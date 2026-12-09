/**
 * @file test_application_persistence.cpp
 * @author TV1 (Vy)
 * @brief Tests application-wide persistence and failure handling.
 */

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "core/ApplicationData.h"
#include "core/PersistenceManager.h"

namespace fs = std::filesystem;

// Test Helpers
fs::path createTestDirectory() {
    const auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path directory = fs::temp_directory_path() / ("pfm_persistence_test_" + std::to_string(timestamp));

    assert(fs::create_directory(directory));

    return directory;
}

// Application Persistence Tests
void testFirstRun(const fs::path& root) {
    const fs::path directory = root / "first_run";

    PersistenceManager persistence(directory.string());

    ApplicationData* data = new ApplicationData();
    ApplicationData* original = data;

    assert(persistence.loadAll(data) == LoadResult::FIRST_RUN);
    assert(data == original);
    assert(data->walletManager.getAllWallets().empty());

    // An existing empty directory is also a first-run state.
    assert(fs::create_directory(directory));

    assert(persistence.loadAll(data) == LoadResult::FIRST_RUN);
    assert(data == original);

    delete data;
}

void testIncompleteDataset(const fs::path& root) {
    const fs::path directory = root / "incomplete";

    assert(fs::create_directories(directory / "current"));

    PersistenceManager persistence(directory.string());

    ApplicationData* data = new ApplicationData();
    ApplicationData* original = data;

    assert(data->walletManager.addWallet("Cash", 1000) == 1);

    assert(persistence.loadAll(data) == LoadResult::FAILED);

    assert(data == original);
    assert(data->walletManager.getWalletBalance(1) == 1000);

    // Saving must not overwrite an incomplete dataset.
    assert(!persistence.saveAll(*data));

    assert(fs::is_directory(directory / "current"));
    assert(!fs::exists(directory / "staging"));

    delete data;
}

void testInterruptedSnapshot(const fs::path& root) {
    const fs::path directory = root / "interrupted";

    assert(fs::create_directories(directory / "backup"));

    PersistenceManager persistence(directory.string());

    ApplicationData* data = new ApplicationData();
    ApplicationData* original = data;

    assert(persistence.loadAll(data) == LoadResult::FAILED);
    assert(data == original);
    assert(!persistence.saveAll(*data));

    // Preserve the backup directory.
    assert(fs::is_directory(directory / "backup"));

    fs::remove_all(directory / "backup");

    // An abandoned staging directory is not a first-run state.
    assert(fs::create_directory(directory / "staging"));

    assert(persistence.loadAll(data) == LoadResult::FAILED);
    assert(!persistence.saveAll(*data));
    assert(fs::is_directory(directory / "staging"));

    delete data;
}

void testCorruptedDataset(const fs::path& root) {
    const fs::path directory = root / "corrupted";

    PersistenceManager persistence(directory.string());

    ApplicationData saved;

    assert(saved.walletManager.addWallet("Saved Wallet", 5000) == 1);
    assert(persistence.saveAll(saved));

    // Corrupt the last dataset in the loading order.
    {
        std::ofstream file(
            directory / "current" / "recurring.bin",
            std::ios::binary | std::ios::trunc);

        assert(file);
    }

    ApplicationData* data = new ApplicationData();
    ApplicationData* original = data;

    assert(data->walletManager.addWallet("Current Wallet", 1000) == 1);

    assert(persistence.loadAll(data) == LoadResult::FAILED);

    // The current dataset must remain unchanged.
    assert(data == original);
    assert(data->walletManager.getWalletName(1) == "Current Wallet");
    assert(data->walletManager.getWalletBalance(1) == 1000);

    // Saving must not overwrite an existing corrupted snapshot.
    assert(!persistence.saveAll(*data));

    // Preserve the corrupted file for investigation or recovery.
    assert(fs::file_size(directory / "current" / "recurring.bin") == 0);

    assert(!fs::exists(directory / "staging"));
    assert(!fs::exists(directory / "backup"));

    delete data;
}

