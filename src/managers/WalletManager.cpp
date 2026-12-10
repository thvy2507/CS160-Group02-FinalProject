/**
 * @file WalletManager.cpp
 * @author TV2
 * @brief Implements WalletManager operations and V2 binary serialization
 */
#include "managers/WalletManager.h"

#include <fstream>
#include <iostream>
#include <limits>

#include "core/BinaryIO.h"

namespace {
    constexpr int32_t WALLET_FORMAT_VERSION = 2;
    constexpr int32_t HEADER_RESERVED = 0;
}

WalletManager::WalletManager()
    : m_wallets(),
      m_nextId(1) {}

bool WalletManager::wouldExceedTotalBalanceOverflow(int walletId, Money delta) const {
    if (delta <= 0) {
        return false;
    }

    Money totalOtherWallets = 0;
    for (int i = 0; i < m_wallets.getSize(); ++i) {
        if (!m_wallets[i].isDeleted() && m_wallets[i].getId() != walletId) {
            Money bal = m_wallets[i].getBalance();
            if (bal > 0 && bal > std::numeric_limits<Money>::max() - totalOtherWallets) {
                return true;
            }
            if (bal < 0 && bal < std::numeric_limits<Money>::min() - totalOtherWallets) {
                return true;
            }
            totalOtherWallets += bal;
        }
    }

    const Wallet* target = getStoredWalletById(walletId);
    Money currentTargetBal = (target != nullptr) ? target->getBalance() : 0;

    if (delta > std::numeric_limits<Money>::max() - currentTargetBal) {
        return true;
    }
    Money newTargetBal = currentTargetBal + delta;

    if (newTargetBal > 0 && totalOtherWallets > std::numeric_limits<Money>::max() - newTargetBal) {
        return true;
    }
    if (newTargetBal < 0 && totalOtherWallets < std::numeric_limits<Money>::min() - newTargetBal) {
        return true;
    }

    return false;
}

int WalletManager::addWallet(const std::string& name, Money initialBalance) {
    if (name.empty() || initialBalance < 0 || findIndexByName(name) != -1) {
        return Wallet::INVALID_ID;
    }

    Money currentTotal = getTotalBalance();
    if (initialBalance > std::numeric_limits<Money>::max() - currentTotal) {
        return Wallet::INVALID_ID;
    }

    int assignedId = m_nextId++;
    m_wallets.add(Wallet(assignedId, name, initialBalance));
    return assignedId;
}

bool WalletManager::editWalletName(int walletId, const std::string& newName) {
    if (newName.empty()) {
        return false;
    }
    int targetIdx = findIndexById(walletId);
    if (targetIdx == -1) {
        return false;
    }
    int duplicateIdx = findIndexByName(newName);
    if (duplicateIdx != -1 && duplicateIdx != targetIdx) {
        return false;
    }
    return m_wallets[targetIdx].setName(newName);
}

bool WalletManager::deleteWallet(int walletId) {
    int targetIdx = findIndexById(walletId);
    if (targetIdx == -1) {
        return false;
    }
    m_wallets[targetIdx].setDeleted(true);
    return true;
}

void WalletManager::viewAllWallets() const {
    for (int i = 0; i < m_wallets.getSize(); ++i) {
        if (!m_wallets[i].isDeleted()) {
            std::cout << "ID: " << m_wallets[i].getId()
                      << " | Name: " << m_wallets[i].getName()
                      << " | Balance: " << m_wallets[i].getBalance() << "\n";
        }
    }
}

bool WalletManager::exists(int walletId) const {
    return findIndexById(walletId) != -1;
}

int WalletManager::findIndexById(int walletId) const {
    for (int i = 0; i < m_wallets.getSize(); ++i) {
        if (!m_wallets[i].isDeleted() && m_wallets[i].getId() == walletId) {
            return i;
        }
    }
    return -1;
}

int WalletManager::findIndexByName(const std::string& name) const {
    for (int i = 0; i < m_wallets.getSize(); ++i) {
        if (!m_wallets[i].isDeleted() && m_wallets[i].getName() == name) {
            return i;
        }
    }
    return -1;
}

