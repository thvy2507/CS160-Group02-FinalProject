/**
 * @file test_master_data.cpp
 * @author TV2
 * @brief Unit and integration tests for Master Data module (V2 binary format & RAM CRUD)
 */
#include <cassert>
#include <iostream>
#include <limits>

#include "managers/ExpenseCategoryManager.h"
#include "managers/IncomeSourceManager.h"
#include "managers/WalletManager.h"

int main() {
    const std::string walletRecPath = "test_wallets.bin";
    const std::string walletPoolPath = "test_walletNames.bin";
    const std::string sourceRecPath = "test_sources.bin";
    const std::string sourcePoolPath = "test_sourceNames.bin";
    const std::string categoryRecPath = "test_categories.bin";
    const std::string categoryPoolPath = "test_categoryNames.bin";

    WalletManager wm;
    IncomeSourceManager ism;
    ExpenseCategoryManager ecm;

    int w1 = wm.addWallet("Cash", 100000);
    int w2 = wm.addWallet("Bank", 200000);
    assert(w1 == 1);
    assert(w2 == 2);
    assert(wm.getTotalBalance() == 300000);

    // Total balance overflow check
    Money nearMax = std::numeric_limits<Money>::max() - 250000;
    assert(!wm.deposit(w1, nearMax));
    assert(wm.getWalletBalance(w1) == 100000);
    assert(wm.getTotalBalance() == 300000);

    // Soft delete and stored lookup
    assert(wm.deleteWallet(w1));
    assert(!wm.exists(w1));
    assert(wm.getStoredWalletById(w1) != nullptr);
    assert(wm.getStoredWalletById(w1)->getName() == "Cash");

    // applyBalanceChanges for historical transaction edit/delete
    assert(wm.applyBalanceChanges(w1, 50000));
    assert(wm.getStoredWalletById(w1)->getBalance() == 150000);

    int s1 = ism.addIncomeSource("Salary");
    assert(s1 == 1);
    assert(ism.deleteIncomeSource(s1));
    assert(ism.getStoredIncomeSourceById(s1) != nullptr);

    int c1 = ecm.addExpenseCategory("Food");
    assert(c1 == 1);
    assert(ecm.deleteExpenseCategory(c1));
    assert(ecm.getStoredExpenseCategoryById(c1) != nullptr);

    assert(wm.saveToBinary(walletRecPath, walletPoolPath));
    assert(ism.saveToBinary(sourceRecPath, sourcePoolPath));
    assert(ecm.saveToBinary(categoryRecPath, categoryPoolPath));

    WalletManager wmLoaded;
    IncomeSourceManager ismLoaded;
    ExpenseCategoryManager ecmLoaded;

    assert(wmLoaded.loadFromBinary(walletRecPath, walletPoolPath));
    assert(ismLoaded.loadFromBinary(sourceRecPath, sourcePoolPath));
    assert(ecmLoaded.loadFromBinary(categoryRecPath, categoryPoolPath));

    // Persistent nextId check
    assert(wmLoaded.addWallet("E-Wallet", 10000) == 3);
    assert(ismLoaded.addIncomeSource("Freelance") == 2);
    assert(ecmLoaded.addExpenseCategory("Transport") == 2);

    // Stored historical records preserved after reload
    assert(wmLoaded.getStoredWalletById(w1) != nullptr);
    assert(wmLoaded.getStoredWalletById(w1)->getBalance() == 150000);
    assert(ismLoaded.getStoredIncomeSourceById(s1) != nullptr);
    assert(ecmLoaded.getStoredExpenseCategoryById(c1) != nullptr);

    std::cout << "All Master Data V2 tests passed.\n";
    return 0;
}
