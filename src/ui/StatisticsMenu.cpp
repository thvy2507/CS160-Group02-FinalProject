/**
 * @file StatisticsMenu.cpp
 * @author TV4
 * @brief Displays date, wallet, annual, and breakdown reports.
 */

#include "ui/StatisticsMenu.h"

#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

#include "core/Date.h"
#include "core/DynamicArray.h"
#include "managers/ExpenseCategoryManager.h"
#include "managers/IncomeSourceManager.h"
#include "managers/WalletManager.h"
#include "statistics/NumberFormatter.h"
#include "statistics/StatisticsManager.h"

namespace {

// Constants
constexpr int BACK = 0;
constexpr int DATE_SUMMARY = 1;
constexpr int WALLET_SUMMARY = 2;
constexpr int ANNUAL_OVERVIEW = 3;
constexpr int INCOME_BREAKDOWN = 4;
constexpr int EXPENSE_BREAKDOWN = 5;

// Input Helpers
bool readYears(DynamicArray<int>& years) {
    std::string line;
    while (true) {
        std::cout << "Years (space-separated, 0 to go back): ";
        if (!std::getline(std::cin, line)) {
            return false;
        }

        std::istringstream input(line);
        DynamicArray<int> selected;
        std::string token;
        bool valid = true;
        while (input >> token) {
            std::istringstream number(token);
            int year;
            char extra;
            if (!(number >> year) || (number >> extra) || year < 1) {
                if (token == "0" && selected.empty() && !(input >> extra)) {
                    return true;
                }
                valid = false;
                break;
            }
            selected.add(year);
        }

        if (valid && !selected.empty()) {
            years = selected;
            return true;
        }
        std::cout << "Enter positive years separated by spaces, or 0 to go back.\n";
    }
}

// Output Helpers
std::string formatAmount(long long amount) {
    std::string formatted;
    NumberFormatter::formatMoney(amount, formatted);
    return formatted;
}

void printTotals(const StatisticsResult& result) {
    std::cout << "Total Income: " << formatAmount(result.totalIncome) << '\n'
              << "Total Expense: " << formatAmount(result.totalExpense) << '\n'
              << "Net Balance: " << formatAmount(result.netBalance) << '\n';
}

template <typename Record>
std::string breakdownLabel(int id, const Record* record, bool hasManager) {
    const std::string idLabel = "ID " + std::to_string(id);

    if (!hasManager) {
        return idLabel;
    }

    if (record == nullptr) {
        return "Unknown (" + idLabel + ")";
    }

    return record->getName() + " (" + idLabel + ")";
}

template <typename Manager, typename Lookup>
void printBreakdown(const DynamicArray<BreakdownResult>& rows, const Manager* manager, Lookup lookup) {
    if (rows.empty()) {
        std::cout << "No matching transactions.\n";
        return;
    }

    for (int i = 0; i < rows.getSize(); ++i) {
        const BreakdownResult& row = rows[i];
        const auto* record = manager ? (manager->*lookup)(row.id) : nullptr;

        std::cout << breakdownLabel(row.id, record, manager != nullptr)
                  << ": " << formatAmount(row.amount) << '\n';
    }
}

} // namespace

// Menu & Navigation
void StatisticsMenu::show() const {
    std::cout << "\n=== STATISTICS ===\n"
              << "1. Summary by date range\n"
              << "2. Summary by date and wallet\n"
              << "3. Annual overview\n"
              << "4. Income by source\n"
              << "5. Expenses by category\n"
              << "0. Back\nChoice: ";
}

int StatisticsMenu::readChoice() const {
    std::string line;

    while (std::getline(std::cin, line)) {
        std::istringstream input(line);
        int choice = BACK;
        char extra;

        if ((input >> choice) && !(input >> extra)
            && choice >= BACK && choice <= EXPENSE_BREAKDOWN) {
            return choice;
        }

        std::cout << "Enter an integer from 0 to 5: ";
    }

    return BACK;
}

void StatisticsMenu::run(const TransactionManager& transactions,
                         const WalletManager& wallets) const {
    runReports(transactions, wallets, nullptr, nullptr);
}

void StatisticsMenu::run(const TransactionManager& transactions, const WalletManager& wallets,
                         const IncomeSourceManager& sources,
                         const ExpenseCategoryManager& categories) const {
    runReports(transactions, wallets, &sources, &categories);
}

// Menu Helpers
void StatisticsMenu::runReports(const TransactionManager& transactions, const WalletManager& wallets,
                                const IncomeSourceManager* sources,
                                const ExpenseCategoryManager* categories) const {
    while (true) {
        show();
        const int choice = readChoice();
        ReportNavigation navigation = ReportNavigation::STAY;

        switch (choice) {
            case DATE_SUMMARY:
                navigation = showDateSummary(transactions);
                break;
            case WALLET_SUMMARY:
                navigation = showWalletSummary(transactions, wallets);
                break;
            case ANNUAL_OVERVIEW:
                navigation = showAnnualOverview(transactions);
                break;
            case INCOME_BREAKDOWN:
            case EXPENSE_BREAKDOWN:
                navigation = showBreakdown(transactions, choice == INCOME_BREAKDOWN,
                                          sources, categories);
                break;
            case BACK:
                return;
        }

        if (navigation == ReportNavigation::LEAVE) {
            return;
        }
    }
}

