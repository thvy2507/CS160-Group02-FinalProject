/**
 * @file TransactionFormatter.cpp
 * @author TV3
 * @brief Implements shared text formatting for transactions and recurring transactions
 * @note Week 5 - keeps IDs inside the data and shows names to the user
 */

#include "managers/TransactionFormatter.h"

#include <iomanip>
#include <sstream>

#include "managers/ExpenseCategoryManager.h"
#include "managers/IncomeSourceManager.h"
#include "managers/WalletManager.h"
#include "statistics/NumberFormatter.h"

namespace {

const char* const DELETED_SUFFIX = " (deleted)";

const int DAY_WIDTH = 2;
const int MONTH_WIDTH = 2;
const int YEAR_WIDTH = 4;

// Used when the manager is missing or the ID was never stored
std::string makeUnknownLabel(int id) {
    return "Unknown (ID " + std::to_string(id) + ")";
}

// Adds a "(deleted)" mark for soft-deleted items
std::string makeLabel(const std::string& name, bool isDeleted) {
    return isDeleted ? name + DELETED_SUFFIX : name;
}

}  // namespace

// Basic Values
std::string TransactionFormatter::formatDate(const Date& date) {
    std::ostringstream text;

    // setfill/setw make 5/1/2026 appear as 05/01/2026
    text << std::setfill('0')
         << std::setw(DAY_WIDTH) << date.getDay() << "/"
         << std::setw(MONTH_WIDTH) << date.getMonth() << "/"
         << std::setw(YEAR_WIDTH) << date.getYear();

    return text.str();
}

std::string TransactionFormatter::formatMoney(long long amount) {
    std::string text;

    // Uses the same formatter as the statistics reports (50000 -> "50,000 VND")
    if (!NumberFormatter::formatMoney(amount, text)) {
        return std::to_string(amount) + " VND";
    }

    return text;
}

std::string TransactionFormatter::getTypeName(TransactionType type) {
    return (type == TransactionType::INCOME) ? "Income" : "Expense";
}

// Name Lookup
// The getStored...ById functions also find deleted items (historical lookup),
// unlike getWalletById and similar functions, which only find active items.
std::string TransactionFormatter::getWalletLabel(const WalletManager* walletManager,
                                                 int walletId) {
    if (walletManager == nullptr) {
        return makeUnknownLabel(walletId);
    }

    const Wallet* wallet = walletManager->getStoredWalletById(walletId);
    if (wallet == nullptr) {
        return makeUnknownLabel(walletId);
    }

    return makeLabel(wallet->getName(), wallet->isDeleted());
}

std::string TransactionFormatter::getIncomeSourceLabel(
    const IncomeSourceManager* incomeSourceManager, int sourceId) {
    if (incomeSourceManager == nullptr) {
        return makeUnknownLabel(sourceId);
    }

    const IncomeSource* source = incomeSourceManager->getStoredIncomeSourceById(sourceId);
    if (source == nullptr) {
        return makeUnknownLabel(sourceId);
    }

    return makeLabel(source->getName(), source->isDeleted());
}

std::string TransactionFormatter::getExpenseCategoryLabel(
    const ExpenseCategoryManager* expenseCategoryManager, int categoryId) {
    if (expenseCategoryManager == nullptr) {
        return makeUnknownLabel(categoryId);
    }

    const ExpenseCategory* category =
        expenseCategoryManager->getStoredExpenseCategoryById(categoryId);
    if (category == nullptr) {
        return makeUnknownLabel(categoryId);
    }

    return makeLabel(category->getName(), category->isDeleted());
}

std::string TransactionFormatter::getReferenceText(
    TransactionType type, int sourceOrCategoryId,
    const IncomeSourceManager* incomeSourceManager,
    const ExpenseCategoryManager* expenseCategoryManager) {
    if (type == TransactionType::INCOME) {
        return "Source: " + getIncomeSourceLabel(incomeSourceManager, sourceOrCategoryId);
    }

    return "Category: " + getExpenseCategoryLabel(expenseCategoryManager, sourceOrCategoryId);
}