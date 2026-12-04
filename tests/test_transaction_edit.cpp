/**
 * @file test_transaction_edit.cpp
 * @author TV3
 * @brief Tests editing and deleting transactions, wallet balances and rollback
 */

#include <cassert>
#include <iostream>
#include <limits>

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
// Each test creates its own context, so the tests do not affect each other.
// Cash starts with 10000 VND and Bank with 5000 VND
struct EditTestContext {
    WalletManager wallets;
    IncomeSourceManager sources;
    ExpenseCategoryManager categories;
    TransactionManager transactions;
    RecurringTransactionManager recurring;

    int cashId;
    int bankId;
    int salaryId;
    int bonusId;
    int foodId;

    EditTestContext()
        : transactions(&wallets, &sources, &categories),
          recurring(&wallets, &sources, &categories) {
        cashId = wallets.addWallet("Cash", 10000);
        bankId = wallets.addWallet("Bank", 5000);
        salaryId = sources.addIncomeSource("Salary");
        bonusId = sources.addIncomeSource("Bonus");
        foodId = categories.addExpenseCategory("Food");

        assert(cashId > 0 && bankId > 0);
        assert(salaryId > 0 && bonusId > 0);
        assert(foodId > 0);
    }

    // Adds an income to a wallet. The new transaction has the last ID
    int addIncome(int walletId, long long amount) {
        const Income income(0, Date(1, 3, 2026), amount, "Income", walletId, salaryId);
        assert(transactions.addIncome(income));
        return transactions.getTransactionAt(transactions.getTransactionCount() - 1)->getId();
    }

    int addExpense(int walletId, long long amount) {
        const Expense expense(0, Date(2, 3, 2026), amount, "Expense", walletId, foodId);
        assert(transactions.addExpense(expense));
        return transactions.getTransactionAt(transactions.getTransactionCount() - 1)->getId();
    }

    long long balance(int walletId) const {
        return wallets.getWalletBalance(walletId);
    }
};

// Test Helpers
Income makeIncome(const EditTestContext& context, int walletId, long long amount) {
    return Income(0, Date(10, 4, 2026), amount, "Edited income", walletId, context.bonusId);
}

Expense makeExpense(const EditTestContext& context, int walletId, long long amount) {
    return Expense(0, Date(11, 4, 2026), amount, "Edited expense", walletId, context.foodId);
}

// Checks that a transaction still has its original values (a failed edit changes nothing)
void checkUnchanged(const EditTestContext& context, int id, long long amount, int walletId) {
    const Transaction* transaction = context.transactions.getTransactionById(id);
    assert(transaction != nullptr);
    assert(transaction->getAmount() == amount);
    assert(transaction->getWalletId() == walletId);
    assert(transaction->getDate() == Date(1, 3, 2026) ||
           transaction->getDate() == Date(2, 3, 2026));
}

// Edit Tests
void testEditIncome() {
    EditTestContext context;
    const int id = context.addIncome(context.cashId, 3000);  // Cash 13000

    // Lower the amount, change the other fields too
    assert(context.transactions.editIncome(id, makeIncome(context, context.cashId, 2000)));
    assert(context.balance(context.cashId) == 12000);

    const Transaction* edited = context.transactions.getTransactionById(id);
    assert(edited->getId() == id);
    assert(edited->getAmount() == 2000);
    assert(edited->getDate() == Date(10, 4, 2026));
    assert(edited->getDescription() == "Edited income");
    assert(static_cast<const Income*>(edited)->getIncomeSourceId() == context.bonusId);

    // Raise the amount
    assert(context.transactions.editIncome(id, makeIncome(context, context.cashId, 5000)));
    assert(context.balance(context.cashId) == 15000);
    assert(context.transactions.getTransactionCount() == 1);

    std::cout << "PASS: Edit income\n";
}

void testEditIncomeToOtherWallet() {
    EditTestContext context;
    const int id = context.addIncome(context.cashId, 3000);  // Cash 13000, Bank 5000

    assert(context.transactions.editIncome(id, makeIncome(context, context.bankId, 4000)));
    assert(context.balance(context.cashId) == 10000);
    assert(context.balance(context.bankId) == 9000);
    assert(context.transactions.getTransactionById(id)->getWalletId() == context.bankId);

    std::cout << "PASS: Edit income to another wallet\n";
}

