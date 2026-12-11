/**
 * @file test_statistics_cli.cpp
 * @author TV1 (Vy)
 * @brief Tests statistics menu integration and historical reporting.
 */

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <cassert>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

#include "core/Date.h"
#include "managers/ExpenseCategoryManager.h"
#include "managers/IncomeSourceManager.h"
#include "managers/TransactionManager.h"
#include "managers/WalletManager.h"
#include "models/Expense.h"
#include "models/Income.h"
#include "ui/StatisticsMenu.h"

// Test Context
struct StatisticsCliContext {
    WalletManager wallets;
    IncomeSourceManager sources;
    ExpenseCategoryManager categories;
    TransactionManager transactions{&wallets, &sources, &categories};
};

// Test Helpers
std::string runStatisticsCli(StatisticsCliContext& context, const std::string& input) {
    std::istringstream inputStream(input);
    std::ostringstream outputStream;

    std::streambuf* oldInput = std::cin.rdbuf(inputStream.rdbuf());
    std::streambuf* oldOutput = std::cout.rdbuf(outputStream.rdbuf());

    StatisticsMenu menu;

    menu.run(context.transactions, context.wallets, context.sources, context.categories);

    std::cin.rdbuf(oldInput);
    std::cout.rdbuf(oldOutput);

    return outputStream.str();
}

// Statistics CLI Tests
void testReportWorkflow() {
    StatisticsCliContext context;

    assert(context.wallets.addWallet("Cash", 100000) == 1);
    assert(context.sources.addIncomeSource("Salary") == 1);
    assert(context.sources.addIncomeSource("Bonus") == 2);
    assert(context.categories.addExpenseCategory("Food") == 1);
    assert(context.categories.addExpenseCategory("Rent") == 2);

    assert(context.transactions.addIncome(Income(0, Date(1, 11, 2026), 50000, "", 1, 1)));
    assert(context.transactions.addIncome(Income(0, Date(1, 11, 2025), 10000, "", 1, 2)));
    assert(context.transactions.addExpense(Expense(0, Date(2, 11, 2026), 20000, "", 1, 1)));
    assert(context.transactions.addExpense(Expense(0, Date(2, 11, 2025), 5000, "", 1, 2)));

    // Historical records must remain available in reports.
    assert(context.sources.deleteIncomeSource(1));
    assert(context.categories.deleteExpenseCategory(1));

    const std::string annual = runStatisticsCli(context, "3\n2026 2025 2026\n");
    const std::string income = runStatisticsCli(context, "4\n2026 2025 2026\n");
    const std::string expense = runStatisticsCli(context, "5\n2026 2025 2026\n");

    assert(annual.find(
        "Year: 2025\n"
        "Total Income: 10,000 VND\n"
        "Total Expense: 5,000 VND\n"
        "Net Balance: 5,000 VND") != std::string::npos);

    assert(annual.find(
        "Year: 2026\n"
        "Total Income: 50,000 VND\n"
        "Total Expense: 20,000 VND\n"
        "Net Balance: 30,000 VND") != std::string::npos);

    assert(income.find(
        "=== INCOME BY SOURCE ===\n"
        "Total Income: 60,000 VND\n"
        "Salary (ID 1): 50,000 VND\n"
        "Bonus (ID 2): 10,000 VND") != std::string::npos);
    assert(expense.find(
        "=== EXPENSES BY CATEGORY ===\n"
        "Total Expense: 25,000 VND\n"
        "Food (ID 1): 20,000 VND\n"
        "Rent (ID 2): 5,000 VND") != std::string::npos);

    assert(context.transactions.getTransactionCount() == 4);
    assert(context.wallets.getWalletBalance(1) == 135000);

    assert(!context.sources.exists(1));
    assert(!context.categories.exists(1));
}

void testReportNavigation() {
    StatisticsCliContext context;

    const std::string output = runStatisticsCli(context,
        "9\n"
        "3\n"
        "abc\n"
        "-2026\n"
        "0\n"
        "4\n2026\n"
        "5\n2026\n"
        "0\n");

    assert(output.find("Enter an integer from 0 to 5:") != std::string::npos);
    assert(output.find("Enter positive years separated by spaces, or 0 to go back.") != std::string::npos);
    assert(output.find("=== ANNUAL OVERVIEW ===") == std::string::npos);
    assert(output.find("=== INCOME BY SOURCE ===\nTotal Income: 0 VND\nNo matching transactions.")
           != std::string::npos);
    assert(output.find("=== EXPENSES BY CATEGORY ===") == std::string::npos);

    const std::string expense = runStatisticsCli(context, "5\n2026\n");
    assert(expense.find("=== EXPENSES BY CATEGORY ===\nTotal Expense: 0 VND\nNo matching transactions.")
           != std::string::npos);
}

void testAggregateBreakdownOverflow() {
    StatisticsCliContext context;
    const int walletId = context.wallets.addWallet("Cash");
    const int salaryId = context.sources.addIncomeSource("Salary");
    const int bonusId = context.sources.addIncomeSource("Bonus");
    const int rentId = context.categories.addExpenseCategory("Rent");
    const int foodId = context.categories.addExpenseCategory("Food");
    const Money MAX_AMOUNT = std::numeric_limits<Money>::max();
    const Date first(1, 1, 2025);
    const Date second(1, 1, 2026);

    // Offset each income with an expense so the wallet balance stays in range.
    assert(context.transactions.addIncome(Income(0, first, MAX_AMOUNT, "", walletId, salaryId)));
    assert(context.transactions.addExpense(Expense(0, first, MAX_AMOUNT, "", walletId, rentId)));
    assert(context.transactions.addIncome(Income(0, second, 1, "", walletId, bonusId)));
    assert(context.transactions.addExpense(Expense(0, second, 1, "", walletId, foodId)));

    const std::string exactIncome = runStatisticsCli(context, "4\n2025\n");
    const std::string exactExpense = runStatisticsCli(context, "5\n2025\n");
    assert(exactIncome.find("Total Income: 9,223,372,036,854,775,807 VND") != std::string::npos);
    assert(exactExpense.find("Total Expense: 9,223,372,036,854,775,807 VND") != std::string::npos);

    const std::string error = "Unable to calculate breakdown. Total amount is out of range.";
    const std::string income = runStatisticsCli(context, "4\n2025 2026\n0\n");
    const std::string expense = runStatisticsCli(context, "5\n2025 2026\n0\n");
    assert(income.find(error) != std::string::npos && income.find("Total Income:") == std::string::npos);
    assert(expense.find(error) != std::string::npos && expense.find("Total Expense:") == std::string::npos);
    assert(context.transactions.getTransactionCount() == 4);
    assert(context.wallets.getWalletBalance(walletId) == 0);
}

int main() {
    std::cout << "===== STATISTICS CLI TESTS =====\n";

    testReportWorkflow();
    std::cout << "PASS: Statistics reports and historical references\n";

    testReportNavigation();
    std::cout << "PASS: Input validation and report navigation\n";

    testAggregateBreakdownOverflow();
    std::cout << "PASS: Aggregate breakdown overflow and exact limit\n";

    std::cout << "\nAll 3 statistics CLI test groups passed!\n";

    return 0;
}
