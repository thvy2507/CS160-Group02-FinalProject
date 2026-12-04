/**
 * @file test_master_data.cpp
 * @author TV2
 * @brief Integration tests for Final Master Data features
 */
#include <iostream>
#include <cassert>

#include "managers/WalletManager.h"
#include "managers/IncomeSourceManager.h"
#include "managers/ExpenseCategoryManager.h"

int main() {
    std::cout << "--- TEST: FINAL MASTER DATA SYNC ---\n";

    std::string dat = "test_final_wallets.bin";
    std::string pool = "test_final_walletNames.bin";

    {
        WalletManager wm;
        int id1 = wm.addWallet("Cash", 1000);
        int id2 = wm.addWallet("Card", 5000);
        
        assert(wm.deleteWallet(id1));
        assert(!wm.exists(id1));
        
        assert(wm.saveToBinary(dat, pool));
    }

    {
        WalletManager wm2;
        assert(wm2.loadFromBinary(dat, pool));
        
        assert(wm2.getActiveWalletCount() == 1);
        
        const Wallet* hist = wm2.getHistoricalWallet(1);
        assert(hist != nullptr && hist->getName() == "Cash");

        assert(wm2.applyBalanceChanges(1, 300));
        assert(wm2.getHistoricalWallet(1)->getBalance() == 1300);

        int id3 = wm2.addWallet("Savings", 0);
        assert(id3 == 3);
    }

    std::cout << "ALL FINAL TESTS PASSED.\n";
    return 0;
}
