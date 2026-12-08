/**
 * @file FinanceManager.h
 * @author TV1 (Vy)
 * @brief Declares the main application controller.
 */

#pragma once

#include <string>

#include "core/ApplicationData.h"
#include "core/Date.h"

class FinanceManager {
public:
    // Constructors & Destructor
    FinanceManager();
    ~FinanceManager();

    // Disable Copying
    FinanceManager(const FinanceManager&) = delete;
    FinanceManager& operator=(const FinanceManager&) = delete;

    // Application Control
    void run();
    bool runWithPersistence(const std::string& dataDirectory = "data");

private:
    enum class OperationResult { SUCCESS , FAILED, END_OF_INPUT };

    // Input Helpers
    bool readInt(const std::string& prompt, int& value) const;
    bool readMoney(const std::string& prompt, long long& amount) const;
    bool readText(const std::string& prompt, std::string& value, bool allowEmpty = false) const;
    bool readDate(const std::string& prompt, Date& date) const;
    bool readTransactionReferences(TransactionType type, int& walletId, int& sourceOrCategoryId) const;
    bool readRecurringDetails(TransactionType type, RecurringTransaction& recurring) const;

    bool selectTransaction(TransactionType type, const Transaction*& transaction) const;

    // Menu & Navigation
    void displayMenu() const;
    bool handleChoice(int choice);

    void runIncomeMenu();
    OperationResult runIncomeSourceMenu();

    void runExpenseMenu();
    OperationResult runExpenseCategoryMenu();

    void runStatisticsMenu() const;

    void runWalletMenu();
    void runRecurringMenu();

    // Transaction Operations
    OperationResult addIncome();
    OperationResult addExpense();
    void viewTransactions(TransactionType type) const;

    OperationResult editTransaction(TransactionType type);
    OperationResult deleteTransaction(TransactionType type);

    // Recurring Transaction Operations
    OperationResult createRecurringTransaction();
    OperationResult editRecurringTransaction();
    OperationResult deleteRecurringTransaction();
    OperationResult generateMonthlyTransactions();
    bool processRecurringTransactions(const Date& asOfDate);

    // Private Members
    ApplicationData* m_data;
};
