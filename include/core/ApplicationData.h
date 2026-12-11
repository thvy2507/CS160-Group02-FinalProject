/**
 * @file ApplicationData.h
 * @author TV1 (Vy)
 * @brief Groups all application data managers into a single dataset.
 */

#pragma once

#include "managers/ExpenseCategoryManager.h"
#include "managers/IncomeSourceManager.h"
#include "managers/RecurringTransactionManager.h"
#include "managers/TransactionManager.h"
#include "managers/WalletManager.h"

struct ApplicationData {
    // Constructors
    ApplicationData();

    // Disable Copying
    ApplicationData(const ApplicationData&) = delete;
    ApplicationData& operator=(const ApplicationData&) = delete;

    // Data Managers
    WalletManager walletManager;
    IncomeSourceManager incomeSourceManager;
    ExpenseCategoryManager expenseCategoryManager;
    TransactionManager transactionManager;
    RecurringTransactionManager recurringTransactionManager;
};
