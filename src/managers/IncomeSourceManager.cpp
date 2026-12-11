/**
 * @file IncomeSourceManager.cpp
 * @author TV2 (Khoi)
 * @brief Implements income source management and V2 binary persistence operations.
 */

#include "managers/IncomeSourceManager.h"

#include <fstream>
#include <iostream>
#include <limits>

#include "core/BinaryIO.h"

namespace {

    bool isBlankName(const std::string& name) {
        return name.find_first_not_of(" \t\r\n") == std::string::npos;
    }

    bool writeIncomeSourceRecord(std::ostream& file, const IncomeSourceRecord& record) {
        return BinaryIO::writeInt32(file, record.id)
            && BinaryIO::writeUInt32(file, record.nameOffset)
            && BinaryIO::writeUInt32(file, record.nameLength)
            && BinaryIO::writeUInt8(file, record.isDeleted);
    }

    bool readIncomeSourceRecord(std::istream& file, IncomeSourceRecord& record) {
        return BinaryIO::readInt32(file, record.id)
            && BinaryIO::readUInt32(file, record.nameOffset)
            && BinaryIO::readUInt32(file, record.nameLength)
            && BinaryIO::readUInt8(file, record.isDeleted);
    }

    bool isValidIncomeSourceRecord(
        const IncomeSourceRecord& record,
        const std::string& name,
        const DynamicArray<IncomeSource>& sources) {

        if (record.id <= IncomeSource::INVALID_ID ||
            record.id == std::numeric_limits<int32_t>::max() ||
            record.isDeleted > 1 ||
            isBlankName(name)) {
            return false;
        }

        for (int i = 0; i < sources.size(); ++i) {
            const IncomeSource& source = sources[i];

            if (source.getId() == record.id) {
                return false;
            }

            if (record.isDeleted == 0 &&
                !source.isDeleted() &&
                source.getName() == name) {
                return false;
            }
        }

        return true;
    }

    bool findIncomeSourceRecordOnDisk(std::istream& recordFile,
                                      const BinaryIO::FileHeader& header,
                                      int sourceId,
                                      int hintIndex,
                                      uint32_t& outDiskIndex,
                                      IncomeSourceRecord& outRecord) {
        if (hintIndex >= 0 && static_cast<uint32_t>(hintIndex) < header.recordCount) {
            uint32_t idx = static_cast<uint32_t>(hintIndex);
            IncomeSourceRecord candidate{};
            if (BinaryIO::seekRecordForRead(recordFile, header, idx)
                && readIncomeSourceRecord(recordFile, candidate)
                && candidate.id == sourceId) {
                outDiskIndex = idx;
                outRecord = candidate;
                return true;
            }
        }

        for (uint32_t i = 0; i < header.recordCount; ++i) {
            IncomeSourceRecord candidate{};
            if (!BinaryIO::seekRecordForRead(recordFile, header, i)
                || !readIncomeSourceRecord(recordFile, candidate)) {
                return false;
            }

            if (candidate.id == sourceId) {
                outDiskIndex = i;
                outRecord = candidate;
                return true;
            }
        }

        return false;
    }

} // namespace

// Constructors & Destructor
IncomeSourceManager::IncomeSourceManager() : m_sources(), m_nextId(1) {}

// CRUD Operations
int IncomeSourceManager::addIncomeSource(const std::string& name) {
    if (m_nextId == std::numeric_limits<int32_t>::max() || isBlankName(name) || findIndexByName(name) != -1) {
        return IncomeSource::INVALID_ID;
    }

    int assignedId = m_nextId++;
    IncomeSource newSource(assignedId, name);
    m_sources.add(newSource);

    return assignedId;
}

void IncomeSourceManager::viewAllIncomeSources() const {
    std::cout << "\n===== INCOME SOURCE LIST =====\n";

    int activeCount = 0;
    for (int i = 0; i < m_sources.getSize(); ++i) {
        if (!m_sources[i].isDeleted()) {
            ++activeCount;
            std::cout << "ID: " << m_sources[i].getId() << " | Name: " << m_sources[i].getName() << "\n";
        }
    }
    if (activeCount == 0) std::cout << "No active income sources found.\n";
}

