/**
 * @file WalletManager.cpp
 * @author TV2
 * @brief Implements WalletManager operations, atomic balance changes, and V2 binary persistence
 */
#include "managers/WalletManager.h"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>

#include "core/BinaryIO.h"

namespace {
    constexpr int32_t WALLET_FORMAT_VERSION = 2;
    constexpr int32_t HEADER_RESERVED = 0;
    constexpr uint64_t HEADER_SIZE = 20;
    constexpr uint64_t WALLET_RECORD_SIZE = 29; // 4B id + 4B offset + 4B len + 8B initBal + 8B bal + 1B deleted
    constexpr uint64_t NAME_OFFSET_FIELD_POS = 4;
    constexpr uint64_t DELETED_FLAG_FIELD_POS = 28;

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

    bool readAndValidateHeader(std::istream& recStream, uint64_t recFileSize,
                               int32_t& outNextId, int32_t& outRecordCount) {
        if (recFileSize < HEADER_SIZE) {
            return false;
        }
        recStream.clear();
        recStream.seekg(0, std::ios::beg);

        char magic[4];
        if (!recStream.read(magic, 4) || std::string(magic, 4) != "WALT") {
            return false;
        }

        int32_t version = 0;
        int32_t nextId = 0;
        int32_t recordCount = 0;
        int32_t reserved = 0;

        if (!BinaryIO::readInt32(recStream, version) || version != WALLET_FORMAT_VERSION) {
            return false;
        }
        if (!BinaryIO::readInt32(recStream, nextId) || nextId < 1) {
            return false;
        }
        if (!BinaryIO::readInt32(recStream, recordCount) || recordCount < 0) {
            return false;
        }
        if (!BinaryIO::readInt32(recStream, reserved) || reserved != HEADER_RESERVED) {
            return false;
        }

        const uint64_t expectedSize = HEADER_SIZE + static_cast<uint64_t>(recordCount) * WALLET_RECORD_SIZE;
        if (recFileSize != expectedSize) {
            return false;
        }

        outNextId = nextId;
        outRecordCount = recordCount;
        return true;
    }

    bool getStreamSize(std::istream& stream, uint64_t& outSize) {
        stream.clear();
        stream.seekg(0, std::ios::end);
        const std::streampos endPos = stream.tellg();
        if (endPos < 0) {
            return false;
        }
        outSize = static_cast<uint64_t>(endPos);
        return true;
    }
}

WalletManager::WalletManager()
    : m_wallets(),
      m_nextId(1) {}

int WalletManager::findStoredIndexById(int walletId) const {
    for (int i = 0; i < m_wallets.getSize(); ++i) {
        if (m_wallets[i].getId() == walletId) {
            return i;
        }
    }
    return -1;
}

bool WalletManager::wouldExceedTotalBalanceLimit(int firstWalletId, Money firstDelta,
                                                 int secondWalletId, Money secondDelta) const {
    Money total = 0;
    bool appliedFirst = false;
    bool appliedSecond = false;

    for (int i = 0; i < m_wallets.getSize(); ++i) {
        if (m_wallets[i].isDeleted()) {
            continue;
        }

        Money projectedBal = m_wallets[i].getBalance();
        const int id = m_wallets[i].getId();

        if (id == firstWalletId) {
            if (willAdditionOverflow(projectedBal, firstDelta)) {
                return true;
            }
            projectedBal += firstDelta;
            appliedFirst = true;
        }
        if (secondWalletId != Wallet::INVALID_ID && id == secondWalletId) {
            if (willAdditionOverflow(projectedBal, secondDelta)) {
                return true;
            }
            projectedBal += secondDelta;
            appliedSecond = true;
        }

        if (willAdditionOverflow(total, projectedBal)) {
            return true;
        }
        total += projectedBal;
    }

    // Handle new wallet creation (firstWalletId == Wallet::INVALID_ID)
    if (firstWalletId == Wallet::INVALID_ID && !appliedFirst) {
        if (willAdditionOverflow(total, firstDelta)) {
            return true;
        }
        total += firstDelta;
    }
    (void)appliedSecond;
    return false;
}

int WalletManager::addWallet(const std::string& name, Money initialBalance) {
    if (isBlankName(name) || initialBalance < 0 || findIndexByName(name) != -1) {
        return Wallet::INVALID_ID;
    }
    if (m_nextId == std::numeric_limits<int>::max()) {
        return Wallet::INVALID_ID;
    }
    if (wouldExceedTotalBalanceLimit(Wallet::INVALID_ID, initialBalance, Wallet::INVALID_ID, 0)) {
        return Wallet::INVALID_ID;
    }

    int assignedId = m_nextId++;
    m_wallets.add(Wallet(assignedId, name, initialBalance));
    return assignedId;
}

