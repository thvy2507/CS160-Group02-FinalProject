/**
 * @file WalletManager.cpp
 * @author TV2 (Khoi)
 * @brief Implements wallet management, atomic balance operations, and V2 binary persistence.
 */

#include "managers/WalletManager.h"

#include <fstream>
#include <iostream>
#include <limits>

#include "core/BinaryIO.h"

namespace {

    bool isBlankName(const std::string& name) {
        return name.find_first_not_of(" \t\r\n") == std::string::npos;
    }

    bool writeWalletRecord(std::ostream& file, const WalletRecord& record) {
        return BinaryIO::writeInt32(file, record.id)
            && BinaryIO::writeUInt32(file, record.nameOffset)
            && BinaryIO::writeUInt32(file, record.nameLength)
            && BinaryIO::writeInt64(file, record.initialBalance)
            && BinaryIO::writeInt64(file, record.balance)
            && BinaryIO::writeUInt8(file, record.isDeleted);
    }

    bool readWalletRecord(std::istream& file, WalletRecord& record) {
        return BinaryIO::readInt32(file, record.id)
            && BinaryIO::readUInt32(file, record.nameOffset)
            && BinaryIO::readUInt32(file, record.nameLength)
            && BinaryIO::readInt64(file, record.initialBalance)
            && BinaryIO::readInt64(file, record.balance)
            && BinaryIO::readUInt8(file, record.isDeleted);
    }

    bool isValidWalletRecord(const WalletRecord& record,
                             const std::string& name,
                             const DynamicArray<Wallet>& wallets) {
        if (record.id <= Wallet::INVALID_ID ||
            record.id == std::numeric_limits<int32_t>::max() ||
            record.isDeleted > 1 ||
            record.initialBalance < 0 ||
            isBlankName(name)) {
            return false;
        }

        for (int i = 0; i < wallets.size(); ++i) {
            const Wallet& wallet = wallets[i];

            if (wallet.getId() == record.id) {
                return false;
            }

            if (record.isDeleted == 0 && !wallet.isDeleted() && wallet.getName() == name) {
                return false;
            }
        }

        return true;
    }

    bool checkedAddMoney(Money value, Money delta, Money& result) {
        const Money maxMoney = std::numeric_limits<Money>::max();
        const Money minMoney = std::numeric_limits<Money>::min();

        if ((delta > 0 && value > maxMoney - delta) || (delta < 0 && value < minMoney - delta)) {
            return false;
        }

        result = value + delta;
        return true;
    }

    bool calculateFinalBalance(Money current, Money firstDelta, Money secondDelta, Money& result) {
        if ((firstDelta > 0 && secondDelta < 0) || (firstDelta < 0 && secondDelta > 0)) {
            return checkedAddMoney(current, firstDelta + secondDelta, result) && result >= 0;
        }

        return checkedAddMoney(current, firstDelta, result)
            && checkedAddMoney(result, secondDelta, result)
            && result >= 0;
    }

    bool isValidTotalBalance(const DynamicArray<Wallet>& wallets,
                             int firstIndex, Money firstBalance,
                             int secondIndex, Money secondBalance) {
        Money total = 0;

        for (int i = 0; i < wallets.getSize(); ++i) {
            if (wallets[i].isDeleted()) {
                continue;
            }

            Money balance = wallets[i].getBalance();

            if (i == firstIndex) {
                balance = firstBalance;
            } else if (i == secondIndex) {
                balance = secondBalance;
            }

            if (!checkedAddMoney(total, balance, total)) {
                return false;
            }
        }

        return true;
    }

    // Verifies that removing an active wallet (e.g., one with a negative balance offsetting
    // near-INT64_MAX wallets, or a positive balance offsetting near-INT64_MIN wallets)
    // does not cause the remaining active aggregate balance to overflow or underflow.
    bool isValidTotalBalanceAfterDelete(const DynamicArray<Wallet>& wallets, int deletedIndex) {
        Money total = 0;

        for (int i = 0; i < wallets.getSize(); ++i) {
            if (i == deletedIndex || wallets[i].isDeleted()) {
                continue;
            }

            if (!checkedAddMoney(total, wallets[i].getBalance(), total)) {
                return false;
            }
        }

        return true;
    }

