/**
 * @file Wallet.cpp
 * @author TV2
 * @brief Implements Wallet model operations with UB-free overflow protection
 */
#include "models/Wallet.h"

#include <limits>

namespace {
    bool isBlankName(const std::string& name) {
        return name.find_first_not_of(" \t\r\n") == std::string::npos;
    }

    bool willAdditionOverflow(Money a, Money b) {
        if (b > 0 && a > std::numeric_limits<Money>::max() - b) {
            return true;
        }
        if (b < 0 && a < std::numeric_limits<Money>::min() - b) {
            return true;
        }
        return false;
    }
}

Wallet::Wallet()
    : m_id(INVALID_ID),
      m_name(""),
      m_initialBalance(0),
      m_balance(0),
      m_isDeleted(false) {}

Wallet::Wallet(int id, const std::string& name, Money initialBalance)
    : m_id(id),
      m_name(name),
      m_initialBalance(initialBalance),
      m_balance(initialBalance),
      m_isDeleted(false) {}

Wallet::Wallet(int id, const std::string& name, Money initialBalance, Money balance, bool isDeleted)
    : m_id(id),
      m_name(name),
      m_initialBalance(initialBalance),
      m_balance(balance),
      m_isDeleted(isDeleted) {}

int Wallet::getId() const {
    return m_id;
}

const std::string& Wallet::getName() const {
    return m_name;
}

Money Wallet::getInitialBalance() const {
    return m_initialBalance;
}

Money Wallet::getBalance() const {
    return m_balance;
}

bool Wallet::isDeleted() const {
    return m_isDeleted;
}

bool Wallet::isValid() const {
    return (m_id > INVALID_ID) && (!m_isDeleted) && (!isBlankName(m_name));
}

bool Wallet::setName(const std::string& name) {
    if (isBlankName(name)) {
        return false;
    }
    m_name = name;
    return true;
}

void Wallet::setInitialBalance(Money initialBalance) {
    m_initialBalance = initialBalance;
}

void Wallet::setBalance(Money balance) {
    m_balance = balance;
}

void Wallet::setDeleted(bool deleted) {
    m_isDeleted = deleted;
}

bool Wallet::canWithdraw(Money amount, bool allowNegative) const {
    if (amount <= 0 || m_isDeleted) {
        return false;
    }
    if (!allowNegative && m_balance < amount) {
        return false;
    }
    // Check m_balance - amount < INT64_MIN safely (amount > 0 => INT64_MIN + amount never overflows)
    if (allowNegative && m_balance < std::numeric_limits<Money>::min() + amount) {
        return false;
    }
    return true;
}

bool Wallet::deposit(Money amount) {
    if (amount <= 0 || m_isDeleted) {
        return false;
    }
    if (willAdditionOverflow(m_balance, amount)) {
        return false;
    }
    m_balance += amount;
    return true;
}

bool Wallet::withdraw(Money amount, bool allowNegative) {
    if (!canWithdraw(amount, allowNegative)) {
        return false;
    }
    m_balance -= amount;
    return true;
}

bool Wallet::adjustBalance(Money delta) {
    if (m_isDeleted) {
        return false;
    }
    if (willAdditionOverflow(m_balance, delta)) {
        return false;
    }
    m_balance += delta;
    return true;
}
