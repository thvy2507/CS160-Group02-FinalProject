/**
 * @file test_annual_statistics.cpp
 * @author TV4
 * @brief Tests yearly totals, year selection, and error handling.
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

bool matches(const AnnualResult& row, int year, StatisticsResult expected) {
    return row.year == year
        && row.summary.totalIncome == expected.totalIncome
        && row.summary.totalExpense == expected.totalExpense
        && row.summary.netBalance == expected.netBalance;
}

bool testAnnualTotals() {
    TestData data;
    DynamicArray<int> years;
    DynamicArray<AnnualResult> result;
    years.add(2026);

    if (!check(data.statistics.calculateAnnualOverview(data.transactions, years, result)
               && result.getSize() == 1 && matches(result[0], 2026, {0, 0, 0}),
               "Empty dataset returns zero totals")) {
        return false;
    }

    const int wallet = data.wallets.addWallet("Cash", 1000);
    const int source = data.sources.addIncomeSource("Salary");
    const int category = data.categories.addExpenseCategory("Food");
    const bool ready =
        data.transactions.addIncome(Income(0, Date(31, 12, 2025), 100, "", wallet, source))
        && data.transactions.addIncome(Income(0, Date(1, 1, 2026), 500, "", wallet, source))
        && data.transactions.addExpense(Expense(0, Date(31, 12, 2026), 600, "", wallet, category));
    if (!ready) {
        return check(false, "Set up sample transactions");
    }

    const auto balanceBefore = data.wallets.getWalletBalance(wallet);
    const int countBefore = data.transactions.getTransactionCount();
    bool passed = check(data.statistics.calculateAnnualOverview(data.transactions, years, result)
                        && result.getSize() == 1 && matches(result[0], 2026, {500, 600, -100}),
                        "Single year includes both date boundaries");

    years.add(2027);
    years.add(2025);
    years.add(2026);
    passed &= check(data.statistics.calculateAnnualOverview(data.transactions, years, result)
                     && result.getSize() == 3
                     && matches(result[0], 2025, {100, 0, 100})
                     && matches(result[1], 2026, {500, 600, -100})
                     && matches(result[2], 2027, {0, 0, 0}),
                     "Multiple years are sorted and deduplicated");

    passed &= check(data.transactions.getTransactionCount() == countBefore
                     && data.wallets.getWalletBalance(wallet) == balanceBefore,
                     "Statistics preserve transactions and wallet balance");
    return passed;
}

bool testInvalidYears() {
    TestData data;
    DynamicArray<int> years;
    DynamicArray<AnnualResult> result;
    result.add({2024, {70, 30, 40}});

    bool passed = check(!data.statistics.calculateAnnualOverview(data.transactions, years, result)
                        && result.getSize() == 1 && matches(result[0], 2024, {70, 30, 40}),
                        "Empty selection preserves the previous result");

    years.add(2025);
    years.add(0);
    passed &= check(!data.statistics.calculateAnnualOverview(data.transactions, years, result)
                     && result.getSize() == 1 && matches(result[0], 2024, {70, 30, 40}),
                     "Invalid year preserves the previous result");
    return passed;
}

bool testAnnualOverflow() {
    TestData data;
    const int wallet = data.wallets.addWallet("Cash");
    const int source = data.sources.addIncomeSource("Salary");
    const int category = data.categories.addExpenseCategory("Food");
    const Money MAX_AMOUNT = std::numeric_limits<Money>::max();

    const bool ready =
        data.transactions.addIncome(Income(0, Date(1, 1, 2026), MAX_AMOUNT, "", wallet, source))
        && data.transactions.addExpense(Expense(0, Date(2, 1, 2026), MAX_AMOUNT, "", wallet, category))
        && data.transactions.addIncome(Income(0, Date(3, 1, 2026), 1, "", wallet, source));
    if (!ready) {
        return check(false, "Set up overflow transactions");
    }

    DynamicArray<int> years;
    years.add(2025);
    years.add(2026);
    DynamicArray<AnnualResult> result;
    result.add({2024, {70, 30, 40}});
    return check(!data.statistics.calculateAnnualOverview(data.transactions, years, result)
                 && result.getSize() == 1 && matches(result[0], 2024, {70, 30, 40}),
                 "Annual overflow preserves the previous result");
}

} // namespace

int main() {
    const bool totalsPassed = testAnnualTotals();
    const bool invalidYearsPassed = testInvalidYears();
    const bool overflowPassed = testAnnualOverflow();
    return totalsPassed && invalidYearsPassed && overflowPassed ? 0 : 1;
}
