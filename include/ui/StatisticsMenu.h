/**
 * @file StatisticsMenu.h
 * @author TV4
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
    void run(const TransactionManager& transactions, const WalletManager& wallets) const;
    void run(const TransactionManager& transactions, const WalletManager& wallets,
             const IncomeSourceManager& sources,
             const ExpenseCategoryManager& categories) const;

private:
    // Private Helpers
    void runReports(const TransactionManager& transactions, const WalletManager& wallets,
                    const IncomeSourceManager* sources,
                    const ExpenseCategoryManager* categories) const;
    bool showAnnualOverview(const TransactionManager& transactions) const;
    bool showBreakdown(const TransactionManager& transactions, bool income,
                       const IncomeSourceManager* sources,
                       const ExpenseCategoryManager* categories) const;
    bool readDate(const char* prompt, Date& date) const;
    bool readDateRange(Date& start, Date& end) const;
    bool showDateSummary(const TransactionManager& transactions) const;
    bool showWalletSummary(const TransactionManager& transactions, const WalletManager& wallets) const;
};