bool WalletManager::editWalletName(int walletId, const std::string& newName) {
    if (isBlankName(newName)) {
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
    int idx = findStoredIndexById(walletId);
    return (idx != -1) ? &m_wallets[idx] : nullptr;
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
            if (willAdditionOverflow(total, bal)) {
                return (bal > 0) ? std::numeric_limits<Money>::max()
                                 : std::numeric_limits<Money>::min();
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
    if (wouldExceedTotalBalanceLimit(walletId, amount, Wallet::INVALID_ID, 0)) {
        return false;
    }
    return m_wallets[idx].deposit(amount);
}

bool WalletManager::withdraw(int walletId, Money amount, bool allowNegative) {
    if (amount <= 0) {
        return false;
    }
    int idx = findIndexById(walletId);
    if (idx == -1) {
        return false;
    }
    if (!m_wallets[idx].canWithdraw(amount, allowNegative)) {
        return false;
    }
    // Check total balance underflow safely (amount > 0 => -amount is valid unless INT64_MIN, which is < 0)
    if (wouldExceedTotalBalanceLimit(walletId, -amount, Wallet::INVALID_ID, 0)) {
        return false;
    }
    return m_wallets[idx].withdraw(amount, allowNegative);
}

bool WalletManager::adjustBalance(int walletId, Money delta) {
    int idx = findIndexById(walletId);
    if (idx == -1) {
        return false;
    }
    if (wouldExceedTotalBalanceLimit(walletId, delta, Wallet::INVALID_ID, 0)) {
        return false;
    }
    return m_wallets[idx].adjustBalance(delta);
}

bool WalletManager::applyBalanceChanges(int walletId, Money delta) {
    int targetIdx = findStoredIndexById(walletId);
    if (targetIdx == -1) {
        return false;
    }

    Money current = m_wallets[targetIdx].getBalance();
    if (willAdditionOverflow(current, delta)) {
        return false;
    }

    if (!m_wallets[targetIdx].isDeleted() &&
        wouldExceedTotalBalanceLimit(walletId, delta, Wallet::INVALID_ID, 0)) {
        return false;
    }

    m_wallets[targetIdx].setBalance(current + delta);
    return true;
}

bool WalletManager::applyBalanceChanges(int firstWalletId, Money firstDelta,
                                        int secondWalletId, Money secondDelta,
                                        bool allowNegative) {
    int firstIdx = findStoredIndexById(firstWalletId);
    int secondIdx = findStoredIndexById(secondWalletId);
    if (firstIdx == -1 || secondIdx == -1) {
        return false;
    }

    // Validate completely BEFORE any mutation (atomic guarantee)
    if (firstIdx == secondIdx) {
        Money bal = m_wallets[firstIdx].getBalance();
        if (willAdditionOverflow(bal, firstDelta)) {
            return false;
        }
        Money intermediate = bal + firstDelta;
        if (willAdditionOverflow(intermediate, secondDelta)) {
            return false;
        }
        Money finalBal = intermediate + secondDelta;
        if (!allowNegative && finalBal < 0) {
            return false;
        }
        if (!m_wallets[firstIdx].isDeleted() &&
            wouldExceedTotalBalanceLimit(firstWalletId, firstDelta, secondWalletId, secondDelta)) {
            return false;
        }
        m_wallets[firstIdx].setBalance(finalBal);
        return true;
    }

    Money firstBal = m_wallets[firstIdx].getBalance();
    Money secondBal = m_wallets[secondIdx].getBalance();

    if (willAdditionOverflow(firstBal, firstDelta) ||
        willAdditionOverflow(secondBal, secondDelta)) {
        return false;
    }

    Money newFirstBal = firstBal + firstDelta;
    Money newSecondBal = secondBal + secondDelta;

    if (!allowNegative && (newFirstBal < 0 || newSecondBal < 0)) {
        return false;
    }

    int activeFirstId = m_wallets[firstIdx].isDeleted() ? Wallet::INVALID_ID : firstWalletId;
    int activeSecondId = m_wallets[secondIdx].isDeleted() ? Wallet::INVALID_ID : secondWalletId;
    if (activeFirstId != Wallet::INVALID_ID || activeSecondId != Wallet::INVALID_ID) {
        if (wouldExceedTotalBalanceLimit(activeFirstId, activeFirstId != Wallet::INVALID_ID ? firstDelta : 0,
                                         activeSecondId, activeSecondId != Wallet::INVALID_ID ? secondDelta : 0)) {
            return false;
        }
    }

    m_wallets[firstIdx].setBalance(newFirstBal);
    m_wallets[secondIdx].setBalance(newSecondBal);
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

    uint64_t currentPoolOffset = 0;

    for (int i = 0; i < m_wallets.getSize(); ++i) {
        const Wallet& wallet = m_wallets[i];
        const std::string& name = wallet.getName();
        if (name.size() > std::numeric_limits<uint32_t>::max() ||
            currentPoolOffset > std::numeric_limits<uint32_t>::max() - name.size()) {
            return false;
        }
        uint32_t nameLength = static_cast<uint32_t>(name.size());

        if (!BinaryIO::writeInt32(recOut, static_cast<int32_t>(wallet.getId()))) return false;
        if (!BinaryIO::writeUint32(recOut, static_cast<uint32_t>(currentPoolOffset))) return false;
        if (!BinaryIO::writeUint32(recOut, nameLength)) return false;
        if (!BinaryIO::writeInt64(recOut, static_cast<int64_t>(wallet.getInitialBalance()))) return false;
        if (!BinaryIO::writeInt64(recOut, static_cast<int64_t>(wallet.getBalance()))) return false;
        if (!BinaryIO::writeUint8(recOut, static_cast<uint8_t>(wallet.isDeleted() ? 1 : 0))) return false;

        if (nameLength > 0) {
            poolOut.write(name.data(), static_cast<std::streamsize>(nameLength));
            if (!poolOut.good()) return false;
        }
        currentPoolOffset += nameLength;
    }

    recOut.flush();
    poolOut.flush();
    return recOut.good() && poolOut.good();
}

bool WalletManager::loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath) {
    const bool recExists = BinaryIO::fileExists(recordFilePath);
    const bool poolExists = BinaryIO::fileExists(namePoolPath);
    if (!recExists && !poolExists) {
        return true;
    }
    if (recExists != poolExists) {
        return false;
    }

    std::ifstream recIn(recordFilePath, std::ios::binary);
    std::ifstream poolIn(namePoolPath, std::ios::binary);
    if (!recIn || !poolIn) {
        return false;
    }

    uint64_t recFileSize = 0;
    uint64_t poolFileSize = 0;
    if (!getStreamSize(recIn, recFileSize) || !getStreamSize(poolIn, poolFileSize)) {
        return false;
    }

    int32_t nextId = 0;
    int32_t recordCount = 0;
    if (!readAndValidateHeader(recIn, recFileSize, nextId, recordCount)) {
        return false;
    }

    DynamicArray<Wallet> loadedWallets;
    int maxSeenId = 0;
    Money activeTotal = 0;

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

        if (id <= Wallet::INVALID_ID || (deletedFlag != 0 && deletedFlag != 1)) {
            return false;
        }
        if (static_cast<uint64_t>(nameOffset) > poolFileSize ||
            static_cast<uint64_t>(nameLength) > poolFileSize - static_cast<uint64_t>(nameOffset)) {
            return false;
        }

        std::string name(nameLength, '\0');
        if (nameLength > 0) {
            poolIn.clear();
            poolIn.seekg(static_cast<std::streamoff>(nameOffset), std::ios::beg);
            if (!poolIn.read(&name[0], static_cast<std::streamsize>(nameLength))) {
                return false;
            }
        }
        if (isBlankName(name)) {
            return false;
        }

        const bool isDeleted = (deletedFlag != 0);
        for (int j = 0; j < loadedWallets.getSize(); ++j) {
            if (loadedWallets[j].getId() == id) {
                return false;
            }
            if (!isDeleted && !loadedWallets[j].isDeleted() && loadedWallets[j].getName() == name) {
                return false;
            }
        }

        if (!isDeleted) {
            if (willAdditionOverflow(activeTotal, balance)) {
                return false;
            }
            activeTotal += balance;
        }

        loadedWallets.add(Wallet(id, name, initialBalance, balance, isDeleted));
        if (id > maxSeenId) {
            maxSeenId = id;
        }
    }

    if (nextId <= maxSeenId) {
        return false;
    }

    m_wallets = loadedWallets;
    m_nextId = static_cast<int>(nextId);
    return true;
}

