/**
 * @file StatisticsMenu.h
 * @author TV4 (Tan)
 * @brief Declares the financial reports menu.
 */

#pragma once

class Date;
class ExpenseCategoryManager;
class IncomeSourceManager;
class TransactionManager;
class WalletManager;

class StatisticsMenu {
public:
    // Menu & Navigation
    void show() const;
    int readChoice() const;

    void run(const TransactionManager& transactions,const WalletManager& wallets) const;
    void run(const TransactionManager& transactions,
             const WalletManager& wallets,
             const IncomeSourceManager& sources,
             const ExpenseCategoryManager& categories) const;

private:
    // Menu Helpers
    void runReports(const TransactionManager& transactions,
                    const WalletManager& wallets,
                    const IncomeSourceManager* sources,
                    const ExpenseCategoryManager* categories) const;

    // Input Helpers
    bool readDate(const char* prompt, Date& date) const;
    bool readDateRange(Date& start, Date& end) const;

    // Report Operations
    bool showDateSummary(const TransactionManager& transactions) const;
    bool showWalletSummary(const TransactionManager& transactions, const WalletManager& wallets) const;
    bool showAnnualOverview(const TransactionManager& transactions) const;
    bool showBreakdown(const TransactionManager& transactions,
                       bool isIncome,
                       const IncomeSourceManager* sources,
                       const ExpenseCategoryManager* categories) const;
};
