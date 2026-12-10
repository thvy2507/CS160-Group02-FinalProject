/**
 * @file test_display_names.cpp
 * @author TV3
 * @brief Tests that transactions and recurring transactions display names instead of IDs
 * @note Week 5 - covers rename, delete (historical lookup) and unknown references
 */

#include <cassert>
#include <iostream>
#include <sstream>
#include <string>

#include "core/Date.h"
#include "managers/ExpenseCategoryManager.h"
#include "managers/IncomeSourceManager.h"
#include "managers/RecurringTransactionManager.h"
#include "managers/TransactionFormatter.h"
#include "managers/TransactionManager.h"
#include "managers/WalletManager.h"
#include "models/Expense.h"
#include "models/Income.h"
#include "models/RecurringTransaction.h"

// Test Context
struct DisplayTestContext {
    WalletManager wallets;
    IncomeSourceManager sources;
    ExpenseCategoryManager categories;
    TransactionManager transactions;
    RecurringTransactionManager recurring;

    int walletId;
    int sourceId;
    int categoryId;

    DisplayTestContext()
        : transactions(&wallets, &sources, &categories),
          recurring(&wallets, &sources, &categories) {
        walletId = wallets.addWallet("Cash", 1000000);
        sourceId = sources.addIncomeSource("Salary");
        categoryId = categories.addExpenseCategory("Food");

        assert(walletId > 0);
        assert(sourceId > 0);
        assert(categoryId > 0);

        assert(transactions.addIncome(
            Income(0, Date(5, 1, 2026), 50000, "January pay", walletId, sourceId)));
        assert(transactions.addExpense(
            Expense(0, Date(6, 1, 2026), 20000, "Lunch", walletId, categoryId)));
        assert(recurring.createRecurringTransaction(
            RecurringTransaction(0, TransactionType::EXPENSE, 3000, "Rice", walletId,
                                 categoryId, Date(1, 1, 2026), 1)));
    }
};

// Test Helpers
bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

// Runs a function and returns everything it printed
template <typename Function>
std::string captureOutput(Function function) {
    std::ostringstream buffer;
    std::streambuf* oldOutput = std::cout.rdbuf(buffer.rdbuf());

    function();

    std::cout.rdbuf(oldOutput);
    return buffer.str();
}

std::string viewAllTransactions(const DisplayTestContext& context) {
    return captureOutput([&]() { context.transactions.viewAllTransactions(); });
}

std::string viewAllRecurring(const DisplayTestContext& context) {
    return captureOutput([&]() { context.recurring.viewAllRecurringTransactions(); });
}

// Display Tests
void testNamesAreShown() {
    DisplayTestContext context;

    const std::string output = viewAllTransactions(context);

    assert(contains(output,
        "ID: 1 | Income | 05/01/2026 | Wallet: Cash | Source: Salary | 50,000 VND | January pay"));
    assert(contains(output,
        "ID: 2 | Expense | 06/01/2026 | Wallet: Cash | Category: Food | 20,000 VND | Lunch"));
    assert(!contains(output, "Wallet: 1"));

    std::cout << "PASS: Transactions show wallet, source and category names\n";
}

void testIdsStayInternal() {
    DisplayTestContext context;

    const Transaction* income = context.transactions.getTransactionById(1);
    const Transaction* expense = context.transactions.getTransactionById(2);

    assert(income != nullptr && expense != nullptr);
    assert(income->getWalletId() == context.walletId);
    assert(static_cast<const Income*>(income)->getIncomeSourceId() == context.sourceId);
    assert(static_cast<const Expense*>(expense)->getExpenseCategoryId() == context.categoryId);

    std::cout << "PASS: IDs are still stored inside the transactions\n";
}

void testRenameIsVisible() {
    DisplayTestContext context;

    assert(context.wallets.editWalletName(context.walletId, "Savings"));
    assert(context.sources.editIncomeSource(context.sourceId, "Job"));
    assert(context.categories.editExpenseCategory(context.categoryId, "Groceries"));

    const std::string output = viewAllTransactions(context);

    assert(contains(output, "Wallet: Savings | Source: Job"));
    assert(contains(output, "Wallet: Savings | Category: Groceries"));
    assert(!contains(output, "Cash"));

    const std::string recurringOutput = viewAllRecurring(context);

    assert(contains(recurringOutput, "Wallet: Savings | Category: Groceries"));

    std::cout << "PASS: Renamed master data is shown with the new name\n";
}

