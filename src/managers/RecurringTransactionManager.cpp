/**
 * @file RecurringTransactionManager.cpp
 * @author TV3
 * @brief Manages recurring transactions and monthly generation.
 * @note Sprint 3 - duplicate prevention, retry support for failed
 * generation and binary persistence.
 */

#include "managers/RecurringTransactionManager.h"

#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>

#include "core/BinaryIO.h"
#include "managers/ExpenseCategoryManager.h"
#include "managers/IncomeSourceManager.h"
#include "managers/TransactionFormatter.h"
#include "managers/TransactionManager.h"
#include "managers/WalletManager.h"
#include "models/Expense.h"
#include "models/Income.h"

namespace {

const int NOT_FOUND = -1;
const int FIRST_RECURRING_ID = 1;
const int FIRST_MONTH = 1;
const int FEBRUARY = 2;
const int MONTHS_PER_YEAR = 12;
const int DAYS_IN_MONTH[MONTHS_PER_YEAR] = {31, 28, 31, 30, 31, 30,
                                            31, 31, 30, 31, 30, 31};

// Date Helpers

// Returns how many days a month has (February depends on the leap year)
int getDaysInMonth(int month, int year) {
    int days = DAYS_IN_MONTH[month - 1];
    const Date firstDay(1, month, year);
    if (month == FEBRUARY && firstDay.isLeapYear()) {
        ++days;
    }
    return days;
}

// Builds the date of one occurrence.
// If the chosen day is too big for the month (e.g. 31 in April), use the last day
Date makeOccurrenceDate(int dayOfMonth, int month, int year) {
    const int lastDay = getDaysInMonth(month, year);
    const int day = (dayOfMonth < lastDay) ? dayOfMonth : lastDay;
    return Date(day, month, year);
}

void moveToNextMonth(int& month, int& year) {
    ++month;
    if (month > MONTHS_PER_YEAR) {
        month = FIRST_MONTH;
        ++year;
    }
}

// Validation Helpers

// Checks the amount, day of month and dates (no data is modified)
bool hasValidScheduleFields(const RecurringTransaction& recurring) {
    if (recurring.getType() != TransactionType::INCOME && recurring.getType() != TransactionType::EXPENSE) {
        return false;
    }

    if (recurring.getAmount() <= 0) {
        return false;
    }
    if (recurring.getDayOfMonth() < MIN_DAY_OF_MONTH ||
        recurring.getDayOfMonth() > MAX_DAY_OF_MONTH) {
        return false;
    }
    if (!recurring.getStartDate().isValid()) {
        return false;
    }
    if (recurring.hasEndDate()) {
        if (!recurring.getEndDate().isValid() ||
            recurring.getEndDate() < recurring.getStartDate()) {
            return false;
        }
    }
    if (recurring.hasLastGeneratedDate() &&
        !recurring.getLastGeneratedDate().isValid()) {
        return false;
    }
    return true;
}

// Checks that the wallet and the income source / expense category exist
bool hasValidReferences(const RecurringTransaction& recurring,
                        const WalletManager* walletManager,
                        const IncomeSourceManager* incomeSourceManager,
                        const ExpenseCategoryManager* expenseCategoryManager) {
    if (walletManager == nullptr || !walletManager->exists(recurring.getWalletId())) {
        return false;
    }

    const int referenceId = recurring.getSourceOrCategoryId();
    if (recurring.getType() == TransactionType::INCOME) {
        return incomeSourceManager != nullptr && incomeSourceManager->exists(referenceId);
    }
    return expenseCategoryManager != nullptr && expenseCategoryManager->exists(referenceId);
}

// Copy & Output Helpers

// Makes a clean copy with the given ID.
// The last generated date is NOT copied here; the caller decides what to keep
RecurringTransaction copyWithId(const RecurringTransaction& source, int id) {
    RecurringTransaction copy(id, source.getType(), source.getAmount(),
                              source.getDescription(), source.getWalletId(),
                              source.getSourceOrCategoryId(), source.getStartDate(),
                              source.getDayOfMonth());
    if (source.hasEndDate()) {
        copy.setEndDate(source.getEndDate());
    }
    copy.setActive(source.isActive());
    return copy;
}

// Prints one recurring transaction on one line.
// The first fields (ID, type, wallet, source/category, amount, description)
// follow the same order as a normal transaction; the schedule comes after them.
void printRecurring(const RecurringTransaction& recurring,
                    const WalletManager* walletManager,
                    const IncomeSourceManager* incomeSourceManager,
                    const ExpenseCategoryManager* expenseCategoryManager) {
    std::cout << "ID: " << recurring.getId()
              << " | " << TransactionFormatter::getTypeName(recurring.getType())
              << " | Wallet: "
              << TransactionFormatter::getWalletLabel(walletManager, recurring.getWalletId())
              << " | "
              << TransactionFormatter::getReferenceText(recurring.getType(),
                                                        recurring.getSourceOrCategoryId(),
                                                        incomeSourceManager,
                                                        expenseCategoryManager)
              << " | " << TransactionFormatter::formatMoney(recurring.getAmount())
              << " | " << recurring.getDescription()
              << " | Day " << recurring.getDayOfMonth() << " of each month"
              << " | Start: " << TransactionFormatter::formatDate(recurring.getStartDate())
              << " | End: ";

    if (recurring.hasEndDate()) {
        std::cout << TransactionFormatter::formatDate(recurring.getEndDate());
    } else {
        std::cout << "none";
    }

    std::cout << " | Last generated: ";
    if (recurring.hasLastGeneratedDate()) {
        std::cout << TransactionFormatter::formatDate(recurring.getLastGeneratedDate());
    } else {
        std::cout << "never";
    }

    std::cout << " | " << (recurring.isActive() ? "Active" : "Inactive") << "\n";
}

// Generation Helpers

// A date is generated only if it is not before the start date
// and it is after the last generated date (this prevents duplicates)
bool shouldGenerate(const RecurringTransaction& recurring, const Date& occurrence) {
    if (occurrence < recurring.getStartDate()) {
        return false;
    }
    if (recurring.hasLastGeneratedDate() &&
        occurrence <= recurring.getLastGeneratedDate()) {
        return false;
    }
    return true;
}

// Creates one real Income or Expense through the TransactionManager.
// The TransactionManager checks the IDs and updates the wallet balance
bool addGeneratedTransaction(const RecurringTransaction& recurring,
                             const Date& date,
                             TransactionManager& transactionManager) {
    if (recurring.getType() == TransactionType::INCOME) {
        const Income income(Transaction::INVALID_ID, date, recurring.getAmount(),
                            recurring.getDescription(), recurring.getWalletId(),
                            recurring.getSourceOrCategoryId());
        return transactionManager.addIncome(income);
    }

    const Expense expense(Transaction::INVALID_ID, date, recurring.getAmount(),
                          recurring.getDescription(), recurring.getWalletId(),
                          recurring.getSourceOrCategoryId());
    return transactionManager.addExpense(expense);
}

// Generates all due occurrences for one recurring transaction.
// Returns false if any occurrence cannot be generated.
bool generateForOne(RecurringTransaction& recurring, const Date& asOfDate, TransactionManager& transactionManager) {
    if (!recurring.isActive()) {
        return true;
    }

    int month = recurring.getStartDate().getMonth();
    int year = recurring.getStartDate().getYear();

    if (recurring.hasLastGeneratedDate()) {
        const Date lastGenerated = recurring.getLastGeneratedDate();

        if (lastGenerated >= asOfDate || (lastGenerated.getMonth() == asOfDate.getMonth() && lastGenerated.getYear() == asOfDate.getYear())) {
            return true;
        }

        month = lastGenerated.getMonth();
        year = lastGenerated.getYear();

        moveToNextMonth(month, year);
    }

    while (true) {
        const Date occurrence = makeOccurrenceDate(recurring.getDayOfMonth(), month, year);

        if (occurrence > asOfDate) {
            break;
        }

        if (recurring.hasEndDate() && occurrence > recurring.getEndDate()) {
            break;
        }

        if (shouldGenerate(recurring, occurrence)) {
            if (!addGeneratedTransaction(recurring, occurrence, transactionManager)) {
                // Stop here; the same month is tried again the next time generation runs
                std::cout << "Could not generate recurring transaction ID " << recurring.getId()
                          << " for " << TransactionFormatter::formatDate(occurrence)
                          << " (check the wallet balance and the wallet, source or category).\n";
                return false;
            }

            recurring.setLastGeneratedDate(occurrence);
        }

        if (month == asOfDate.getMonth() && year == asOfDate.getYear()) {
            break;
        }

        moveToNextMonth(month, year);
    }

    return true;
}

// Binary Helpers

// Values stored in the "type" byte of a record
const uint8_t TYPE_INCOME = 0;
const uint8_t TYPE_EXPENSE = 1;

// Values of a boolean flag
const uint8_t FLAG_FALSE = 0;
const uint8_t FLAG_TRUE = 1;

// Written for the day, month and year of a date that is not set
const int32_t NO_DATE_PART = 0;

// IDs are stored as int32, and INT32_MAX is kept as the "no more IDs" value
const int32_t MAX_STORED_ID = std::numeric_limits<int32_t>::max() - 1;
const uint32_t MAX_RECORD_COUNT = static_cast<uint32_t>(MAX_STORED_ID);

// The three functions below also search deleted wallets / sources / categories,
// because old schedules may still point to something that was deleted
bool walletIdKnown(const WalletManager* walletManager, int id) {
    return walletManager->getStoredWalletById(id) != nullptr;
}

bool incomeSourceIdKnown(const IncomeSourceManager* sourceManager, int id) {
    return sourceManager->getStoredIncomeSourceById(id) != nullptr;
}

bool expenseCategoryIdKnown(const ExpenseCategoryManager* categoryManager, int id) {
    return categoryManager->getStoredExpenseCategoryById(id) != nullptr;
}

bool containsId(const DynamicArray<RecurringTransaction>& recurringTransactions, int id) {
    for (int i = 0; i < recurringTransactions.size(); ++i) {
        if (recurringTransactions[i].getId() == id) {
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

// A date is saved as three int32 values (12 bytes)
bool writeDate(std::ostream& file, const Date& date) {
    return BinaryIO::writeInt32(file, date.getDay()) &&
           BinaryIO::writeInt32(file, date.getMonth()) &&
           BinaryIO::writeInt32(file, date.getYear());
}

// An optional date is a flag followed by 12 bytes.
// When the date is not set, the 12 bytes are zeros
bool writeOptionalDate(std::ostream& file, bool hasDate, const Date& date) {
    if (!BinaryIO::writeUInt8(file, hasDate ? FLAG_TRUE : FLAG_FALSE)) {
        return false;
    }
    if (hasDate) {
        return writeDate(file, date);
    }
    return BinaryIO::writeInt32(file, NO_DATE_PART) &&
           BinaryIO::writeInt32(file, NO_DATE_PART) &&
           BinaryIO::writeInt32(file, NO_DATE_PART);
}

bool readDate(std::istream& file, Date& date) {
    int32_t day = 0;
    int32_t month = 0;
    int32_t year = 0;

    if (!BinaryIO::readInt32(file, day) || !BinaryIO::readInt32(file, month) ||
        !BinaryIO::readInt32(file, year)) {
        return false;
    }
    return makeDate(day, month, year, date);
}

// Reads the flag and the 12 date bytes after it.
// Flag 0: the bytes must be zeros and the date stays unset.
// Flag 1: the bytes must be a valid date. Any other flag is rejected
bool readOptionalDate(std::istream& file, bool& hasDate, Date& date) {
    uint8_t flag = 0;
    int32_t day = 0;
    int32_t month = 0;
    int32_t year = 0;

    if (!BinaryIO::readUInt8(file, flag) || !BinaryIO::readInt32(file, day) ||
        !BinaryIO::readInt32(file, month) || !BinaryIO::readInt32(file, year)) {
        return false;
    }

    if (flag == FLAG_FALSE) {
        hasDate = false;
        return day == NO_DATE_PART && month == NO_DATE_PART && year == NO_DATE_PART;
    }
    if (flag == FLAG_TRUE) {
        hasDate = true;
        return makeDate(day, month, year, date);
    }
    return false;
}

// Writes one recurring record (72 bytes). The description text itself
// is stored in the pool file; the record only keeps its offset and length
bool writeRecurring(std::ostream& file, const RecurringTransaction& recurring,
                    uint32_t descriptionOffset, uint32_t descriptionLength) {
    const uint8_t typeByte =
        (recurring.getType() == TransactionType::INCOME) ? TYPE_INCOME : TYPE_EXPENSE;

    return BinaryIO::writeInt32(file, recurring.getId()) &&
           BinaryIO::writeUInt8(file, typeByte) &&
           BinaryIO::writeInt64(file, recurring.getAmount()) &&
           BinaryIO::writeInt32(file, recurring.getWalletId()) &&
           BinaryIO::writeInt32(file, recurring.getSourceOrCategoryId()) &&
           BinaryIO::writeUInt32(file, descriptionOffset) &&
           BinaryIO::writeUInt32(file, descriptionLength) &&
           writeDate(file, recurring.getStartDate()) &&
           writeOptionalDate(file, recurring.hasEndDate(), recurring.getEndDate()) &&
           BinaryIO::writeInt32(file, recurring.getDayOfMonth()) &&
           writeOptionalDate(file, recurring.hasLastGeneratedDate(),
                             recurring.getLastGeneratedDate()) &&
           BinaryIO::writeUInt8(file, recurring.isActive() ? FLAG_TRUE : FLAG_FALSE);
}

// Reads one record into 'recurring'. Returns false if the file ends early
// or any value is invalid ('recurring' is not changed in that case)
bool readRecurring(std::istream& recordFile, std::istream& poolFile, uint64_t poolSize,
                   const WalletManager* walletManager,
                   const IncomeSourceManager* incomeSourceManager,
                   const ExpenseCategoryManager* expenseCategoryManager,
                   RecurringTransaction& recurring) {
    int32_t id = 0;
    uint8_t type = 0;
    int64_t amount = 0;
    int32_t walletId = 0;
    int32_t referenceId = 0;
    uint32_t descriptionOffset = 0;
    uint32_t descriptionLength = 0;
    Date startDate;
    bool hasEndDate = false;
    Date endDate;
    int32_t dayOfMonth = 0;
    bool hasLastGeneratedDate = false;
    Date lastGeneratedDate;
    uint8_t isActive = 0;

    // Read every field in the order of the file format
    if (!BinaryIO::readInt32(recordFile, id) || !BinaryIO::readUInt8(recordFile, type) ||
        !BinaryIO::readInt64(recordFile, amount) ||
        !BinaryIO::readInt32(recordFile, walletId) ||
        !BinaryIO::readInt32(recordFile, referenceId) ||
        !BinaryIO::readUInt32(recordFile, descriptionOffset) ||
        !BinaryIO::readUInt32(recordFile, descriptionLength) ||
        !readDate(recordFile, startDate) ||
        !readOptionalDate(recordFile, hasEndDate, endDate) ||
        !BinaryIO::readInt32(recordFile, dayOfMonth) ||
        !readOptionalDate(recordFile, hasLastGeneratedDate, lastGeneratedDate) ||
        !BinaryIO::readUInt8(recordFile, isActive)) {
        return false;
    }

    // Check the values
    if (id <= 0 || id > MAX_STORED_ID || amount <= 0) {
        return false;
    }
    if (dayOfMonth < MIN_DAY_OF_MONTH || dayOfMonth > MAX_DAY_OF_MONTH) {
        return false;
    }
    if (hasEndDate && endDate < startDate) {
        return false;
    }
    if (isActive != FLAG_FALSE && isActive != FLAG_TRUE) {
        return false;
    }
    if (!walletIdKnown(walletManager, walletId)) {
        return false;
    }

    TransactionType transactionType = TransactionType::INCOME;
    if (type == TYPE_INCOME) {
        if (!incomeSourceIdKnown(incomeSourceManager, referenceId)) {
            return false;
        }
    } else if (type == TYPE_EXPENSE) {
        transactionType = TransactionType::EXPENSE;
        if (!expenseCategoryIdKnown(expenseCategoryManager, referenceId)) {
            return false;
        }
    } else {
        return false;
    }

    std::string description;
    if (!BinaryIO::readString(poolFile, descriptionOffset, descriptionLength, poolSize,
                              description)) {
        return false;
    }

    // Build a new object and restore the optional parts
    RecurringTransaction record(id, transactionType, amount, description, walletId,
                                referenceId, startDate, dayOfMonth);
    if (hasEndDate) {
        record.setEndDate(endDate);
    }
    if (hasLastGeneratedDate) {
        record.setLastGeneratedDate(lastGeneratedDate);
    }
    record.setActive(isActive == FLAG_TRUE);

    recurring = record;
    return true;
}

}  // namespace

// Constructors & Destructor
RecurringTransactionManager::RecurringTransactionManager(
    WalletManager* walletManager, IncomeSourceManager* incomeSourceManager,
    ExpenseCategoryManager* expenseCategoryManager)
    : m_recurringTransactions(),
      m_nextId(FIRST_RECURRING_ID),
      m_walletManager(walletManager),
      m_incomeSourceManager(incomeSourceManager),
      m_expenseCategoryManager(expenseCategoryManager) {}

RecurringTransactionManager::~RecurringTransactionManager() {}

// CRUD Operations
bool RecurringTransactionManager::createRecurringTransaction(
    const RecurringTransaction& recurring) {
    // Validate first, so a failed call changes nothing
    if (m_nextId == std::numeric_limits<int>::max() ||
        !hasValidScheduleFields(recurring) ||
        !hasValidReferences(recurring, m_walletManager, m_incomeSourceManager,
                            m_expenseCategoryManager)) {
        return false;
    }

    RecurringTransaction record = copyWithId(recurring, m_nextId);
    if (recurring.hasLastGeneratedDate()) {
        record.setLastGeneratedDate(recurring.getLastGeneratedDate());
    }

    m_recurringTransactions.add(record);
    ++m_nextId;
    return true;
}

void RecurringTransactionManager::viewAllRecurringTransactions() const {
    if (m_recurringTransactions.empty()) {
        std::cout << "No recurring transactions.\n";
        return;
    }

    for (int i = 0; i < m_recurringTransactions.size(); ++i) {
        printRecurring(m_recurringTransactions[i], m_walletManager,
                       m_incomeSourceManager, m_expenseCategoryManager);
    }
}

bool RecurringTransactionManager::viewRecurringTransaction(int id) const {
    const RecurringTransaction* recurring = getRecurringTransactionById(id);
    if (recurring == nullptr) {
        return false;
    }

    printRecurring(*recurring, m_walletManager,
                   m_incomeSourceManager, m_expenseCategoryManager);
    return true;
}

bool RecurringTransactionManager::editRecurringTransaction(
    int id, const RecurringTransaction& updated) {
    const int index = findRecurringIndex(id);
    if (index == NOT_FOUND) {
        return false;
    }
    if (!hasValidScheduleFields(updated) ||
        !hasValidReferences(updated, m_walletManager, m_incomeSourceManager,
                            m_expenseCategoryManager)) {
        return false;
    }

    // Keep the old last generated date, so editing never causes duplicates
    RecurringTransaction record = copyWithId(updated, id);
    const RecurringTransaction& existing = m_recurringTransactions[index];
    if (existing.hasLastGeneratedDate()) {
        record.setLastGeneratedDate(existing.getLastGeneratedDate());
    }

    m_recurringTransactions[index] = record;
    return true;
}

bool RecurringTransactionManager::deleteRecurringTransaction(int id) {
    const int index = findRecurringIndex(id);
    if (index == NOT_FOUND) {
        return false;
    }

    m_recurringTransactions.remove(index);
    return true;
}

// Search & Access
const RecurringTransaction* RecurringTransactionManager::getRecurringTransactionById(
    int id) const {
    const int index = findRecurringIndex(id);
    if (index == NOT_FOUND) {
        return nullptr;
    }
    return &m_recurringTransactions[index];
}

int RecurringTransactionManager::getRecurringTransactionCount() const {
    return m_recurringTransactions.size();
}

// Domain-specific Operations
bool RecurringTransactionManager::generateMonthlyTransactions(
    const Date& asOfDate, TransactionManager& transactionManager) {
    if (!asOfDate.isValid()) {
        return false;
    }

    bool success = true;

    for (int i = 0; i < m_recurringTransactions.size(); ++i) {
        if (!generateForOne(m_recurringTransactions[i], asOfDate, transactionManager)) {
            success = false;
        }
    }

    return success;
}

// Binary File Operations

// Writes the records file and the description pool file (old files are replaced).
// The next ID is saved in the file header, so IDs are not reused after a restart
bool RecurringTransactionManager::saveToBinary(const std::string& recordFilePath,
                                               const std::string& descriptionPoolPath) const {
    if (recordFilePath == descriptionPoolPath) {
        return false;
    }

    std::ofstream recordFile(recordFilePath, std::ios::binary | std::ios::trunc);
    std::ofstream poolFile(descriptionPoolPath, std::ios::binary | std::ios::trunc);
    if (!recordFile || !poolFile) {
        return false;
    }

    const uint32_t count = static_cast<uint32_t>(m_recurringTransactions.size());
    if (!BinaryIO::writeHeader(recordFile, BinaryIO::RECURRING_MAGIC,
                               BinaryIO::RECURRING_RECORD_SIZE, count, m_nextId)) {
        return false;
    }

    for (int i = 0; i < m_recurringTransactions.size(); ++i) {
        const RecurringTransaction& recurring = m_recurringTransactions[i];
        uint32_t offset = 0;
        uint32_t length = 0;

        // Text goes to the pool first, then the record remembers where it is
        if (!BinaryIO::appendString(poolFile, recurring.getDescription(), offset, length) ||
            !writeRecurring(recordFile, recurring, offset, length)) {
            return false;
        }
    }

    recordFile.close();
    poolFile.close();
    return !recordFile.fail() && !poolFile.fail();
}

// Reads everything into a temporary array first. Only when every record is
// valid, the old schedules are replaced. Nothing is generated here and no
// wallet balance is changed. The next ID is restored from the file header.
// Load wallets, income sources and expense categories before calling this.
bool RecurringTransactionManager::loadFromBinary(const std::string& recordFilePath,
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
        !BinaryIO::validateHeader(header, BinaryIO::RECURRING_MAGIC,
                                  BinaryIO::RECURRING_RECORD_SIZE, recordFileSize,
                                  MAX_RECORD_COUNT)) {
        return false;
    }

    DynamicArray<RecurringTransaction> loaded;
    int maxId = 0;

    for (uint32_t i = 0; i < header.recordCount; ++i) {
        RecurringTransaction recurring;

        // A bad record or a repeated ID: stop and keep the old data
        if (!readRecurring(recordFile, poolFile, poolSize, m_walletManager,
                           m_incomeSourceManager, m_expenseCategoryManager, recurring) ||
            containsId(loaded, recurring.getId())) {
            return false;
        }

        loaded.add(recurring);
        if (recurring.getId() > maxId) {
            maxId = recurring.getId();
        }
    }

    // The saved next ID must be bigger than every stored ID
    if (header.nextId <= maxId) {
        return false;
    }

    // Everything is valid, so replace the old data
    m_recurringTransactions = loaded;
    m_nextId = header.nextId;
    return true;
}

// Private Helpers
int RecurringTransactionManager::findRecurringIndex(int id) const {
    for (int i = 0; i < m_recurringTransactions.size(); ++i) {
        if (m_recurringTransactions[i].getId() == id) {
            return i;
        }
    }
    return NOT_FOUND;
}