bool WalletManager::renameWalletInBinary(int walletId, const std::string& newName,
                                         const std::string& recordFilePath,
                                         const std::string& namePoolPath) {
    if (isBlankName(newName)) {
        return false;
    }
    int ramIdx = findIndexById(walletId);
    if (ramIdx == -1) {
        return false;
    }
    int duplicateIdx = findIndexByName(newName);
    if (duplicateIdx != -1 && duplicateIdx != ramIdx) {
        return false;
    }
    if (!BinaryIO::fileExists(recordFilePath) || !BinaryIO::fileExists(namePoolPath)) {
        return false;
    }

    std::fstream recFile(recordFilePath, std::ios::binary | std::ios::in | std::ios::out);
    std::fstream poolFile(namePoolPath, std::ios::binary | std::ios::in | std::ios::out);
    if (!recFile || !poolFile) {
        return false;
    }

    uint64_t recFileSize = 0;
    uint64_t poolFileSize = 0;
    if (!getStreamSize(recFile, recFileSize) || !getStreamSize(poolFile, poolFileSize)) {
        return false;
    }

    int32_t nextId = 0;
    int32_t recordCount = 0;
    if (!readAndValidateHeader(recFile, recFileSize, nextId, recordCount)) {
        return false;
    }

    int32_t targetDiskIdx = -1;
    for (int32_t i = 0; i < recordCount; ++i) {
        const uint64_t recPos = HEADER_SIZE + static_cast<uint64_t>(i) * WALLET_RECORD_SIZE;
        recFile.clear();
        recFile.seekg(static_cast<std::streamoff>(recPos), std::ios::beg);

        int32_t diskId = 0;
        if (!BinaryIO::readInt32(recFile, diskId)) {
            return false;
        }
        if (diskId == walletId) {
            recFile.seekg(static_cast<std::streamoff>(recPos + DELETED_FLAG_FIELD_POS), std::ios::beg);
            uint8_t deletedFlag = 1;
            if (!BinaryIO::readUint8(recFile, deletedFlag) || deletedFlag != 0) {
                return false;
            }
            targetDiskIdx = i;
            break;
        }
    }

    if (targetDiskIdx == -1) {
        return false;
    }

    if (newName.size() > std::numeric_limits<uint32_t>::max() ||
        poolFileSize > std::numeric_limits<uint32_t>::max() - newName.size()) {
        return false;
    }

    // Append new name to Name Pool (preserves existing offsets/integrity)
    poolFile.clear();
    poolFile.seekp(0, std::ios::end);
    const std::streampos appendPos = poolFile.tellp();
    if (appendPos < 0) {
        return false;
    }
    const uint32_t newOffset = static_cast<uint32_t>(appendPos);
    const uint32_t newLength = static_cast<uint32_t>(newName.size());

    poolFile.write(newName.data(), static_cast<std::streamsize>(newLength));
    poolFile.flush();
    if (!poolFile.good()) {
        return false;
    }

    // Random-access in-place update of nameOffset & nameLength in fixed-size record
    const uint64_t targetFieldPos = HEADER_SIZE
        + static_cast<uint64_t>(targetDiskIdx) * WALLET_RECORD_SIZE
        + NAME_OFFSET_FIELD_POS;
    recFile.clear();
    recFile.seekp(static_cast<std::streamoff>(targetFieldPos), std::ios::beg);
    if (!BinaryIO::writeUint32(recFile, newOffset) ||
        !BinaryIO::writeUint32(recFile, newLength)) {
        return false;
    }
    recFile.flush();
    if (!recFile.good()) {
        return false;
    }

    return m_wallets[ramIdx].setName(newName);
}