Wallet* WalletManager::getWalletById(int walletId) {
    int idx = findIndexById(walletId);
    return (idx != -1) ? &m_wallets[idx] : nullptr;
}

const Wallet* WalletManager::getWalletById(int walletId) const {
    int idx = findIndexById(walletId);
    return (idx != -1) ? &m_wallets[idx] : nullptr;
}

std::string WalletManager::getWalletName(int walletId) const {
    const Wallet* wallet = getWalletById(walletId);
    return wallet ? wallet->getName() : "";
}

const Wallet* WalletManager::getStoredWalletById(int walletId) const {
    for (int i = 0; i < m_wallets.getSize(); ++i) {
        if (m_wallets[i].getId() == walletId) {
            return &m_wallets[i];
        }
    }
    return nullptr;
}

const DynamicArray<Wallet>& WalletManager::getAllWallets() const {
    return m_wallets;
}

int WalletManager::getActiveWalletCount() const {
    int count = 0;
    for (int i = 0; i < m_wallets.getSize(); ++i) {
        if (!m_wallets[i].isDeleted()) {
            ++count;
        }
    }
    return count;
}

Money WalletManager::getWalletBalance(int walletId) const {
    const Wallet* wallet = getWalletById(walletId);
    return wallet ? wallet->getBalance() : 0;
}

Money WalletManager::getTotalBalance() const {
    Money total = 0;
    for (int i = 0; i < m_wallets.getSize(); ++i) {
        if (!m_wallets[i].isDeleted()) {
            Money bal = m_wallets[i].getBalance();
            if (bal > 0 && bal > std::numeric_limits<Money>::max() - total) {
                return std::numeric_limits<Money>::max();
            }
            if (bal < 0 && bal < std::numeric_limits<Money>::min() - total) {
                return std::numeric_limits<Money>::min();
            }
            total += bal;
        }
    }
    return total;
}

bool WalletManager::canWithdraw(int walletId, Money amount, bool allowNegative) const {
    const Wallet* wallet = getWalletById(walletId);
    return wallet ? wallet->canWithdraw(amount, allowNegative) : false;
}

bool WalletManager::deposit(int walletId, Money amount) {
    if (amount <= 0) {
        return false;
    }
    int idx = findIndexById(walletId);
    if (idx == -1) {
        return false;
    }
    if (wouldExceedTotalBalanceOverflow(walletId, amount)) {
        return false;
    }
    return m_wallets[idx].deposit(amount);
}

bool WalletManager::withdraw(int walletId, Money amount, bool allowNegative) {
    int idx = findIndexById(walletId);
    if (idx == -1) {
        return false;
    }
    return m_wallets[idx].withdraw(amount, allowNegative);
}

bool WalletManager::adjustBalance(int walletId, Money delta) {
    int idx = findIndexById(walletId);
    if (idx == -1) {
        return false;
    }
    if (delta > 0 && wouldExceedTotalBalanceOverflow(walletId, delta)) {
        return false;
    }
    return m_wallets[idx].adjustBalance(delta);
}

bool WalletManager::applyBalanceChanges(int walletId, Money delta) {
    int targetIdx = -1;
    for (int i = 0; i < m_wallets.getSize(); ++i) {
        if (m_wallets[i].getId() == walletId) {
            targetIdx = i;
            break;
        }
    }
    if (targetIdx == -1) {
        return false;
    }

    Money current = m_wallets[targetIdx].getBalance();
    if (delta > 0 && delta > std::numeric_limits<Money>::max() - current) {
        return false;
    }
    if (delta < 0 && delta < std::numeric_limits<Money>::min() - current) {
        return false;
    }

    if (!m_wallets[targetIdx].isDeleted() && delta > 0 && wouldExceedTotalBalanceOverflow(walletId, delta)) {
        return false;
    }

    m_wallets[targetIdx].setBalance(current + delta);
    return true;
}

