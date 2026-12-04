/**
 * @file test_breakdown_statistics.cpp
 * @author TV4
 * @brief Tests income and expense breakdowns by year and group ID.
 */

#include <iostream>
#include <limits>

#include "core/Date.h"
#include "core/DynamicArray.h"
#include "managers/ExpenseCategoryManager.h"
#include "managers/IncomeSourceManager.h"
#include "managers/TransactionManager.h"
#include "managers/WalletManager.h"
#include "models/Expense.h"
#include "models/Income.h"
#include "statistics/StatisticsManager.h"

namespace {

struct TestData {
    WalletManager wallets;
    IncomeSourceManager sources;
    ExpenseCategoryManager categories;
    TransactionManager transactions{&wallets, &sources, &categories};
    StatisticsManager statistics;
};

bool check(bool passed, const char* name) {
    std::cout << (passed ? "PASS: " : "FAIL: ") << name << '\n';
    return passed;
}

bool hasTotal(const DynamicArray<BreakdownResult>& rows, int id, long long amount) {
    for (int i = 0; i < rows.getSize(); ++i) {
        if (rows[i].id == id && rows[i].amount == amount) {
            return true;
        }
    }
    return false;
}

bool testGroupedTotals() {
    TestData data;
    const int cash = data.wallets.addWallet("Cash", 500000);
    const int bank = data.wallets.addWallet("Bank", 1000000);
    const int salary = data.sources.addIncomeSource("Salary");
    const int bonus = data.sources.addIncomeSource("Bonus");
    const int food = data.categories.addExpenseCategory("Food");
    const int rent = data.categories.addExpenseCategory("Rent");
    const bool ready =
        data.transactions.addIncome(Income(0, Date(31, 12, 2025), 100000, "", cash, bonus))
        && data.transactions.addIncome(Income(0, Date(1, 10, 2026), 2000000, "", bank, salary))
        && data.transactions.addExpense(Expense(0, Date(3, 10, 2026), 50000, "", cash, food))
        && data.transactions.addExpense(Expense(0, Date(10, 10, 2026), 500000, "", bank, rent))
        && data.transactions.addExpense(Expense(0, Date(31, 10, 2026), 10000, "", cash, food))
        && data.transactions.addIncome(Income(0, Date(1, 11, 2026), 200000, "", cash, bonus))
        && data.transactions.addIncome(Income(0, Date(1, 1, 2027), 1, "", bank, salary))
        && data.transactions.addExpense(Expense(0, Date(1, 1, 2027), 1, "", bank, rent))
        && data.sources.deleteIncomeSource(bonus)
        && data.categories.deleteExpenseCategory(food);
    if (!ready) {
        return check(false, "Set up sample transactions");
    }

    const int countBefore = data.transactions.getTransactionCount();
    const auto cashBefore = data.wallets.getWalletBalance(cash);
    const auto bankBefore = data.wallets.getWalletBalance(bank);
    DynamicArray<int> years;
    years.add(2026);
    years.add(2025);
    years.add(2026);
    DynamicArray<BreakdownResult> rows;

    bool passed = check(data.statistics.calculateIncomeBySource(data.transactions, years, rows)
                        && rows.getSize() == 2
                        && hasTotal(rows, salary, 2000000) && hasTotal(rows, bonus, 300000),
                        "Income groups include historical sources and skip unselected years");
    passed &= check(data.statistics.calculateExpensesByCategory(data.transactions, years, rows)
                     && rows.getSize() == 2
                     && hasTotal(rows, food, 60000) && hasTotal(rows, rent, 500000),
                     "Expense groups include historical categories and count duplicate years once");
    passed &= check(data.transactions.getTransactionCount() == countBefore
                     && data.wallets.getWalletBalance(cash) == cashBefore
                     && data.wallets.getWalletBalance(bank) == bankBefore,
                     "Breakdowns preserve transactions and wallet balances");
    return passed;
}

bool testYearSelection() {
    TestData data;
    DynamicArray<int> years;
    DynamicArray<BreakdownResult> rows;
    rows.add({99, 42});
    bool passed = check(!data.statistics.calculateIncomeBySource(data.transactions, years, rows)
                        && rows.getSize() == 1 && hasTotal(rows, 99, 42),
                        "Empty selection preserves the previous result");

    years.add(2026);
    years.add(0);
    passed &= check(!data.statistics.calculateExpensesByCategory(data.transactions, years, rows)
                     && rows.getSize() == 1 && hasTotal(rows, 99, 42),
                     "Invalid year preserves the previous result");

    years.remove(1);
    passed &= check(data.statistics.calculateExpensesByCategory(data.transactions, years, rows)
                     && rows.empty(), "No matching transactions clear the previous result");
    return passed;
}

bool testOverflow() {
    TestData data;
    const int cash = data.wallets.addWallet("Cash");
    const int salary = data.sources.addIncomeSource("Salary");
    const int food = data.categories.addExpenseCategory("Food");
    const Money MAX_AMOUNT = std::numeric_limits<Money>::max();
    const bool ready =
        data.transactions.addIncome(Income(0, Date(1, 1, 2026), MAX_AMOUNT, "", cash, salary))
        && data.transactions.addExpense(Expense(0, Date(1, 1, 2026), MAX_AMOUNT, "", cash, food))
        && data.transactions.addIncome(Income(0, Date(1, 1, 2027), 1, "", cash, salary))
        && data.transactions.addExpense(Expense(0, Date(1, 1, 2027), 1, "", cash, food));
    if (!ready) {
        return check(false, "Set up overflow transactions");
    }

    DynamicArray<int> years;
    years.add(2026);
    DynamicArray<BreakdownResult> rows;
    bool passed = check(data.statistics.calculateIncomeBySource(data.transactions, years, rows)
                        && rows.getSize() == 1 && hasTotal(rows, salary, MAX_AMOUNT)
                        && data.statistics.calculateExpensesByCategory(data.transactions, years, rows)
                        && rows.getSize() == 1 && hasTotal(rows, food, MAX_AMOUNT),
                        "Both reports accept the exact amount limit");

    rows.clear();
    rows.add({99, 42});
    years.add(2027);
    passed &= check(!data.statistics.calculateIncomeBySource(data.transactions, years, rows)
                     && rows.getSize() == 1 && hasTotal(rows, 99, 42),
                     "Income overflow preserves the previous result");
    passed &= check(!data.statistics.calculateExpensesByCategory(data.transactions, years, rows)
                     && rows.getSize() == 1 && hasTotal(rows, 99, 42),
                     "Expense overflow preserves the previous result");
    return passed;
}

} // namespace

int main() {
    const bool totalsPassed = testGroupedTotals();
    const bool yearsPassed = testYearSelection();
    const bool overflowPassed = testOverflow();
    return totalsPassed && yearsPassed && overflowPassed ? 0 : 1;
}