bool IncomeSourceManager::editIncomeSource(int sourceId, const std::string& newName) {
    if (isBlankName(newName)) return false;

    int targetIdx = findIndexById(sourceId);
    if (targetIdx == -1) return false;

    int duplicateIdx = findIndexByName(newName);
    if (duplicateIdx != -1 && duplicateIdx != targetIdx) return false;

    return m_sources[targetIdx].setName(newName);
}

bool IncomeSourceManager::deleteIncomeSource(int sourceId) {
    int targetIdx = findIndexById(sourceId);
    if (targetIdx == -1) return false;

    m_sources[targetIdx].setDeleted(true);
    return true;
}

// Search & Access
bool IncomeSourceManager::exists(int sourceId) const { return findIndexById(sourceId) != -1; }

int IncomeSourceManager::findIndexById(int sourceId) const {
    if (sourceId <= IncomeSource::INVALID_ID) return -1;
    for (int i = 0; i < m_sources.getSize(); ++i) {
        if (!m_sources[i].isDeleted() && m_sources[i].getId() == sourceId) return i;
    }

    return -1;
}

int IncomeSourceManager::findIndexByName(const std::string& name) const {
    if (isBlankName(name)) return -1;
    for (int i = 0; i < m_sources.getSize(); ++i) {
        if (!m_sources[i].isDeleted() && m_sources[i].getName() == name) return i;
    }

    return -1;
}

IncomeSource* IncomeSourceManager::getIncomeSourceById(int sourceId) {
    int idx = findIndexById(sourceId);
    return (idx != -1) ? &m_sources[idx] : nullptr;
}

const IncomeSource* IncomeSourceManager::getIncomeSourceById(int sourceId) const {
    int idx = findIndexById(sourceId);
    return (idx != -1) ? &m_sources[idx] : nullptr;
}

std::string IncomeSourceManager::getIncomeSourceName(int sourceId) const {
    const IncomeSource* source = getIncomeSourceById(sourceId);
    return (source != nullptr) ? source->getName() : "";
}

const DynamicArray<IncomeSource>& IncomeSourceManager::getAllIncomeSources() const { return m_sources; }

int IncomeSourceManager::getActiveCount() const {
    int count = 0;

    for (int i = 0; i < m_sources.getSize(); ++i) {
        if (!m_sources[i].isDeleted()) ++count;
    }

    return count;
}

const IncomeSource* IncomeSourceManager::getStoredIncomeSourceById(int sourceId) const {
    if (sourceId <= IncomeSource::INVALID_ID) return nullptr;

    for (int i = 0; i < m_sources.getSize(); ++i) {
        if (m_sources[i].getId() == sourceId) {
            return &m_sources[i];
        }
    }

    return nullptr;
}

// Binary File Operations
bool IncomeSourceManager::loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath) {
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
        !BinaryIO::validateHeader(
            header, BinaryIO::INCOME_SOURCE_MAGIC,
            BinaryIO::INCOME_SOURCE_RECORD_SIZE, recordFileSize,
            std::numeric_limits<int>::max() - 1) ||
        poolSize > std::numeric_limits<uint32_t>::max()) {
        return false;
    }

    DynamicArray<IncomeSource> tempSources(header.recordCount == 0 ?
                                           4 : static_cast<int>(header.recordCount));

    int maxId = 0;
    for (uint32_t i = 0; i < header.recordCount; ++i) {
        IncomeSourceRecord record{};
        std::string name;

        if (!readIncomeSourceRecord(recordFile, record) ||
            !BinaryIO::readString(namePool, record.nameOffset, record.nameLength, poolSize, name) ||
            !isValidIncomeSourceRecord(record, name, tempSources)) {
            return false;
        }

        tempSources.add(IncomeSource::fromRecord(record, name));

        if (record.id > maxId) {
            maxId = record.id;
        }
    }

    if (header.nextId <= maxId) {
        return false;
    }

    m_sources = tempSources;
    m_nextId = header.nextId;

    return true;
}

