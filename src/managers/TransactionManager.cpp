/**
 * @file TransactionManager.cpp
 * @author TV3
 * @brief Manages income and expense transactions in memory
 * @note Sprint 3 - add, view, edit, delete and binary persistence.
 * Wallet balance updates always go through WalletManager.
 */

#include "managers/TransactionManager.h"

#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>

#include "core/BinaryIO.h"
#include "core/Date.h"
#include "managers/ExpenseCategoryManager.h"
#include "managers/IncomeSourceManager.h"
#include "managers/WalletManager.h"

namespace {

const int NOT_FOUND = -1;
const int FIRST_TRANSACTION_ID = 1;

// Values stored in the "type" byte of a record
const uint8_t TYPE_INCOME = 0;
const uint8_t TYPE_EXPENSE = 1;

// IDs are stored as int32, and INT32_MAX is kept as the "no more IDs" value
const int32_t MAX_STORED_ID = std::numeric_limits<int32_t>::max() - 1;
const uint32_t MAX_RECORD_COUNT = static_cast<uint32_t>(MAX_STORED_ID);

// Validation Helpers

// Checks the fields shared by Income and Expense (no data is modified)
bool hasValidCommonFields(const Transaction& transaction,
                          const WalletManager* walletManager) {
    if (walletManager == nullptr) {
        return false;
    }
    if (transaction.getAmount() <= 0) {
        return false;
    }
    if (!transaction.getDate().isValid()) {
        return false;
    }
    return walletManager->exists(transaction.getWalletId());
}

// The three functions below also search deleted wallets / sources / categories,
// because old transactions may still point to something that was deleted
bool walletIdKnown(const WalletManager* walletManager, int id) {
    const DynamicArray<Wallet>& wallets = walletManager->getAllWallets();
    for (int i = 0; i < wallets.size(); ++i) {
        if (wallets[i].getId() == id) {
            return true;
        }
    }
    return false;
}

bool incomeSourceIdKnown(const IncomeSourceManager* sourceManager, int id) {
    const DynamicArray<IncomeSource>& sources = sourceManager->getAllIncomeSources();
    for (int i = 0; i < sources.size(); ++i) {
        if (sources[i].getId() == id) {
            return true;
        }
    }
    return false;
}

bool expenseCategoryIdKnown(const ExpenseCategoryManager* categoryManager, int id) {
    const DynamicArray<ExpenseCategory>& categories = categoryManager->getAllExpenseCategories();
    for (int i = 0; i < categories.size(); ++i) {
        if (categories[i].getId() == id) {
            return true;
        }
    }
    return false;
}

// Output Helpers
void printTransaction(const Transaction& transaction) {
    const Date date = transaction.getDate();
    const char* typeName =
        (transaction.getType() == TransactionType::INCOME) ? "Income" : "Expense";

    std::cout << "ID: " << transaction.getId()
              << " | " << typeName
              << " | " << date.getDay() << "/" << date.getMonth() << "/" << date.getYear()
              << " | Wallet: " << transaction.getWalletId()
              << " | " << transaction.getAmount() << " VND"
              << " | " << transaction.getDescription()
              << "\n";
}

// Wallet Balance Helpers

// Adds the effect of a transaction to its wallet (income: deposit, expense: withdraw)
bool applyToWallet(WalletManager* walletManager, const Transaction& transaction) {
    if (transaction.getType() == TransactionType::INCOME) {
        return walletManager->deposit(transaction.getWalletId(), transaction.getAmount());
    }
    return walletManager->withdraw(transaction.getWalletId(), transaction.getAmount());
}

// Removes the effect of a transaction from its wallet (income: withdraw, expense: deposit)
bool undoOnWallet(WalletManager* walletManager, const Transaction& transaction) {
    if (transaction.getType() == TransactionType::INCOME) {
        return walletManager->withdraw(transaction.getWalletId(), transaction.getAmount());
    }
    return walletManager->deposit(transaction.getWalletId(), transaction.getAmount());
}

// Replaces the wallet effect of oldTransaction with the effect of newTransaction.
// The deposit is always done first, so a change is not rejected when the
// final balance would be fine. If the second step fails, the first step is
// reversed, so the wallets stay exactly as they were.
bool changeWalletBalance(WalletManager* walletManager,
                         const Transaction& oldTransaction,
                         const Transaction& newTransaction) {
    if (newTransaction.getType() == TransactionType::INCOME) {
        if (!applyToWallet(walletManager, newTransaction)) {
            return false;
        }
        if (!undoOnWallet(walletManager, oldTransaction)) {
            undoOnWallet(walletManager, newTransaction);
            return false;
        }
        return true;
    }

    if (!undoOnWallet(walletManager, oldTransaction)) {
        return false;
    }
    if (!applyToWallet(walletManager, newTransaction)) {
        applyToWallet(walletManager, oldTransaction);
        return false;
    }
    return true;
}

// Binary Helpers

// Frees every transaction in the array and empties it
void deleteAll(DynamicArray<Transaction*>& transactions) {
    for (int i = 0; i < transactions.size(); ++i) {
        delete transactions[i];
    }
    transactions.clear();
}

bool containsId(const DynamicArray<Transaction*>& transactions, int id) {
    for (int i = 0; i < transactions.size(); ++i) {
        if (transactions[i]->getId() == id) {
            return true;
        }
    }
    return false;
}

// Builds a Date without letting the exception escape (false = invalid date)
bool makeDate(int day, int month, int year, Date& date) {
    try {
        date = Date(day, month, year);
        return true;
    } catch (const std::invalid_argument&) {
        return false;
    }
}

// Writes one transaction record (41 bytes). The description text itself
// is stored in the pool file; the record only keeps its offset and length
bool writeTransaction(std::ostream& file, const Transaction& transaction,
                      uint32_t descriptionOffset, uint32_t descriptionLength) {
    const Date date = transaction.getDate();
    uint8_t typeByte = TYPE_EXPENSE;
    int referenceId = 0;

    if (transaction.getType() == TransactionType::INCOME) {
        typeByte = TYPE_INCOME;
        referenceId = static_cast<const Income&>(transaction).getIncomeSourceId();
    } else {
        referenceId = static_cast<const Expense&>(transaction).getExpenseCategoryId();
    }

    return BinaryIO::writeInt32(file, transaction.getId()) &&
           BinaryIO::writeUInt8(file, typeByte) &&
           BinaryIO::writeInt32(file, date.getDay()) &&
           BinaryIO::writeInt32(file, date.getMonth()) &&
           BinaryIO::writeInt32(file, date.getYear()) &&
           BinaryIO::writeInt64(file, transaction.getAmount()) &&
           BinaryIO::writeInt32(file, transaction.getWalletId()) &&
           BinaryIO::writeInt32(file, referenceId) &&
           BinaryIO::writeUInt32(file, descriptionOffset) &&
           BinaryIO::writeUInt32(file, descriptionLength);
}

// Reads one record and builds a new Income or Expense from it.
// Returns nullptr if the file ends early or any value is invalid.
// The caller owns the returned object.
Transaction* readTransaction(std::istream& recordFile, std::istream& poolFile,
                             uint64_t poolSize, const WalletManager* walletManager,
                             const IncomeSourceManager* incomeSourceManager,
                             const ExpenseCategoryManager* expenseCategoryManager) {
    int32_t id = 0;
    uint8_t type = 0;
    int32_t day = 0;
    int32_t month = 0;
    int32_t year = 0;
    int64_t amount = 0;
    int32_t walletId = 0;
    int32_t referenceId = 0;
    uint32_t descriptionOffset = 0;
    uint32_t descriptionLength = 0;

    if (!BinaryIO::readInt32(recordFile, id) || !BinaryIO::readUInt8(recordFile, type) ||
        !BinaryIO::readInt32(recordFile, day) || !BinaryIO::readInt32(recordFile, month) ||
        !BinaryIO::readInt32(recordFile, year) || !BinaryIO::readInt64(recordFile, amount) ||
        !BinaryIO::readInt32(recordFile, walletId) ||
        !BinaryIO::readInt32(recordFile, referenceId) ||
        !BinaryIO::readUInt32(recordFile, descriptionOffset) ||
        !BinaryIO::readUInt32(recordFile, descriptionLength)) {
        return nullptr;
    }

    // Check the values
    Date date;
    if (id <= 0 || id > MAX_STORED_ID || amount <= 0 ||
        !makeDate(day, month, year, date) || !walletIdKnown(walletManager, walletId)) {
        return nullptr;
    }

    std::string description;
    if (!BinaryIO::readString(poolFile, descriptionOffset, descriptionLength, poolSize,
                              description)) {
        return nullptr;
    }

    if (type == TYPE_INCOME && incomeSourceIdKnown(incomeSourceManager, referenceId)) {
        return new Income(id, date, amount, description, walletId, referenceId);
    }
    if (type == TYPE_EXPENSE && expenseCategoryIdKnown(expenseCategoryManager, referenceId)) {
        return new Expense(id, date, amount, description, walletId, referenceId);
    }
    return nullptr;
}

}  // namespace