void testEditExpense() {
    EditTestContext context;
    const int id = context.addExpense(context.cashId, 4000);  // Cash 6000

    assert(context.transactions.editExpense(id, makeExpense(context, context.cashId, 1000)));
    assert(context.balance(context.cashId) == 9000);

    // Spend everything that is left
    assert(context.transactions.editExpense(id, makeExpense(context, context.cashId, 10000)));
    assert(context.balance(context.cashId) == 0);

    // Move to the other wallet
    assert(context.transactions.editExpense(id, makeExpense(context, context.bankId, 2000)));
    assert(context.balance(context.cashId) == 10000);
    assert(context.balance(context.bankId) == 3000);

    const Transaction* edited = context.transactions.getTransactionById(id);
    assert(edited->getDescription() == "Edited expense");
    assert(edited->getDate() == Date(11, 4, 2026));

    std::cout << "PASS: Edit expense\n";
}

void testEditExpenseInsufficientBalance() {
    EditTestContext context;
    const int id = context.addExpense(context.cashId, 4000);  // Cash 6000

    // 10001 is more than the wallet can ever pay: rollback must restore everything
    assert(!context.transactions.editExpense(id, makeExpense(context, context.cashId, 10001)));
    assert(context.balance(context.cashId) == 6000);
    checkUnchanged(context, id, 4000, context.cashId);

    // Same for a move to a wallet that has too little money
    assert(!context.transactions.editExpense(id, makeExpense(context, context.bankId, 5001)));
    assert(context.balance(context.cashId) == 6000);
    assert(context.balance(context.bankId) == 5000);
    checkUnchanged(context, id, 4000, context.cashId);

    std::cout << "PASS: Edit expense with insufficient balance is rolled back\n";
}

void testEditIncomeAlreadySpent() {
    EditTestContext context;
    const int incomeId = context.addIncome(context.cashId, 3000);  // Cash 13000
    context.addExpense(context.cashId, 12000);                     // Cash 1000

    // 3000 -> 2500 leaves 500: allowed
    assert(context.transactions.editIncome(incomeId, makeIncome(context, context.cashId, 2500)));
    assert(context.balance(context.cashId) == 500);

    // 2500 -> 1000 would need 1500 from a wallet that has 500: rejected
    assert(!context.transactions.editIncome(incomeId, makeIncome(context, context.cashId, 1000)));
    assert(context.balance(context.cashId) == 500);
    assert(context.transactions.getTransactionById(incomeId)->getAmount() == 2500);

    // Moving the income away would also take money that is already spent
    assert(!context.transactions.editIncome(incomeId, makeIncome(context, context.bankId, 2500)));
    assert(context.balance(context.cashId) == 500);
    assert(context.balance(context.bankId) == 5000);

    std::cout << "PASS: Edit income whose money was already spent\n";
}

void testEditOverflow() {
    // A separate context: the huge wallet must be the only one
    WalletManager wallets;
    IncomeSourceManager sources;
    ExpenseCategoryManager categories;
    TransactionManager transactions(&wallets, &sources, &categories);

    const long long maxMoney = std::numeric_limits<long long>::max();
    const int hugeId = wallets.addWallet("Huge", maxMoney - 1000);
    const int sourceId = sources.addIncomeSource("Salary");
    assert(hugeId > 0 && sourceId > 0);

    const Income income(0, Date(1, 3, 2026), 500, "Income", hugeId, sourceId);
    assert(transactions.addIncome(income));

    // The new amount would be more than a 64-bit balance can hold
    const Income tooBig(0, Date(1, 3, 2026), 2000, "Too big", hugeId, sourceId);
    assert(!transactions.editIncome(1, tooBig));
    assert(wallets.getWalletBalance(hugeId) == maxMoney - 500);
    assert(transactions.getTransactionById(1)->getAmount() == 500);

    // Deleting an income only removes money, so it is allowed
    assert(transactions.deleteTransaction(1));
    assert(wallets.getWalletBalance(hugeId) == maxMoney - 1000);

    std::cout << "PASS: Edit that would overflow is rejected\n";
}