void testFailedSave(const fs::path& root) {
    const fs::path directory = root / "failed_save";

    PersistenceManager persistence(directory.string());

    ApplicationData data;

    assert(data.walletManager.addWallet("Cash", 1000) == 1);
    assert(persistence.saveAll(data));

    assert(data.walletManager.deposit(1, 500));

    // Simulate an abandoned staging snapshot.
    assert(fs::create_directory(directory / "staging"));

    assert(!persistence.saveAll(data));

    // Verify that the previous snapshot remains intact.
    ApplicationData* restored = new ApplicationData();

    assert(persistence.loadAll(restored) == LoadResult::SUCCESS);
    assert(restored->walletManager.getWalletBalance(1) == 1000);

    assert(data.walletManager.getWalletBalance(1) == 1500);
    assert(!fs::exists(directory / "staging"));
    assert(fs::is_directory(directory / "staging.abandoned"));

    delete restored;
}

void testCompleteRoundTrip(const fs::path& root) {
    const fs::path directory = root / "round_trip";

    PersistenceManager persistence(directory.string());

    {
        ApplicationData data;

        assert(data.walletManager.addWallet("Cash", 100000) == 1);
        assert(data.incomeSourceManager.addIncomeSource("Salary") == 1);
        assert(data.expenseCategoryManager.addExpenseCategory("Rent") == 1);

        RecurringTransaction salary(
            0, TransactionType::INCOME, 50000, "Monthly salary",
            1, 1, Date(5, 11, 2026), 5);

        assert(data.recurringTransactionManager.createRecurringTransaction(salary));

        assert(data.recurringTransactionManager.generateMonthlyTransactions(
            Date(30, 11, 2026), data.transactionManager));

        assert(data.transactionManager.getTransactionCount() == 1);
        assert(data.walletManager.getWalletBalance(1) == 150000);

        assert(persistence.saveAll(data));
    }

    // Simulate a new application session.
    ApplicationData* restored = new ApplicationData();

    assert(persistence.loadAll(restored) == LoadResult::SUCCESS);

    assert(restored->walletManager.getWalletName(1) == "Cash");
    assert(restored->walletManager.getWalletBalance(1) == 150000);
    assert(restored->incomeSourceManager.getIncomeSourceName(1) == "Salary");
    assert(restored->expenseCategoryManager.getExpenseCategoryName(1) == "Rent");

    assert(restored->transactionManager.getTransactionCount() == 1);
    assert(restored->recurringTransactionManager.getRecurringTransactionCount() == 1);

    const RecurringTransaction* recurring =
        restored->recurringTransactionManager.getRecurringTransactionById(1);

    assert(recurring != nullptr);
    assert(recurring->hasLastGeneratedDate());
    assert(recurring->getLastGeneratedDate() == Date(5, 11, 2026));

    // Repeated generation must not duplicate existing transactions.
    assert(restored->recurringTransactionManager.generateMonthlyTransactions(
        Date(30, 11, 2026), restored->transactionManager));

    assert(restored->transactionManager.getTransactionCount() == 1);
    assert(restored->walletManager.getWalletBalance(1) == 150000);

    // Generate the next monthly occurrence.
    assert(restored->recurringTransactionManager.generateMonthlyTransactions(
        Date(31, 12, 2026), restored->transactionManager));

    assert(restored->transactionManager.getTransactionCount() == 2);
    assert(restored->transactionManager.getTransactionById(2) != nullptr);
    assert(restored->walletManager.getWalletBalance(1) == 200000);

    delete restored;
}

void testSnapshotReplacement(const fs::path& root) {
    const fs::path directory = root / "replacement";

    PersistenceManager persistence(directory.string());

    ApplicationData data;

    assert(data.walletManager.addWallet("Cash", 1000) == 1);
    assert(persistence.saveAll(data));

    assert(data.walletManager.deposit(1, 500));
    assert(data.walletManager.addWallet("Bank", 2000) == 2);

    assert(persistence.saveAll(data));

    // Verify that only the latest snapshot remains.
    assert(fs::is_directory(directory / "current"));
    assert(!fs::exists(directory / "staging"));
    assert(!fs::exists(directory / "backup"));

    ApplicationData* restored = new ApplicationData();

    assert(persistence.loadAll(restored) == LoadResult::SUCCESS);

    assert(restored->walletManager.getAllWallets().size() == 2);
    assert(restored->walletManager.getWalletBalance(1) == 1500);
    assert(restored->walletManager.getWalletBalance(2) == 2000);
    assert(restored->walletManager.getTotalBalance() == 3500);

    assert(restored->walletManager.addWallet("Savings", 0) == 3);

    delete restored;
}

