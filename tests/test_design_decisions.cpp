/**
 * @file test_design_decisions.cpp
 * @author TV3
 * @brief Tests two agreed behaviours: back-filling after reactivation and editing with deleted references
 * @note Week 5 - these tests keep the documented design decisions from changing by accident
 */

#include <cassert>
#include <iostream>

#include "core/Date.h"
#include "managers/ExpenseCategoryManager.h"
#include "managers/IncomeSourceManager.h"
#include "managers/RecurringTransactionManager.h"
#include "managers/TransactionManager.h"
#include "managers/WalletManager.h"
#include "models/Expense.h"
#include "models/Income.h"
#include "models/RecurringTransaction.h"

// Test Context
// Each test creates its own context, so the tests do not affect each other
struct DecisionTestContext {
    WalletManager wallets;
    IncomeSourceManager sources;
    ExpenseCategoryManager categories;
    TransactionManager transactions;
    RecurringTransactionManager recurring;

    int walletId;
    int sourceId;
    int categoryId;

    DecisionTestContext()
        : transactions(&wallets, &sources, &categories),
          recurring(&wallets, &sources, &categories) {
        walletId = wallets.addWallet("Cash", 100000);
        sourceId = sources.addIncomeSource("Salary");
        categoryId = categories.addExpenseCategory("Food");

        assert(walletId > 0);
        assert(sourceId > 0);
        assert(categoryId > 0);
    }
};

// Decision 1: a schedule that is switched back on generates the months it missed
void testReactivationGeneratesMissedMonths() {
    DecisionTestContext context;

    // Income of 1000 VND on the 5th of every month, created as inactive
    RecurringTransaction paused(0, TransactionType::INCOME, 1000, "Salary",
                                context.walletId, context.sourceId, Date(5, 1, 2026), 5);
    paused.setActive(false);
    assert(context.recurring.createRecurringTransaction(paused));

    // While it is inactive nothing is generated and nothing is remembered
    assert(context.recurring.generateMonthlyTransactions(Date(5, 3, 2026), context.transactions));
    assert(context.transactions.getTransactionCount() == 0);
    assert(!context.recurring.getRecurringTransactionById(1)->hasLastGeneratedDate());

    // Switch it back on (the same values, only the status changes)
    RecurringTransaction active(0, TransactionType::INCOME, 1000, "Salary",
                                context.walletId, context.sourceId, Date(5, 1, 2026), 5);
    active.setActive(true);
    assert(context.recurring.editRecurringTransaction(1, active));

    // January, February and March are generated now (the months missed while inactive)
    assert(context.recurring.generateMonthlyTransactions(Date(5, 3, 2026), context.transactions));
    assert(context.transactions.getTransactionCount() == 3);
    assert(context.transactions.getTransactionAt(0)->getDate() == Date(5, 1, 2026));
    assert(context.transactions.getTransactionAt(1)->getDate() == Date(5, 2, 2026));
    assert(context.transactions.getTransactionAt(2)->getDate() == Date(5, 3, 2026));
    assert(context.wallets.getWalletBalance(context.walletId) == 103000);

    // Running again creates nothing new
    assert(context.recurring.generateMonthlyTransactions(Date(5, 3, 2026), context.transactions));
    assert(context.transactions.getTransactionCount() == 3);

    std::cout << "PASS: Reactivated schedule generates the missed months once\n";
}

// Decision 2: an edit must use an active source or category; a deleted one is rejected
void testEditWithDeletedIncomeSource() {
    DecisionTestContext context;

    assert(context.transactions.addIncome(
        Income(0, Date(5, 1, 2026), 50000, "Original", context.walletId, context.sourceId)));
    const int bonusId = context.sources.addIncomeSource("Bonus");
    assert(bonusId > 0);

    assert(context.sources.deleteIncomeSource(context.sourceId));

    // Keeping the deleted source is rejected, even if only the description changes
    Income keepDeleted(1, Date(5, 1, 2026), 50000, "Changed", context.walletId, context.sourceId);
    assert(!context.transactions.editIncome(1, keepDeleted));

    // The transaction and the wallet are unchanged
    const Transaction* record = context.transactions.getTransactionById(1);
    assert(record != nullptr);
    assert(record->getDescription() == "Original");
    assert(context.transactions.getTransactionCount() == 1);
    assert(context.wallets.getWalletBalance(context.walletId) == 150000);

    // Choosing an active source works
    Income useBonus(1, Date(5, 1, 2026), 50000, "Changed", context.walletId, bonusId);
    assert(context.transactions.editIncome(1, useBonus));
    assert(context.transactions.getTransactionById(1)->getDescription() == "Changed");
    assert(context.wallets.getWalletBalance(context.walletId) == 150000);

    std::cout << "PASS: Edit with a deleted income source is rejected\n";
}

void testEditWithDeletedExpenseCategory() {
    DecisionTestContext context;

    assert(context.transactions.addExpense(
        Expense(0, Date(6, 1, 2026), 20000, "Original", context.walletId, context.categoryId)));
    const int travelId = context.categories.addExpenseCategory("Travel");
    assert(travelId > 0);

    assert(context.categories.deleteExpenseCategory(context.categoryId));

    // Keeping the deleted category is rejected, even if only the description changes
    Expense keepDeleted(1, Date(6, 1, 2026), 20000, "Changed", context.walletId, context.categoryId);
    assert(!context.transactions.editExpense(1, keepDeleted));

    const Transaction* record = context.transactions.getTransactionById(1);
    assert(record != nullptr);
    assert(record->getDescription() == "Original");
    assert(context.transactions.getTransactionCount() == 1);
    assert(context.wallets.getWalletBalance(context.walletId) == 80000);

    // Choosing an active category works
    Expense useTravel(1, Date(6, 1, 2026), 20000, "Changed", context.walletId, travelId);
    assert(context.transactions.editExpense(1, useTravel));
    assert(context.transactions.getTransactionById(1)->getDescription() == "Changed");
    assert(context.wallets.getWalletBalance(context.walletId) == 80000);

    std::cout << "PASS: Edit with a deleted expense category is rejected\n";
}

int main() {
    std::cout << "===== DESIGN DECISION TESTS =====\n\n";

    testReactivationGeneratesMissedMonths();
    testEditWithDeletedIncomeSource();
    testEditWithDeletedExpenseCategory();

    std::cout << "\nAll design decision tests passed!\n";

    return 0;
}