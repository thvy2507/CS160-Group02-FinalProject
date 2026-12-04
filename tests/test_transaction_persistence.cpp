/**
 * @file test_transaction_persistence.cpp
 * @author TV3
 * @brief Tests binary save/load of transactions and recurring transactions
 */

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

#include "core/BinaryIO.h"
#include "core/Date.h"
#include "managers/ExpenseCategoryManager.h"
#include "managers/IncomeSourceManager.h"
#include "managers/RecurringTransactionManager.h"
#include "managers/TransactionManager.h"
#include "managers/WalletManager.h"
#include "models/Expense.h"
#include "models/Income.h"
#include "models/RecurringTransaction.h"

// Test Files
const std::string TRANSACTION_FILE = "persist_test_transactions.bin";
const std::string TRANSACTION_POOL_FILE = "persist_test_transactionDescriptions.bin";
const std::string RECURRING_FILE = "persist_test_recurring.bin";
const std::string RECURRING_POOL_FILE = "persist_test_recurringDescriptions.bin";

const long long START_BALANCE = 100000;

// Sizes from the binary format specification (version 2: 20-byte header).
// The next ID is stored in the last 4 bytes of the header
const int HEADER_SIZE = static_cast<int>(BinaryIO::HEADER_SIZE);
const int TRANSACTION_RECORD_SIZE = static_cast<int>(BinaryIO::TRANSACTION_RECORD_SIZE);
const int RECURRING_RECORD_SIZE = static_cast<int>(BinaryIO::RECURRING_RECORD_SIZE);
const size_t NEXT_ID_POSITION = 16;

// Test Context
// Each test creates its own context, so the tests do not affect each other.
// Every context has the same master data (wallet 1, source 1, category 1)
struct PersistContext {
    WalletManager wallets;
    IncomeSourceManager sources;
    ExpenseCategoryManager categories;
    TransactionManager transactions;
    RecurringTransactionManager recurring;

    int walletId;
    int sourceId;
    int categoryId;

    PersistContext()
        : transactions(&wallets, &sources, &categories),
          recurring(&wallets, &sources, &categories) {
        walletId = wallets.addWallet("Cash", START_BALANCE);
        sourceId = sources.addIncomeSource("Salary");
        categoryId = categories.addExpenseCategory("Food");

        assert(walletId > 0);
        assert(sourceId > 0);
        assert(categoryId > 0);
    }

    // Adds an income and returns its new ID (the ID of the last transaction)
    int addIncome(int wallet, long long amount) {
        const Income income(0, Date(1, 1, 2026), amount, "Extra", wallet, sourceId);
        assert(transactions.addIncome(income));
        return transactions.getTransactionAt(transactions.getTransactionCount() - 1)->getId();
    }
};

// Test Helpers
void removeTestFiles() {
    std::remove(TRANSACTION_FILE.c_str());
    std::remove(TRANSACTION_POOL_FILE.c_str());
    std::remove(RECURRING_FILE.c_str());
    std::remove(RECURRING_POOL_FILE.c_str());
}

