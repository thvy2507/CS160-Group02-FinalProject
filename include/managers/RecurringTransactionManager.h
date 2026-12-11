/**
 * @file RecurringTransactionManager.h
 * @author TV3
 * @brief Interface for managing monthly recurring transactions
 * @note Sprint 3 - supports recurring transaction management, monthly
 * generation through TransactionManager and binary persistence.
 */

#ifndef RECURRING_TRANSACTION_MANAGER_H
#define RECURRING_TRANSACTION_MANAGER_H

#include <string>

#include "core/Date.h"
#include "core/DynamicArray.h"
#include "models/RecurringTransaction.h"

class WalletManager;
class IncomeSourceManager;
class ExpenseCategoryManager;
class TransactionManager;

class RecurringTransactionManager {
public:
    // Constructors & Destructor
    RecurringTransactionManager(WalletManager* walletManager,
                                IncomeSourceManager* incomeSourceManager,
                                ExpenseCategoryManager* expenseCategoryManager);
    ~RecurringTransactionManager();

    // CRUD Operations
    bool createRecurringTransaction(const RecurringTransaction& recurring);
    void viewAllRecurringTransactions() const;
    bool viewRecurringTransaction(int id) const;
    bool editRecurringTransaction(int id, const RecurringTransaction& updated);
    bool deleteRecurringTransaction(int id);

    // Search & Access
    const RecurringTransaction* getRecurringTransactionById(int id) const;
    int getRecurringTransactionCount() const;

    // Domain-specific Operations
    // Returns false if any due transaction cannot be generated.
    bool generateMonthlyTransactions(const Date& asOfDate,
                                TransactionManager& transactionManager);

    // Binary File Operations
    bool saveToBinary(const std::string& recordFilePath,
                      const std::string& descriptionPoolPath) const;
    // Loads into temporary storage first; on failure the current data is kept
    bool loadFromBinary(const std::string& recordFilePath,
                        const std::string& descriptionPoolPath);

private:
    // Private Helpers
    int findRecurringIndex(int id) const;

    // Private Members
    DynamicArray<RecurringTransaction> m_recurringTransactions;
    int m_nextId;

    // Non-owning Manager Pointers
    WalletManager* m_walletManager;
    IncomeSourceManager* m_incomeSourceManager;
    ExpenseCategoryManager* m_expenseCategoryManager;
};

#endif