bool WalletManager::saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const {
    std::ofstream recOut(recordFilePath, std::ios::binary | std::ios::trunc);
    std::ofstream poolOut(namePoolPath, std::ios::binary | std::ios::trunc);
    if (!recOut || !poolOut) {
        return false;
    }

    // 20-byte header: 4B magic + 4B version + 4B nextId + 4B recordCount + 4B reserved
    recOut.write("WALT", 4);
    if (!recOut.good()) return false;
    if (!BinaryIO::writeInt32(recOut, WALLET_FORMAT_VERSION)) return false;
    if (!BinaryIO::writeInt32(recOut, static_cast<int32_t>(m_nextId))) return false;
    if (!BinaryIO::writeInt32(recOut, static_cast<int32_t>(m_wallets.getSize()))) return false;
    if (!BinaryIO::writeInt32(recOut, HEADER_RESERVED)) return false;

    uint32_t currentPoolOffset = 0;

    for (int i = 0; i < m_wallets.getSize(); ++i) {
        const Wallet& wallet = m_wallets[i];
        const std::string& name = wallet.getName();
        uint32_t nameLength = static_cast<uint32_t>(name.size());

        if (!BinaryIO::writeInt32(recOut, static_cast<int32_t>(wallet.getId()))) return false;
        if (!BinaryIO::writeUint32(recOut, currentPoolOffset)) return false;
        if (!BinaryIO::writeUint32(recOut, nameLength)) return false;
        if (!BinaryIO::writeInt64(recOut, static_cast<int64_t>(wallet.getInitialBalance()))) return false;
        if (!BinaryIO::writeInt64(recOut, static_cast<int64_t>(wallet.getBalance()))) return false;
        if (!BinaryIO::writeUint8(recOut, static_cast<uint8_t>(wallet.isDeleted() ? 1 : 0))) return false;

        if (nameLength > 0) {
            poolOut.write(name.data(), nameLength);
            if (!poolOut.good()) return false;
        }
        currentPoolOffset += nameLength;
    }

    return true;
}

bool WalletManager::loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath) {
    if (!BinaryIO::fileExists(recordFilePath) || !BinaryIO::fileExists(namePoolPath)) {
        return true;
    }

    std::ifstream recIn(recordFilePath, std::ios::binary);
    std::ifstream poolIn(namePoolPath, std::ios::binary);
    if (!recIn || !poolIn) {
        return false;
    }

    char magic[4];
    if (!recIn.read(magic, 4) || std::string(magic, 4) != "WALT") {
        return false;
    }

    int32_t version = 0;
    int32_t nextId = 0;
    int32_t recordCount = 0;
    int32_t reserved = 0;

    if (!BinaryIO::readInt32(recIn, version) || version != WALLET_FORMAT_VERSION) return false;
    if (!BinaryIO::readInt32(recIn, nextId) || nextId < 1) return false;
    if (!BinaryIO::readInt32(recIn, recordCount) || recordCount < 0) return false;
    if (!BinaryIO::readInt32(recIn, reserved)) return false;

    DynamicArray<Wallet> loadedWallets;
    int maxSeenId = 0;

    for (int32_t i = 0; i < recordCount; ++i) {
        int32_t id = 0;
        uint32_t nameOffset = 0;
        uint32_t nameLength = 0;
        int64_t initialBalance = 0;
        int64_t balance = 0;
        uint8_t deletedFlag = 0;

        if (!BinaryIO::readInt32(recIn, id)) return false;
        if (!BinaryIO::readUint32(recIn, nameOffset)) return false;
        if (!BinaryIO::readUint32(recIn, nameLength)) return false;
        if (!BinaryIO::readInt64(recIn, initialBalance)) return false;
        if (!BinaryIO::readInt64(recIn, balance)) return false;
        if (!BinaryIO::readUint8(recIn, deletedFlag)) return false;

        std::string name(nameLength, '\0');
        if (nameLength > 0) {
            poolIn.clear();
            poolIn.seekg(nameOffset, std::ios::beg);
            if (!poolIn.read(&name[0], nameLength)) {
                return false;
            }
        }

        loadedWallets.add(Wallet(id, name, initialBalance, balance, deletedFlag != 0));
        if (id > maxSeenId) {
            maxSeenId = id;
        }
    }

    m_wallets = loadedWallets;
    m_nextId = (nextId > maxSeenId) ? nextId : (maxSeenId + 1);
    return true;
}
