/**
 * @file Dashboard.cpp
 * @author TV4
 * @brief Displays the current balances of active wallets.
 */

#include "ui/Dashboard.h"

#include <iostream>
#include <limits>
#include <string>

#include "core/DynamicArray.h"
#include "models/Wallet.h"
#include "statistics/NumberFormatter.h"

namespace {

// Enough room for a signed 64-bit amount formatted with separators and VND.
constexpr std::string::size_type BALANCE_COLUMN_WIDTH = 30;
constexpr Money MAX_BALANCE = std::numeric_limits<Money>::max();
constexpr Money MIN_BALANCE = std::numeric_limits<Money>::min();

void printWalletRow(const std::string& balance, const std::string& walletName) {
    if (balance.size() < BALANCE_COLUMN_WIDTH) {
        std::cout << std::string(BALANCE_COLUMN_WIDTH - balance.size(), ' ');
    }
    std::cout << balance << " | " << walletName << '\n';
}

} // namespace

bool Dashboard::show(const DynamicArray<Wallet>& wallets) const {
    Money total = 0;
    bool hasActiveWallets = false;
    for (int i = 0; i < wallets.getSize(); ++i) {
        const Wallet& wallet = wallets[i];
        if (wallet.isDeleted()) {
            continue;
        }

        const Money balance = wallet.getBalance();
        if ((balance > 0 && total > MAX_BALANCE - balance) ||
            (balance < 0 && total < MIN_BALANCE - balance)) {
            return false;
        }
        total += balance;
        hasActiveWallets = true;
    }

    std::string formatted;
    if (!NumberFormatter::formatMoney(total, formatted)) {
        return false;
    }
    std::cout << "=== DASHBOARD ===\n"
              << "Total balance: " << formatted << '\n';

    if (!hasActiveWallets) {
        std::cout << "No wallets available.\n";
        return static_cast<bool>(std::cout);
    }

    printWalletRow("Current balance", "Wallet name");
    for (int i = 0; i < wallets.getSize(); ++i) {
        const Wallet& wallet = wallets[i];
        if (wallet.isDeleted()) {
            continue;
        }
        if (!NumberFormatter::formatMoney(wallet.getBalance(), formatted)) {
            return false;
        }
        printWalletRow(formatted, wallet.getName());
    }
    return static_cast<bool>(std::cout);
}

void Dashboard::showPreview() const {
    std::cout << "=== DASHBOARD: DESIGN PREVIEW ===\n"
              << "Total balance: [sum of current wallet balances]\n"
              << "Wallet name | Current balance (VND)\n"
              << "[wallet]    | [balance]\n"
              << "No wallets: No wallets available; total 0 VND.\n";
}
