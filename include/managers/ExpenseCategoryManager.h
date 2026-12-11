/**
 * @file ExpenseCategoryManager.h
 * @author TV2 (Khoi)
 * @brief Declares expense category management and V2 binary persistence operations.
 */

#ifndef MANAGERS_EXPENSE_CATEGORY_MANAGER_H
#define MANAGERS_EXPENSE_CATEGORY_MANAGER_H

#include <string>

#include "core/DynamicArray.h"
#include "models/ExpenseCategory.h"

class ExpenseCategoryManager {
public:
    // Constructors & Destructor
    ExpenseCategoryManager();
    ~ExpenseCategoryManager() = default;

    // CRUD Operations (RAM-only; live snapshot staging, backup, and recovery are managed by PersistenceManager)
    int addExpenseCategory(const std::string& name);
    void viewAllExpenseCategories() const;
    bool editExpenseCategory(int categoryId, const std::string& newName);
    bool deleteExpenseCategory(int categoryId);

    // Search & Access
    bool exists(int categoryId) const;
    int findIndexById(int categoryId) const;
    int findIndexByName(const std::string& name) const;

    ExpenseCategory* getExpenseCategoryById(int categoryId);
    const ExpenseCategory* getExpenseCategoryById(int categoryId) const;
    std::string getExpenseCategoryName(int categoryId) const;

    const DynamicArray<ExpenseCategory>& getAllExpenseCategories() const;
    int getActiveCount() const;

    const ExpenseCategory* getStoredExpenseCategoryById(int categoryId) const;

    // Binary File Operations (V2 Snapshot Persistence)
    bool loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath);
    bool saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const;

    /**
     * @brief Performs an in-place random-access expense category rename on a V2 binary file pair.
     * @note Intended ONLY for working copies or temporary snapshots. Do NOT invoke
     *       directly on live files under `data/current/`, because the application uses
     *       snapshot persistence with staging, backup, and recovery orchestrated by
     *       PersistenceManager. Any future integration into live CRUD flows must target
     *       staged working copies and preserve RAM-to-snapshot consistency.
     */
    bool renameExpenseCategoryInBinary(int categoryId, const std::string& newName,
                                       const std::string& recordFilePath, const std::string& namePoolPath);

    /**
     * @brief Performs an in-place random-access soft delete on a V2 binary record file.
     * @note Intended ONLY for working copies or temporary snapshots. Do NOT invoke
     *       directly on live files under `data/current/`, because the application uses
     *       snapshot persistence with staging, backup, and recovery orchestrated by
     *       PersistenceManager.
     */
    bool deleteExpenseCategoryInBinary(int categoryId, const std::string& recordFilePath);

private:
    // Private Members
    DynamicArray<ExpenseCategory> m_categories;
    int m_nextId;
};

#endif // MANAGERS_EXPENSE_CATEGORY_MANAGER_H
