/**
 * @file ExpenseCategoryManager.h
 * @author TV2
 * @brief Manages expense categories, historical lookup, and V2 binary persistence
 */
#ifndef MANAGERS_EXPENSE_CATEGORY_MANAGER_H
#define MANAGERS_EXPENSE_CATEGORY_MANAGER_H

#include <string>

#include "core/DynamicArray.h"
#include "models/ExpenseCategory.h"

class ExpenseCategoryManager {
public:
    ExpenseCategoryManager();
    ~ExpenseCategoryManager() = default;

    // RAM-only CRUD operations
    int addExpenseCategory(const std::string& name);
    bool editExpenseCategory(int categoryId, const std::string& newName);
    bool deleteExpenseCategory(int categoryId);
    void viewAllExpenseCategories() const;

    // Search and active/historical access
    bool exists(int categoryId) const;
    int findIndexById(int categoryId) const;
    int findIndexByName(const std::string& name) const;
    ExpenseCategory* getExpenseCategoryById(int categoryId);
    const ExpenseCategory* getExpenseCategoryById(int categoryId) const;
    std::string getExpenseCategoryName(int categoryId) const;
    const ExpenseCategory* getStoredExpenseCategoryById(int categoryId) const;

    const DynamicArray<ExpenseCategory>& getAllExpenseCategories() const;
    int getActiveCount() const;

    // Binary Format V2 snapshot persistence (20-byte header + persistent nextId)
    bool loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath);
    bool saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const;

    // Random-access in-place Rename/Delete using seekg()/seekp() via shared BinaryIO
    bool renameExpenseCategoryInBinary(int categoryId, const std::string& newName,
                                       const std::string& recordFilePath, const std::string& namePoolPath);
    bool deleteExpenseCategoryInBinary(int categoryId, const std::string& recordFilePath);

private:
    DynamicArray<ExpenseCategory> m_categories;
    int m_nextId;
};

#endif
