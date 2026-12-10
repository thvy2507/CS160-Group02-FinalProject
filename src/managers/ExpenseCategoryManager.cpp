/**
 * @file ExpenseCategoryManager.cpp
 * @author TV2
 * @brief Implements ExpenseCategoryManager operations and V2 binary persistence
 */
#include "managers/ExpenseCategoryManager.h"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>

#include "core/BinaryIO.h"

namespace {
    constexpr int32_t CATEGORY_FORMAT_VERSION = 2;
    constexpr int32_t HEADER_RESERVED = 0;
    constexpr uint64_t HEADER_SIZE = 20;
    constexpr uint64_t CATEGORY_RECORD_SIZE = 13; // 4B id + 4B offset + 4B len + 1B deleted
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
        if (!recStream.read(magic, 4) || std::string(magic, 4) != "EXPC") {
            return false;
        }

        int32_t version = 0;
        int32_t nextId = 0;
        int32_t recordCount = 0;
        int32_t reserved = 0;

        if (!BinaryIO::readInt32(recStream, version) || version != CATEGORY_FORMAT_VERSION) {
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

        const uint64_t expectedSize = HEADER_SIZE + static_cast<uint64_t>(recordCount) * CATEGORY_RECORD_SIZE;
        if (recFileSize != expectedSize) {
            return false;
        }

        outNextId = nextId;
        outRecordCount = recordCount;
        return true;
    }
}

ExpenseCategoryManager::ExpenseCategoryManager()
    : m_categories(),
      m_nextId(1) {}

int ExpenseCategoryManager::addExpenseCategory(const std::string& name) {
    if (isBlankName(name) || findIndexByName(name) != -1) {
        return ExpenseCategory::INVALID_ID;
    }
    if (m_nextId == std::numeric_limits<int>::max()) {
        return ExpenseCategory::INVALID_ID;
    }
    int assignedId = m_nextId++;
    m_categories.add(ExpenseCategory(assignedId, name));
    return assignedId;
}

bool ExpenseCategoryManager::editExpenseCategory(int categoryId, const std::string& newName) {
    if (isBlankName(newName)) {
        return false;
    }
    int targetIdx = findIndexById(categoryId);
    if (targetIdx == -1) {
        return false;
    }
    int duplicateIdx = findIndexByName(newName);
    if (duplicateIdx != -1 && duplicateIdx != targetIdx) {
        return false;
    }
    return m_categories[targetIdx].setName(newName);
}

bool ExpenseCategoryManager::deleteExpenseCategory(int categoryId) {
    int targetIdx = findIndexById(categoryId);
    if (targetIdx == -1) {
        return false;
    }
    m_categories[targetIdx].setDeleted(true);
    return true;
}

void ExpenseCategoryManager::viewAllExpenseCategories() const {
    for (int i = 0; i < m_categories.getSize(); ++i) {
        if (!m_categories[i].isDeleted()) {
            std::cout << "ID: " << m_categories[i].getId()
                      << " | Name: " << m_categories[i].getName() << "\n";
        }
    }
}

bool ExpenseCategoryManager::exists(int categoryId) const {
    return findIndexById(categoryId) != -1;
}

int ExpenseCategoryManager::findIndexById(int categoryId) const {
    for (int i = 0; i < m_categories.getSize(); ++i) {
        if (!m_categories[i].isDeleted() && m_categories[i].getId() == categoryId) {
            return i;
        }
    }
    return -1;
}

int ExpenseCategoryManager::findIndexByName(const std::string& name) const {
    for (int i = 0; i < m_categories.getSize(); ++i) {
        if (!m_categories[i].isDeleted() && m_categories[i].getName() == name) {
            return i;
        }
    }
    return -1;
}

ExpenseCategory* ExpenseCategoryManager::getExpenseCategoryById(int categoryId) {
    int idx = findIndexById(categoryId);
    return (idx != -1) ? &m_categories[idx] : nullptr;
}

const ExpenseCategory* ExpenseCategoryManager::getExpenseCategoryById(int categoryId) const {
    int idx = findIndexById(categoryId);
    return (idx != -1) ? &m_categories[idx] : nullptr;
}

std::string ExpenseCategoryManager::getExpenseCategoryName(int categoryId) const {
    const ExpenseCategory* cat = getExpenseCategoryById(categoryId);
    return cat ? cat->getName() : "";
}

const ExpenseCategory* ExpenseCategoryManager::getStoredExpenseCategoryById(int categoryId) const {
    for (int i = 0; i < m_categories.getSize(); ++i) {
        if (m_categories[i].getId() == categoryId) {
            return &m_categories[i];
        }
    }
    return nullptr;
}

