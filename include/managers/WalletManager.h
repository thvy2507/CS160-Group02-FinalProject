/**
 * @file WalletManager.h
 * @author TV2
 * @brief Manages wallets, balances, historical lookup, and V2 binary persistence
 */
#ifndef MANAGERS_WALLET_MANAGER_H
#define MANAGERS_WALLET_MANAGER_H

#include <string>

#include "core/DynamicArray.h"
#include "models/Wallet.h"

class WalletManager {
public:
    WalletManager();
    ~WalletManager() = default;

    // RAM-only CRUD operations (snapshot persistence handled by PersistenceManager)
    int addWallet(const std::string& name, Money initialBalance = 0);
    bool editWalletName(int walletId, const std::string& newName);
    bool deleteWallet(int walletId);
    void viewAllWallets() const;

    // Search and active/historical access
    bool exists(int walletId) const;
    int findIndexById(int walletId) const;
    int findIndexByName(const std::string& name) const;
    Wallet* getWalletById(int walletId);
    const Wallet* getWalletById(int walletId) const;
    std::string getWalletName(int walletId) const;
    const Wallet* getStoredWalletById(int walletId) const;

    const DynamicArray<Wallet>& getAllWallets() const;
    int getActiveWalletCount() const;

    // Balance operations with single-wallet and total-balance overflow protection
    Money getWalletBalance(int walletId) const;
    Money getTotalBalance() const;
    bool canWithdraw(int walletId, Money amount, bool allowNegative = false) const;
    bool deposit(int walletId, Money amount);
    bool withdraw(int walletId, Money amount, bool allowNegative = false);
    bool adjustBalance(int walletId, Money delta);

    // Atomic balance adjustments for Transaction Edit/Delete (TV3)
    bool applyBalanceChanges(int walletId, Money delta);
    bool applyBalanceChanges(int firstWalletId, Money firstDelta,
                             int secondWalletId, Money secondDelta,
                             bool allowNegative = false);

    // Binary Format V2 snapshot persistence (20-byte header + persistent nextId)
    bool loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath);
    bool saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const;

    // Random-access in-place Rename/Delete using seekg()/seekp() via shared BinaryIO
    bool renameWalletInBinary(int walletId, const std::string& newName,
                              const std::string& recordFilePath, const std::string& namePoolPath);
    bool deleteWalletInBinary(int walletId, const std::string& recordFilePath);

private:
    int findStoredIndexById(int walletId) const;
    bool wouldExceedTotalBalanceLimit(int firstWalletId, Money firstDelta,
                                      int secondWalletId, Money secondDelta) const;

    DynamicArray<Wallet> m_wallets;
    int m_nextId;
};

#endif
