/**
 * @file Wallet.h
 * @author TV2
 * @brief Represents a user wallet and its balance
 */
#ifndef MODELS_WALLET_H
#define MODELS_WALLET_H

#include <cstdint>
#include <string>

using Money = int64_t;

class Wallet {
public:
    static constexpr int INVALID_ID = 0;

    Wallet();
    Wallet(int id, const std::string& name, Money initialBalance = 0);
    Wallet(int id, const std::string& name, Money initialBalance, Money balance, bool isDeleted = false);

    int getId() const;
    const std::string& getName() const;
    Money getInitialBalance() const;
    Money getBalance() const;
    bool isDeleted() const;
    bool isValid() const;

    bool setName(const std::string& name);
    void setInitialBalance(Money initialBalance);
    void setBalance(Money balance);
    void setDeleted(bool deleted);

    bool canWithdraw(Money amount, bool allowNegative = false) const;
    bool deposit(Money amount);
    bool withdraw(Money amount, bool allowNegative = false);
    bool adjustBalance(Money delta);

private:
    int m_id;
    std::string m_name;
    Money m_initialBalance;
    Money m_balance;
    bool m_isDeleted;
};

#endif
