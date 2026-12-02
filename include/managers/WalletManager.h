/**
 * @file WalletManager.h
 * @author TV2
 * @brief Manages wallets and their balances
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

    int addWallet(const std::string& name, Money initialBalance, const std::string& recordPath = "", const std::string& poolPath = "");
    bool editWalletName(int walletId, const std::string& newName, const std::string& recordPath = "", const std::string& poolPath = "");
    bool deleteWallet(int walletId, const std::string& recordPath = "");
    void viewAllWallets() const;

    bool exists(int walletId) const;
    int findIndexById(int walletId) const;
    int findIndexByName(const std::string& name) const;
    Wallet* getWalletById(int walletId);
    const Wallet* getWalletById(int walletId) const;
    std::string getWalletName(int walletId) const;
    const DynamicArray<Wallet>& getAllWallets() const;
    int getActiveWalletCount() const;

    Money getWalletBalance(int walletId) const;
    Money getTotalBalance() const;
    bool canWithdraw(int walletId, Money amount, bool allowNegative = false) const;
    
    bool deposit(int walletId, Money amount, const std::string& recordPath = "");
    bool withdraw(int walletId, Money amount, bool allowNegative = false, const std::string& recordPath = "");
    bool adjustBalance(int walletId, Money delta, const std::string& recordPath = "");

    bool loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath);
    bool saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const;

private:
    bool updateRecordInFile(int index, const std::string& recordPath) const;

    DynamicArray<Wallet> m_wallets;
    int m_nextId;
};

#endif