std::string readBytes(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

void writeBytes(const std::string& path, const std::string& bytes) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

// Puts a few transactions in the context (ids 1, 2 and 3)
void addSampleTransactions(PersistContext& context) {
    const Income income(0, Date(5, 3, 2026), 5000, "Salary March", context.walletId,
                        context.sourceId);
    const Expense lunch(0, Date(6, 3, 2026), 1200, "Lunch", context.walletId,
                        context.categoryId);
    const Expense noText(0, Date(29, 2, 2028), 300, "", context.walletId, context.categoryId);

    assert(context.transactions.addIncome(income));
    assert(context.transactions.addExpense(lunch));
    assert(context.transactions.addExpense(noText));
}

bool sameTransaction(const Transaction* a, const Transaction* b) {
    if (a == nullptr || b == nullptr) {
        return false;
    }
    if (a->getId() != b->getId() || a->getType() != b->getType() ||
        a->getDate() != b->getDate() || a->getAmount() != b->getAmount() ||
        a->getDescription() != b->getDescription() || a->getWalletId() != b->getWalletId()) {
        return false;
    }

    if (a->getType() == TransactionType::INCOME) {
        return static_cast<const Income*>(a)->getIncomeSourceId() ==
               static_cast<const Income*>(b)->getIncomeSourceId();
    }
    return static_cast<const Expense*>(a)->getExpenseCategoryId() ==
           static_cast<const Expense*>(b)->getExpenseCategoryId();
}

bool sameRecurring(const RecurringTransaction* a, const RecurringTransaction* b) {
    if (a == nullptr || b == nullptr) {
        return false;
    }
    if (a->getId() != b->getId() || a->getType() != b->getType() ||
        a->getAmount() != b->getAmount() || a->getDescription() != b->getDescription() ||
        a->getWalletId() != b->getWalletId() ||
        a->getSourceOrCategoryId() != b->getSourceOrCategoryId() ||
        a->getStartDate() != b->getStartDate() || a->getDayOfMonth() != b->getDayOfMonth() ||
        a->isActive() != b->isActive() || a->hasEndDate() != b->hasEndDate() ||
        a->hasLastGeneratedDate() != b->hasLastGeneratedDate()) {
        return false;
    }
    if (a->hasEndDate() && a->getEndDate() != b->getEndDate()) {
        return false;
    }
    if (a->hasLastGeneratedDate() && a->getLastGeneratedDate() != b->getLastGeneratedDate()) {
        return false;
    }
    return true;
}

// Creates a context that already holds one income (ID 1, 777 VND).
// Failed loads must leave this data exactly as it is
void addExistingTransaction(PersistContext& context) {
    const Income income(0, Date(1, 1, 2026), 777, "Existing", context.walletId,
                        context.sourceId);
    assert(context.transactions.addIncome(income));
}

void checkTransactionDataKept(PersistContext& context) {
    assert(context.transactions.getTransactionCount() == 1);
    assert(context.transactions.getTransactionAt(0)->getId() == 1);
    assert(context.transactions.getTransactionAt(0)->getAmount() == 777);
    assert(context.transactions.getTransactionAt(0)->getDescription() == "Existing");

    // The next ID must be kept too
    const Income next(0, Date(2, 1, 2026), 10, "Next", context.walletId, context.sourceId);
    assert(context.transactions.addIncome(next));
    assert(context.transactions.getTransactionAt(1)->getId() == 2);
}

// Tries to load changed bytes and checks that the load is rejected
// and that the existing data is not changed
void checkTransactionLoadRejected(const std::string& recordBytes, const std::string& poolBytes) {
    writeBytes(TRANSACTION_FILE, recordBytes);
    writeBytes(TRANSACTION_POOL_FILE, poolBytes);

    PersistContext context;
    addExistingTransaction(context);
    const long long balanceBefore = context.wallets.getWalletBalance(context.walletId);

    assert(!context.transactions.loadFromBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));
    assert(context.wallets.getWalletBalance(context.walletId) == balanceBefore);
    checkTransactionDataKept(context);
}

// Changes one byte of a string
std::string withByte(std::string bytes, size_t position, unsigned char value) {
    assert(position < bytes.size());
    bytes[position] = static_cast<char>(value);
    return bytes;
}

// Sets several bytes of a string to zero
std::string withZeros(std::string bytes, size_t position, size_t count) {
    assert(position + count <= bytes.size());
    for (size_t i = 0; i < count; ++i) {
        bytes[position + i] = '\0';
    }
    return bytes;
}

// Transaction Persistence Tests
void testTransactionRoundTrip() {
    removeTestFiles();

    PersistContext source;
    addSampleTransactions(source);
    // Delete the middle one, so the saved IDs are 1 and 3
    assert(source.transactions.deleteTransaction(2));
    assert(source.transactions.saveToBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));

    // File size, magic and little-endian ID of the first record
    const std::string bytes = readBytes(TRANSACTION_FILE);
    assert(bytes.size() == static_cast<size_t>(HEADER_SIZE + 2 * TRANSACTION_RECORD_SIZE));
    assert(bytes.substr(0, 4) == "TRAN");
    assert(bytes[4] == 2);                                       // format version 2
    assert(bytes[NEXT_ID_POSITION] == 4);                        // next ID is 4
    assert(bytes[HEADER_SIZE] == 1 && bytes[HEADER_SIZE + 1] == 0);

    // A new session: same master data, wallet balance is not replayed
    PersistContext loaded;
    assert(loaded.transactions.loadFromBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));
    assert(loaded.transactions.getTransactionCount() == 2);
    for (int i = 0; i < 2; ++i) {
        assert(sameTransaction(source.transactions.getTransactionAt(i),
                               loaded.transactions.getTransactionAt(i)));
    }
    assert(loaded.wallets.getWalletBalance(loaded.walletId) == START_BALANCE);

    // The next ID continues after the biggest saved ID
    const Income next(0, Date(1, 4, 2026), 100, "After load", loaded.walletId,
                      loaded.sourceId);
    assert(loaded.transactions.addIncome(next));
    assert(loaded.transactions.getTransactionAt(2)->getId() == 4);

    removeTestFiles();
    std::cout << "PASS: Transaction save and load round-trip\n";
}