// Input Helpers
bool StatisticsMenu::readDate(const char* prompt, Date& date) const {
    std::string line;

    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, line)) {
            return false;
        }

        std::istringstream input(line);
        int day, month, year;
        char separator1, separator2, extra;

        if ((input >> day >> separator1 >> month >> separator2 >> year)
            && separator1 == '/' && separator2 == '/'
            && !(input >> extra)) {
            try {
                date = Date(day, month, year);
                return true;
            } catch (const std::invalid_argument&) {
                std::cout << "Invalid date.\n";
                continue;
            }
        }

        std::cout << "Invalid format. Please use DD/MM/YYYY.\n";
    }
}

bool StatisticsMenu::readDateRange(Date& start, Date& end) const {
    return readDate("Start date (DD/MM/YYYY): ", start)
        && readDate("End date (DD/MM/YYYY): ", end);
}

// Report Operations
StatisticsMenu::ReportNavigation StatisticsMenu::showDateSummary(
    const TransactionManager& transactions) const {
    Date start;
    Date end;
    if (!readDateRange(start, end)) {
        return ReportNavigation::LEAVE;
    }

    StatisticsManager statistics;
    StatisticsResult result;
    if (!statistics.calculateSummary(transactions, start, end, result)) {
        std::cout << "Unable to calculate summary. Check the date range "
                  << "and transaction data.\n";
        return ReportNavigation::STAY;
    }

    std::cout << "\n=== DATE-RANGE SUMMARY ===\n";
    printTotals(result);
    return ReportNavigation::LEAVE;
}

StatisticsMenu::ReportNavigation StatisticsMenu::showWalletSummary(
    const TransactionManager& transactions, const WalletManager& wallets) const {
    if (wallets.getActiveWalletCount() == 0) {
        std::cout << "No active wallets found.\n";
        return ReportNavigation::STAY;
    }

    wallets.viewAllWallets();
    int walletId = BACK;
    std::string line;

    while (true) {
        std::cout << "Wallet ID (0 to go back): ";
        if (!std::getline(std::cin, line)) {
            return ReportNavigation::LEAVE;
        }

        std::istringstream input(line);
        char extra;
        if ((input >> walletId) && !(input >> extra)) {
            if (walletId == BACK) {
                return ReportNavigation::STAY;
            }
            if (wallets.exists(walletId)) {
                break;
            }
        }
        std::cout << "Invalid wallet ID. Choose an active wallet.\n";
    }

    Date start;
    Date end;
    if (!readDateRange(start, end)) {
        return ReportNavigation::LEAVE;
    }

    StatisticsManager statistics;
    StatisticsResult result;
    if (!statistics.calculateWalletSummary(
            transactions, start, end, walletId, wallets.getAllWallets(), result)) {
        std::cout << "Unable to calculate wallet summary. Check the date range "
                  << "and transaction data.\n";
        return ReportNavigation::STAY;
    }

    std::cout << "\n=== WALLET SUMMARY ===\n"
              << "Wallet: " << wallets.getWalletName(walletId)
              << " (ID: " << walletId << ")\n";
    printTotals(result);
    return ReportNavigation::LEAVE;
}

StatisticsMenu::ReportNavigation StatisticsMenu::showAnnualOverview(
    const TransactionManager& transactions) const {
    DynamicArray<int> years;
    if (!readYears(years)) {
        return ReportNavigation::LEAVE;
    }
    if (years.empty()) {
        return ReportNavigation::STAY;
    }

    StatisticsManager statistics;
    DynamicArray<AnnualResult> rows;
    if (!statistics.calculateAnnualOverview(transactions, years, rows)) {
        std::cout << "Unable to calculate annual overview. Check the transaction data.\n";
        return ReportNavigation::STAY;
    }

    std::cout << "\n=== ANNUAL OVERVIEW ===\n";
    for (int i = 0; i < rows.getSize(); ++i) {
        std::cout << "Year: " << rows[i].year << '\n';
        printTotals(rows[i].summary);
    }
    return ReportNavigation::LEAVE;
}

StatisticsMenu::ReportNavigation StatisticsMenu::showBreakdown(
    const TransactionManager& transactions, bool isIncome,
    const IncomeSourceManager* sources, const ExpenseCategoryManager* categories) const {
    DynamicArray<int> years;
    if (!readYears(years)) {
        return ReportNavigation::LEAVE;
    }
    if (years.empty()) {
        return ReportNavigation::STAY;
    }

    StatisticsManager statistics;
    DynamicArray<BreakdownResult> rows;
    const bool success = isIncome ? statistics.calculateIncomeBySource(transactions, years, rows)
                                  : statistics.calculateExpensesByCategory(transactions, years, rows);
    if (!success) {
        std::cout << "Unable to calculate breakdown. Check the transaction data.\n";
        return ReportNavigation::STAY;
    }

    long long total = 0;
    for (int i = 0; i < rows.getSize(); ++i) {
        const long long amount = rows[i].amount;
        if (amount > std::numeric_limits<long long>::max() - total) {
            std::cout << "Unable to calculate breakdown. Total amount is out of range.\n";
            return ReportNavigation::STAY;
        }
        total += amount;
    }

    if (isIncome) {
        std::cout << "\n=== INCOME BY SOURCE ===\n"
                  << "Total Income: " << formatAmount(total) << '\n';
        printBreakdown(rows, sources, &IncomeSourceManager::getStoredIncomeSourceById);
    } else {
        std::cout << "\n=== EXPENSES BY CATEGORY ===\n"
                  << "Total Expense: " << formatAmount(total) << '\n';
        printBreakdown(rows, categories, &ExpenseCategoryManager::getStoredExpenseCategoryById);
    }
    return ReportNavigation::LEAVE;
}
