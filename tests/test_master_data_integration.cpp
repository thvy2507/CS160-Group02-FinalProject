/**
 * @file test_master_data_integration.cpp
 * @author TV1
 * @brief Tests shared APIs required for application integration.
 */

#include <cassert>
#include <iostream>
#include <limits>

#include "managers/WalletManager.h"
#include "managers/IncomeSourceManager.h"
#include "managers/ExpenseCategoryManager.h"

void testHistoricalLookup() {
    WalletManager wallets;
    IncomeSourceManager sources;
    ExpenseCategoryManager categories;

    int walletId = wallets.addWallet("Cash", 100);
    int sourceId = sources.addIncomeSource("Salary");
    int categoryId = categories.addExpenseCategory("Food");

    assert(wallets.getStoredWalletById(walletId) != nullptr);
    assert(sources.getStoredIncomeSourceById(sourceId) != nullptr);
    assert(categories.getStoredExpenseCategoryById(categoryId) != nullptr);

    assert(wallets.deleteWallet(walletId));
    assert(sources.deleteIncomeSource(sourceId));
    assert(categories.deleteExpenseCategory(categoryId));

    assert(wallets.getWalletById(walletId) == nullptr);
    assert(sources.getIncomeSourceById(sourceId) == nullptr);
    assert(categories.getExpenseCategoryById(categoryId) == nullptr);

    assert(wallets.getStoredWalletById(walletId)->isDeleted());
    assert(sources.getStoredIncomeSourceById(sourceId)->isDeleted());
    assert(categories.getStoredExpenseCategoryById(categoryId)->isDeleted());

    assert(wallets.getStoredWalletById(999) == nullptr);
    assert(sources.getStoredIncomeSourceById(999) == nullptr);
    assert(categories.getStoredExpenseCategoryById(999) == nullptr);

    std::cout << "PASS: Historical master data lookup\n";
}

void testSingleWalletChanges() {
    WalletManager wallets;
    int id = wallets.addWallet("Cash", 100);

    assert(wallets.applyBalanceChanges(id, 50));
    assert(wallets.getWalletBalance(id) == 150);

    assert(wallets.applyBalanceChanges(id, -50));
    assert(wallets.getWalletBalance(id) == 100);

    assert(!wallets.applyBalanceChanges(id, -101));
    assert(wallets.getWalletBalance(id) == 100);

    std::cout << "PASS: Single wallet balance changes\n";
}

void testSameWalletChanges() {
    WalletManager wallets;
    int id = wallets.addWallet("Cash", 100);

    assert(wallets.applyBalanceChanges(id, -200, id, 150));
    assert(wallets.getWalletBalance(id) == 50);

    assert(!wallets.applyBalanceChanges(id, -100, id, 20));
    assert(wallets.getWalletBalance(id) == 50);

    std::cout << "PASS: Same wallet net balance changes\n";
}

void testDifferentWalletChanges() {
    WalletManager wallets;
    int first = wallets.addWallet("Cash", 100);
    int second = wallets.addWallet("Bank", 200);

    assert(wallets.applyBalanceChanges(first, -50, second, 50));
    assert(wallets.getWalletBalance(first) == 50);
    assert(wallets.getWalletBalance(second) == 250);

    assert(!wallets.applyBalanceChanges(first, 100, second, -251));
    assert(wallets.getWalletBalance(first) == 50);
    assert(wallets.getWalletBalance(second) == 250);

    std::cout << "PASS: Atomic changes across two wallets\n";
}

void testInvalidReferences() {
    WalletManager wallets;
    int first = wallets.addWallet("Cash", 100);
    int second = wallets.addWallet("Bank", 200);

    assert(!wallets.applyBalanceChanges(999, 10));
    assert(!wallets.applyBalanceChanges(first, 10, 999, 20));
    assert(!wallets.applyBalanceChanges(first, 10, 0, 20));

    assert(wallets.deleteWallet(second));
    assert(!wallets.applyBalanceChanges(second, 10));
    assert(!wallets.applyBalanceChanges(first, 10, second, 20));

    assert(wallets.getWalletBalance(first) == 100);
    assert(wallets.getStoredWalletById(second)->getBalance() == 200);

    std::cout << "PASS: Invalid and deleted wallet references\n";
}

void testIndividualOverflow() {
    WalletManager wallets;
    const Money maxMoney = std::numeric_limits<Money>::max();
    const Money minMoney = std::numeric_limits<Money>::min();

    int id = wallets.addWallet("Cash", maxMoney);

    assert(!wallets.applyBalanceChanges(id, 1));
    assert(wallets.getWalletBalance(id) == maxMoney);

    assert(wallets.applyBalanceChanges(id, 100, id, -100));
    assert(wallets.getWalletBalance(id) == maxMoney);

    assert(!wallets.applyBalanceChanges(id, minMoney));
    assert(wallets.getWalletBalance(id) == maxMoney);

    std::cout << "PASS: Individual overflow and net delta validation\n";
}

void testAggregateOverflow() {
    WalletManager wallets;
    const Money maxMoney = std::numeric_limits<Money>::max();

    int first = wallets.addWallet("Cash", maxMoney - 100);
    int second = wallets.addWallet("Bank", 100);

    assert(!wallets.applyBalanceChanges(second, 1));
    assert(wallets.getTotalBalance() == maxMoney);

    assert(wallets.applyBalanceChanges(second, 50, first, -50));
    assert(wallets.getWalletBalance(first) == maxMoney - 150);
    assert(wallets.getWalletBalance(second) == 150);
    assert(wallets.getTotalBalance() == maxMoney);

    std::cout << "PASS: Aggregate overflow validation\n";
}

int main() {
    std::cout << "===== MASTER DATA INTEGRATION TESTS =====\n\n";

    testHistoricalLookup();
    testSingleWalletChanges();
    testSameWalletChanges();
    testDifferentWalletChanges();
    testInvalidReferences();
    testIndividualOverflow();
    testAggregateOverflow();

    std::cout << "\nAll 7 master data integration test groups passed!\n";

    return 0;
}