const DynamicArray<ExpenseCategory>& ExpenseCategoryManager::getAllExpenseCategories() const {
    return m_categories;
}

int ExpenseCategoryManager::getActiveCount() const {
    int count = 0;
    for (int i = 0; i < m_categories.getSize(); ++i) {
        if (!m_categories[i].isDeleted()) {
            ++count;
        }
    }
    return count;
}

bool ExpenseCategoryManager::saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const {
    std::ofstream recOut(recordFilePath, std::ios::binary | std::ios::trunc);
    std::ofstream poolOut(namePoolPath, std::ios::binary | std::ios::trunc);
    if (!recOut || !poolOut) {
        return false;
    }

    // 20-byte header
    recOut.write("EXPC", 4);
    if (!recOut.good()) return false;
    if (!BinaryIO::writeInt32(recOut, CATEGORY_FORMAT_VERSION)) return false;
    if (!BinaryIO::writeInt32(recOut, static_cast<int32_t>(m_nextId))) return false;
    if (!BinaryIO::writeInt32(recOut, static_cast<int32_t>(m_categories.getSize()))) return false;
    if (!BinaryIO::writeInt32(recOut, HEADER_RESERVED)) return false;

    uint64_t currentPoolOffset = 0;

    for (int i = 0; i < m_categories.getSize(); ++i) {
        const ExpenseCategory& cat = m_categories[i];
        const std::string& name = cat.getName();
        if (name.size() > std::numeric_limits<uint32_t>::max() ||
            currentPoolOffset > std::numeric_limits<uint32_t>::max() - name.size()) {
            return false;
        }
        uint32_t nameLength = static_cast<uint32_t>(name.size());

        if (!BinaryIO::writeInt32(recOut, static_cast<int32_t>(cat.getId()))) return false;
        if (!BinaryIO::writeUint32(recOut, static_cast<uint32_t>(currentPoolOffset))) return false;
        if (!BinaryIO::writeUint32(recOut, nameLength)) return false;
        if (!BinaryIO::writeUint8(recOut, static_cast<uint8_t>(cat.isDeleted() ? 1 : 0))) return false;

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

bool ExpenseCategoryManager::loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath) {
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

    DynamicArray<ExpenseCategory> loadedCategories;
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

        if (id <= ExpenseCategory::INVALID_ID || (deletedFlag != 0 && deletedFlag != 1)) {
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
        for (int j = 0; j < loadedCategories.getSize(); ++j) {
            if (loadedCategories[j].getId() == id) {
                return false;
            }
            if (!isDeleted && !loadedCategories[j].isDeleted() && loadedCategories[j].getName() == name) {
                return false;
            }
        }

        loadedCategories.add(ExpenseCategory(id, name, isDeleted));
        if (id > maxSeenId) {
            maxSeenId = id;
        }
    }

    if (nextId <= maxSeenId) {
        return false;
    }

    m_categories = loadedCategories;
    m_nextId = static_cast<int>(nextId);
    return true;
}

bool ExpenseCategoryManager::renameExpenseCategoryInBinary(int categoryId, const std::string& newName,
                                                           const std::string& recordFilePath,
                                                           const std::string& namePoolPath) {
    if (isBlankName(newName)) {
        return false;
    }
    int ramIdx = findIndexById(categoryId);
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
        const uint64_t recPos = HEADER_SIZE + static_cast<uint64_t>(i) * CATEGORY_RECORD_SIZE;
        recFile.clear();
        recFile.seekg(static_cast<std::streamoff>(recPos), std::ios::beg);

        int32_t diskId = 0;
        if (!BinaryIO::readInt32(recFile, diskId)) {
            return false;
        }
        if (diskId == categoryId) {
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
        + static_cast<uint64_t>(targetDiskIdx) * CATEGORY_RECORD_SIZE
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

    return m_categories[ramIdx].setName(newName);
}

bool ExpenseCategoryManager::deleteExpenseCategoryInBinary(int categoryId, const std::string& recordFilePath) {
    int ramIdx = findIndexById(categoryId);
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
        const uint64_t recPos = HEADER_SIZE + static_cast<uint64_t>(i) * CATEGORY_RECORD_SIZE;
        recFile.clear();
        recFile.seekg(static_cast<std::streamoff>(recPos), std::ios::beg);

        int32_t diskId = 0;
        if (!BinaryIO::readInt32(recFile, diskId)) {
            return false;
        }
        if (diskId == categoryId) {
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
        + static_cast<uint64_t>(targetDiskIdx) * CATEGORY_RECORD_SIZE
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

    m_categories[ramIdx].setDeleted(true);
    return true;
}
