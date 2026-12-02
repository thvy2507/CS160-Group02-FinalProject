/**
 * @file ExpenseCategoryManager.cpp
 * @author TV2
 * @brief Manages expense categories implementation
 */
#include <fstream>
#include <iostream>
#include <vector>

#include "managers/ExpenseCategoryManager.h"
#include "core/BinaryIO.h"

ExpenseCategoryManager::ExpenseCategoryManager() : m_categories(), m_nextId(1) {}

bool ExpenseCategoryManager::updateRecordInFile(int index, const std::string& recordPath) const {
    if (recordPath.empty()) return true;
    const ExpenseCategory& cat = m_categories[index];
    size_t byteOffset = index * sizeof(ExpenseCategoryRecord);
    ExpenseCategoryRecord rec{};
    if (BinaryIO::fileExists(recordPath)) {
        std::fstream fs(recordPath, std::ios::in | std::ios::binary);
        if (fs) {
            fs.seekg(byteOffset);
            fs.read(reinterpret_cast<char*>(&rec), sizeof(ExpenseCategoryRecord));
        }
    }
    rec.id = cat.getId();
    rec.isDeleted = cat.isDeleted() ? 1 : 0;
    return BinaryIO::writeRecordAtOffset(recordPath, byteOffset, &rec, sizeof(ExpenseCategoryRecord));
}

int ExpenseCategoryManager::addExpenseCategory(const std::string& name, const std::string& recordPath, const std::string& poolPath) {
    if (name.empty() || findIndexByName(name) != -1) return ExpenseCategory::INVALID_ID;
    int assignedId = m_nextId++;
    m_categories.pushBack(ExpenseCategory(assignedId, name));
    if (!recordPath.empty() && !poolPath.empty()) {
        uint32_t offset = 0, length = 0;
        if (BinaryIO::appendStringWithOffset(poolPath, name, offset, length)) {
            ExpenseCategoryRecord rec = m_categories[m_categories.size() - 1].toRecord(offset, length);
            BinaryIO::appendBuffer(recordPath, &rec, sizeof(ExpenseCategoryRecord));
        }
    }
    return assignedId;
}

bool ExpenseCategoryManager::editExpenseCategory(int categoryId, const std::string& newName, const std::string& recordPath, const std::string& poolPath) {
    if (newName.empty()) return false;
    int targetIdx = findIndexById(categoryId);
    if (targetIdx == -1) return false;
    int duplicateIdx = findIndexByName(newName);
    if (duplicateIdx != -1 && duplicateIdx != targetIdx) return false;
    m_categories[targetIdx].setName(newName);
    
    if (!recordPath.empty() && !poolPath.empty()) {
        uint32_t offset = 0, length = 0;
        if (BinaryIO::appendStringWithOffset(poolPath, newName, offset, length)) {
            ExpenseCategoryRecord rec = m_categories[targetIdx].toRecord(offset, length);
            size_t byteOffset = targetIdx * sizeof(ExpenseCategoryRecord);
            BinaryIO::writeRecordAtOffset(recordPath, byteOffset, &rec, sizeof(ExpenseCategoryRecord));
        }
    }
    return true;
}

bool ExpenseCategoryManager::deleteExpenseCategory(int categoryId, const std::string& recordPath) {
    int targetIdx = findIndexById(categoryId);
    if (targetIdx == -1) return false;
    m_categories[targetIdx].setDeleted(true);
    return updateRecordInFile(targetIdx, recordPath);
}

void ExpenseCategoryManager::viewAllExpenseCategories() const {
    for (int i = 0; i < m_categories.size(); ++i) {
        if (!m_categories[i].isDeleted()) std::cout << "ID: " << m_categories[i].getId() << " | Name: " << m_categories[i].getName() << "\n";
    }
}
bool ExpenseCategoryManager::exists(int categoryId) const { return findIndexById(categoryId) != -1; }
int ExpenseCategoryManager::findIndexById(int categoryId) const {
    for (int i = 0; i < m_categories.size(); ++i) {
        if (!m_categories[i].isDeleted() && m_categories[i].getId() == categoryId) return i;
    }
    return -1;
}
int ExpenseCategoryManager::findIndexByName(const std::string& name) const {
    for (int i = 0; i < m_categories.size(); ++i) {
        if (!m_categories[i].isDeleted() && m_categories[i].getName() == name) return i;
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
const DynamicArray<ExpenseCategory>& ExpenseCategoryManager::getAllExpenseCategories() const { return m_categories; }
int ExpenseCategoryManager::getActiveCount() const {
    int c = 0;
    for (int i = 0; i < m_categories.size(); ++i) if (!m_categories[i].isDeleted()) c++;
    return c;
}

bool ExpenseCategoryManager::saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const {
    std::string namePool = "";
    std::vector<ExpenseCategoryRecord> records;
    for (int i = 0; i < m_categories.size(); ++i) {
        const ExpenseCategory& cat = m_categories[i];
        uint32_t offset = static_cast<uint32_t>(namePool.size());
        uint32_t len = static_cast<uint32_t>(cat.getName().size());
        namePool += cat.getName();
        records.push_back(cat.toRecord(offset, len));
    }
    if (!records.empty()) {
        if (!BinaryIO::writeBuffer(recordFilePath, records.data(), records.size() * sizeof(ExpenseCategoryRecord))) return false;
    } else { BinaryIO::writeBuffer(recordFilePath, "", 0); }
    if (!namePool.empty()) {
        if (!BinaryIO::writeBuffer(namePoolPath, namePool.data(), namePool.size())) return false;
    } else { BinaryIO::writeBuffer(namePoolPath, "", 0); }
    return true;
}

bool ExpenseCategoryManager::loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath) {
    if (!BinaryIO::fileExists(recordFilePath) || !BinaryIO::fileExists(namePoolPath)) return true;
    size_t recordSize = BinaryIO::getFileSize(recordFilePath);
    size_t poolSize = BinaryIO::getFileSize(namePoolPath);
    if (recordSize % sizeof(ExpenseCategoryRecord) != 0) return false;
    
    std::vector<ExpenseCategoryRecord> records(recordSize / sizeof(ExpenseCategoryRecord));
    std::string pool(poolSize, '\0');
    if (recordSize > 0 && !BinaryIO::readBuffer(recordFilePath, records.data(), recordSize)) return false;
    if (poolSize > 0 && !BinaryIO::readBuffer(namePoolPath, pool.data(), poolSize)) return false;

    DynamicArray<ExpenseCategory> tempCats;
    int maxId = 0;
    for (const auto& rec : records) {
        if (rec.nameOffset + rec.nameLength > poolSize) return false;
        std::string name = pool.substr(rec.nameOffset, rec.nameLength);
        tempCats.pushBack(ExpenseCategory::fromRecord(rec, name));
        if (rec.id > maxId) maxId = rec.id;
    }
    m_categories = tempCats;
    m_nextId = maxId + 1;
    return true;
}