// Constructors & Destructor
TransactionManager::TransactionManager(WalletManager* walletManager,
                                       IncomeSourceManager* incomeSourceManager,
                                       ExpenseCategoryManager* expenseCategoryManager)
    : m_transactions(),
      m_nextId(FIRST_TRANSACTION_ID),
      m_walletManager(walletManager),
      m_incomeSourceManager(incomeSourceManager),
      m_expenseCategoryManager(expenseCategoryManager) {}

TransactionManager::~TransactionManager() {
    deleteAll(m_transactions);
}

// CRUD Operations
bool TransactionManager::addIncome(const Income& income) {
    if (m_nextId == std::numeric_limits<int>::max()) {
        return false;
    }
    if (!hasValidCommonFields(income, m_walletManager)) {
        return false;
    }
    if (m_incomeSourceManager == nullptr ||
        !m_incomeSourceManager->exists(income.getIncomeSourceId())) {
        return false;
    }

    Income* record = new Income(m_nextId, income.getDate(), income.getAmount(),
                                income.getDescription(), income.getWalletId(),
                                income.getIncomeSourceId());
    m_transactions.add(record);

    if (!m_walletManager->deposit(income.getWalletId(), income.getAmount())) {
        m_transactions.remove(m_transactions.size() - 1);
        delete record;
        return false;
    }

    ++m_nextId;
    return true;
}

