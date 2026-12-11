/**
 * @file FinanceManager.cpp
 * @author TV1 (Vy)
 * @brief Implements application navigation, input validation,
 *        and integration of financial management modules.
 */

#include "core/FinanceManager.h"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "core/PersistenceManager.h"
#include "ui/Dashboard.h"
#include "ui/StatisticsMenu.h"

// Constructors & Destructor
FinanceManager::FinanceManager()
    : m_data(new ApplicationData()) {}

FinanceManager::~FinanceManager() {
    delete m_data;
}

// Application Control
void FinanceManager::run() {
    while (true) {
        displayMenu();

        int choice;

        if (!readInt("Choose an option: ", choice)) {
            return;
        }

        if (!handleChoice(choice) || !std::cin) {
            return;
        }
    }
}

bool FinanceManager::runWithPersistence(const std::string& dataDirectory) {
    PersistenceManager persistence(dataDirectory);

    LoadResult result = persistence.loadAll(m_data);

    switch (result) {
        case LoadResult::FIRST_RUN:
            std::cout << "No saved data found. Starting a new session.\n";
            break;

        case LoadResult::SUCCESS:
            std::cout << "Application data loaded successfully.\n";
            break;

        case LoadResult::FAILED:
            std::cout << "Unable to load application data.\n";
            std::cout << "Existing data has been preserved.\n";
            return false;
    }

    if (m_data->recurringTransactionManager.getRecurringTransactionCount() > 0) {
        std::cout << "\nChecking recurring transaction...\n";

        Date today;
        processRecurringTransactions(today);
    }

    run();

    if (!persistence.saveAll(*m_data)) {
        std::cout << "Unable to save application data.\n";
        return false;
    }

    std::cout << "Application data saved successfully.\n";

    return true;
}

// Input Helpers
bool FinanceManager::readInt(const std::string& prompt, int& value) const {
    std::string line;

    while (true) {
        std::cout << prompt;

        if (!std::getline(std::cin, line)) {
            return false;
        }

        std::istringstream input(line);
        char extra;

        if ((input >> value) && !(input >> extra)) {
            return true;
        }

        std::cout << "Invalid input. Please enter an integer.\n";
    }
}

bool FinanceManager::readMoney(const std::string& prompt, long long& amount) const {
    std::string line;

    while (true) {
        std::cout << prompt;

        if (!std::getline(std::cin, line)) {
            return false;
        }

        std::istringstream input(line);
        char extra;

        if ((input >> amount) && !(input >> extra)) {
            return true;
        }

        std::cout << "Invalid amount. Please enter an integer.\n";
    }
}

bool FinanceManager::readText(const std::string& prompt, std::string& value, bool allowEmpty) const {
    while (true) {
        std::cout << prompt;

        if (!std::getline(std::cin, value)) {
            return false;
        }

        if (value.find_first_not_of(" \t\r\n") != std::string::npos) {
            return true;
        }

        if (allowEmpty) {
            value.clear();
            return true;
        }

        std::cout << "Input cannot be empty.\n";
    }
}

