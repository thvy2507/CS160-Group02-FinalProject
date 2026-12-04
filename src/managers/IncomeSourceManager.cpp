/**
 * @file IncomeSourceManager.cpp
 * @author TV2
 * @brief Manages income sources implementation
 */
#include <fstream>
#include <iostream>

#include "managers/IncomeSourceManager.h"
#include "core/BinaryIO.h"

IncomeSourceManager::IncomeSourceManager() : m_sources(), m_nextId(1) {}

int IncomeSourceManager::addIncomeSource(const std::string& name) {
    if (name.empty() || findIndexByName(name) != -1) return IncomeSource::INVALID_ID;
    int assignedId = m_nextId++;
    m_sources.pushBack(IncomeSource(assignedId, name));
    return assignedId;
}

bool IncomeSourceManager::editIncomeSource(int sourceId, const std::string& newName) {
    if (newName.empty()) return false;
    int targetIdx = findIndexById(sourceId);
    if (targetIdx == -1) return false;
    int duplicateIdx = findIndexByName(newName);
    if (duplicateIdx != -1 && duplicateIdx != targetIdx) return false;
    m_sources[targetIdx].setName(newName);
    return true;
}

bool IncomeSourceManager::deleteIncomeSource(int sourceId) {
    int targetIdx = findIndexById(sourceId);
    if (targetIdx == -1) return false;
    m_sources[targetIdx].setDeleted(true);
    return true;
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
const IncomeSource* IncomeSourceManager::getHistoricalIncomeSource(int sourceId) const {
    for (int i = 0; i < m_sources.size(); ++i) {
        if (m_sources[i].getId() == sourceId) return &m_sources[i];
    }
    return nullptr;
}

const DynamicArray<IncomeSource>& IncomeSourceManager::getAllIncomeSources() const { return m_sources; }
int IncomeSourceManager::getActiveCount() const {
    int c = 0;
    for (int i = 0; i < m_sources.size(); ++i) if (!m_sources[i].isDeleted()) c++;
    return c;
}

bool IncomeSourceManager::saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const {
    std::ofstream recOut(recordFilePath, std::ios::binary | std::ios::trunc);
    std::ofstream poolOut(namePoolPath, std::ios::binary | std::ios::trunc);
    if (!recOut || !poolOut) return false;

    recOut.write("INCS", 4);
    BinaryIO::writeInt32(recOut, 2);
    BinaryIO::writeInt32(recOut, m_nextId);
    BinaryIO::writeInt32(recOut, m_sources.getSize());
    BinaryIO::writeInt32(recOut, 0);

    uint32_t currentPoolOffset = 0;

    for (int i = 0; i < m_sources.getSize(); ++i) {
        const IncomeSource& c = m_sources[i];
        
        uint32_t nLen = static_cast<uint32_t>(c.getName().size());
        
        BinaryIO::writeInt32(recOut, c.getId());
        BinaryIO::writeUint32(recOut, currentPoolOffset);
        BinaryIO::writeUint32(recOut, nLen);
        BinaryIO::writeUint8(recOut, c.isDeleted() ? 1 : 0);

        if (nLen > 0) {
            poolOut.write(c.getName().data(), nLen);
        }
        currentPoolOffset += nLen;
    }
    return true;
}

bool IncomeSourceManager::loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath) {
    if (!BinaryIO::fileExists(recordFilePath) || !BinaryIO::fileExists(namePoolPath)) return true;
    
    std::ifstream recIn(recordFilePath, std::ios::binary);
    std::ifstream poolIn(namePoolPath, std::ios::binary);
    if (!recIn || !poolIn) return false;

    char magic[4];
    if (!recIn.read(magic, 4) || std::string(magic, 4) != "INCS") return false;

    int32_t version, nextId, recordCount, reserved;
    if (!BinaryIO::readInt32(recIn, version) || version != 2) return false;
    if (!BinaryIO::readInt32(recIn, nextId)) return false;
    if (!BinaryIO::readInt32(recIn, recordCount)) return false;
    if (!BinaryIO::readInt32(recIn, reserved)) return false;

    DynamicArray<IncomeSource> tempSrcs;
    
    for (int32_t i = 0; i < recordCount; ++i) {
        int32_t id;
        uint32_t nOff, nLen;
        uint8_t isDel;

        if (!BinaryIO::readInt32(recIn, id)) return false;
        if (!BinaryIO::readUint32(recIn, nOff)) return false;
        if (!BinaryIO::readUint32(recIn, nLen)) return false;
        if (!BinaryIO::readUint8(recIn, isDel)) return false;

        std::string name(nLen, '\0');
        if (nLen > 0) {
            poolIn.seekg(nOff);
            if (!poolIn.read(&name[0], nLen)) return false;
        }

        tempSrcs.pushBack(IncomeSource(id, name, isDel != 0));
    }

    m_sources = tempSrcs;
    m_nextId = nextId;
    return true;
}