bool WalletManager::deleteWalletInBinary(int walletId, const std::string& recordFilePath) {
    int ramIdx = findIndexById(walletId);
    if (ramIdx == -1) {
        return false;
    }
    if (!BinaryIO::fileExists(recordFilePath)) {
        return false;
    }

    std::fstream recFile(recordFilePath, std::ios::binary | std::ios::in | std::ios::out);
    if (!recFile) {
        return false;
    }

    uint64_t recFileSize = 0;
    if (!getStreamSize(recFile, recFileSize)) {
        return false;
    }

    int32_t nextId = 0;
    int32_t recordCount = 0;
    if (!readAndValidateHeader(recFile, recFileSize, nextId, recordCount)) {
        return false;
    }

    int32_t targetDiskIdx = -1;
    for (int32_t i = 0; i < recordCount; ++i) {
        const uint64_t recPos = HEADER_SIZE + static_cast<uint64_t>(i) * WALLET_RECORD_SIZE;
        recFile.clear();
        recFile.seekg(static_cast<std::streamoff>(recPos), std::ios::beg);

        int32_t diskId = 0;
        if (!BinaryIO::readInt32(recFile, diskId)) {
            return false;
        }
        if (diskId == walletId) {
            recFile.seekg(static_cast<std::streamoff>(recPos + DELETED_FLAG_FIELD_POS), std::ios::beg);
            uint8_t deletedFlag = 1;
            if (!BinaryIO::readUint8(recFile, deletedFlag) || deletedFlag != 0) {
                return false;
            }
            targetDiskIdx = i;
            break;
        }
    }

    if (targetDiskIdx == -1) {
        return false;
    }

    // Random-access in-place update of soft-delete flag
    const uint64_t flagPos = HEADER_SIZE
        + static_cast<uint64_t>(targetDiskIdx) * WALLET_RECORD_SIZE
        + DELETED_FLAG_FIELD_POS;
    recFile.clear();
    recFile.seekp(static_cast<std::streamoff>(flagPos), std::ios::beg);
    if (!BinaryIO::writeUint8(recFile, 1)) {
        return false;
    }
    recFile.flush();
    if (!recFile.good()) {
        return false;
    }

    m_wallets[ramIdx].setDeleted(true);
    return true;
}