void testTransactionDescriptionsKept() {
    removeTestFiles();

    PersistContext source;
    const Expense text(0, Date(1, 1, 2026), 100, "Cà phê sáng ☕", source.walletId,
                       source.categoryId);
    assert(source.transactions.addExpense(text));
    assert(source.transactions.saveToBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));

    PersistContext loaded;
    assert(loaded.transactions.loadFromBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));
    assert(loaded.transactions.getTransactionAt(0)->getDescription() == "Cà phê sáng ☕");

    removeTestFiles();
    std::cout << "PASS: UTF-8 and empty descriptions are kept\n";
}

void testTransactionNextIdKept() {
    removeTestFiles();

    // Delete the newest transactions: their IDs must still not be used again
    PersistContext source;
    addSampleTransactions(source);
    assert(source.transactions.deleteTransaction(3));
    assert(source.transactions.saveToBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));

    PersistContext loaded;
    assert(loaded.transactions.loadFromBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));
    assert(loaded.transactions.getTransactionCount() == 2);
    assert(loaded.addIncome(loaded.walletId, 100) == 4);

    // The next ID is kept even when every transaction was deleted
    PersistContext allDeleted;
    addSampleTransactions(allDeleted);
    assert(allDeleted.transactions.deleteTransaction(1));
    assert(allDeleted.transactions.deleteTransaction(2));
    assert(allDeleted.transactions.deleteTransaction(3));
    assert(allDeleted.transactions.saveToBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));

    PersistContext reloaded;
    assert(reloaded.transactions.loadFromBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));
    assert(reloaded.transactions.getTransactionCount() == 0);
    assert(reloaded.addIncome(reloaded.walletId, 100) == 4);

    removeTestFiles();
    std::cout << "PASS: Transaction next ID is restored from the header\n";
}

void testInvalidTransactionNextId() {
    removeTestFiles();

    // Saved IDs are 1 and 3, the saved next ID is 4
    PersistContext source;
    addSampleTransactions(source);
    assert(source.transactions.deleteTransaction(2));
    assert(source.transactions.saveToBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));

    const std::string records = readBytes(TRANSACTION_FILE);
    const std::string pool = readBytes(TRANSACTION_POOL_FILE);

    // Zero, negative, equal to the biggest ID, and not bigger than the record count
    checkTransactionLoadRejected(withByte(records, NEXT_ID_POSITION, 0), pool);
    checkTransactionLoadRejected(withByte(records, NEXT_ID_POSITION + 3, 0x80), pool);
    checkTransactionLoadRejected(withByte(records, NEXT_ID_POSITION, 3), pool);
    checkTransactionLoadRejected(withByte(records, NEXT_ID_POSITION, 2), pool);

    // A bigger next ID is valid and is used for the next transaction
    writeBytes(TRANSACTION_FILE, withByte(records, NEXT_ID_POSITION, 10));
    PersistContext loaded;
    assert(loaded.transactions.loadFromBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));
    assert(loaded.addIncome(loaded.walletId, 100) == 10);

    // The same file cannot be used as both the record file and the pool file
    assert(!loaded.transactions.saveToBinary(TRANSACTION_FILE, TRANSACTION_FILE));
    assert(!loaded.transactions.loadFromBinary(TRANSACTION_FILE, TRANSACTION_FILE));

    removeTestFiles();
    std::cout << "PASS: Invalid next ID is rejected\n";
}