    bool findWalletRecordOnDisk(std::istream& recordFile,
                                const BinaryIO::FileHeader& header,
                                int walletId,
                                int hintIndex,
                                uint32_t& outDiskIndex,
                                WalletRecord& outRecord) {
        // Fast path: O(1) random-access seek using RAM index hint
        if (hintIndex >= 0 && static_cast<uint32_t>(hintIndex) < header.recordCount) {
            uint32_t idx = static_cast<uint32_t>(hintIndex);
            WalletRecord candidate{};
            if (BinaryIO::seekRecordForRead(recordFile, header, idx)
                && readWalletRecord(recordFile, candidate)
                && candidate.id == walletId) {
                outDiskIndex = idx;
                outRecord = candidate;
                return true;
            }
        }

        // Fallback scan using shared seekRecordForRead
        for (uint32_t i = 0; i < header.recordCount; ++i) {
            WalletRecord candidate{};
            if (!BinaryIO::seekRecordForRead(recordFile, header, i)
                || !readWalletRecord(recordFile, candidate)) {
                return false;
            }

            if (candidate.id == walletId) {
                outDiskIndex = i;
                outRecord = candidate;
                return true;
            }
        }

        return false;
    }

} // namespace

// Constructors & Destructor
WalletManager::WalletManager() : m_wallets(), m_nextId(1) {}

// CRUD Operations
int WalletManager::addWallet(const std::string& name, Money initialBalance) {
    if (m_nextId == std::numeric_limits<int32_t>::max() ||
        isBlankName(name) || initialBalance < 0 ||
        findIndexByName(name) != -1) {
        return Wallet::INVALID_ID;
    }

    Money newTotal = 0;
    if (!checkedAddMoney(getTotalBalance(), initialBalance, newTotal)) {
        return Wallet::INVALID_ID;
    }

    int assignedId = m_nextId++;
    Wallet newWallet(assignedId, name, initialBalance);
    m_wallets.add(newWallet);

    return assignedId;
}

void WalletManager::viewAllWallets() const {
    std::cout << "\n===== WALLET LIST =====\n";

    int activeCount = 0;

    for (int i = 0; i < m_wallets.getSize(); ++i) {
        if (m_wallets[i].isDeleted()) continue;
        ++activeCount;

        std::cout << "ID: " << m_wallets[i].getId()
                  << " | Name: " << m_wallets[i].getName()
                  << " | Balance: " << m_wallets[i].getBalance()
                  << " | Initial balance: " << m_wallets[i].getInitialBalance()
                  << "\n";
    }

    if (activeCount == 0) std::cout << "No active wallets found.\n";

    std::cout << "Total balance: " << getTotalBalance() << "\n";
}

bool WalletManager::editWalletName(int walletId, const std::string& newName) {
    if (isBlankName(newName)) return false;

    int targetIdx = findIndexById(walletId);
    if (targetIdx == -1) return false;

    int duplicateIdx = findIndexByName(newName);
    if (duplicateIdx != -1 && duplicateIdx != targetIdx) return false;

    return m_wallets[targetIdx].setName(newName);
}

bool WalletManager::deleteWallet(int walletId) {
    int targetIdx = findIndexById(walletId);
    if (targetIdx == -1) return false;

    if (!isValidTotalBalanceAfterDelete(m_wallets, targetIdx)) {
        return false;
    }

    m_wallets[targetIdx].setDeleted(true);
    return true;
}

// Search & Access
bool WalletManager::exists(int walletId) const { return findIndexById(walletId) != -1; }

int WalletManager::findIndexById(int walletId) const {
    if (walletId <= Wallet::INVALID_ID) return -1;

    for (int i = 0; i < m_wallets.getSize(); ++i) {
        if (!m_wallets[i].isDeleted() && m_wallets[i].getId() == walletId) return i;
    }

    return -1;
}

