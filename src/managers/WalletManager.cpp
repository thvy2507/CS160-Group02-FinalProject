/**
 * @file WalletManager.cpp
 * @author TV2
 * @brief Manages wallets and their balances implementation
 */
#include <fstream>
#include <iostream>

#include "managers/WalletManager.h"
#include "core/BinaryIO.h"

WalletManager::WalletManager() : m_wallets(), m_nextId(1) {}

int WalletManager::addWallet(const std::string& name, Money initialBalance) {
    if (name.empty() || initialBalance < 0 || findIndexByName(name) != -1) return Wallet::INVALID_ID;
    int assignedId = m_nextId++;
    m_wallets.pushBack(Wallet(assignedId, name, initialBalance));
    return assignedId;
}

bool WalletManager::editWalletName(int walletId, const std::string& newName) {
    if (newName.empty()) return false;
    int targetIdx = findIndexById(walletId);
    if (targetIdx == -1) return false;
    int duplicateIdx = findIndexByName(newName);
    if (duplicateIdx != -1 && duplicateIdx != targetIdx) return false;
    m_wallets[targetIdx].setName(newName);
    return true;
}

bool WalletManager::deleteWallet(int walletId) {
    int targetIdx = findIndexById(walletId);
    if (targetIdx == -1) return false;
    m_wallets[targetIdx].setDeleted(true);
    return true;
}

void WalletManager::viewAllWallets() const {
    for (int i = 0; i < m_wallets.size(); ++i) {
        if (!m_wallets[i].isDeleted()) {
            std::cout << "ID: " << m_wallets[i].getId() << " | Name: " << m_wallets[i].getName() << " | Bal: " << m_wallets[i].getBalance() << "\n";
        }
    }
}