bool FinanceManager::readDate(const std::string& prompt, Date& date) const {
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
            && separator1 == '/' && separator2 == '/' && !(input >> extra)) {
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

bool FinanceManager::readTransactionReferences(
    TransactionType type, int& walletId,
    int& sourceOrCategoryId) const {

    if (type == TransactionType::INCOME && m_data->incomeSourceManager.getActiveCount() == 0) {
        std::cout << "Please create an income source first.\n";
        return false;
    }

    if (type == TransactionType::EXPENSE && m_data->expenseCategoryManager.getActiveCount() == 0) {
        std::cout << "Please create an expense category first.\n";
        return false;
    }

    m_data->walletManager.viewAllWallets();

    if (!readInt("Wallet ID: ", walletId)) {
        return false;
    }

    if (!m_data->walletManager.exists(walletId)) {
        std::cout << "Wallet not found.\n";
        return false;
    }

    if (type == TransactionType::INCOME) {
        m_data->incomeSourceManager.viewAllIncomeSources();

        if (!readInt("Income source ID: ", sourceOrCategoryId)) {
            return false;
        }

        if (!m_data->incomeSourceManager.exists(sourceOrCategoryId)) {
            std::cout << "Income source not found.\n";
            return false;
        }
    } else {
        m_data->expenseCategoryManager.viewAllExpenseCategories();

        if (!readInt("Expense category ID: ", sourceOrCategoryId)) {
            return false;
        }

        if (!m_data->expenseCategoryManager.exists(sourceOrCategoryId)) {
            std::cout << "Expense category not found.\n";
            return false;
        }
    }

    return true;
}

bool FinanceManager::readRecurringDetails(
    TransactionType type, RecurringTransaction& recurring) const {

    int walletId, sourceOrCategoryId, dayOfMonth;
    long long amount;
    Date startDate;
    std::string description;
    int hasEndDate;

    if (!readTransactionReferences(type, walletId, sourceOrCategoryId)) {
        return false;
    }

    if (!readMoney("Amount (VND): ", amount)) {
        return false;
    }

    if (amount <= 0) {
        std::cout << "Amount must be greater than zero.\n";
        return false;
    }

    if (!readDate("Start date (DD/MM/YYYY): ", startDate) || !readInt("Day of month (1-31): ", dayOfMonth)) {
        return false;
    }

    if (dayOfMonth < MIN_DAY_OF_MONTH || dayOfMonth > MAX_DAY_OF_MONTH) {
        std::cout << "Invalid day of month.\n";
        return false;
    }

    if (!readText("Description: ", description, true) || !readInt("Set end date? (1. Yes, 0. No): ", hasEndDate)) {
        return false;
    }

    if (hasEndDate != 0 && hasEndDate != 1) {
        std::cout << "Invalid option.\n";
        return false;
    }

    RecurringTransaction candidate(RecurringTransaction::INVALID_ID,
                                   type, amount, description, walletId,
                                   sourceOrCategoryId, startDate, dayOfMonth);

    if (hasEndDate == 1) {
        Date endDate;
        if (!readDate("End date (DD/MM/YYYY): ", endDate)) {
            return false;
        }

        if (endDate < startDate) {
            std::cout << "End date cannot be before start date.\n";
            return false;
        }

        candidate.setEndDate(endDate);
    }

    recurring = candidate;
    return true;
}

bool FinanceManager::selectTransaction(TransactionType type, const Transaction*& transaction) const {
    transaction = nullptr;

    bool found = false;

    for (int i = 0; i < m_data->transactionManager.getTransactionCount(); ++i) {
        const Transaction* current = m_data->transactionManager.getTransactionAt(i);
        if (current && current->getType() == type) {
            found = true;
            break;
        }
    }

    if (!found) {
        std::cout << "No transactions found.\n";
        return true;
    }

    viewTransactions(type);

    int id;
    if (!readInt("Transaction ID: ", id)) {
        return false;
    }

    const Transaction* selected = m_data->transactionManager.getTransactionById(id);
    if (!selected || selected->getType() != type) {
        std::cout << "Transaction not found.\n";
        return true;
    }

    transaction = selected;

    return true;
}

// Menu & Navigation
void FinanceManager::displayMenu() const {
    Dashboard dashboard;
    if (!dashboard.show(m_data->walletManager.getAllWallets())) {
        std::cout << "Unable to display dashboard.\n";
    }

    std::cout << "\n===== PERSONAL FINANCE MANAGER =====\n";
    std::cout << "1. Income Management\n";
    std::cout << "2. Expense Management\n";
    std::cout << "3. Reports and Statistics\n";
    std::cout << "4. Wallet Management\n";
    std::cout << "5. Recurring Transactions\n";
    std::cout << "0. Exit\n";
}

bool FinanceManager::handleChoice(int choice) {
    switch (choice) {
        case 0:
            std::cout << "Goodbye!\n";
            return false;

        case 1:
            runIncomeMenu();
            return true;

        case 2:
            runExpenseMenu();
            return true;

        case 3:
            runStatisticsMenu();
            return true;

        case 4:
            runWalletMenu();
            return true;

        case 5:
            runRecurringMenu();
            return true;

        default:
            std::cout << "Invalid option. Please try again.\n";
            return true;
    }
}

void FinanceManager::runIncomeMenu() {
    while (true) {
        std::cout << "\n===== INCOME MANAGEMENT =====\n";
        std::cout << "1. Add Income\n";
        std::cout << "2. View Income\n";
        std::cout << "3. Edit Income\n";
        std::cout << "4. Delete Income\n";
        std::cout << "5. Manage Income Sources\n";
        std::cout << "0. Back\n";

        int choice;

        if (!readInt("Choose an option: ", choice)) {
            return;
        }

        switch (choice) {
            case 0:
                return;

            case 1:
                if (addIncome() != OperationResult::FAILED) {
                    return;
                }
                break;

            case 2:
                viewTransactions(TransactionType::INCOME);
                return;

            case 3:
                if (editTransaction(TransactionType::INCOME) != OperationResult::FAILED) {
                    return;
                }
                break;

            case 4:
                if (deleteTransaction(TransactionType::INCOME) != OperationResult::FAILED) {
                    return;
                }
                break;

            case 5:
                if (runIncomeSourceMenu() != OperationResult::FAILED) {
                    return;
                }
                break;

            default:
                std::cout << "Invalid option. Please try again.\n";
        }
    }
}

FinanceManager::OperationResult FinanceManager::runIncomeSourceMenu() {
    while (true) {
        std::cout << "\n===== INCOME SOURCE MANAGEMENT =====\n";
        std::cout << "1. Add Income Source\n";
        std::cout << "2. View Income Sources\n";
        std::cout << "3. Edit Income Source\n";
        std::cout << "4. Delete Income Source\n";
        std::cout << "0. Back\n";

        int choice;

        if (!readInt("Choose an option: ", choice)) {
            return OperationResult::END_OF_INPUT;
        }

        switch (choice) {
            case 0:
                return OperationResult::FAILED;

            case 1: {
                std::string name;

                if (!readText("Income source name: ", name)) {
                    return OperationResult::END_OF_INPUT;
                }

                int id = m_data->incomeSourceManager.addIncomeSource(name);

                if (id > 0) {
                    std::cout << "Income source added successfully. ID: " << id << "\n";
                    return OperationResult::SUCCESS;
                } else {
                    std::cout << "Unable to add income source. Check the name.\n";
                }

                break;
            }

            case 2:
                m_data->incomeSourceManager.viewAllIncomeSources();
                return OperationResult::SUCCESS;

            case 3: {
                m_data->incomeSourceManager.viewAllIncomeSources();

                int id;
                std::string name;

                if (!readInt("Income source ID: ", id)) {
                    return OperationResult::END_OF_INPUT;
                }

                if (!m_data->incomeSourceManager.exists(id)) {
                    std::cout << "Income source not found.\n";
                    break;
                }

                if (!readText("New name: ", name)) {
                    return OperationResult::END_OF_INPUT;
                }

                if (m_data->incomeSourceManager.editIncomeSource(id, name)) {
                    std::cout << "Income source updated successfully.\n";
                    return OperationResult::SUCCESS;
                } else {
                    std::cout << "Unable to update income source.\n";
                }

                break;
            }

            case 4: {
                m_data->incomeSourceManager.viewAllIncomeSources();

                int id;

                if (!readInt("Income source ID: ", id)) {
                    return OperationResult::END_OF_INPUT;
                }

                if (m_data->incomeSourceManager.deleteIncomeSource(id)) {
                    std::cout << "Income source deleted successfully.\n";
                    return OperationResult::SUCCESS;
                } else {
                    std::cout << "Income source not found.\n";
                }

                break;
            }

            default:
                std::cout << "Invalid option. Please try again.\n";
        }
    }
}

void FinanceManager::runExpenseMenu() {
    while (true) {
        std::cout << "\n===== EXPENSE MANAGEMENT =====\n";
        std::cout << "1. Add Expense\n";
        std::cout << "2. View Expenses\n";
        std::cout << "3. Edit Expense\n";
        std::cout << "4. Delete Expense\n";
        std::cout << "5. Manage Expense Categories\n";
        std::cout << "0. Back\n";

        int choice;

        if (!readInt("Choose an option: ", choice)) {
            return;
        }

        switch (choice) {
            case 0:
                return;

            case 1:
                if (addExpense() != OperationResult::FAILED) {
                    return;
                }
                break;

            case 2:
                viewTransactions(TransactionType::EXPENSE);
                return;

            case 3:
                if (editTransaction(TransactionType::EXPENSE) != OperationResult::FAILED) {
                    return;
                }
                break;
            case 4:
                if (deleteTransaction(TransactionType::EXPENSE) != OperationResult::FAILED) {
                    return;
                }
                break;

            case 5:
                if (runExpenseCategoryMenu() != OperationResult::FAILED) {
                    return;
                }
                break;

            default:
                std::cout << "Invalid option. Please try again.\n";
        }
    }
}

FinanceManager::OperationResult FinanceManager::runExpenseCategoryMenu() {
    while (true) {
        std::cout << "\n===== EXPENSE CATEGORY MANAGEMENT =====\n";
        std::cout << "1. Add Expense Category\n";
        std::cout << "2. View Expense Categories\n";
        std::cout << "3. Edit Expense Category\n";
        std::cout << "4. Delete Expense Category\n";
        std::cout << "0. Back\n";

        int choice;

        if (!readInt("Choose an option: ", choice)) {
            return OperationResult::END_OF_INPUT;
        }

        switch (choice) {
            case 0:
                return OperationResult::FAILED;

            case 1: {
                std::string name;

                if (!readText("Expense category name: ", name)) {
                    return OperationResult::END_OF_INPUT;
                }

                int id = m_data->expenseCategoryManager.addExpenseCategory(name);

                if (id > 0) {
                    std::cout << "Expense category added successfully. ID: " << id << "\n";
                    return OperationResult::SUCCESS;
                } else {
                    std::cout << "Unable to add expense category. Check the name.\n";
                }

                break;
            }

            case 2:
                m_data->expenseCategoryManager.viewAllExpenseCategories();
                return OperationResult::SUCCESS;

            case 3: {
                m_data->expenseCategoryManager.viewAllExpenseCategories();

                int id;
                std::string name;

                if (!readInt("Expense category ID: ", id)) {
                    return OperationResult::END_OF_INPUT;
                }

                if (!m_data->expenseCategoryManager.exists(id)) {
                    std::cout << "Expense category not found.\n";
                    break;
                }

                if (!readText("New name: ", name)) {
                    return OperationResult::END_OF_INPUT;
                }

                if (m_data->expenseCategoryManager.editExpenseCategory(id, name)) {
                    std::cout << "Expense category updated successfully.\n";
                    return OperationResult::SUCCESS;
                } else {
                    std::cout << "Unable to update expense category.\n";
                }

                break;
            }

            case 4: {
                m_data->expenseCategoryManager.viewAllExpenseCategories();

                int id;

                if (!readInt("Expense category ID: ", id)) {
                    return OperationResult::END_OF_INPUT;
                }

                if (m_data->expenseCategoryManager.deleteExpenseCategory(id)) {
                    std::cout << "Expense category deleted successfully.\n";
                    return OperationResult::SUCCESS;
                } else {
                    std::cout << "Expense category not found.\n";
                }

                break;
            }

            default:
                std::cout << "Invalid option. Please try again.\n";
        }
    }
}

void FinanceManager::runStatisticsMenu() const {
    StatisticsMenu menu;
    menu.run(m_data->transactionManager,
             m_data->walletManager,
             m_data->incomeSourceManager,
             m_data->expenseCategoryManager);
}

void FinanceManager::runWalletMenu() {
    while (true) {
        std::cout << "\n===== WALLET MANAGEMENT =====\n";
        std::cout << "1. Add Wallet\n";
        std::cout << "2. View Wallets\n";
        std::cout << "3. Edit Wallet\n";
        std::cout << "4. Delete Wallet\n";
        std::cout << "0. Back\n";

        int choice;

        if (!readInt("Choose an option: ", choice)) {
            return;
        }

        switch (choice) {
            case 0:
                return;

            case 1: {
                std::string name;
                long long initialBalance;

                if (!readText("Wallet name: ", name)) {
                    return;
                }

                if (!readMoney("Initial balance (VND): ", initialBalance)) {
                    return;
                }

                if (initialBalance < 0) {
                    std::cout << "Initial balance cannot be negative.\n";
                    break;
                }

                int id = m_data->walletManager.addWallet(name, initialBalance);

                if (id > 0) {
                    std::cout << "Wallet added successfully. ID: " << id << "\n";
                    return;
                } else {
                    std::cout << "Unable to add wallet. Check the name.\n";
                }

                break;
            }

            case 2:
                m_data->walletManager.viewAllWallets();
                return;

            case 3: {
                m_data->walletManager.viewAllWallets();

                int id;
                std::string name;

                if (!readInt("Wallet ID: ", id)) {
                    return;
                }

                if (!m_data->walletManager.exists(id)) {
                    std::cout << "Wallet not found.\n";
                    break;
                }

                if (!readText("New wallet name: ", name)) {
                    return;
                }

                if (m_data->walletManager.editWalletName(id, name)) {
                    std::cout << "Wallet updated successfully.\n";
                    return;
                } else {
                    std::cout << "Unable to update wallet.\n";
                }

                break;
            }

            case 4: {
                m_data->walletManager.viewAllWallets();

                int id;

                if (!readInt("Wallet ID: ", id)) {
                    return;
                }

                if (m_data->walletManager.deleteWallet(id)) {
                    std::cout << "Wallet deleted successfully.\n";
                    return;
                } else {
                    std::cout << "Wallet not found.\n";
                }

                break;
            }

            default:
                std::cout << "Invalid option. Please try again.\n";
        }
    }
}

void FinanceManager::runRecurringMenu() {
    while (true) {
        std::cout << "\n===== RECURRING TRANSACTIONS =====\n";
        std::cout << "1. Create Recurring Transaction\n";
        std::cout << "2. View Recurring Transactions\n";
        std::cout << "3. Edit Recurring Transaction\n";
        std::cout << "4. Delete Recurring Transaction\n";
        std::cout << "5. Generate Monthly Transactions\n";
        std::cout << "0. Back\n";

        int choice;

        if (!readInt("Choose an option: ", choice)) {
            return;
        }

        switch (choice) {
            case 0:
                return;

            case 1:
                if (createRecurringTransaction() != OperationResult::FAILED) {
                    return;
                }
                break;

            case 2:
                m_data->recurringTransactionManager.viewAllRecurringTransactions();
                return;

            case 3:
                if (editRecurringTransaction() != OperationResult::FAILED) {
                    return;
                }
                break;

            case 4:
                if (deleteRecurringTransaction() != OperationResult::FAILED) {
                    return;
                }
                break;

            case 5:
                if (generateMonthlyTransactions() != OperationResult::FAILED) {
                    return;
                }
                break;

            default:
                std::cout << "Invalid option. Please try again.\n";
        }
    }
}

// Transaction Operations
// Return the operation result to control menu navigation.
FinanceManager::OperationResult FinanceManager::addIncome() {
    if (m_data->walletManager.getActiveWalletCount() == 0) {
        std::cout << "Please create a wallet first.\n";
        return OperationResult::FAILED;
    }

    if (m_data->incomeSourceManager.getActiveCount() == 0) {
        std::cout << "Please create an income source first.\n";
        return OperationResult::FAILED;
    }

    int walletId;
    int sourceId;
    long long amount;
    Date date;
    std::string description;

    m_data->walletManager.viewAllWallets();

    if (!readInt("Wallet ID: ", walletId)) {
        return OperationResult::END_OF_INPUT;
    }

    if (!m_data->walletManager.exists(walletId)) {
        std::cout << "Wallet not found.\n";
        return OperationResult::FAILED;
    }

    m_data->incomeSourceManager.viewAllIncomeSources();

    if (!readInt("Income source ID: ", sourceId)) {
        return OperationResult::END_OF_INPUT;
    }

    if (!m_data->incomeSourceManager.exists(sourceId)) {
        std::cout << "Income source not found.\n";
        return OperationResult::FAILED;
    }

    if (!readMoney("Amount (VND): ", amount)) {
        return OperationResult::END_OF_INPUT;
    }

    if (amount <= 0) {
        std::cout << "Amount must be greater than zero.\n";
        return OperationResult::FAILED;
    }

    if (!readDate("Date (DD/MM/YYYY): ", date)) {
        return OperationResult::END_OF_INPUT;
    }

    if (!readText("Description: ", description, true)) {
        return OperationResult::END_OF_INPUT;
    }

    Income income(Transaction::INVALID_ID, date, amount, description, walletId, sourceId);

    if (m_data->transactionManager.addIncome(income)) {
        std::cout << "Income added successfully.\n";
        std::cout << "Current wallet balance: " << m_data->walletManager.getWalletBalance(walletId) << " VND\n";

        return OperationResult::SUCCESS;
    }

    std::cout << "Unable to add income.\n";
    return OperationResult::FAILED;
}

FinanceManager::OperationResult FinanceManager::addExpense() {
    if (m_data->walletManager.getActiveWalletCount() == 0) {
        std::cout << "Please create a wallet first.\n";
        return OperationResult::FAILED;
    }

    if (m_data->expenseCategoryManager.getActiveCount() == 0) {
        std::cout << "Please create an expense category first.\n";
        return OperationResult::FAILED;
    }

    int walletId;
    int categoryId;
    long long amount;
    Date date;
    std::string description;

    m_data->walletManager.viewAllWallets();

    if (!readInt("Wallet ID: ", walletId)) {
        return OperationResult::END_OF_INPUT;
    }

    if (!m_data->walletManager.exists(walletId)) {
        std::cout << "Wallet not found.\n";
        return OperationResult::FAILED;
    }

    m_data->expenseCategoryManager.viewAllExpenseCategories();

    if (!readInt("Expense category ID: ", categoryId)) {
        return OperationResult::END_OF_INPUT;
    }

    if (!m_data->expenseCategoryManager.exists(categoryId)) {
        std::cout << "Expense category not found.\n";
        return OperationResult::FAILED;
    }

    if (!readMoney("Amount (VND): ", amount)) {
        return OperationResult::END_OF_INPUT;
    }

    if (amount <= 0) {
        std::cout << "Amount must be greater than zero.\n";
        return OperationResult::FAILED;
    }

    if (!m_data->walletManager.canWithdraw(walletId, amount)) {
        std::cout << "Insufficient wallet balance.\n";
        return OperationResult::FAILED;
    }

    if (!readDate("Date (DD/MM/YYYY): ", date)) {
        return OperationResult::END_OF_INPUT;
    }

    if (!readText("Description: ", description, true)) {
        return OperationResult::END_OF_INPUT;
    }

    Expense expense(Transaction::INVALID_ID, date, amount, description, walletId, categoryId);

    if (m_data->transactionManager.addExpense(expense)) {
        std::cout << "Expense added successfully.\n";
        std::cout << "Current wallet balance: " << m_data->walletManager.getWalletBalance(walletId) << " VND\n";

        return OperationResult::SUCCESS;
    }

    std::cout << "Unable to add expense.\n";
    return OperationResult::FAILED;
}

void FinanceManager::viewTransactions(TransactionType type) const {
    if (type == TransactionType::INCOME) {
        std::cout << "\n===== INCOME LIST =====\n";
    } else {
        std::cout << "\n===== EXPENSE LIST =====\n";
    }

    bool found = false;

    for (int i = 0; i < m_data->transactionManager.getTransactionCount(); ++i) {
        const Transaction* transaction = m_data->transactionManager.getTransactionAt(i);

        if (transaction && transaction->getType() == type) {
            m_data->transactionManager.viewTransaction(transaction->getId());
            found = true;
        }
    }

    if (!found) {
        std::cout << "No transactions found.\n";
    }
}

FinanceManager::OperationResult FinanceManager::editTransaction(TransactionType type) {
    const Transaction* existing = nullptr;
    if (!selectTransaction(type, existing)) {
        return OperationResult::END_OF_INPUT;
    }

    if (!existing) {
        return OperationResult::FAILED;
    }

    int id = existing->getId();
    int walletId;
    int sourceOrCategoryId;
    long long amount;
    Date date;
    std::string description;

    if (m_data->walletManager.getActiveWalletCount() == 0) {
        std::cout << "Please create a wallet first.\n";
        return OperationResult::FAILED;
    }

    if (!readTransactionReferences(type, walletId, sourceOrCategoryId)) {
        return std::cin ? OperationResult::FAILED
                        : OperationResult::END_OF_INPUT;
    }

    if (!readMoney("New amount (VND): ", amount)) {
        return OperationResult::END_OF_INPUT;
    }

    if (amount <= 0) {
        std::cout << "Amount must be greater than zero.\n";
        return OperationResult::FAILED;
    }

    if (!readDate("New date (DD/MM/YYYY): ", date)) {
        return OperationResult::END_OF_INPUT;
    }

    if (!readText("New description: ", description, true)) {
        return OperationResult::END_OF_INPUT;
    }

    bool success;

    if (type == TransactionType::INCOME) {
        Income updated(id, date, amount, description, walletId, sourceOrCategoryId);

        success = m_data->transactionManager.editIncome(id, updated);
    } else {
        Expense updated(id, date, amount, description, walletId, sourceOrCategoryId);

        success = m_data->transactionManager.editExpense(id, updated);
    }

    if (success) {
        std::cout << "Transaction updated successfully.\n";
        return OperationResult::SUCCESS;
    }

    std::cout << "Unable to update transaction.\n";
    return OperationResult::FAILED;
}

FinanceManager::OperationResult FinanceManager::deleteTransaction(TransactionType type) {
    const Transaction* existing = nullptr;
    if (!selectTransaction(type, existing)) {
        return OperationResult::END_OF_INPUT;
    }

    if (!existing) {
        return OperationResult::FAILED;
    }

    int id = existing->getId();
    int confirmation;

    if (!readInt("Confirm deletion (1. Yes, 0. No): ", confirmation)) {
        return OperationResult::END_OF_INPUT;
    }

    if (confirmation == 0) {
        std::cout << "Deletion cancelled.\n";
        return OperationResult::FAILED;
    }

    if (confirmation != 1) {
        std::cout << "Invalid option.\n";
        return OperationResult::FAILED;
    }

    if (m_data->transactionManager.deleteTransaction(id)) {
        std::cout << "Transaction deleted successfully.\n";
        return OperationResult::SUCCESS;
    }

    std::cout << "Unable to delete transaction.\n";
    return OperationResult::FAILED;
}

// Recurring Transaction Operations
FinanceManager::OperationResult FinanceManager::createRecurringTransaction() {
    if (m_data->walletManager.getActiveWalletCount() == 0) {
        std::cout << "Please create a wallet first.\n";
        return OperationResult::FAILED;
    }

    int typeChoice;

    std::cout << "1. Income\n";
    std::cout << "2. Expense\n";

    if (!readInt("Transaction type: ", typeChoice)) {
        return OperationResult::END_OF_INPUT;
    }

    if (typeChoice != 1 && typeChoice != 2) {
        std::cout << "Invalid transaction type.\n";
        return OperationResult::FAILED;
    }

    TransactionType type = (typeChoice == 1) ? TransactionType::INCOME
                                             : TransactionType::EXPENSE;

    RecurringTransaction recurring;

    if (!readRecurringDetails(type, recurring)) {
        return std::cin ? OperationResult::FAILED
                        : OperationResult::END_OF_INPUT;
    }

    if (m_data->recurringTransactionManager.createRecurringTransaction(recurring)) {
        std::cout << "Recurring transaction created successfully.\n";
        return OperationResult::SUCCESS;
    }

    std::cout << "Unable to create recurring transaction.\n";
    return OperationResult::FAILED;
}

FinanceManager::OperationResult FinanceManager::editRecurringTransaction() {
    if (m_data->recurringTransactionManager.getRecurringTransactionCount() == 0) {
        std::cout << "No recurring transactions.\n";
        return OperationResult::FAILED;
    }

    m_data->recurringTransactionManager.viewAllRecurringTransactions();

    int id;
    if (!readInt("Recurring transaction ID: ", id)) {
        return OperationResult::END_OF_INPUT;
    }

    const RecurringTransaction* existing = m_data->recurringTransactionManager.getRecurringTransactionById(id);
    if (!existing) {
        std::cout << "Recurring transaction not found.\n";
        return OperationResult::FAILED;
    }

    if (m_data->walletManager.getActiveWalletCount() == 0) {
        std::cout << "Please create a wallet first.\n";
        return OperationResult::FAILED;
    }

    RecurringTransaction updated;
    if (!readRecurringDetails(existing->getType(), updated)) {
        return std::cin ? OperationResult::FAILED
                        : OperationResult::END_OF_INPUT;
    }

    int activeChoice;
    if (!readInt("Status (1. Active, 0. Inactive): ", activeChoice)) {
        return OperationResult::END_OF_INPUT;
    }

    if (activeChoice != 0 && activeChoice != 1) {
        std::cout << "Invalid status.\n";
        return OperationResult::FAILED;
    }

    updated.setActive(activeChoice == 1);
    if (m_data->recurringTransactionManager.editRecurringTransaction(id, updated)) {
        std::cout << "Recurring transaction updated successfully.\n";
        return OperationResult::SUCCESS;
    }

    std::cout << "Unable to update recurring transaction.\n";
    return OperationResult::FAILED;
}

FinanceManager::OperationResult FinanceManager::deleteRecurringTransaction() {
    if (m_data->recurringTransactionManager.getRecurringTransactionCount() == 0) {
        std::cout << "No recurring transactions.\n";
        return OperationResult::FAILED;
    }

    m_data->recurringTransactionManager.viewAllRecurringTransactions();

    int id;
    if (!readInt("Recurring transaction ID: ", id)) {
        return OperationResult::END_OF_INPUT;
    }

    if (m_data->recurringTransactionManager.deleteRecurringTransaction(id)) {
        std::cout << "Recurring transaction deleted successfully.\n";
        return OperationResult::SUCCESS;
    }

    std::cout << "Recurring transaction not found.\n";
    return OperationResult::FAILED;
}

FinanceManager::OperationResult FinanceManager::generateMonthlyTransactions() {
    if (m_data->recurringTransactionManager.getRecurringTransactionCount() == 0) {
        std::cout << "No recurring transactions.\n";
        return OperationResult::FAILED;
    }

    Date asOfDate;
    if (!readDate("Generate up to (DD/MM/YYYY): ", asOfDate)) {
        return OperationResult::END_OF_INPUT;
    }

    return processRecurringTransactions(asOfDate) ? OperationResult::SUCCESS
                                                  : OperationResult::FAILED;
}

bool FinanceManager::processRecurringTransactions(const Date& asOfDate) {
    int previousCount = m_data->transactionManager.getTransactionCount();

    bool success = m_data->recurringTransactionManager.generateMonthlyTransactions(
        asOfDate, m_data->transactionManager
    );

    int generatedCount = m_data->transactionManager.getTransactionCount() - previousCount;
    std::cout << "Generated transactions: " << generatedCount << "\n";

    if (!success) {
        std::cout << "Some recurring transactions could not be generated.\n";
    } else if (generatedCount == 0) {
        std::cout << "No recurring transactions are due.\n";
    } else {
        std::cout << "Monthly transactions generated successfully.\n";
    }

    return success;
}