void testEditIntermediateOverflow() {
    WalletManager wallets;
    IncomeSourceManager sources;
    ExpenseCategoryManager categories;
    TransactionManager transactions(&wallets, &sources, &categories);

    const Money maxMoney = std::numeric_limits<Money>::max();
    const int walletId = wallets.addWallet("Cash", maxMoney - 1000);
    const int sourceId = sources.addIncomeSource("Salary");

    Income income(0, Date(1, 3, 2026), 1000, "Income", walletId, sourceId);

    assert(transactions.addIncome(income));
    assert(wallets.getWalletBalance(walletId) == maxMoney);

    Income updated(0, Date(1, 3, 2026), 500, "Edited income", walletId, sourceId);

    assert(transactions.editIncome(1, updated));
    assert(wallets.getWalletBalance(walletId) == maxMoney - 500);
    assert(transactions.getTransactionById(1)->getAmount() == 500);

    std::cout << "PASS: Edit with intermediate overflow but valid final balance\n";
}

void testEditInvalidValues() {
    EditTestContext context;
    const int incomeId = context.addIncome(context.cashId, 3000);   // Cash 13000
    const int expenseId = context.addExpense(context.bankId, 1000);  // Bank 4000

    // Unknown ID
    assert(!context.transactions.editIncome(99, makeIncome(context, context.cashId, 100)));
    assert(!context.transactions.editExpense(99, makeExpense(context, context.cashId, 100)));

    // Wrong kind: an income cannot be edited as an expense and the other way round
    assert(!context.transactions.editExpense(incomeId, makeExpense(context, context.cashId, 100)));
    assert(!context.transactions.editIncome(expenseId, makeIncome(context, context.cashId, 100)));

    // Amount must be positive
    assert(!context.transactions.editIncome(incomeId, makeIncome(context, context.cashId, 0)));
    assert(!context.transactions.editIncome(incomeId, makeIncome(context, context.cashId, -5)));
    assert(!context.transactions.editExpense(expenseId, makeExpense(context, context.bankId, 0)));

    // Wallet, source and category must exist
    assert(!context.transactions.editIncome(incomeId, makeIncome(context, 99, 100)));
    const Income badSource(0, Date(1, 3, 2026), 100, "Bad", context.cashId, 99);
    assert(!context.transactions.editIncome(incomeId, badSource));
    const Expense badCategory(0, Date(1, 3, 2026), 100, "Bad", context.bankId, 99);
    assert(!context.transactions.editExpense(expenseId, badCategory));

    // Nothing changed
    assert(context.balance(context.cashId) == 13000);
    assert(context.balance(context.bankId) == 4000);
    checkUnchanged(context, incomeId, 3000, context.cashId);
    checkUnchanged(context, expenseId, 1000, context.bankId);

    std::cout << "PASS: Edit with invalid values changes nothing\n";
}

void testDeletedWalletTransactions() {
    EditTestContext context;
    const int incomeId = context.addIncome(context.bankId, 1000);  // Bank 6000
    assert(context.wallets.deleteWallet(context.bankId));

    // The wallet cannot be adjusted any more, so edit and delete are rejected
    assert(!context.transactions.editIncome(incomeId, makeIncome(context, context.bankId, 500)));
    assert(!context.transactions.editIncome(incomeId, makeIncome(context, context.cashId, 1000)));
    assert(!context.transactions.deleteTransaction(incomeId));
    assert(context.balance(context.cashId) == 10000);
    assert(context.transactions.getTransactionCount() == 1);
    checkUnchanged(context, incomeId, 1000, context.bankId);

    std::cout << "PASS: Transactions of a deleted wallet cannot be edited or deleted\n";
}