void testEmptyTransactionFile() {
    removeTestFiles();

    PersistContext empty;
    assert(empty.transactions.saveToBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));
    assert(readBytes(TRANSACTION_FILE).size() == static_cast<size_t>(HEADER_SIZE));

    // Loading an empty file is valid and replaces the old data
    PersistContext context;
    addExistingTransaction(context);
    assert(context.transactions.loadFromBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));
    assert(context.transactions.getTransactionCount() == 0);

    // The next ID starts again from 1
    const Income income(0, Date(1, 1, 2026), 10, "First", context.walletId, context.sourceId);
    assert(context.transactions.addIncome(income));
    assert(context.transactions.getTransactionAt(0)->getId() == 1);

    removeTestFiles();
    std::cout << "PASS: Empty transaction file\n";
}

void testDeletedMasterDataReferences() {
    removeTestFiles();

    PersistContext source;
    addSampleTransactions(source);
    assert(source.transactions.saveToBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));

    // Old transactions may point to wallets, sources and categories that were deleted
    PersistContext loaded;
    assert(loaded.wallets.deleteWallet(loaded.walletId));
    assert(loaded.sources.deleteIncomeSource(loaded.sourceId));
    assert(loaded.categories.deleteExpenseCategory(loaded.categoryId));
    assert(loaded.transactions.loadFromBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));
    assert(loaded.transactions.getTransactionCount() == 3);

    // But the IDs must exist at all: a context without master data is rejected
    WalletManager noWallets;
    IncomeSourceManager noSources;
    ExpenseCategoryManager noCategories;
    TransactionManager nothing(&noWallets, &noSources, &noCategories);
    assert(!nothing.loadFromBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));
    assert(nothing.getTransactionCount() == 0);

    removeTestFiles();
    std::cout << "PASS: Deleted master data references are accepted\n";
}

void testInvalidTransactionFiles() {
    removeTestFiles();

    // A valid file with 2 records: income (ID 1) and expense (ID 2)
    PersistContext source;
    const Income income(0, Date(5, 3, 2026), 5000, "Salary", source.walletId, source.sourceId);
    const Expense expense(0, Date(6, 3, 2026), 1200, "Lunch", source.walletId,
                          source.categoryId);
    assert(source.transactions.addIncome(income));
    assert(source.transactions.addExpense(expense));
    assert(source.transactions.saveToBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));

    const std::string records = readBytes(TRANSACTION_FILE);
    const std::string pool = readBytes(TRANSACTION_POOL_FILE);
    const size_t second = HEADER_SIZE + TRANSACTION_RECORD_SIZE;  // start of record 2

    // Missing files
    removeTestFiles();
    PersistContext missing;
    addExistingTransaction(missing);
    assert(!missing.transactions.loadFromBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));
    checkTransactionDataKept(missing);

    // Header problems
    checkTransactionLoadRejected("", pool);
    checkTransactionLoadRejected(records.substr(0, 10), pool);
    checkTransactionLoadRejected(withByte(records, 0, 'X'), pool);   // wrong magic
    checkTransactionLoadRejected(withByte(records, 4, 1), pool);     // old version 1
    checkTransactionLoadRejected(withByte(records, 8, 40), pool);    // wrong record size
    checkTransactionLoadRejected(withByte(records, 12, 3), pool);    // wrong record count

    // File size problems
    checkTransactionLoadRejected(records.substr(0, records.size() - 1), pool);
    checkTransactionLoadRejected(records + "x", pool);

    // Wrong values inside a record
    checkTransactionLoadRejected(withByte(records, HEADER_SIZE, 0), pool);        // ID 0
    checkTransactionLoadRejected(withByte(records, second, 1), pool);             // duplicate ID
    checkTransactionLoadRejected(withByte(records, HEADER_SIZE + 4, 2), pool);    // type 2
    checkTransactionLoadRejected(withByte(records, HEADER_SIZE + 9, 13), pool);   // month 13
    checkTransactionLoadRejected(withByte(withByte(records, HEADER_SIZE + 9, 2), HEADER_SIZE + 5, 30),
                                 pool);  // 30/2
    checkTransactionLoadRejected(withZeros(records, HEADER_SIZE + 17, 8), pool);  // amount 0
    checkTransactionLoadRejected(withByte(records, HEADER_SIZE + 25, 99), pool);  // unknown wallet
    checkTransactionLoadRejected(withByte(records, HEADER_SIZE + 29, 99), pool);  // unknown source
    checkTransactionLoadRejected(withByte(records, second + 29, 99), pool);       // unknown category

    // Description pool problems
    checkTransactionLoadRejected(withByte(records, HEADER_SIZE + 33, 200), pool);  // offset after the end
    checkTransactionLoadRejected(withByte(records, HEADER_SIZE + 37, 200), pool);  // length too big
    checkTransactionLoadRejected(records, pool.substr(0, pool.size() - 1));        // pool too short

    removeTestFiles();
    std::cout << "PASS: Invalid transaction files are rejected and old data is kept\n";
}