int WalletManager::findIndexByName(const std::string& name) const {
    if (isBlankName(name)) return -1;

    for (int i = 0; i < m_wallets.getSize(); ++i) {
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
    const Wallet* wallet = getWalletById(walletId);

    return (wallet != nullptr) ? wallet->getName() : "";
}

const DynamicArray<Wallet>& WalletManager::getAllWallets() const { return m_wallets; }

int WalletManager::getActiveWalletCount() const {
    int count = 0;

    for (int i = 0; i < m_wallets.getSize(); ++i) {
        if (!m_wallets[i].isDeleted()) ++count;
    }

    return count;
}

const Wallet* WalletManager::getStoredWalletById(int walletId) const {
    if (walletId <= Wallet::INVALID_ID) return nullptr;

    for (int i = 0; i < m_wallets.getSize(); ++i) {
        if (m_wallets[i].getId() == walletId) {
            return &m_wallets[i];
        }
    }

    return nullptr;
}

// Balance Operations
Money WalletManager::getWalletBalance(int walletId) const {
    const Wallet* wallet = getWalletById(walletId);

    return (wallet != nullptr) ? wallet->getBalance() : 0;
}

Money WalletManager::getTotalBalance() const {
    Money total = 0;
    for (int i = 0; i < m_wallets.getSize(); ++i) {
        if (!m_wallets[i].isDeleted()) {
            Money nextTotal = 0;
            if (!checkedAddMoney(total, m_wallets[i].getBalance(), nextTotal)) {
                return (m_wallets[i].getBalance() > 0)
                    ? std::numeric_limits<Money>::max()
                    : std::numeric_limits<Money>::min();
            }
            total = nextTotal;
        }
    }

    return total;
}

bool WalletManager::deposit(int walletId, Money amount) {
    int idx = findIndexById(walletId);
    if (idx == -1 || amount <= 0) {
        return false;
    }

    Money newBalance = 0;
    if (!checkedAddMoney(m_wallets[idx].getBalance(), amount, newBalance)) {
        return false;
    }

    if (!isValidTotalBalance(m_wallets, idx, newBalance, -1, 0)) {
        return false;
    }

    return m_wallets[idx].deposit(amount);
}

bool WalletManager::canWithdraw(int walletId, Money amount, bool allowNegative) const {
    int idx = findIndexById(walletId);
    if (idx == -1 || amount <= 0) return false;

    if (!m_wallets[idx].canWithdraw(amount, allowNegative)) {
        return false;
    }

    Money newBalance = 0;
    if (!checkedAddMoney(m_wallets[idx].getBalance(), -amount, newBalance)) {
        return false;
    }

    return isValidTotalBalance(m_wallets, idx, newBalance, -1, 0);
}

bool WalletManager::withdraw(int walletId, Money amount, bool allowNegative) {
    int idx = findIndexById(walletId);
    if (idx == -1 || amount <= 0) return false;

    if (!canWithdraw(walletId, amount, allowNegative)) {
        return false;
    }

    return m_wallets[idx].withdraw(amount, allowNegative);
}

bool WalletManager::adjustBalance(int walletId, Money delta) {
    int idx = findIndexById(walletId);
    if (idx == -1) return false;

    Money newBalance = 0;
    if (!checkedAddMoney(m_wallets[idx].getBalance(), delta, newBalance)) {
        return false;
    }

    if (!isValidTotalBalance(m_wallets, idx, newBalance, -1, 0)) {
        return false;
    }

    m_wallets[idx].setBalance(newBalance);
    return true;
}

bool WalletManager::applyBalanceChanges(int firstWalletId, Money firstDelta,
                                        int secondWalletId, Money secondDelta) {
    const int firstIndex = findIndexById(firstWalletId);
    int secondIndex = -1;

    if (firstIndex == -1) {
        return false;
    }

    if (secondWalletId != Wallet::INVALID_ID) {
        secondIndex = findIndexById(secondWalletId);
        if (secondIndex == -1) {
            return false;
        }
    } else if (secondDelta != 0) {
        return false;
    }

    const bool sameWallet = firstIndex == secondIndex;
    Money firstBalance = 0;
    Money secondBalance = 0;

    if (!calculateFinalBalance(m_wallets[firstIndex].getBalance(),
                               firstDelta, sameWallet ? secondDelta : 0,
                               firstBalance)) {
        return false;
    }

    if (secondIndex != -1 && !sameWallet &&
        !calculateFinalBalance(m_wallets[secondIndex].getBalance(),
                               secondDelta, 0, secondBalance)) {
        return false;
    }

    if (!isValidTotalBalance(m_wallets, firstIndex, firstBalance,
                             secondIndex, secondBalance)) {
        return false;
    }

    m_wallets[firstIndex].setBalance(firstBalance);

    if (secondIndex != -1 && !sameWallet) {
        m_wallets[secondIndex].setBalance(secondBalance);
    }

    return true;
}

// Binary File Operations
bool WalletManager::loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath) {
    if (recordFilePath == namePoolPath) {
        return false;
    }

    std::ifstream recordFile(recordFilePath, std::ios::binary);
    std::ifstream namePool(namePoolPath, std::ios::binary);

    if (!recordFile || !namePool) {
        return false;
    }

    uint64_t recordFileSize = 0;
    uint64_t poolSize = 0;
    BinaryIO::FileHeader header{};

    if (!BinaryIO::getFileSize(recordFile, recordFileSize) ||
        !BinaryIO::getFileSize(namePool, poolSize) ||
        !BinaryIO::readHeader(recordFile, header) ||
        !BinaryIO::validateHeader(header, BinaryIO::WALLET_MAGIC,
                                  BinaryIO::WALLET_RECORD_SIZE, recordFileSize,
                                  std::numeric_limits<int>::max() - 1) ||
        poolSize > std::numeric_limits<uint32_t>::max()) {
        return false;
    }

    DynamicArray<Wallet> tempWallets(header.recordCount == 0 ?
                                     4 : static_cast<int>(header.recordCount));

    int maxId = 0;
    Money totalBalance = 0;
    for (uint32_t i = 0; i < header.recordCount; ++i) {
        WalletRecord record{};
        std::string name;

        if (!readWalletRecord(recordFile, record) ||
            !BinaryIO::readString(namePool, record.nameOffset, record.nameLength, poolSize, name) ||
            !isValidWalletRecord(record, name, tempWallets)) {
            return false;
        }

        if (record.isDeleted == 0) {
            if (!checkedAddMoney(totalBalance, record.balance, totalBalance)) {
                return false;
            }
        }

        tempWallets.add(Wallet::fromRecord(record, name));

        if (record.id > maxId) {
            maxId = record.id;
        }
    }

    if (header.nextId <= maxId) {
        return false;
    }

    m_wallets = tempWallets;
    m_nextId = header.nextId;

    return true;
}

