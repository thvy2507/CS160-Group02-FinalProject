/**
 * @file ExpenseCategoryManager.h
 * @author TV2
 * @brief Manages expense categories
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

    int addExpenseCategory(const std::string& name, const std::string& recordPath = "", const std::string& poolPath = "");
    bool editExpenseCategory(int categoryId, const std::string& newName, const std::string& recordPath = "", const std::string& poolPath = "");
    bool deleteExpenseCategory(int categoryId, const std::string& recordPath = "");
    void viewAllExpenseCategories() const;

    bool exists(int categoryId) const;
    int findIndexById(int categoryId) const;
    int findIndexByName(const std::string& name) const;
    ExpenseCategory* getExpenseCategoryById(int categoryId);
    const ExpenseCategory* getExpenseCategoryById(int categoryId) const;
    std::string getExpenseCategoryName(int categoryId) const;
    const DynamicArray<ExpenseCategory>& getAllExpenseCategories() const;
    int getActiveCount() const;

    bool loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath);
    bool saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const;

private:
    bool updateRecordInFile(int index, const std::string& recordPath) const;
    DynamicArray<ExpenseCategory> m_categories;
    int m_nextId;
};

#endif