// Recurring Persistence Tests
void testRecurringRoundTrip() {
    removeTestFiles();

    PersistContext source;

    // 1: income without end date, 2: expense with end date, 3: inactive income
    RecurringTransaction salary(0, TransactionType::INCOME, 1000, "Monthly salary",
                                source.walletId, source.sourceId, Date(31, 1, 2026), 31);
    RecurringTransaction rent(0, TransactionType::EXPENSE, 2500, "Rent", source.walletId,
                              source.categoryId, Date(1, 1, 2026), 1);
    rent.setEndDate(Date(31, 12, 2026));
    RecurringTransaction paused(0, TransactionType::INCOME, 50, "", source.walletId,
                                source.sourceId, Date(10, 2, 2026), 10);
    paused.setActive(false);

    assert(source.recurring.createRecurringTransaction(salary));
    assert(source.recurring.createRecurringTransaction(rent));
    assert(source.recurring.createRecurringTransaction(paused));

    // Generation sets the "last generated date" of the active schedules
    assert(source.recurring.generateMonthlyTransactions(Date(15, 4, 2026), source.transactions));
    assert(source.recurring.getRecurringTransactionById(1)->hasLastGeneratedDate());
    assert(!source.recurring.getRecurringTransactionById(3)->hasLastGeneratedDate());

    assert(source.recurring.saveToBinary(RECURRING_FILE, RECURRING_POOL_FILE));

    const std::string bytes = readBytes(RECURRING_FILE);
    assert(bytes.size() == static_cast<size_t>(HEADER_SIZE + 3 * RECURRING_RECORD_SIZE));
    assert(bytes.substr(0, 4) == "RECR");

    PersistContext loaded;
    assert(loaded.recurring.loadFromBinary(RECURRING_FILE, RECURRING_POOL_FILE));
    assert(loaded.recurring.getRecurringTransactionCount() == 3);
    for (int id = 1; id <= 3; ++id) {
        assert(sameRecurring(source.recurring.getRecurringTransactionById(id),
                             loaded.recurring.getRecurringTransactionById(id)));
    }

    // Loading does not generate anything and does not change the wallet
    assert(loaded.transactions.getTransactionCount() == 0);
    assert(loaded.wallets.getWalletBalance(loaded.walletId) == START_BALANCE);

    // The next recurring ID continues after the biggest saved ID
    assert(loaded.recurring.createRecurringTransaction(salary));
    assert(loaded.recurring.getRecurringTransactionById(4) != nullptr);

    removeTestFiles();
    std::cout << "PASS: Recurring save and load round-trip\n";
}

// Tries to load changed bytes and checks that the load is rejected
// and that the existing schedule is not changed
void checkRecurringLoadRejected(const std::string& recordBytes, const std::string& poolBytes) {
    writeBytes(RECURRING_FILE, recordBytes);
    writeBytes(RECURRING_POOL_FILE, poolBytes);

    PersistContext context;
    const RecurringTransaction existing(0, TransactionType::INCOME, 777, "Existing",
                                        context.walletId, context.sourceId, Date(1, 1, 2026), 1);
    assert(context.recurring.createRecurringTransaction(existing));

    assert(!context.recurring.loadFromBinary(RECURRING_FILE, RECURRING_POOL_FILE));
    assert(context.recurring.getRecurringTransactionCount() == 1);
    assert(context.recurring.getRecurringTransactionById(1)->getAmount() == 777);

    // The next ID must be kept too
    assert(context.recurring.createRecurringTransaction(existing));
    assert(context.recurring.getRecurringTransactionById(2) != nullptr);
}

