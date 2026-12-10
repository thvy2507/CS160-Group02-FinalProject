/**
 * @file TransactionFormatter.h
 * @author TV3
 * @brief Shared text formatting for transactions and recurring transactions
 * @note Week 5 - shows names instead of IDs, using the historical lookup
 * APIs so deleted wallets, sources and categories can still be displayed.
 */

#ifndef TRANSACTION_FORMATTER_H
#define TRANSACTION_FORMATTER_H

#include <string>

#include "core/Date.h"
#include "models/Transaction.h"

class WalletManager;
class IncomeSourceManager;
class ExpenseCategoryManager;

namespace TransactionFormatter {

    // Basic Values
    // Returns the date as DD/MM/YYYY (the same format used for input)
    std::string formatDate(const Date& date);
    // Returns the amount with thousands separators and " VND" (e.g. "50,000 VND")
    std::string formatMoney(long long amount);
    // Returns "Income" or "Expense"
    std::string getTypeName(TransactionType type);

    // Name Lookup
    // Each function returns the stored name of the item, even if it was
    // deleted ("Cash (deleted)"), or "Unknown (ID 7)" if it cannot be found.
    std::string getWalletLabel(const WalletManager* walletManager, int walletId);
    std::string getIncomeSourceLabel(const IncomeSourceManager* incomeSourceManager,
                                     int sourceId);
    std::string getExpenseCategoryLabel(const ExpenseCategoryManager* expenseCategoryManager,
                                        int categoryId);

    // Returns "Source: <name>" for an income or "Category: <name>" for an expense
    std::string getReferenceText(TransactionType type, int sourceOrCategoryId,
                                 const IncomeSourceManager* incomeSourceManager,
                                 const ExpenseCategoryManager* expenseCategoryManager);

}  // namespace TransactionFormatter

#endif