/**
 * @file WalletManager.h
 * @author TV2 (Khoi)
 * @brief Declares wallet management, balance operations, and V2 binary persistence.
 */

#ifndef MANAGERS_WALLET_MANAGER_H
#define MANAGERS_WALLET_MANAGER_H

#include <string>

#include "core/DynamicArray.h"
#include "models/Wallet.h"

class WalletManager {
public:
    // Constructors & Destructor
    WalletManager();
    ~WalletManager() = default;

    // CRUD Operations (RAM-only; live snapshot staging, backup, and recovery are managed by PersistenceManager)
    int addWallet(const std::string& name, Money initialBalance = 0);
    void viewAllWallets() const;
    bool editWalletName(int walletId, const std::string& newName);
    bool deleteWallet(int walletId);

    // Search & Access
    bool exists(int walletId) const;
    int findIndexById(int walletId) const;
    int findIndexByName(const std::string& name) const;

    Wallet* getWalletById(int walletId);
    const Wallet* getWalletById(int walletId) const;
    std::string getWalletName(int walletId) const;

    const DynamicArray<Wallet>& getAllWallets() const;
    int getActiveWalletCount() const;

    const Wallet* getStoredWalletById(int walletId) const;

    // Balance Operations
    Money getWalletBalance(int walletId) const;
    Money getTotalBalance() const;
    bool deposit(int walletId, Money amount);
    bool canWithdraw(int walletId, Money amount, bool allowNegative = false) const;
    bool withdraw(int walletId, Money amount, bool allowNegative = false);
    bool adjustBalance(int walletId, Money delta);

    bool applyBalanceChanges(int firstWalletId, Money firstDelta, int secondWalletId = 0, Money secondDelta = 0);

    // Binary File Operations (V2 Snapshot Persistence)
    bool loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath);
    bool saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const;

    /**
     * @brief Performs an in-place random-access wallet rename on a V2 binary file pair.
     * @note Intended ONLY for working copies or temporary snapshots. Do NOT invoke
     *       directly on live files under `data/current/`, because the application uses
     *       snapshot persistence with staging, backup, and recovery orchestrated by
     *       PersistenceManager. Any future integration into live CRUD flows must target
     *       staged working copies and preserve RAM-to-snapshot consistency.
     */
    bool renameWalletInBinary(int walletId, const std::string& newName,
                              const std::string& recordFilePath, const std::string& namePoolPath);

    /**
     * @brief Performs an in-place random-access soft delete on a V2 binary record file.
     * @note Intended ONLY for working copies or temporary snapshots. Do NOT invoke
     *       directly on live files under `data/current/`, because the application uses
     *       snapshot persistence with staging, backup, and recovery orchestrated by
     *       PersistenceManager. Also rejects deletion if removing the wallet's balance
     *       would overflow or underflow the remaining aggregate active balance.
     */
    bool deleteWalletInBinary(int walletId, const std::string& recordFilePath);

private:
    // Private Members
    DynamicArray<Wallet> m_wallets;
    int m_nextId;
};

#endif // MANAGERS_WALLET_MANAGER_H
