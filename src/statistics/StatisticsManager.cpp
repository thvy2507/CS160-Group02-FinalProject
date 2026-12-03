/**
 * @file StatisticsManager.cpp
 * @author TV4 (Tan)
 * @brief Provides financial reports and statistics.
 * @note Reports aggregate read-only transaction data.
 */

#include "statistics/StatisticsManager.h"

#include <limits>
#include <optional>

#include "core/Date.h"
#include "core/DynamicArray.h"
#include "managers/TransactionManager.h"
#include "models/Expense.h"
#include "models/Income.h"
#include "models/Transaction.h"
#include "models/Wallet.h"

namespace {

// Constants
constexpr long long MAX_AMOUNT = std::numeric_limits<long long>::max();

// Statistics Helpers
bool calculateSummaryForRange(
    const TransactionManager& transactions,
    const Date& start, const Date& end,
    StatisticsResult& result,
    std::optional<int> walletIdFilter) {
    if (!start.isValid() || !end.isValid() || start > end) {
        return false;
    }

    StatisticsResult summary;

    for (int i = 0; i < transactions.getTransactionCount(); ++i) {
        const Transaction* transaction = transactions.getTransactionAt(i);
        if (transaction == nullptr) {
            return false;
        }

        if (walletIdFilter && transaction->getWalletId() != *walletIdFilter) {
            continue;
        }

        const Date date = transaction->getDate();

        if (!date.isValid()) {
            return false;
        }

        if (date < start || date > end) {
            continue;
        }

        const long long amount = transaction->getAmount();
        if (amount <= 0) {
            return false;
        }

        if (transaction->getType() == TransactionType::INCOME) {
            if (amount > MAX_AMOUNT - summary.totalIncome) {
                return false;
            }
            summary.totalIncome += amount;
        } else if (transaction->getType() == TransactionType::EXPENSE) {
            if (amount > MAX_AMOUNT - summary.totalExpense) {
                return false;
            }
            summary.totalExpense += amount;
        } else {
            return false;
        }
    }

    summary.netBalance = summary.totalIncome - summary.totalExpense;
    result = summary;
    return true;
}

// Year Selection Helpers
bool includesYear(const DynamicArray<int>& years, int year) {
    for (int i = 0; i < years.getSize(); ++i) {
        if (years[i] == year) {
            return true;
        }
    }
    return false;
}

// Breakdown Helpers
int getBreakdownId(const Transaction& transaction, TransactionType type) {
    if (type == TransactionType::INCOME) {
        const Income* income = dynamic_cast<const Income*>(&transaction);

        return income ? income->getIncomeSourceId() : Transaction::INVALID_ID;
    }

    if (type == TransactionType::EXPENSE) {
        const Expense* expense = dynamic_cast<const Expense*>(&transaction);

        return expense ? expense->getExpenseCategoryId() : Transaction::INVALID_ID;
    }

    return Transaction::INVALID_ID;
}

bool addBreakdownAmount(DynamicArray<BreakdownResult>& totals, int id, long long amount) {
    if (id <= Transaction::INVALID_ID || amount <= 0) {
        return false;
    }

    for (int i = 0; i < totals.getSize(); ++i) {
        BreakdownResult& group = totals[i];
        if (group.id != id) {
            continue;
        }
        if (amount > MAX_AMOUNT - group.amount) {
            return false;
        }
        group.amount += amount;
        return true;
    }

    totals.add({id, amount});
    return true;
}

bool calculateBreakdown(const TransactionManager& transactions, const DynamicArray<int>& years,
                        TransactionType type, DynamicArray<BreakdownResult>& result) {
    if (years.empty()) {
        return false;
    }

    for (int i = 0; i < years.getSize(); ++i) {
        if (years[i] < 1) {
            return false;
        }
    }

    DynamicArray<BreakdownResult> totals;
    for (int i = 0; i < transactions.getTransactionCount(); ++i) {
        const Transaction* transaction = transactions.getTransactionAt(i);
        if (transaction == nullptr) {
            return false;
        }
        if (transaction->getType() != type) {
            continue;
        }

        const Date date = transaction->getDate();
        if (!date.isValid()) {
            return false;
        }
        if (!includesYear(years, date.getYear())) {
            continue;
        }

        const int id = getBreakdownId(*transaction, type);
        if (!addBreakdownAmount(totals, id, transaction->getAmount())) {
            return false;
        }
    }

    result = totals;
    return true;
}

} // namespace

// Statistics Operations
bool StatisticsManager::calculateSummary(
    const TransactionManager& transactions,
    const Date& start, const Date& end,
    StatisticsResult& result) const {
    return calculateSummaryForRange(
        transactions, start, end, result, std::nullopt);
}

bool StatisticsManager::calculateWalletSummary(
    const TransactionManager& transactions,
    const Date& start, const Date& end, int walletId,
    const DynamicArray<Wallet>& wallets, StatisticsResult& result) const {
    if (walletId <= Wallet::INVALID_ID) {
        return false;
    }

    for (int i = 0; i < wallets.getSize(); ++i) {
        const Wallet& wallet = wallets[i];
        if (wallet.getId() == walletId && !wallet.isDeleted()) {
            return calculateSummaryForRange(
                transactions, start, end, result, walletId);
        }
    }

    return false;
}

bool StatisticsManager::calculateAnnualOverview(
    const TransactionManager& transactions, const DynamicArray<int>& years,
    DynamicArray<AnnualResult>& result) const {
    if (years.empty()) {
        return false;
    }

    DynamicArray<AnnualResult> summaries(years.getSize());

    for (int i = 0; i < years.getSize(); ++i) {
        const int year = years[i];
        if (year < 1) {
            return false;
        }

        int position = 0;
        while (position < summaries.getSize() && summaries[position].year < year) {
            ++position;
        }
        if (position < summaries.getSize() && summaries[position].year == year) {
            continue;
        }

        const Date firstDayOfYear(1, 1, year);
        const Date lastDayOfYear(31, 12, year);
        AnnualResult entry;
        entry.year = year;
        if (!calculateSummary(transactions, firstDayOfYear, lastDayOfYear, entry.summary)) {
            return false;
        }

        summaries.add(entry);
        for (int j = summaries.getSize() - 1; j > position; --j) {
            summaries[j] = summaries[j - 1];
        }
        summaries[position] = entry;
    }

    result = summaries;
    return true;
}

bool StatisticsManager::calculateIncomeBySource(
    const TransactionManager& transactions, const DynamicArray<int>& years,
    DynamicArray<BreakdownResult>& result) const {
    return calculateBreakdown(transactions, years, TransactionType::INCOME, result);
}

bool StatisticsManager::calculateExpensesByCategory(
    const TransactionManager& transactions, const DynamicArray<int>& years,
    DynamicArray<BreakdownResult>& result) const {
    return calculateBreakdown(transactions, years, TransactionType::EXPENSE, result);
}