bool TransactionManager::addExpense(const Expense& expense) {
    if (m_nextId == std::numeric_limits<int>::max()) {
        return false;
    }
    if (!hasValidCommonFields(expense, m_walletManager)) {
        return false;
    }
    if (m_expenseCategoryManager == nullptr ||
        !m_expenseCategoryManager->exists(expense.getExpenseCategoryId())) {
        return false;
    }

    Expense* record = new Expense(m_nextId, expense.getDate(), expense.getAmount(),
                                  expense.getDescription(), expense.getWalletId(),
                                  expense.getExpenseCategoryId());
    m_transactions.add(record);

    // withdraw() rejects insufficient funds, so the balance is unchanged on failure
    if (!m_walletManager->withdraw(expense.getWalletId(), expense.getAmount())) {
        m_transactions.remove(m_transactions.size() - 1);
        delete record;
        return false;
    }

    ++m_nextId;
    return true;
}

void TransactionManager::viewAllTransactions() const {
    if (m_transactions.empty()) {
        std::cout << "No transactions.\n";
        return;
    }

    for (int i = 0; i < m_transactions.size(); ++i) {
        printTransaction(*m_transactions[i]);
    }
}

bool TransactionManager::viewTransaction(int id) const {
    const Transaction* transaction = getTransactionById(id);
    if (transaction == nullptr) {
        return false;
    }

    printTransaction(*transaction);
    return true;
}

