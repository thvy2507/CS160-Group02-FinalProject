/**
 * @file ExpenseCategoryManager.cpp
 * @author TV2
 * @brief Manages expense categories implementation
 */
#include <fstream>
#include <iostream>

#include "managers/ExpenseCategoryManager.h"
#include "core/BinaryIO.h"

ExpenseCategoryManager::ExpenseCategoryManager() : m_categories(), m_nextId(1) {}

int ExpenseCategoryManager::addExpenseCategory(const std::string& name) {
    if (name.empty() || findIndexByName(name) != -1) return ExpenseCategory::INVALID_ID;
    int assignedId = m_nextId++;
    m_categories.pushBack(ExpenseCategory(assignedId, name));
    return assignedId;
}

bool ExpenseCategoryManager::editExpenseCategory(int categoryId, const std::string& newName) {
    if (newName.empty()) return false;
    int targetIdx = findIndexById(categoryId);
    if (targetIdx == -1) return false;
    int duplicateIdx = findIndexByName(newName);
    if (duplicateIdx != -1 && duplicateIdx != targetIdx) return false;
    m_categories[targetIdx].setName(newName);
    return true;
}

bool ExpenseCategoryManager::deleteExpenseCategory(int categoryId) {
    int targetIdx = findIndexById(categoryId);
    if (targetIdx == -1) return false;
    m_categories[targetIdx].setDeleted(true);
    return true;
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
const ExpenseCategory* ExpenseCategoryManager::getHistoricalExpenseCategory(int categoryId) const {
    for (int i = 0; i < m_categories.size(); ++i) {
        if (m_categories[i].getId() == categoryId) return &m_categories[i];
    }
    return nullptr;
}

const DynamicArray<ExpenseCategory>& ExpenseCategoryManager::getAllExpenseCategories() const { return m_categories; }
int ExpenseCategoryManager::getActiveCount() const {
    int c = 0;
    for (int i = 0; i < m_categories.size(); ++i) if (!m_categories[i].isDeleted()) c++;
    return c;
}

bool ExpenseCategoryManager::saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const {
    std::ofstream recOut(recordFilePath, std::ios::binary | std::ios::trunc);
    std::ofstream poolOut(namePoolPath, std::ios::binary | std::ios::trunc);
    if (!recOut || !poolOut) return false;

    recOut.write("EXPC", 4);
    BinaryIO::writeInt32(recOut, 2);
    BinaryIO::writeInt32(recOut, m_nextId);
    BinaryIO::writeInt32(recOut, m_categories.getSize());
    BinaryIO::writeInt32(recOut, 0);

    uint32_t currentPoolOffset = 0;

    for (int i = 0; i < m_categories.getSize(); ++i) {
        const ExpenseCategory& c = m_categories[i];
        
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

bool ExpenseCategoryManager::loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath) {
    if (!BinaryIO::fileExists(recordFilePath) || !BinaryIO::fileExists(namePoolPath)) return true;
    
    std::ifstream recIn(recordFilePath, std::ios::binary);
    std::ifstream poolIn(namePoolPath, std::ios::binary);
    if (!recIn || !poolIn) return false;

    char magic[4];
    if (!recIn.read(magic, 4) || std::string(magic, 4) != "EXPC") return false;

    int32_t version, nextId, recordCount, reserved;
    if (!BinaryIO::readInt32(recIn, version) || version != 2) return false;
    if (!BinaryIO::readInt32(recIn, nextId)) return false;
    if (!BinaryIO::readInt32(recIn, recordCount)) return false;
    if (!BinaryIO::readInt32(recIn, reserved)) return false;

    DynamicArray<ExpenseCategory> tempCats;
    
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

        tempCats.pushBack(ExpenseCategory(id, name, isDel != 0));
    }

    m_categories = tempCats;
    m_nextId = nextId;
    return true;
}
