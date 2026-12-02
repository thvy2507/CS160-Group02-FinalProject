/**
 * @file WalletManager.cpp
 * @author TV2
 * @brief Manages wallets and their balances implementation
 */
#include <fstream>
#include <iostream>
#include <vector>

#include "managers/WalletManager.h"
#include "core/BinaryIO.h"

WalletManager::WalletManager() : m_wallets(), m_nextId(1) {}

bool WalletManager::updateRecordInFile(int index, const std::string& recordPath) const {
    if (recordPath.empty()) return true; 
    const Wallet& w = m_wallets[index];
    size_t byteOffset = index * sizeof(WalletRecord);
    WalletRecord rec{};
    if (BinaryIO::fileExists(recordPath)) {
        std::fstream fs(recordPath, std::ios::in | std::ios::binary); 
        if (fs) {
            fs.seekg(byteOffset);
            fs.read(reinterpret_cast<char*>(&rec), sizeof(WalletRecord));
        }
    }
    rec.id = w.getId();
    rec.initialBalance = w.getInitialBalance();
    rec.balance = w.getBalance();
    rec.isDeleted = w.isDeleted() ? 1 : 0;
    return BinaryIO::writeRecordAtOffset(recordPath, byteOffset, &rec, sizeof(WalletRecord));
}

int WalletManager::addWallet(const std::string& name, Money initialBalance, const std::string& recordPath, const std::string& poolPath) {
    if (name.empty() || initialBalance < 0 || findIndexByName(name) != -1) return Wallet::INVALID_ID;
    int assignedId = m_nextId++;
    m_wallets.pushBack(Wallet(assignedId, name, initialBalance));
    if (!recordPath.empty() && !poolPath.empty()) {
        uint32_t offset = 0, length = 0;
        if (BinaryIO::appendStringWithOffset(poolPath, name, offset, length)) {
            WalletRecord rec = m_wallets[m_wallets.size() - 1].toRecord(offset, length);
            BinaryIO::appendBuffer(recordPath, &rec, sizeof(WalletRecord));
        }
    }
    return assignedId;
}

bool WalletManager::editWalletName(int walletId, const std::string& newName, const std::string& recordPath, const std::string& poolPath) {
    if (newName.empty()) return false;
    int targetIdx = findIndexById(walletId);
    if (targetIdx == -1) return false;
    int duplicateIdx = findIndexByName(newName);
    if (duplicateIdx != -1 && duplicateIdx != targetIdx) return false;
    m_wallets[targetIdx].setName(newName);
    if (!recordPath.empty() && !poolPath.empty()) {
        uint32_t offset = 0, length = 0;
        if (BinaryIO::appendStringWithOffset(poolPath, newName, offset, length)) {
            WalletRecord rec = m_wallets[targetIdx].toRecord(offset, length);
            size_t byteOffset = targetIdx * sizeof(WalletRecord);
            BinaryIO::writeRecordAtOffset(recordPath, byteOffset, &rec, sizeof(WalletRecord));
        }
    }
    return true;
}

bool WalletManager::deleteWallet(int walletId, const std::string& recordPath) {
    int targetIdx = findIndexById(walletId);
    if (targetIdx == -1) return false;
    m_wallets[targetIdx].setDeleted(true);
    return updateRecordInFile(targetIdx, recordPath);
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

bool WalletManager::deposit(int walletId, Money amount, const std::string& recordPath) {
    int idx = findIndexById(walletId);
    if (idx == -1) return false;
    if (!m_wallets[idx].deposit(amount)) return false;
    return updateRecordInFile(idx, recordPath);
}

bool WalletManager::withdraw(int walletId, Money amount, bool allowNegative, const std::string& recordPath) {
    int idx = findIndexById(walletId);
    if (idx == -1) return false;
    if (!m_wallets[idx].withdraw(amount, allowNegative)) return false;
    return updateRecordInFile(idx, recordPath);
}

bool WalletManager::adjustBalance(int walletId, Money delta, const std::string& recordPath) {
    int idx = findIndexById(walletId);
    if (idx == -1) return false;
    if (!m_wallets[idx].adjustBalance(delta)) return false;
    return updateRecordInFile(idx, recordPath);
}

bool WalletManager::saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const {
    std::string namePool = "";
    std::vector<WalletRecord> records;
    for (int i = 0; i < m_wallets.size(); ++i) {
        const Wallet& w = m_wallets[i];
        uint32_t offset = static_cast<uint32_t>(namePool.size());
        uint32_t len = static_cast<uint32_t>(w.getName().size());
        namePool += w.getName();
        records.push_back(w.toRecord(offset, len));
    }
    if (!records.empty()) {
        if (!BinaryIO::writeBuffer(recordFilePath, records.data(), records.size() * sizeof(WalletRecord))) return false;
    } else {
        BinaryIO::writeBuffer(recordFilePath, "", 0);
    }
    if (!namePool.empty()) {
        if (!BinaryIO::writeBuffer(namePoolPath, namePool.data(), namePool.size())) return false;
    } else {
        BinaryIO::writeBuffer(namePoolPath, "", 0);
    }
    return true;
}

bool WalletManager::loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath) {
    if (!BinaryIO::fileExists(recordFilePath) || !BinaryIO::fileExists(namePoolPath)) return true;
    size_t recordSize = BinaryIO::getFileSize(recordFilePath);
    size_t poolSize = BinaryIO::getFileSize(namePoolPath);
    if (recordSize % sizeof(WalletRecord) != 0) return false;
    
    std::vector<WalletRecord> records(recordSize / sizeof(WalletRecord));
    std::string pool(poolSize, '\0');
    if (recordSize > 0 && !BinaryIO::readBuffer(recordFilePath, records.data(), recordSize)) return false;
    if (poolSize > 0 && !BinaryIO::readBuffer(namePoolPath, pool.data(), poolSize)) return false;

    DynamicArray<Wallet> tempWallets;
    int maxId = 0;
    for (const auto& rec : records) {
        if (rec.nameOffset + rec.nameLength > poolSize) return false;
        std::string name = pool.substr(rec.nameOffset, rec.nameLength);
        tempWallets.pushBack(Wallet::fromRecord(rec, name));
        if (rec.id > maxId) maxId = rec.id;
    }
    m_wallets = tempWallets;
    m_nextId = maxId + 1;
    return true;
}