// Replaces the values of an existing income (the ID and the type stay the same).
// Returns false and changes nothing if the values are invalid or the
// wallet balances cannot be adjusted (for example: not enough money)
bool TransactionManager::editIncome(int id, const Income& updated) {
    const int index = findTransactionIndex(id);
    if (index == NOT_FOUND || m_transactions[index]->getType() != TransactionType::INCOME) {
        return false;
    }

    // Validate first, so a failed edit changes nothing
    if (!hasValidCommonFields(updated, m_walletManager)) {
        return false;
    }
    if (m_incomeSourceManager == nullptr ||
        !m_incomeSourceManager->exists(updated.getIncomeSourceId())) {
        return false;
    }

    // A deleted wallet cannot be adjusted, so editing its transactions fails here
    if (!changeWalletBalance(m_walletManager, *m_transactions[index], updated)) {
        return false;
    }

    Income* income = static_cast<Income*>(m_transactions[index]);
    income->setDate(updated.getDate());
    income->setAmount(updated.getAmount());
    income->setDescription(updated.getDescription());
    income->setWalletId(updated.getWalletId());
    income->setIncomeSourceId(updated.getIncomeSourceId());
    return true;
}

// Same as editIncome, but for an expense
bool TransactionManager::editExpense(int id, const Expense& updated) {
    const int index = findTransactionIndex(id);
    if (index == NOT_FOUND || m_transactions[index]->getType() != TransactionType::EXPENSE) {
        return false;
    }

    if (!hasValidCommonFields(updated, m_walletManager)) {
        return false;
    }
    if (m_expenseCategoryManager == nullptr ||
        !m_expenseCategoryManager->exists(updated.getExpenseCategoryId())) {
        return false;
    }

    if (!changeWalletBalance(m_walletManager, *m_transactions[index], updated)) {
        return false;
    }

    Expense* expense = static_cast<Expense*>(m_transactions[index]);
    expense->setDate(updated.getDate());
    expense->setAmount(updated.getAmount());
    expense->setDescription(updated.getDescription());
    expense->setWalletId(updated.getWalletId());
    expense->setExpenseCategoryId(updated.getExpenseCategoryId());
    return true;
}

// Deletes a transaction and reverses its effect on the wallet.
// If the wallet cannot be adjusted (for example: the income was already
// spent, or the wallet is deleted), nothing is deleted.
// A transaction made by a recurring schedule is deleted like any other one;
// the schedule keeps its last generated date, so it is not generated again.
bool TransactionManager::deleteTransaction(int id) {
    const int index = findTransactionIndex(id);
    if (index == NOT_FOUND || m_walletManager == nullptr) {
        return false;
    }

    Transaction* transaction = m_transactions[index];
    if (!undoOnWallet(m_walletManager, *transaction)) {
        return false;
    }

    m_transactions.remove(index);
    delete transaction;
    return true;
}

// Search & Access
const Transaction* TransactionManager::getTransactionAt(int index) const {
    if (index < 0 || index >= m_transactions.size()) {
        return nullptr;
    }
    return m_transactions[index];
}

const Transaction* TransactionManager::getTransactionById(int id) const {
    int index = findTransactionIndex(id);
    if (index == NOT_FOUND) {
        return nullptr;
    }
    return m_transactions[index];
}

int TransactionManager::getTransactionCount() const {
    return m_transactions.size();
}

// Binary File Operations