// Delete Tests
void testDeleteTransaction() {
    EditTestContext context;
    const int incomeId = context.addIncome(context.cashId, 3000);   // Cash 13000
    const int expenseId = context.addExpense(context.cashId, 4000);  // Cash 9000

    // Deleting an expense gives the money back
    assert(context.transactions.deleteTransaction(expenseId));
    assert(context.balance(context.cashId) == 13000);
    assert(context.transactions.getTransactionById(expenseId) == nullptr);
    assert(context.transactions.getTransactionCount() == 1);

    // Deleting an income removes the money
    assert(context.transactions.deleteTransaction(incomeId));
    assert(context.balance(context.cashId) == 10000);
    assert(context.transactions.getTransactionCount() == 0);

    // The same ID cannot be deleted twice
    assert(!context.transactions.deleteTransaction(incomeId));
    assert(!context.transactions.deleteTransaction(99));
    assert(context.balance(context.cashId) == 10000);

    std::cout << "PASS: Delete transaction\n";
}

void testDeleteIncomeAlreadySpent() {
    EditTestContext context;
    const int incomeId = context.addIncome(context.cashId, 3000);        // Cash 13000
    const int expenseId = context.addExpense(context.cashId, 12000);     // Cash 1000

    // 3000 cannot be taken from a wallet with 1000: nothing is deleted
    assert(!context.transactions.deleteTransaction(incomeId));
    assert(context.balance(context.cashId) == 1000);
    assert(context.transactions.getTransactionCount() == 2);

    // After the expense is deleted, the income can be deleted
    assert(context.transactions.deleteTransaction(expenseId));
    assert(context.transactions.deleteTransaction(incomeId));
    assert(context.balance(context.cashId) == 10000);

    std::cout << "PASS: Delete income whose money was already spent\n";
}

void testIdsAfterDelete() {
    EditTestContext context;
    context.addIncome(context.cashId, 100);
    context.addIncome(context.cashId, 100);
    const int lastId = context.addIncome(context.cashId, 100);
    assert(lastId == 3);

    // IDs of deleted transactions are not used again in the same session
    assert(context.transactions.deleteTransaction(lastId));
    assert(context.addIncome(context.cashId, 100) == 4);

    std::cout << "PASS: IDs are not reused after delete\n";
}

// Generated transactions are normal transactions, so they can be edited and deleted.
// Deleting one must not make the recurring schedule create it again
void testGeneratedTransactions() {
    EditTestContext context;
    const RecurringTransaction salary(0, TransactionType::INCOME, 1000, "Salary",
                                      context.cashId, context.salaryId, Date(5, 1, 2026), 5);
    assert(context.recurring.createRecurringTransaction(salary));
    assert(context.recurring.generateMonthlyTransactions(Date(20, 1, 2026), context.transactions));
    assert(context.transactions.getTransactionCount() == 1);
    assert(context.balance(context.cashId) == 11000);

    const int id = context.transactions.getTransactionAt(0)->getId();
    assert(context.transactions.editIncome(id, makeIncome(context, context.cashId, 1500)));
    assert(context.balance(context.cashId) == 11500);

    assert(context.transactions.deleteTransaction(id));
    assert(context.balance(context.cashId) == 10000);

    // The schedule remembers January, so it is not generated again
    assert(context.recurring.generateMonthlyTransactions(Date(20, 1, 2026), context.transactions));
    assert(context.transactions.getTransactionCount() == 0);
    assert(context.balance(context.cashId) == 10000);

    // The next month is generated as usual
    assert(context.recurring.generateMonthlyTransactions(Date(20, 2, 2026), context.transactions));
    assert(context.transactions.getTransactionCount() == 1);

    std::cout << "PASS: Edit and delete of generated transactions\n";
}

int main() {
    std::cout << "===== TRANSACTION EDIT / DELETE TESTS =====\n\n";

    testEditIncome();
    testEditIncomeToOtherWallet();
    testEditExpense();
    testEditExpenseInsufficientBalance();
    testEditIncomeAlreadySpent();
    testEditOverflow();
    testEditIntermediateOverflow();
    testEditInvalidValues();
    testDeletedWalletTransactions();
    testDeleteTransaction();
    testDeleteIncomeAlreadySpent();
    testIdsAfterDelete();
    testGeneratedTransactions();

    std::cout << "\nAll transaction edit/delete tests passed!\n";

    return 0;
}