bool WalletManager::saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const {
    if (recordFilePath == namePoolPath) {
        return false;
    }

    std::ofstream recordFile(recordFilePath, std::ios::binary | std::ios::trunc);
    std::ofstream namePool(namePoolPath, std::ios::binary | std::ios::trunc);

    if (!recordFile || !namePool) {
        return false;
    }

    uint32_t recordCount = static_cast<uint32_t>(m_wallets.size());
    if (!BinaryIO::writeHeader(recordFile, BinaryIO::WALLET_MAGIC, BinaryIO::WALLET_RECORD_SIZE, recordCount, m_nextId)) {
        return false;
    }

    for (int i = 0; i < m_wallets.size(); ++i) {
        const Wallet& wallet = m_wallets[i];

        uint32_t offset = 0;
        uint32_t length = 0;

        if (!BinaryIO::appendString(namePool, wallet.getName(), offset, length)) {
            return false;
        }

        WalletRecord record = wallet.toRecord(offset, length);

        if (!writeWalletRecord(recordFile, record)) {
            return false;
        }
    }

    recordFile.close();
    namePool.close();

    return static_cast<bool>(recordFile) && static_cast<bool>(namePool);
}

// Random-access utility for working copies / temporary snapshots ONLY (never live data/current/).
bool WalletManager::renameWalletInBinary(int walletId, const std::string& newName,
                                         const std::string& recordFilePath,
                                         const std::string& namePoolPath) {
    if (recordFilePath == namePoolPath || isBlankName(newName)) {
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

    std::fstream recordFile(recordFilePath, std::ios::binary | std::ios::in | std::ios::out);
    std::fstream namePool(namePoolPath, std::ios::binary | std::ios::in | std::ios::out);
    if (!recordFile || !namePool) {
        return false;
    }

    uint64_t recordFileSize = 0;
    uint64_t poolSize = 0;
    BinaryIO::FileHeader header{};

    if (!BinaryIO::getFileSize(recordFile, recordFileSize) ||
        !BinaryIO::getFileSize(namePool, poolSize) ||
        !BinaryIO::readHeader(recordFile, header) ||
        !BinaryIO::validateHeader(header, BinaryIO::WALLET_MAGIC,
                                  BinaryIO::WALLET_RECORD_SIZE, recordFileSize,
                                  std::numeric_limits<int>::max() - 1) ||
        poolSize > std::numeric_limits<uint32_t>::max()) {
        return false;
    }

    uint32_t diskIndex = 0;
    WalletRecord record{};
    if (!findWalletRecordOnDisk(recordFile, header, walletId, targetIdx, diskIndex, record)) {
        return false;
    }

    if (record.isDeleted != 0 || !BinaryIO::isValidPoolReference(record.nameOffset, record.nameLength, poolSize)) {
        return false;
    }

    uint32_t newOffset = 0;
    uint32_t newLength = 0;
    if (!BinaryIO::appendString(namePool, newName, newOffset, newLength)) {
        return false;
    }

    record.nameOffset = newOffset;
    record.nameLength = newLength;

    if (!BinaryIO::seekRecordForWrite(recordFile, header, diskIndex) ||
        !writeWalletRecord(recordFile, record)) {
        return false;
    }

    recordFile.close();
    namePool.close();
    if (!static_cast<bool>(recordFile) || !static_cast<bool>(namePool)) {
        return false;
    }

    return m_wallets[targetIdx].setName(newName);
}

// Random-access utility for working copies / temporary snapshots ONLY (never live data/current/).
bool WalletManager::deleteWalletInBinary(int walletId, const std::string& recordFilePath) {
    int targetIdx = findIndexById(walletId);
    if (targetIdx == -1) {
        return false;
    }

    if (!isValidTotalBalanceAfterDelete(m_wallets, targetIdx)) {
        return false;
    }

    std::fstream recordFile(recordFilePath, std::ios::binary | std::ios::in | std::ios::out);
    if (!recordFile) {
        return false;
    }

    uint64_t recordFileSize = 0;
    BinaryIO::FileHeader header{};

    if (!BinaryIO::getFileSize(recordFile, recordFileSize) ||
        !BinaryIO::readHeader(recordFile, header) ||
        !BinaryIO::validateHeader(header, BinaryIO::WALLET_MAGIC,
                                  BinaryIO::WALLET_RECORD_SIZE, recordFileSize,
                                  std::numeric_limits<int>::max() - 1)) {
        return false;
    }

    uint32_t diskIndex = 0;
    WalletRecord record{};
    if (!findWalletRecordOnDisk(recordFile, header, walletId, targetIdx, diskIndex, record)) {
        return false;
    }

    if (record.isDeleted != 0) {
        return false;
    }

    record.isDeleted = 1;

    if (!BinaryIO::seekRecordForWrite(recordFile, header, diskIndex) ||
        !writeWalletRecord(recordFile, record)) {
        return false;
    }

    recordFile.close();
    if (!static_cast<bool>(recordFile)) {
        return false;
    }

    m_wallets[targetIdx].setDeleted(true);
    return true;
}