void testInvalidRecurringFiles() {
    removeTestFiles();

    // A valid file with 2 records:
    // 1: income, no end date and no last generated date
    // 2: expense with an end date
    PersistContext source;
    const RecurringTransaction first(0, TransactionType::INCOME, 1000, "Salary",
                                     source.walletId, source.sourceId, Date(5, 1, 2026), 5);
    RecurringTransaction second(0, TransactionType::EXPENSE, 2000, "Rent", source.walletId,
                                source.categoryId, Date(1, 2, 2026), 1);
    second.setEndDate(Date(31, 12, 2026));
    assert(source.recurring.createRecurringTransaction(first));
    assert(source.recurring.createRecurringTransaction(second));
    assert(source.recurring.saveToBinary(RECURRING_FILE, RECURRING_POOL_FILE));

    const std::string records = readBytes(RECURRING_FILE);
    const std::string pool = readBytes(RECURRING_POOL_FILE);
    const size_t r1 = HEADER_SIZE;                          // start of record 1
    const size_t r2 = HEADER_SIZE + RECURRING_RECORD_SIZE;  // start of record 2

    // Header and size problems
    checkRecurringLoadRejected("", pool);
    checkRecurringLoadRejected(withByte(records, 0, 'X'), pool);
    checkRecurringLoadRejected(withByte(records, 8, 40), pool);
    checkRecurringLoadRejected(records.substr(0, records.size() - 1), pool);
    checkRecurringLoadRejected(records + "x", pool);

    // Wrong values inside a record
    checkRecurringLoadRejected(withByte(records, r1, 0), pool);         // ID 0
    checkRecurringLoadRejected(withByte(records, r2, 1), pool);         // duplicate ID
    checkRecurringLoadRejected(withByte(records, r1 + 4, 5), pool);     // type 5
    checkRecurringLoadRejected(withByte(records, r1 + 12, 0x80), pool); // negative amount
    checkRecurringLoadRejected(withByte(records, r1 + 13, 99), pool);   // unknown wallet
    checkRecurringLoadRejected(withByte(records, r1 + 17, 99), pool);   // unknown source
    checkRecurringLoadRejected(withByte(records, r2 + 17, 99), pool);   // unknown category
    checkRecurringLoadRejected(withByte(records, r1 + 33, 13), pool);   // start month 13
    checkRecurringLoadRejected(withByte(records, r1 + 54, 0), pool);    // day of month 0
    checkRecurringLoadRejected(withByte(records, r1 + 54, 32), pool);   // day of month 32
    checkRecurringLoadRejected(withByte(records, r1 + 71, 2), pool);    // active flag 2

    // Optional dates
    checkRecurringLoadRejected(withByte(records, r1 + 41, 2), pool);    // end flag 2
    checkRecurringLoadRejected(withByte(records, r1 + 42, 1), pool);    // flag 0 but date is not zero
    checkRecurringLoadRejected(withByte(records, r1 + 41, 1), pool);    // flag 1 but date is 0/0/0
    checkRecurringLoadRejected(withByte(records, r2 + 50, 0x07), pool); // end year 1799, before the start date
    checkRecurringLoadRejected(withByte(records, r1 + 58, 3), pool);    // last generated flag 3
    checkRecurringLoadRejected(withByte(records, r1 + 58, 1), pool);    // flag 1 but date is 0/0/0

    // Description pool problems
    checkRecurringLoadRejected(withByte(records, r1 + 21, 200), pool);  // offset after the end
    checkRecurringLoadRejected(withByte(records, r1 + 25, 200), pool);  // length too big
    checkRecurringLoadRejected(records, pool.substr(0, pool.size() - 1));

    removeTestFiles();
    std::cout << "PASS: Invalid recurring files are rejected and old data is kept\n";
}