bool IncomeSourceManager::saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const {
    if (recordFilePath == namePoolPath) {
        return false;
    }

    std::ofstream recordFile(recordFilePath, std::ios::binary | std::ios::trunc);
    std::ofstream namePool(namePoolPath, std::ios::binary | std::ios::trunc);

    if (!recordFile || !namePool) {
        return false;
    }

    uint32_t recordCount = static_cast<uint32_t>(m_sources.size());
    if (!BinaryIO::writeHeader(recordFile, BinaryIO::INCOME_SOURCE_MAGIC, BinaryIO::INCOME_SOURCE_RECORD_SIZE, recordCount, m_nextId)) {
        return false;
    }

    for (int i = 0; i < m_sources.size(); ++i) {
        const IncomeSource& source = m_sources[i];

        uint32_t offset = 0;
        uint32_t length = 0;

        if (!BinaryIO::appendString(namePool, source.getName(), offset, length)) {
            return false;
        }

        IncomeSourceRecord record = source.toRecord(offset, length);
        if (!writeIncomeSourceRecord(recordFile, record)) {
            return false;
        }
    }

    recordFile.close();
    namePool.close();

    return static_cast<bool>(recordFile) && static_cast<bool>(namePool);
}

// Random-access utility for working copies / temporary snapshots ONLY (never live data/current/).
bool IncomeSourceManager::renameIncomeSourceInBinary(int sourceId, const std::string& newName,
                                                     const std::string& recordFilePath,
                                                     const std::string& namePoolPath) {
    if (recordFilePath == namePoolPath || isBlankName(newName)) {
        return false;
    }

    int targetIdx = findIndexById(sourceId);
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
        !BinaryIO::validateHeader(
            header, BinaryIO::INCOME_SOURCE_MAGIC,
            BinaryIO::INCOME_SOURCE_RECORD_SIZE, recordFileSize,
            std::numeric_limits<int>::max() - 1) ||
        poolSize > std::numeric_limits<uint32_t>::max()) {
        return false;
    }

    uint32_t diskIndex = 0;
    IncomeSourceRecord record{};
    if (!findIncomeSourceRecordOnDisk(recordFile, header, sourceId, targetIdx, diskIndex, record)) {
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
        !writeIncomeSourceRecord(recordFile, record)) {
        return false;
    }

    recordFile.close();
    namePool.close();
    if (!static_cast<bool>(recordFile) || !static_cast<bool>(namePool)) {
        return false;
    }

    return m_sources[targetIdx].setName(newName);
}

// Random-access utility for working copies / temporary snapshots ONLY (never live data/current/).
bool IncomeSourceManager::deleteIncomeSourceInBinary(int sourceId, const std::string& recordFilePath) {
    int targetIdx = findIndexById(sourceId);
    if (targetIdx == -1) {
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
        !BinaryIO::validateHeader(
            header, BinaryIO::INCOME_SOURCE_MAGIC,
            BinaryIO::INCOME_SOURCE_RECORD_SIZE, recordFileSize,
            std::numeric_limits<int>::max() - 1)) {
        return false;
    }

    uint32_t diskIndex = 0;
    IncomeSourceRecord record{};
    if (!findIncomeSourceRecordOnDisk(recordFile, header, sourceId, targetIdx, diskIndex, record)) {
        return false;
    }

    if (record.isDeleted != 0) {
        return false;
    }

    record.isDeleted = 1;

    if (!BinaryIO::seekRecordForWrite(recordFile, header, diskIndex) ||
        !writeIncomeSourceRecord(recordFile, record)) {
        return false;
    }

    recordFile.close();
    if (!static_cast<bool>(recordFile)) {
        return false;
    }

    m_sources[targetIdx].setDeleted(true);
    return true;
}
