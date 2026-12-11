/**
 * @file ApplicationData.cpp
 * @author TV1 (Vy)
 * @brief Initialises application data and manager dependencies.
 */

#include "core/ApplicationData.h"

ApplicationData::ApplicationData()
    : transactionManager(&walletManager,
                         &incomeSourceManager,
                         &expenseCategoryManager),
      recurringTransactionManager(&walletManager,
                                  &incomeSourceManager,
                                  &expenseCategoryManager) {}
