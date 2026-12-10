/**
 * @file IncomeSourceManager.cpp
 * @author TV2
 * @brief Implements IncomeSourceManager operations and V2 binary persistence
 */
#include "managers/IncomeSourceManager.h"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>

#include "core/BinaryIO.h"

namespace {
    constexpr int32_t SOURCE_FORMAT_VERSION = 2;
    constexpr int32_t HEADER_RESERVED = 0;
    constexpr uint64_t HEADER_SIZE = 20;
    constexpr uint64_t SOURCE_RECORD_SIZE = 13; // 4B id + 4B offset + 4B len + 1B deleted
    constexpr uint64_t NAME_OFFSET_FIELD_POS = 4;
    constexpr uint64_t DELETED_FLAG_FIELD_POS = 12;

    bool isBlankName(const std::string& name) {
        return name.find_first_not_of(" \t\r\n") == std::string::npos;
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

    bool readAndValidateHeader(std::istream& recStream, uint64_t recFileSize,
                               int32_t& outNextId, int32_t& outRecordCount) {
        if (recFileSize < HEADER_SIZE) {
            return false;
        }
        recStream.clear();
        recStream.seekg(0, std::ios::beg);

        char magic[4];
        if (!recStream.read(magic, 4) || std::string(magic, 4) != "INCS") {
            return false;
        }

        int32_t version = 0;
        int32_t nextId = 0;
        int32_t recordCount = 0;
        int32_t reserved = 0;

        if (!BinaryIO::readInt32(recStream, version) || version != SOURCE_FORMAT_VERSION) {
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

        const uint64_t expectedSize = HEADER_SIZE + static_cast<uint64_t>(recordCount) * SOURCE_RECORD_SIZE;
        if (recFileSize != expectedSize) {
            return false;
        }

        outNextId = nextId;
        outRecordCount = recordCount;
        return true;
    }
}

IncomeSourceManager::IncomeSourceManager()
    : m_sources(),
      m_nextId(1) {}

int IncomeSourceManager::addIncomeSource(const std::string& name) {
    if (isBlankName(name) || findIndexByName(name) != -1) {
        return IncomeSource::INVALID_ID;
    }
    if (m_nextId == std::numeric_limits<int>::max()) {
        return IncomeSource::INVALID_ID;
    }
    int assignedId = m_nextId++;
    m_sources.add(IncomeSource(assignedId, name));
    return assignedId;
}

bool IncomeSourceManager::editIncomeSource(int sourceId, const std::string& newName) {
    if (isBlankName(newName)) {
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
    return m_sources[targetIdx].setName(newName);
}

bool IncomeSourceManager::deleteIncomeSource(int sourceId) {
    int targetIdx = findIndexById(sourceId);
    if (targetIdx == -1) {
        return false;
    }
    m_sources[targetIdx].setDeleted(true);
    return true;
}

void IncomeSourceManager::viewAllIncomeSources() const {
    for (int i = 0; i < m_sources.getSize(); ++i) {
        if (!m_sources[i].isDeleted()) {
            std::cout << "ID: " << m_sources[i].getId()
                      << " | Name: " << m_sources[i].getName() << "\n";
        }
    }
}

bool IncomeSourceManager::exists(int sourceId) const {
    return findIndexById(sourceId) != -1;
}

int IncomeSourceManager::findIndexById(int sourceId) const {
    for (int i = 0; i < m_sources.getSize(); ++i) {
        if (!m_sources[i].isDeleted() && m_sources[i].getId() == sourceId) {
            return i;
        }
    }
    return -1;
}

int IncomeSourceManager::findIndexByName(const std::string& name) const {
    for (int i = 0; i < m_sources.getSize(); ++i) {
        if (!m_sources[i].isDeleted() && m_sources[i].getName() == name) {
            return i;
        }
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
    const IncomeSource* src = getIncomeSourceById(sourceId);
    return src ? src->getName() : "";
}

const IncomeSource* IncomeSourceManager::getStoredIncomeSourceById(int sourceId) const {
    for (int i = 0; i < m_sources.getSize(); ++i) {
        if (m_sources[i].getId() == sourceId) {
            return &m_sources[i];
        }
    }
    return nullptr;
}

const DynamicArray<IncomeSource>& IncomeSourceManager::getAllIncomeSources() const {
    return m_sources;
}

int IncomeSourceManager::getActiveCount() const {
    int count = 0;
    for (int i = 0; i < m_sources.getSize(); ++i) {
        if (!m_sources[i].isDeleted()) {
            ++count;
        }
    }
    return count;
}

bool IncomeSourceManager::saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const {
    std::ofstream recOut(recordFilePath, std::ios::binary | std::ios::trunc);
    std::ofstream poolOut(namePoolPath, std::ios::binary | std::ios::trunc);
    if (!recOut || !poolOut) {
        return false;
    }

    // 20-byte header
    recOut.write("INCS", 4);
    if (!recOut.good()) return false;
    if (!BinaryIO::writeInt32(recOut, SOURCE_FORMAT_VERSION)) return false;
    if (!BinaryIO::writeInt32(recOut, static_cast<int32_t>(m_nextId))) return false;
    if (!BinaryIO::writeInt32(recOut, static_cast<int32_t>(m_sources.getSize()))) return false;
    if (!BinaryIO::writeInt32(recOut, HEADER_RESERVED)) return false;

    uint64_t currentPoolOffset = 0;

    for (int i = 0; i < m_sources.getSize(); ++i) {
        const IncomeSource& src = m_sources[i];
        const std::string& name = src.getName();
        if (name.size() > std::numeric_limits<uint32_t>::max() ||
            currentPoolOffset > std::numeric_limits<uint32_t>::max() - name.size()) {
            return false;
        }
        uint32_t nameLength = static_cast<uint32_t>(name.size());

        if (!BinaryIO::writeInt32(recOut, static_cast<int32_t>(src.getId()))) return false;
        if (!BinaryIO::writeUint32(recOut, static_cast<uint32_t>(currentPoolOffset))) return false;
        if (!BinaryIO::writeUint32(recOut, nameLength)) return false;
        if (!BinaryIO::writeUint8(recOut, static_cast<uint8_t>(src.isDeleted() ? 1 : 0))) return false;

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

bool IncomeSourceManager::loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath) {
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

    DynamicArray<IncomeSource> loadedSources;
    int maxSeenId = 0;

    for (int32_t i = 0; i < recordCount; ++i) {
        int32_t id = 0;
        uint32_t nameOffset = 0;
        uint32_t nameLength = 0;
        uint8_t deletedFlag = 0;

        if (!BinaryIO::readInt32(recIn, id)) return false;
        if (!BinaryIO::readUint32(recIn, nameOffset)) return false;
        if (!BinaryIO::readUint32(recIn, nameLength)) return false;
        if (!BinaryIO::readUint8(recIn, deletedFlag)) return false;

        if (id <= IncomeSource::INVALID_ID || (deletedFlag != 0 && deletedFlag != 1)) {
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
        for (int j = 0; j < loadedSources.getSize(); ++j) {
            if (loadedSources[j].getId() == id) {
                return false;
            }
            if (!isDeleted && !loadedSources[j].isDeleted() && loadedSources[j].getName() == name) {
                return false;
            }
        }

        loadedSources.add(IncomeSource(id, name, isDeleted));
        if (id > maxSeenId) {
            maxSeenId = id;
        }
    }

    if (nextId <= maxSeenId) {
        return false;
    }

    m_sources = loadedSources;
    m_nextId = static_cast<int>(nextId);
    return true;
}

bool IncomeSourceManager::renameIncomeSourceInBinary(int sourceId, const std::string& newName,
                                                     const std::string& recordFilePath,
                                                     const std::string& namePoolPath) {
    if (isBlankName(newName)) {
        return false;
    }
    int ramIdx = findIndexById(sourceId);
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
        const uint64_t recPos = HEADER_SIZE + static_cast<uint64_t>(i) * SOURCE_RECORD_SIZE;
        recFile.clear();
        recFile.seekg(static_cast<std::streamoff>(recPos), std::ios::beg);

        int32_t diskId = 0;
        if (!BinaryIO::readInt32(recFile, diskId)) {
            return false;
        }
        if (diskId == sourceId) {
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

    const uint64_t targetFieldPos = HEADER_SIZE
        + static_cast<uint64_t>(targetDiskIdx) * SOURCE_RECORD_SIZE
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

    return m_sources[ramIdx].setName(newName);
}

bool IncomeSourceManager::deleteIncomeSourceInBinary(int sourceId, const std::string& recordFilePath) {
    int ramIdx = findIndexById(sourceId);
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
        const uint64_t recPos = HEADER_SIZE + static_cast<uint64_t>(i) * SOURCE_RECORD_SIZE;
        recFile.clear();
        recFile.seekg(static_cast<std::streamoff>(recPos), std::ios::beg);

        int32_t diskId = 0;
        if (!BinaryIO::readInt32(recFile, diskId)) {
            return false;
        }
        if (diskId == sourceId) {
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

    const uint64_t flagPos = HEADER_SIZE
        + static_cast<uint64_t>(targetDiskIdx) * SOURCE_RECORD_SIZE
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

    m_sources[ramIdx].setDeleted(true);
    return true;
}
