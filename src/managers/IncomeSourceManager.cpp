/**
 * @file IncomeSourceManager.cpp
 * @author TV2
 * @brief Manages income sources implementation
 */
#include <fstream>
#include <iostream>
#include <vector>

#include "managers/IncomeSourceManager.h"
#include "core/BinaryIO.h"

IncomeSourceManager::IncomeSourceManager() : m_sources(), m_nextId(1) {}

bool IncomeSourceManager::updateRecordInFile(int index, const std::string& recordPath) const {
    if (recordPath.empty()) return true;
    const IncomeSource& src = m_sources[index];
    size_t byteOffset = index * sizeof(IncomeSourceRecord);
    IncomeSourceRecord rec{};
    if (BinaryIO::fileExists(recordPath)) {
        std::fstream fs(recordPath, std::ios::in | std::ios::binary);
        if (fs) {
            fs.seekg(byteOffset);
            fs.read(reinterpret_cast<char*>(&rec), sizeof(IncomeSourceRecord));
        }
    }
    rec.id = src.getId();
    rec.isDeleted = src.isDeleted() ? 1 : 0;
    return BinaryIO::writeRecordAtOffset(recordPath, byteOffset, &rec, sizeof(IncomeSourceRecord));
}

int IncomeSourceManager::addIncomeSource(const std::string& name, const std::string& recordPath, const std::string& poolPath) {
    if (name.empty() || findIndexByName(name) != -1) return IncomeSource::INVALID_ID;
    int assignedId = m_nextId++;
    m_sources.pushBack(IncomeSource(assignedId, name));
    if (!recordPath.empty() && !poolPath.empty()) {
        uint32_t offset = 0, length = 0;
        if (BinaryIO::appendStringWithOffset(poolPath, name, offset, length)) {
            IncomeSourceRecord rec = m_sources[m_sources.size() - 1].toRecord(offset, length);
            BinaryIO::appendBuffer(recordPath, &rec, sizeof(IncomeSourceRecord));
        }
    }
    return assignedId;
}

bool IncomeSourceManager::editIncomeSource(int sourceId, const std::string& newName, const std::string& recordPath, const std::string& poolPath) {
    if (newName.empty()) return false;
    int targetIdx = findIndexById(sourceId);
    if (targetIdx == -1) return false;
    int duplicateIdx = findIndexByName(newName);
    if (duplicateIdx != -1 && duplicateIdx != targetIdx) return false;
    m_sources[targetIdx].setName(newName);
    
    if (!recordPath.empty() && !poolPath.empty()) {
        uint32_t offset = 0, length = 0;
        if (BinaryIO::appendStringWithOffset(poolPath, newName, offset, length)) {
            IncomeSourceRecord rec = m_sources[targetIdx].toRecord(offset, length);
            size_t byteOffset = targetIdx * sizeof(IncomeSourceRecord);
            BinaryIO::writeRecordAtOffset(recordPath, byteOffset, &rec, sizeof(IncomeSourceRecord));
        }
    }
    return true;
}

bool IncomeSourceManager::deleteIncomeSource(int sourceId, const std::string& recordPath) {
    int targetIdx = findIndexById(sourceId);
    if (targetIdx == -1) return false;
    m_sources[targetIdx].setDeleted(true);
    return updateRecordInFile(targetIdx, recordPath);
}

void IncomeSourceManager::viewAllIncomeSources() const {
    for (int i = 0; i < m_sources.size(); ++i) {
        if (!m_sources[i].isDeleted()) std::cout << "ID: " << m_sources[i].getId() << " | Name: " << m_sources[i].getName() << "\n";
    }
}
bool IncomeSourceManager::exists(int sourceId) const { return findIndexById(sourceId) != -1; }
int IncomeSourceManager::findIndexById(int sourceId) const {
    for (int i = 0; i < m_sources.size(); ++i) {
        if (!m_sources[i].isDeleted() && m_sources[i].getId() == sourceId) return i;
    }
    return -1;
}
int IncomeSourceManager::findIndexByName(const std::string& name) const {
    for (int i = 0; i < m_sources.size(); ++i) {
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
    const IncomeSource* src = getIncomeSourceById(sourceId);
    return src ? src->getName() : "";
}
const DynamicArray<IncomeSource>& IncomeSourceManager::getAllIncomeSources() const { return m_sources; }
int IncomeSourceManager::getActiveCount() const {
    int c = 0;
    for (int i = 0; i < m_sources.size(); ++i) if (!m_sources[i].isDeleted()) c++;
    return c;
}

bool IncomeSourceManager::saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const {
    std::string namePool = "";
    std::vector<IncomeSourceRecord> records;
    for (int i = 0; i < m_sources.size(); ++i) {
        const IncomeSource& src = m_sources[i];
        uint32_t offset = static_cast<uint32_t>(namePool.size());
        uint32_t len = static_cast<uint32_t>(src.getName().size());
        namePool += src.getName();
        records.push_back(src.toRecord(offset, len));
    }
    if (!records.empty()) {
        if (!BinaryIO::writeBuffer(recordFilePath, records.data(), records.size() * sizeof(IncomeSourceRecord))) return false;
    } else { BinaryIO::writeBuffer(recordFilePath, "", 0); }
    if (!namePool.empty()) {
        if (!BinaryIO::writeBuffer(namePoolPath, namePool.data(), namePool.size())) return false;
    } else { BinaryIO::writeBuffer(namePoolPath, "", 0); }
    return true;
}

bool IncomeSourceManager::loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath) {
    if (!BinaryIO::fileExists(recordFilePath) || !BinaryIO::fileExists(namePoolPath)) return true;
    size_t recordSize = BinaryIO::getFileSize(recordFilePath);
    size_t poolSize = BinaryIO::getFileSize(namePoolPath);
    if (recordSize % sizeof(IncomeSourceRecord) != 0) return false;
    
    std::vector<IncomeSourceRecord> records(recordSize / sizeof(IncomeSourceRecord));
    std::string pool(poolSize, '\0');
    if (recordSize > 0 && !BinaryIO::readBuffer(recordFilePath, records.data(), recordSize)) return false;
    if (poolSize > 0 && !BinaryIO::readBuffer(namePoolPath, pool.data(), poolSize)) return false;

    DynamicArray<IncomeSource> tempSrcs;
    int maxId = 0;
    for (const auto& rec : records) {
        if (rec.nameOffset + rec.nameLength > poolSize) return false;
        std::string name = pool.substr(rec.nameOffset, rec.nameLength);
        tempSrcs.pushBack(IncomeSource::fromRecord(rec, name));
        if (rec.id > maxId) maxId = rec.id;
    }
    m_sources = tempSrcs;
    m_nextId = maxId + 1;
    return true;
}
