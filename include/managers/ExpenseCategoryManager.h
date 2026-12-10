/**
 * @file ExpenseCategoryManager.h
 * @author TV2
 * @brief Manages expense categories, historical lookup, and V2 binary persistence
 */
#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "models/ExpenseCategory.h"

class ExpenseCategoryManager {
public:
    ExpenseCategoryManager();
    ~ExpenseCategoryManager() = default;

    int addExpenseCategory(const std::string& name);
    bool editExpenseCategory(int categoryId, const std::string& newName);
    bool deleteExpenseCategory(int categoryId);
    void viewAllExpenseCategories() const;

    bool exists(int categoryId) const;
    int findIndexById(int categoryId) const;
    int findIndexByName(const std::string& name) const;
    ExpenseCategory* getExpenseCategoryById(int categoryId);
    const ExpenseCategory* getExpenseCategoryById(int categoryId) const;
    std::string getExpenseCategoryName(int categoryId) const;
    const ExpenseCategory* getStoredExpenseCategoryById(int categoryId) const;

    const DynamicArray<ExpenseCategory>& getAllExpenseCategories() const;
    int getActiveCount() const;

    bool loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath);
    bool saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const;

private:
    DynamicArray<ExpenseCategory> m_categories;
    int m_nextId;
};
