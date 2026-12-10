/**
 * @file IncomeSourceManager.cpp
 * @author TV2
 * @brief Implements IncomeSourceManager operations and V2 binary serialization
 */
#include "managers/IncomeSourceManager.h"

#include <fstream>
#include <iostream>

#include "core/BinaryIO.h"

namespace {
    constexpr int32_t SOURCE_FORMAT_VERSION = 2;
    constexpr int32_t HEADER_RESERVED = 0;
}

IncomeSourceManager::IncomeSourceManager()
    : m_sources(),
      m_nextId(1) {}

int IncomeSourceManager::addIncomeSource(const std::string& name) {
    if (name.empty() || findIndexByName(name) != -1) {
        return IncomeSource::INVALID_ID;
    }
    int assignedId = m_nextId++;
    m_sources.add(IncomeSource(assignedId, name));
    return assignedId;
}

bool IncomeSourceManager::editIncomeSource(int sourceId, const std::string& newName) {
    if (newName.empty()) {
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

    uint32_t currentPoolOffset = 0;

    for (int i = 0; i < m_sources.getSize(); ++i) {
        const IncomeSource& src = m_sources[i];
        const std::string& name = src.getName();
        uint32_t nameLength = static_cast<uint32_t>(name.size());

        if (!BinaryIO::writeInt32(recOut, static_cast<int32_t>(src.getId()))) return false;
        if (!BinaryIO::writeUint32(recOut, currentPoolOffset)) return false;
        if (!BinaryIO::writeUint32(recOut, nameLength)) return false;
        if (!BinaryIO::writeUint8(recOut, static_cast<uint8_t>(src.isDeleted() ? 1 : 0))) return false;

        if (nameLength > 0) {
            poolOut.write(name.data(), nameLength);
            if (!poolOut.good()) return false;
        }
        currentPoolOffset += nameLength;
    }

    return true;
}

bool IncomeSourceManager::loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath) {
    if (!BinaryIO::fileExists(recordFilePath) || !BinaryIO::fileExists(namePoolPath)) {
        return true;
    }

    std::ifstream recIn(recordFilePath, std::ios::binary);
    std::ifstream poolIn(namePoolPath, std::ios::binary);
    if (!recIn || !poolIn) {
        return false;
    }

    char magic[4];
    if (!recIn.read(magic, 4) || std::string(magic, 4) != "INCS") {
        return false;
    }

    int32_t version = 0;
    int32_t nextId = 0;
    int32_t recordCount = 0;
    int32_t reserved = 0;

    if (!BinaryIO::readInt32(recIn, version) || version != SOURCE_FORMAT_VERSION) return false;
    if (!BinaryIO::readInt32(recIn, nextId) || nextId < 1) return false;
    if (!BinaryIO::readInt32(recIn, recordCount) || recordCount < 0) return false;
    if (!BinaryIO::readInt32(recIn, reserved)) return false;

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

        std::string name(nameLength, '\0');
        if (nameLength > 0) {
            poolIn.clear();
            poolIn.seekg(nameOffset, std::ios::beg);
            if (!poolIn.read(&name[0], nameLength)) {
                return false;
            }
        }

        loadedSources.add(IncomeSource(id, name, deletedFlag != 0));
        if (id > maxSeenId) {
            maxSeenId = id;
        }
    }

    m_sources = loadedSources;
    m_nextId = (nextId > maxSeenId) ? nextId : (maxSeenId + 1);
    return true;
}
