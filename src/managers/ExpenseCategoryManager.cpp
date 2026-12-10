/**
 * @file ExpenseCategoryManager.cpp
 * @author TV2
 * @brief Implements ExpenseCategoryManager operations and V2 binary serialization
 */
#include "managers/ExpenseCategoryManager.h"

#include <fstream>
#include <iostream>

#include "core/BinaryIO.h"

namespace {
    constexpr int32_t CATEGORY_FORMAT_VERSION = 2;
    constexpr int32_t HEADER_RESERVED = 0;
}

ExpenseCategoryManager::ExpenseCategoryManager()
    : m_categories(),
      m_nextId(1) {}

int ExpenseCategoryManager::addExpenseCategory(const std::string& name) {
    if (name.empty() || findIndexByName(name) != -1) {
        return ExpenseCategory::INVALID_ID;
    }
    int assignedId = m_nextId++;
    m_categories.add(ExpenseCategory(assignedId, name));
    return assignedId;
}

bool ExpenseCategoryManager::editExpenseCategory(int categoryId, const std::string& newName) {
    if (newName.empty()) {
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

    uint32_t currentPoolOffset = 0;

    for (int i = 0; i < m_categories.getSize(); ++i) {
        const ExpenseCategory& cat = m_categories[i];
        const std::string& name = cat.getName();
        uint32_t nameLength = static_cast<uint32_t>(name.size());

        if (!BinaryIO::writeInt32(recOut, static_cast<int32_t>(cat.getId()))) return false;
        if (!BinaryIO::writeUint32(recOut, currentPoolOffset)) return false;
        if (!BinaryIO::writeUint32(recOut, nameLength)) return false;
        if (!BinaryIO::writeUint8(recOut, static_cast<uint8_t>(cat.isDeleted() ? 1 : 0))) return false;

        if (nameLength > 0) {
            poolOut.write(name.data(), nameLength);
            if (!poolOut.good()) return false;
        }
        currentPoolOffset += nameLength;
    }

    return true;
}

bool ExpenseCategoryManager::loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath) {
    if (!BinaryIO::fileExists(recordFilePath) || !BinaryIO::fileExists(namePoolPath)) {
        return true;
    }

    std::ifstream recIn(recordFilePath, std::ios::binary);
    std::ifstream poolIn(namePoolPath, std::ios::binary);
    if (!recIn || !poolIn) {
        return false;
    }

    char magic[4];
    if (!recIn.read(magic, 4) || std::string(magic, 4) != "EXPC") {
        return false;
    }

    int32_t version = 0;
    int32_t nextId = 0;
    int32_t recordCount = 0;
    int32_t reserved = 0;

    if (!BinaryIO::readInt32(recIn, version) || version != CATEGORY_FORMAT_VERSION) return false;
    if (!BinaryIO::readInt32(recIn, nextId) || nextId < 1) return false;
    if (!BinaryIO::readInt32(recIn, recordCount) || recordCount < 0) return false;
    if (!BinaryIO::readInt32(recIn, reserved)) return false;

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

        std::string name(nameLength, '\0');
        if (nameLength > 0) {
            poolIn.clear();
            poolIn.seekg(nameOffset, std::ios::beg);
            if (!poolIn.read(&name[0], nameLength)) {
                return false;
            }
        }

        loadedCategories.add(ExpenseCategory(id, name, deletedFlag != 0));
        if (id > maxSeenId) {
            maxSeenId = id;
        }
    }

    m_categories = loadedCategories;
    m_nextId = (nextId > maxSeenId) ? nextId : (maxSeenId + 1);
    return true;
}