void testDeletedNamesAreKept() {
    DisplayTestContext context;

    assert(context.sources.deleteIncomeSource(context.sourceId));
    assert(context.categories.deleteExpenseCategory(context.categoryId));
    assert(context.wallets.deleteWallet(context.walletId));

    const std::string output = viewAllTransactions(context);

    assert(contains(output, "Wallet: Cash (deleted) | Source: Salary (deleted)"));
    assert(contains(output, "Wallet: Cash (deleted) | Category: Food (deleted)"));

    const std::string recurringOutput = viewAllRecurring(context);

    assert(contains(recurringOutput, "Wallet: Cash (deleted) | Category: Food (deleted)"));

    // The IDs and the number of records do not change
    assert(context.transactions.getTransactionCount() == 2);
    assert(context.transactions.getTransactionById(1)->getWalletId() == context.walletId);

    std::cout << "PASS: Deleted master data keeps its name and is marked as deleted\n";
}

void testRecurringList() {
    DisplayTestContext context;

    const std::string output = viewAllRecurring(context);

    assert(contains(output,
        "ID: 1 | Expense | Wallet: Cash | Category: Food | 3,000 VND | Rice | Day 1 of each month"));
    assert(contains(output, "Start: 01/01/2026 | End: none | Last generated: never | Active"));

    std::cout << "PASS: Recurring list shows meaningful names\n";
}

void testGeneratedTransactionsShowNames() {
    DisplayTestContext context;

    assert(context.recurring.generateMonthlyTransactions(Date(1, 2, 2026), context.transactions));

    const std::string output = viewAllTransactions(context);

    assert(contains(output,
        "Expense | 01/02/2026 | Wallet: Cash | Category: Food | 3,000 VND | Rice"));

    std::cout << "PASS: Generated transactions show names\n";
}

void testUnknownReferences() {
    assert(TransactionFormatter::getWalletLabel(nullptr, 7) == "Unknown (ID 7)");
    assert(TransactionFormatter::getIncomeSourceLabel(nullptr, 8) == "Unknown (ID 8)");
    assert(TransactionFormatter::getExpenseCategoryLabel(nullptr, 9) == "Unknown (ID 9)");

    WalletManager wallets;
    assert(TransactionFormatter::getWalletLabel(&wallets, 99) == "Unknown (ID 99)");

    std::cout << "PASS: Unknown references show a safe label\n";
}

void testFormatDate() {
    assert(TransactionFormatter::formatDate(Date(5, 1, 2026)) == "05/01/2026");
    assert(TransactionFormatter::formatDate(Date(31, 12, 2026)) == "31/12/2026");

    std::cout << "PASS: Dates use DD/MM/YYYY\n";
}

void testFormatMoney() {
    assert(TransactionFormatter::formatMoney(0) == "0 VND");
    assert(TransactionFormatter::formatMoney(999) == "999 VND");
    assert(TransactionFormatter::formatMoney(50000) == "50,000 VND");
    assert(TransactionFormatter::formatMoney(1234567) == "1,234,567 VND");
    assert(TransactionFormatter::formatMoney(-2500) == "-2,500 VND");

    std::cout << "PASS: Money uses thousands separators\n";
}

void testFailedGenerationMessage() {
    DisplayTestContext context;

    // This expense is larger than the wallet balance, so it cannot be generated
    assert(context.recurring.createRecurringTransaction(
        RecurringTransaction(0, TransactionType::EXPENSE, 5000000, "Too big",
                             context.walletId, context.categoryId, Date(1, 1, 2026), 1)));

    bool success = true;
    const std::string output = captureOutput([&]() {
        success = context.recurring.generateMonthlyTransactions(Date(1, 1, 2026),
                                                                context.transactions);
    });

    assert(!success);
    assert(contains(output, "Could not generate recurring transaction ID 2 for 01/01/2026"));

    std::cout << "PASS: Failed generation prints a message with the schedule ID\n";
}

int main() {
    std::cout << "===== DISPLAY NAME TESTS =====\n\n";

    testNamesAreShown();
    testIdsStayInternal();
    testRenameIsVisible();
    testDeletedNamesAreKept();
    testRecurringList();
    testGeneratedTransactionsShowNames();
    testUnknownReferences();
    testFormatDate();
    testFormatMoney();
    testFailedGenerationMessage();

    std::cout << "\nAll display name tests passed!\n";

    return 0;
}