void testBackupRecovery(const fs::path& root) {
    for (bool hasStaging : {false, true}) {
        const fs::path directory = root / (hasStaging ? "recovery_with_staging"
                                                      : "recovery_without_staging");

        PersistenceManager persistence(directory.string());

        ApplicationData saved;

        assert(saved.walletManager.addWallet("Cash", 1000) == 1);
        assert(persistence.saveAll(saved));

        // Simulate interruption during snapshot publication.
        fs::rename(directory / "current", directory / "backup");

        if (hasStaging) {
            assert(fs::create_directory(directory / "staging"));

            std::ofstream file(directory / "staging" / "wallets.bin", std::ios::binary);

            assert(file);
            file << "unfinished snapshot";
        }

        ApplicationData* restored = new ApplicationData();

        // Recover the last committed snapshot.
        assert(persistence.loadAll(restored) == LoadResult::SUCCESS);

        assert(restored->walletManager.getWalletName(1) == "Cash");
        assert(restored->walletManager.getWalletBalance(1) == 1000);

        assert(fs::is_directory(directory / "current"));
        assert(!fs::exists(directory / "backup"));
        assert(!fs::exists(directory / "staging"));

        if (hasStaging) {
            assert(fs::is_regular_file(directory / "staging.abandoned" / "wallets.bin"));
        }

        // The recovered application must remain usable.
        assert(restored->walletManager.deposit(1, 500));
        assert(persistence.saveAll(*restored));

        assert(persistence.loadAll(restored) == LoadResult::SUCCESS);
        assert(restored->walletManager.getWalletBalance(1) == 1500);

        delete restored;
    }
}

void testStaleSnapshotRecovery(const fs::path& root) {
    const fs::path directory = root / "stale_snapshots";

    PersistenceManager persistence(directory.string());

    ApplicationData saved;

    assert(saved.walletManager.addWallet("Cash", 1000) == 1);
    assert(persistence.saveAll(saved));

    // Preserve an older snapshot.
    fs::copy(directory / "current", directory / "previous", fs::copy_options::recursive);

    assert(saved.walletManager.deposit(1, 500));
    assert(persistence.saveAll(saved));

    // Simulate leftover directories.
    fs::rename(directory / "previous", directory / "backup");

    assert(fs::create_directory(directory / "staging"));

    // Simulate archives from previous recoveries.
    assert(fs::create_directory(directory / "staging.abandoned"));
    assert(fs::create_directory(directory / "backup.abandoned"));

    ApplicationData* restored = new ApplicationData();

    assert(persistence.loadAll(restored) == LoadResult::SUCCESS);

    // Always prioritize the committed current snapshot.
    assert(restored->walletManager.getWalletBalance(1) == 1500);

    // Remove conflicts without overwriting previous archives.
    assert(!fs::exists(directory / "staging"));
    assert(!fs::exists(directory / "backup"));

    assert(fs::is_directory(directory / "staging.abandoned"));
    assert(fs::is_directory(directory / "backup.abandoned"));

    assert(fs::is_directory(directory / "staging.abandoned.1"));
    assert(fs::is_regular_file(directory / "backup.abandoned.1" / "wallets.bin"));

    // Verify that saving works again.
    assert(restored->walletManager.deposit(1, 500));
    assert(persistence.saveAll(*restored));

    assert(persistence.loadAll(restored) == LoadResult::SUCCESS);
    assert(restored->walletManager.getWalletBalance(1) == 2000);

    delete restored;
}

int main() {
    const fs::path root = createTestDirectory();

    std::cout << "===== APPLICATION PERSISTENCE TESTS =====\n";

    testFirstRun(root);
    std::cout << "PASS: First-run detection\n";

    testIncompleteDataset(root);
    std::cout << "PASS: Reject incomplete datasets\n";

    testInterruptedSnapshot(root);
    std::cout << "PASS: Reject interrupted snapshots\n";

    testCorruptedDataset(root);
    std::cout << "PASS: Preserve application data after failed load\n";

    testFailedSave(root);
    std::cout << "PASS: Preserve previous snapshot after failed save\n";

    testCompleteRoundTrip(root);
    std::cout << "PASS: Complete application persistence round-trip\n";

    testSnapshotReplacement(root);
    std::cout << "PASS: Replace saved snapshot successfully\n";

    testBackupRecovery(root);
    std::cout << "PASS: Recover interrupted application snapshots\n";

    testStaleSnapshotRecovery(root);
    std::cout << "PASS: Recover stale snapshot directories\n";

    fs::remove_all(root);

    std::cout << "\nAll 9 application persistence test groups passed!\n";

    return 0;
}