// Writes the records file and the description pool file (old files are replaced).
// The next ID is saved in the file header, so IDs are not reused after a restart
bool TransactionManager::saveToBinary(const std::string& recordFilePath,
                                      const std::string& descriptionPoolPath) const {
    if (recordFilePath == descriptionPoolPath) {
        return false;
    }

    std::ofstream recordFile(recordFilePath, std::ios::binary | std::ios::trunc);
    std::ofstream poolFile(descriptionPoolPath, std::ios::binary | std::ios::trunc);
    if (!recordFile || !poolFile) {
        return false;
    }

    const uint32_t count = static_cast<uint32_t>(m_transactions.size());
    if (!BinaryIO::writeHeader(recordFile, BinaryIO::TRANSACTION_MAGIC,
                               BinaryIO::TRANSACTION_RECORD_SIZE, count, m_nextId)) {
        return false;
    }

    for (int i = 0; i < m_transactions.size(); ++i) {
        const Transaction& transaction = *m_transactions[i];
        uint32_t offset = 0;
        uint32_t length = 0;

        // Text goes to the pool first, then the record remembers where it is
        if (!BinaryIO::appendString(poolFile, transaction.getDescription(), offset, length) ||
            !writeTransaction(recordFile, transaction, offset, length)) {
            return false;
        }
    }

    recordFile.close();
    poolFile.close();
    return !recordFile.fail() && !poolFile.fail();
}

// Reads everything into a temporary array first. Only when every record is
// valid, the old transactions are replaced. Wallet balances are never touched
// here, because the saved balances already include these transactions.
// The next ID is restored from the file header.
// Load wallets, income sources and expense categories before calling this.
bool TransactionManager::loadFromBinary(const std::string& recordFilePath,
                                        const std::string& descriptionPoolPath) {
    if (recordFilePath == descriptionPoolPath || m_walletManager == nullptr ||
        m_incomeSourceManager == nullptr || m_expenseCategoryManager == nullptr) {
        return false;
    }

    std::ifstream recordFile(recordFilePath, std::ios::binary);
    std::ifstream poolFile(descriptionPoolPath, std::ios::binary);
    if (!recordFile || !poolFile) {
        return false;
    }

    uint64_t recordFileSize = 0;
    uint64_t poolSize = 0;
    if (!BinaryIO::getFileSize(recordFile, recordFileSize) ||
        !BinaryIO::getFileSize(poolFile, poolSize)) {
        return false;
    }

    // The header check also makes sure the file size matches the record count
    BinaryIO::FileHeader header{};
    if (!BinaryIO::readHeader(recordFile, header) ||
        !BinaryIO::validateHeader(header, BinaryIO::TRANSACTION_MAGIC,
                                  BinaryIO::TRANSACTION_RECORD_SIZE, recordFileSize,
                                  MAX_RECORD_COUNT)) {
        return false;
    }

    DynamicArray<Transaction*> loaded;
    int maxId = 0;

    for (uint32_t i = 0; i < header.recordCount; ++i) {
        Transaction* transaction = readTransaction(recordFile, poolFile, poolSize,
                                                   m_walletManager, m_incomeSourceManager,
                                                   m_expenseCategoryManager);

        // A bad record or a repeated ID: free the temporary data, keep the old data
        if (transaction == nullptr || containsId(loaded, transaction->getId())) {
            delete transaction;
            deleteAll(loaded);
            return false;
        }

        loaded.add(transaction);
        if (transaction->getId() > maxId) {
            maxId = transaction->getId();
        }
    }

    // The saved next ID must be bigger than every stored ID
    if (header.nextId <= maxId) {
        deleteAll(loaded);
        return false;
    }

    // Everything is valid, so replace the old data
    deleteAll(m_transactions);
    m_transactions = loaded;
    m_nextId = header.nextId;
    return true;
}

// Private Helpers
int TransactionManager::findTransactionIndex(int id) const {
    for (int i = 0; i < m_transactions.size(); ++i) {
        if (m_transactions[i]->getId() == id) {
            return i;
        }
    }
    return NOT_FOUND;
}