/**
 * @file test_sprint4.cpp
 * @author TV2
 * @brief Integration tests for Sprint 4 features
 */
#include <iostream>
#include <cassert>

#include "managers/WalletManager.h"
#include "core/BinaryIO.h"

int main() {
    std::cout << "--- TEST SPRINT 4: RANDOM ACCESS & BALANCE OVERFLOW ---\n";

    std::string dat = "test_sprint4_wallets.dat";
    std::string pool = "test_sprint4_wallets.pool";

    // 1. Initial Save
    {
        WalletManager wm;
        wm.addWallet("Main", 1000, dat, pool);
        wm.addWallet("Savings", 5000, dat, pool);
    }

    // 2. Random Access Update (Edit & Balance)
    {
        WalletManager wm2;
        assert(wm2.loadFromBinary(dat, pool));
        
        assert(wm2.deposit(1, 200, dat)); // Main: 1200
        assert(wm2.withdraw(2, 500, false, dat)); // Savings: 4500
        assert(wm2.editWalletName(1, "Main Checking", dat, pool));
    }

    // 3. Verify Updates and Test Overflow
    {
        WalletManager wm3;
        assert(wm3.loadFromBinary(dat, pool));
        
        assert(wm3.getWalletName(1) == "Main Checking");
        assert(wm3.getWalletBalance(1) == 1200);
        assert(wm3.getWalletBalance(2) == 4500);

        // Overflow test
        assert(!wm3.deposit(1, INT64_MAX)); // Should fail gracefully
        assert(wm3.getWalletBalance(1) == 1200);

        // Delete test
        assert(wm3.deleteWallet(2, dat));
    }

    // 4. Verify Deletion
    {
        WalletManager wm4;
        assert(wm4.loadFromBinary(dat, pool));
        assert(wm4.getActiveWalletCount() == 1);
        assert(!wm4.exists(2));
    }

    std::cout << "ALL SPRINT 4 TESTS PASSED.\n";
    return 0;
}