bool WalletManager::exists(int walletId) const { return findIndexById(walletId) != -1; }
int WalletManager::findIndexById(int walletId) const {
    for (int i = 0; i < m_wallets.size(); ++i) {
        if (!m_wallets[i].isDeleted() && m_wallets[i].getId() == walletId) return i;
    }
    return -1;
}
int WalletManager::findIndexByName(const std::string& name) const {
    for (int i = 0; i < m_wallets.size(); ++i) {
        if (!m_wallets[i].isDeleted() && m_wallets[i].getName() == name) return i;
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
    const Wallet* w = getWalletById(walletId);
    return w ? w->getName() : "";
}
const Wallet* WalletManager::getHistoricalWallet(int walletId) const {
    for (int i = 0; i < m_wallets.size(); ++i) {
        if (m_wallets[i].getId() == walletId) return &m_wallets[i];
    }
    return nullptr;
}

const DynamicArray<Wallet>& WalletManager::getAllWallets() const { return m_wallets; }
int WalletManager::getActiveWalletCount() const {
    int c = 0;
    for (int i = 0; i < m_wallets.size(); ++i) if (!m_wallets[i].isDeleted()) c++;
    return c;
}
Money WalletManager::getWalletBalance(int walletId) const {
    const Wallet* w = getWalletById(walletId);
    return w ? w->getBalance() : 0;
}
Money WalletManager::getTotalBalance() const {
    Money t = 0;
    for (int i = 0; i < m_wallets.size(); ++i) if (!m_wallets[i].isDeleted()) t += m_wallets[i].getBalance();
    return t;
}
bool WalletManager::canWithdraw(int walletId, Money amount, bool allowNegative) const {
    const Wallet* w = getWalletById(walletId);
    return w ? w->canWithdraw(amount, allowNegative) : false;
}

bool WalletManager::deposit(int walletId, Money amount) {
    int idx = findIndexById(walletId);
    if (idx == -1) return false;
    return m_wallets[idx].deposit(amount);
}

bool WalletManager::withdraw(int walletId, Money amount, bool allowNegative) {
    int idx = findIndexById(walletId);
    if (idx == -1) return false;
    return m_wallets[idx].withdraw(amount, allowNegative);
}

bool WalletManager::adjustBalance(int walletId, Money delta) {
    int idx = findIndexById(walletId);
    if (idx == -1) return false;
    return m_wallets[idx].adjustBalance(delta);
}

bool WalletManager::applyBalanceChanges(int walletId, Money delta) {
    int targetIdx = -1;
    for (int i = 0; i < m_wallets.size(); ++i) {
        if (m_wallets[i].getId() == walletId) {
            targetIdx = i;
            break;
        }
    }
    if (targetIdx == -1) return false; 
    
    Money current = m_wallets[targetIdx].getBalance();
    if (delta > 0 && delta > INT64_MAX - current) return false;
    if (delta < 0 && current < INT64_MIN - delta) return false;
    
    m_wallets[targetIdx].setBalance(current + delta);
    return true;
}

bool WalletManager::saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const {
    std::ofstream recOut(recordFilePath, std::ios::binary | std::ios::trunc);
    std::ofstream poolOut(namePoolPath, std::ios::binary | std::ios::trunc);
    if (!recOut || !poolOut) return false;

    recOut.write("WALT", 4);
    BinaryIO::writeInt32(recOut, 2);
    BinaryIO::writeInt32(recOut, m_nextId);
    BinaryIO::writeInt32(recOut, m_wallets.getSize());
    BinaryIO::writeInt32(recOut, 0);

    uint32_t currentPoolOffset = 0;

    for (int i = 0; i < m_wallets.getSize(); ++i) {
        const Wallet& w = m_wallets[i];
        
        uint32_t nLen = static_cast<uint32_t>(w.getName().size());
        
        BinaryIO::writeInt32(recOut, w.getId());
        BinaryIO::writeUint32(recOut, currentPoolOffset);
        BinaryIO::writeUint32(recOut, nLen);
        BinaryIO::writeInt64(recOut, w.getInitialBalance());
        BinaryIO::writeInt64(recOut, w.getBalance());
        BinaryIO::writeUint8(recOut, w.isDeleted() ? 1 : 0);

        if (nLen > 0) {
            poolOut.write(w.getName().data(), nLen);
        }
        currentPoolOffset += nLen;
    }
    return true;
}

bool WalletManager::loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath) {
    if (!BinaryIO::fileExists(recordFilePath) || !BinaryIO::fileExists(namePoolPath)) return true;
    
    std::ifstream recIn(recordFilePath, std::ios::binary);
    std::ifstream poolIn(namePoolPath, std::ios::binary);
    if (!recIn || !poolIn) return false;

    char magic[4];
    if (!recIn.read(magic, 4) || std::string(magic, 4) != "WALT") return false;

    int32_t version, nextId, recordCount, reserved;
    if (!BinaryIO::readInt32(recIn, version) || version != 2) return false;
    if (!BinaryIO::readInt32(recIn, nextId)) return false;
    if (!BinaryIO::readInt32(recIn, recordCount)) return false;
    if (!BinaryIO::readInt32(recIn, reserved)) return false;

    DynamicArray<Wallet> tempWallets;
    
    for (int32_t i = 0; i < recordCount; ++i) {
        int32_t id;
        uint32_t nOff, nLen;
        Money iBal, cBal;
        uint8_t isDel;

        if (!BinaryIO::readInt32(recIn, id)) return false;
        if (!BinaryIO::readUint32(recIn, nOff)) return false;
        if (!BinaryIO::readUint32(recIn, nLen)) return false;
        if (!BinaryIO::readInt64(recIn, iBal)) return false;
        if (!BinaryIO::readInt64(recIn, cBal)) return false;
        if (!BinaryIO::readUint8(recIn, isDel)) return false;

        std::string name(nLen, '\0');
        if (nLen > 0) {
            poolIn.seekg(nOff);
            if (!poolIn.read(&name[0], nLen)) return false;
        }

        tempWallets.pushBack(Wallet(id, name, iBal, cBal, isDel != 0));
    }

    m_wallets = tempWallets;
    m_nextId = nextId;
    return true;
}