void testRecurringNextId() {
    removeTestFiles();

    // Three schedules, then delete the last one: ID 3 must not be used again
    PersistContext source;
    const RecurringTransaction salary(0, TransactionType::INCOME, 1000, "Salary",
                                      source.walletId, source.sourceId, Date(5, 1, 2026), 5);
    assert(source.recurring.createRecurringTransaction(salary));
    assert(source.recurring.createRecurringTransaction(salary));
    assert(source.recurring.createRecurringTransaction(salary));
    assert(source.recurring.deleteRecurringTransaction(3));
    assert(source.recurring.saveToBinary(RECURRING_FILE, RECURRING_POOL_FILE));

    const std::string records = readBytes(RECURRING_FILE);
    const std::string pool = readBytes(RECURRING_POOL_FILE);
    assert(records[4] == 2);
    assert(records[NEXT_ID_POSITION] == 4);

    PersistContext loaded;
    assert(loaded.recurring.loadFromBinary(RECURRING_FILE, RECURRING_POOL_FILE));
    assert(loaded.recurring.getRecurringTransactionCount() == 2);
    assert(loaded.recurring.createRecurringTransaction(salary));
    assert(loaded.recurring.getRecurringTransactionById(3) == nullptr);
    assert(loaded.recurring.getRecurringTransactionById(4) != nullptr);

    // Invalid next IDs
    checkRecurringLoadRejected(withByte(records, NEXT_ID_POSITION, 0), pool);
    checkRecurringLoadRejected(withByte(records, NEXT_ID_POSITION, 2), pool);
    checkRecurringLoadRejected(withByte(records, NEXT_ID_POSITION + 3, 0x80), pool);

    // The same file cannot be used as both the record file and the pool file
    assert(!loaded.recurring.saveToBinary(RECURRING_FILE, RECURRING_FILE));
    assert(!loaded.recurring.loadFromBinary(RECURRING_FILE, RECURRING_FILE));

    removeTestFiles();
    std::cout << "PASS: Recurring next ID is restored from the header\n";
}

// Duplicate prevention must still work after the program is restarted
void testGenerationAfterReload() {
    removeTestFiles();

    // Session 1: monthly income of 1000 on day 5, generated until 20/3/2026
    PersistContext session1;
    const RecurringTransaction salary(0, TransactionType::INCOME, 1000, "Salary",
                                      session1.walletId, session1.sourceId, Date(5, 1, 2026), 5);
    assert(session1.recurring.createRecurringTransaction(salary));
    assert(session1.recurring.generateMonthlyTransactions(Date(20, 3, 2026),
                                                          session1.transactions));
    assert(session1.transactions.getTransactionCount() == 3);

    assert(session1.transactions.saveToBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));
    assert(session1.recurring.saveToBinary(RECURRING_FILE, RECURRING_POOL_FILE));

    // Session 2: load both files, the wallet is not changed by loading
    PersistContext session2;
    assert(session2.transactions.loadFromBinary(TRANSACTION_FILE, TRANSACTION_POOL_FILE));
    assert(session2.recurring.loadFromBinary(RECURRING_FILE, RECURRING_POOL_FILE));
    assert(session2.transactions.getTransactionCount() == 3);
    assert(session2.wallets.getWalletBalance(session2.walletId) == START_BALANCE);

    // Same date again: nothing new is created
    assert(session2.recurring.generateMonthlyTransactions(Date(20, 3, 2026),
                                                          session2.transactions));
    assert(session2.transactions.getTransactionCount() == 3);
    assert(session2.wallets.getWalletBalance(session2.walletId) == START_BALANCE);

    // Later date: the missed months (April, May, June) are created once
    assert(session2.recurring.generateMonthlyTransactions(Date(20, 6, 2026),
                                                          session2.transactions));
    assert(session2.transactions.getTransactionCount() == 6);
    assert(session2.wallets.getWalletBalance(session2.walletId) == START_BALANCE + 3000);

    // New transactions continue the saved IDs
    assert(session2.transactions.getTransactionAt(3)->getId() == 4);
    assert(session2.transactions.getTransactionAt(5)->getId() == 6);

    removeTestFiles();
    std::cout << "PASS: Recurring generation after reload (no duplicates, missed months)\n";
}

int main() {
    std::cout << "===== TRANSACTION AND RECURRING PERSISTENCE TESTS =====\n\n";

    testTransactionRoundTrip();
    testTransactionDescriptionsKept();
    testTransactionNextIdKept();
    testInvalidTransactionNextId();
    testEmptyTransactionFile();
    testDeletedMasterDataReferences();
    testInvalidTransactionFiles();
    testRecurringRoundTrip();
    testInvalidRecurringFiles();
    testRecurringNextId();
    testGenerationAfterReload();

    std::cout << "\nAll transaction and recurring persistence tests passed!\n";

    return 0;
}