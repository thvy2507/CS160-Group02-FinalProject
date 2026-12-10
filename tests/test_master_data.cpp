/**
 * @file test_master_data.cpp
 * @author TV2
 * @brief Comprehensive Sprint 5 tests for Master Data CRUD, random-access V2 binary I/O,
 *        wallet balance overflow/atomicity, corruption handling, and BinaryIO regressions.
 */
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

#include "core/BinaryIO.h"
#include "managers/ExpenseCategoryManager.h"
#include "managers/IncomeSourceManager.h"
#include "managers/WalletManager.h"

namespace {

void removeFileIfPresent(const std::string& path) {
    std::remove(path.c_str());
}

uint64_t fileSizeOf(const std::string& path) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    assert(in.good());
    return static_cast<uint64_t>(in.tellg());
}

void testBinaryIORegression() {
    const std::string path = "test_s5_bio.bin";
    removeFileIfPresent(path);
    assert(!BinaryIO::fileExists(path));

    {
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        assert(out.good());
        assert(BinaryIO::writeInt32(out, -123456));
        assert(BinaryIO::writeUint32(out, 4000000000U));
        assert(BinaryIO::writeInt64(out, std::numeric_limits<int64_t>::max()));
        assert(BinaryIO::writeInt64(out, std::numeric_limits<int64_t>::min()));
        assert(BinaryIO::writeUint8(out, 255));
    }

    assert(BinaryIO::fileExists(path));
    {
        std::ifstream in(path, std::ios::binary);
        assert(in.good());
        int32_t i32 = 0;
        uint32_t u32 = 0;
        int64_t i64Max = 0;
        int64_t i64Min = 0;
        uint8_t u8 = 0;
        assert(BinaryIO::readInt32(in, i32) && i32 == -123456);
        assert(BinaryIO::readUint32(in, u32) && u32 == 4000000000U);
        assert(BinaryIO::readInt64(in, i64Max) && i64Max == std::numeric_limits<int64_t>::max());
        assert(BinaryIO::readInt64(in, i64Min) && i64Min == std::numeric_limits<int64_t>::min());
        assert(BinaryIO::readUint8(in, u8) && u8 == 255);
    }

    removeFileIfPresent(path);
}

void testCrudAndValidation() {
    WalletManager wm;
    IncomeSourceManager ism;
    ExpenseCategoryManager ecm;

    // Invalid creations: empty, whitespace, negative balance
    assert(wm.addWallet("", 100) == Wallet::INVALID_ID);
    assert(wm.addWallet("   \t ", 100) == Wallet::INVALID_ID);
    assert(wm.addWallet("Cash", -1) == Wallet::INVALID_ID);
    assert(ism.addIncomeSource("") == IncomeSource::INVALID_ID);
    assert(ism.addIncomeSource("  ") == IncomeSource::INVALID_ID);
    assert(ecm.addExpenseCategory("") == ExpenseCategory::INVALID_ID);
    assert(ecm.addExpenseCategory("\n\t") == ExpenseCategory::INVALID_ID);

    // Valid additions and duplicate rejection
    int w1 = wm.addWallet("Cash", 50000);
    int w2 = wm.addWallet("Bank", 150000);
    assert(w1 == 1 && w2 == 2);
    assert(wm.addWallet("Cash", 0) == Wallet::INVALID_ID);
    assert(wm.getActiveWalletCount() == 2);

    int s1 = ism.addIncomeSource("Salary");
    int s2 = ism.addIncomeSource("Bonus");
    assert(s1 == 1 && s2 == 2);
    assert(ism.addIncomeSource("Salary") == IncomeSource::INVALID_ID);
    assert(ism.getActiveCount() == 2);

    int c1 = ecm.addExpenseCategory("Food");
    int c2 = ecm.addExpenseCategory("Rent");
    assert(c1 == 1 && c2 == 2);
    assert(ecm.addExpenseCategory("Food") == ExpenseCategory::INVALID_ID);
    assert(ecm.getActiveCount() == 2);

    // Edit validations
    assert(!wm.editWalletName(w1, ""));
    assert(!wm.editWalletName(w1, "   "));
    assert(!wm.editWalletName(w1, "Bank")); // duplicate
    assert(!wm.editWalletName(999, "Ghost")); // invalid ID
    assert(wm.editWalletName(w1, "Cash")); // same name OK
    assert(wm.editWalletName(w1, "Pocket Cash"));
    assert(wm.getWalletName(w1) == "Pocket Cash");

    assert(!ism.editIncomeSource(s1, "Bonus"));
    assert(!ism.editIncomeSource(999, "Other"));
    assert(ism.editIncomeSource(s1, "Monthly Salary"));
    assert(ism.getIncomeSourceName(s1) == "Monthly Salary");

    assert(!ecm.editExpenseCategory(c1, "Rent"));
    assert(!ecm.editExpenseCategory(999, "Other"));
    assert(ecm.editExpenseCategory(c1, "Dining"));
    assert(ecm.getExpenseCategoryName(c1) == "Dining");

    // Soft-delete, historical preservation, and name reuse after delete
    assert(wm.deleteWallet(w1));
    assert(!wm.deleteWallet(w1)); // double delete fails
    assert(!wm.exists(w1));
    assert(wm.getWalletById(w1) == nullptr);
    assert(wm.getStoredWalletById(w1) != nullptr);
    assert(wm.getStoredWalletById(w1)->getName() == "Pocket Cash");
    assert(wm.getStoredWalletById(w1)->isDeleted());
    assert(!wm.editWalletName(w1, "Cannot Edit Deleted"));

    int w3 = wm.addWallet("Pocket Cash", 1000); // reuse name of deleted wallet allowed
    assert(w3 == 3);

    assert(ism.deleteIncomeSource(s1));
    assert(!ism.exists(s1));
    assert(ism.getStoredIncomeSourceById(s1) != nullptr);
    assert(ism.getStoredIncomeSourceById(s1)->getName() == "Monthly Salary");
    assert(ism.addIncomeSource("Monthly Salary") == 3);

    assert(ecm.deleteExpenseCategory(c1));
    assert(!ecm.exists(c1));
    assert(ecm.getStoredExpenseCategoryById(c1) != nullptr);
    assert(ecm.getStoredExpenseCategoryById(c1)->getName() == "Dining");
    assert(ecm.addExpenseCategory("Dining") == 3);
}

void testWalletBalanceOverflowAndAtomicity() {
    WalletManager wm;
    const Money maxVal = std::numeric_limits<Money>::max();
    const Money minVal = std::numeric_limits<Money>::min();

    int w1 = wm.addWallet("Primary", maxVal - 100);
    int w2 = wm.addWallet("Secondary", 50);
    assert(w1 == 1 && w2 == 2);
    assert(wm.getTotalBalance() == maxVal - 50);

    // Adding a wallet that would overflow total balance must fail
    assert(wm.addWallet("OverflowWallet", 51) == Wallet::INVALID_ID);
    assert(wm.getActiveWalletCount() == 2);

    // Deposit overflowing total balance (even if single wallet wouldn't) must fail & preserve balance
    assert(!wm.deposit(w2, 51));
    assert(wm.getWalletBalance(w2) == 50);
    assert(wm.getTotalBalance() == maxVal - 50);

    // Exact total balance limit succeeds
    assert(wm.deposit(w2, 50));
    assert(wm.getWalletBalance(w2) == 100);
    assert(wm.getTotalBalance() == maxVal);

    // Single-wallet positive overflow must fail
    assert(!wm.deposit(w1, 1));
    assert(wm.getWalletBalance(w1) == maxVal - 100);

    // Withdraw checks
    assert(!wm.withdraw(w2, 0));
    assert(!wm.withdraw(w2, -10));
    assert(!wm.withdraw(w2, 101, false));
    assert(wm.getWalletBalance(w2) == 100);
    assert(wm.withdraw(w2, 150, true));
    assert(wm.getWalletBalance(w2) == -50);

    // Negative underflow check (UB-free)
    WalletManager wmNeg;
    int wn1 = wmNeg.addWallet("Neg1", 0);
    int wn2 = wmNeg.addWallet("Neg2", 0);
    assert(wmNeg.withdraw(wn1, maxVal, true)); // -maxVal == minVal + 1
    assert(wmNeg.getWalletBalance(wn1) == minVal + 1);
    assert(!wmNeg.withdraw(wn1, 2, true)); // would underflow single wallet
    assert(wmNeg.getWalletBalance(wn1) == minVal + 1);
    assert(!wmNeg.withdraw(wn2, 2, true)); // would underflow total balance
    assert(wmNeg.getWalletBalance(wn2) == 0);
    assert(wmNeg.withdraw(wn2, 1, true)); // exact minVal total succeeds
    assert(wmNeg.getTotalBalance() == minVal);

    // Atomic 2-wallet applyBalanceChanges (e.g., Transaction Edit moving from wallet A to wallet B)
    WalletManager wmAtom;
    int a = wmAtom.addWallet("WalletA", 1000);
    int b = wmAtom.addWallet("WalletB", 500);
    assert(a == 1 && b == 2);

    // Failure on second wallet (negative disallowed) must NOT modify first wallet
    assert(!wmAtom.applyBalanceChanges(a, 200, b, -600, false));
    assert(wmAtom.getWalletBalance(a) == 1000);
    assert(wmAtom.getWalletBalance(b) == 500);

    // Failure on non-existent second wallet must NOT modify first wallet
    assert(!wmAtom.applyBalanceChanges(a, 200, 999, 100, true));
    assert(wmAtom.getWalletBalance(a) == 1000);

    // Valid atomic 2-wallet adjustment succeeds on both
    assert(wmAtom.applyBalanceChanges(a, -300, b, 300, false));
    assert(wmAtom.getWalletBalance(a) == 700);
    assert(wmAtom.getWalletBalance(b) == 800);

    // Same-wallet combined atomic adjustment
    assert(wmAtom.applyBalanceChanges(a, -200, a, 50, false));
    assert(wmAtom.getWalletBalance(a) == 550);

    // Referenced/soft-deleted wallet adjustment (Transaction Delete on historical wallet)
    assert(wmAtom.deleteWallet(a));
    assert(wmAtom.getTotalBalance() == 800); // deleted wallet excluded from active total
    assert(wmAtom.applyBalanceChanges(a, 150));
    assert(wmAtom.getStoredWalletById(a)->getBalance() == 700);
    assert(wmAtom.getTotalBalance() == 800);
}

void testRandomAccessRenameDeleteAndMultiSessionPersistence() {
    const std::string wRec = "test_s5_wallets.bin";
    const std::string wPool = "test_s5_walletNames.bin";
    const std::string sRec = "test_s5_sources.bin";
    const std::string sPool = "test_s5_sourceNames.bin";
    const std::string cRec = "test_s5_categories.bin";
    const std::string cPool = "test_s5_categoryNames.bin";

    removeFileIfPresent(wRec);
    removeFileIfPresent(wPool);
    removeFileIfPresent(sRec);
    removeFileIfPresent(sPool);
    removeFileIfPresent(cRec);
    removeFileIfPresent(cPool);

    // Session 1: Create initial data and save snapshot
    {
        WalletManager wm;
        IncomeSourceManager ism;
        ExpenseCategoryManager ecm;

        assert(wm.addWallet("Cash", 1000) == 1);
        assert(wm.addWallet("Bank", 2000) == 2);
        assert(ism.addIncomeSource("Salary") == 1);
        assert(ism.addIncomeSource("Stock") == 2);
        assert(ecm.addExpenseCategory("Food") == 1);
        assert(ecm.addExpenseCategory("Travel") == 2);

        assert(wm.saveToBinary(wRec, wPool));
        assert(ism.saveToBinary(sRec, sPool));
        assert(ecm.saveToBinary(cRec, cPool));

        const uint64_t initialWalletRecSize = fileSizeOf(wRec);
        const uint64_t initialWalletPoolSize = fileSizeOf(wPool);
        assert(initialWalletRecSize == 20 + 2 * 29);

        // Repeated random-access Rename & Delete in binary via seekg/seekp
        assert(wm.renameWalletInBinary(1, "Cash Renamed 1", wRec, wPool));
        assert(wm.renameWalletInBinary(1, "Cash Final", wRec, wPool));
        assert(!wm.renameWalletInBinary(1, "Bank", wRec, wPool)); // duplicate rejected
        assert(!wm.renameWalletInBinary(99, "Nope", wRec, wPool)); // invalid ID rejected
        assert(wm.deleteWalletInBinary(2, wRec));
        assert(!wm.deleteWalletInBinary(2, wRec)); // already deleted
        assert(!wm.renameWalletInBinary(2, "DeletedRename", wRec, wPool));

        // Fixed-size record file size unchanged; Name Pool grew append-only
        assert(fileSizeOf(wRec) == initialWalletRecSize);
        assert(fileSizeOf(wPool) == initialWalletPoolSize + std::string("Cash Renamed 1").size() + std::string("Cash Final").size());

        assert(ism.renameIncomeSourceInBinary(1, "Main Salary", sRec, sPool));
        assert(ism.deleteIncomeSourceInBinary(2, sRec));
        assert(fileSizeOf(sRec) == 20 + 2 * 13);

        assert(ecm.renameExpenseCategoryInBinary(1, "Groceries", cRec, cPool));
        assert(ecm.deleteExpenseCategoryInBinary(2, cRec));
        assert(fileSizeOf(cRec) == 20 + 2 * 13);
    }

    // Session 2: Reload after random-access mutations, verify historical refs & nextId, add more, snapshot save
    {
        WalletManager wm;
        IncomeSourceManager ism;
        ExpenseCategoryManager ecm;

        assert(wm.loadFromBinary(wRec, wPool));
        assert(ism.loadFromBinary(sRec, sPool));
        assert(ecm.loadFromBinary(cRec, cPool));

        assert(wm.getActiveWalletCount() == 1);
        assert(wm.getWalletName(1) == "Cash Final");
        assert(wm.getWalletBalance(1) == 1000);
        assert(!wm.exists(2));
        assert(wm.getStoredWalletById(2) != nullptr);
        assert(wm.getStoredWalletById(2)->getName() == "Bank");
        assert(wm.getStoredWalletById(2)->getBalance() == 2000);

        assert(ism.getIncomeSourceName(1) == "Main Salary");
        assert(!ism.exists(2));
        assert(ism.getStoredIncomeSourceById(2)->getName() == "Stock");

        assert(ecm.getExpenseCategoryName(1) == "Groceries");
        assert(!ecm.exists(2));
        assert(ecm.getStoredExpenseCategoryById(2)->getName() == "Travel");

        // Verify nextId restoration (must be 3, never reusing 2)
        assert(wm.addWallet("Savings", 5000) == 3);
        assert(ism.addIncomeSource("Freelance") == 3);
        assert(ecm.addExpenseCategory("Health") == 3);

        assert(wm.saveToBinary(wRec, wPool));
        assert(ism.saveToBinary(sRec, sPool));
        assert(ecm.saveToBinary(cRec, cPool));
    }

    // Session 3: Reload compacted snapshot and confirm everything survived across 3 sessions
    {
        WalletManager wm;
        IncomeSourceManager ism;
        ExpenseCategoryManager ecm;

        assert(wm.loadFromBinary(wRec, wPool));
        assert(ism.loadFromBinary(sRec, sPool));
        assert(ecm.loadFromBinary(cRec, cPool));

        assert(wm.getActiveWalletCount() == 2);
        assert(wm.getTotalBalance() == 6000);
        assert(wm.getWalletName(3) == "Savings");
        assert(wm.getStoredWalletById(2)->getName() == "Bank");
        assert(wm.addWallet("Next", 0) == 4);

        assert(ism.getIncomeSourceName(3) == "Freelance");
        assert(ism.getStoredIncomeSourceById(2)->getName() == "Stock");

        assert(ecm.getExpenseCategoryName(3) == "Health");
        assert(ecm.getStoredExpenseCategoryById(2)->getName() == "Travel");
    }

    removeFileIfPresent(wRec);
    removeFileIfPresent(wPool);
    removeFileIfPresent(sRec);
    removeFileIfPresent(sPool);
    removeFileIfPresent(cRec);
    removeFileIfPresent(cPool);
}

void testCorruptedBinaryFiles() {
    const std::string wRec = "test_s5_corrupt_w.bin";
    const std::string wPool = "test_s5_corrupt_wp.bin";

    removeFileIfPresent(wRec);
    removeFileIfPresent(wPool);

    WalletManager wm;
    int existingId = wm.addWallet("SafeWallet", 777);
    assert(existingId == 1);

    // 1. Missing pair (only record file exists) -> must fail & preserve RAM
    {
        std::ofstream out(wRec, std::ios::binary | std::ios::trunc);
        out.write("WALT", 4);
    }
    assert(!wm.loadFromBinary(wRec, wPool));
    assert(wm.getWalletName(1) == "SafeWallet" && wm.getWalletBalance(1) == 777);

    // 2. Bad magic
    {
        std::ofstream out(wRec, std::ios::binary | std::ios::trunc);
        std::ofstream pool(wPool, std::ios::binary | std::ios::trunc);
        out.write("XXXX", 4);
        BinaryIO::writeInt32(out, 2);
        BinaryIO::writeInt32(out, 1);
        BinaryIO::writeInt32(out, 0);
        BinaryIO::writeInt32(out, 0);
    }
    assert(!wm.loadFromBinary(wRec, wPool));
    assert(wm.getWalletBalance(1) == 777);

    // 3. Wrong version (version = 1)
    {
        std::ofstream out(wRec, std::ios::binary | std::ios::trunc);
        std::ofstream pool(wPool, std::ios::binary | std::ios::trunc);
        out.write("WALT", 4);
        BinaryIO::writeInt32(out, 1);
        BinaryIO::writeInt32(out, 1);
        BinaryIO::writeInt32(out, 0);
        BinaryIO::writeInt32(out, 0);
    }
    assert(!wm.loadFromBinary(wRec, wPool));

    // 4. Truncated record file (claims 1 record, has 0 record bytes)
    {
        std::ofstream out(wRec, std::ios::binary | std::ios::trunc);
        std::ofstream pool(wPool, std::ios::binary | std::ios::trunc);
        out.write("WALT", 4);
        BinaryIO::writeInt32(out, 2);
        BinaryIO::writeInt32(out, 2);
        BinaryIO::writeInt32(out, 1);
        BinaryIO::writeInt32(out, 0);
    }
    assert(!wm.loadFromBinary(wRec, wPool));

    // 5. Out-of-bounds Name Pool offset/length
    {
        std::ofstream out(wRec, std::ios::binary | std::ios::trunc);
        std::ofstream pool(wPool, std::ios::binary | std::ios::trunc);
        out.write("WALT", 4);
        BinaryIO::writeInt32(out, 2);
        BinaryIO::writeInt32(out, 2);
        BinaryIO::writeInt32(out, 1);
        BinaryIO::writeInt32(out, 0);
        // Record pointing to offset 100 len 5 while pool is 3 bytes
        BinaryIO::writeInt32(out, 1);
        BinaryIO::writeUint32(out, 100);
        BinaryIO::writeUint32(out, 5);
        BinaryIO::writeInt64(out, 0);
        BinaryIO::writeInt64(out, 0);
        BinaryIO::writeUint8(out, 0);
        pool.write("abc", 3);
    }
    assert(!wm.loadFromBinary(wRec, wPool));

    // 6. Corrupted nextId (nextId <= maxSeenId)
    {
        std::ofstream out(wRec, std::ios::binary | std::ios::trunc);
        std::ofstream pool(wPool, std::ios::binary | std::ios::trunc);
        out.write("WALT", 4);
        BinaryIO::writeInt32(out, 2);
        BinaryIO::writeInt32(out, 1); // invalid: id=1 exists so nextId must be >= 2
        BinaryIO::writeInt32(out, 1);
        BinaryIO::writeInt32(out, 0);
        BinaryIO::writeInt32(out, 1);
        BinaryIO::writeUint32(out, 0);
        BinaryIO::writeUint32(out, 4);
        BinaryIO::writeInt64(out, 10);
        BinaryIO::writeInt64(out, 10);
        BinaryIO::writeUint8(out, 0);
        pool.write("Cash", 4);
    }
    assert(!wm.loadFromBinary(wRec, wPool));

    // 7. Corrupted deletedFlag (value = 2)
    {
        std::ofstream out(wRec, std::ios::binary | std::ios::trunc);
        std::ofstream pool(wPool, std::ios::binary | std::ios::trunc);
        out.write("WALT", 4);
        BinaryIO::writeInt32(out, 2);
        BinaryIO::writeInt32(out, 2);
        BinaryIO::writeInt32(out, 1);
        BinaryIO::writeInt32(out, 0);
        BinaryIO::writeInt32(out, 1);
        BinaryIO::writeUint32(out, 0);
        BinaryIO::writeUint32(out, 4);
        BinaryIO::writeInt64(out, 10);
        BinaryIO::writeInt64(out, 10);
        BinaryIO::writeUint8(out, 2);
        pool.write("Cash", 4);
    }
    assert(!wm.loadFromBinary(wRec, wPool));

    // RAM state must still be completely untouched after all corrupted load attempts
    assert(wm.getActiveWalletCount() == 1);
    assert(wm.getWalletName(1) == "SafeWallet");
    assert(wm.getWalletBalance(1) == 777);

    removeFileIfPresent(wRec);
    removeFileIfPresent(wPool);
}

} // namespace

int main() {
    testBinaryIORegression();
    testCrudAndValidation();
    testWalletBalanceOverflowAndAtomicity();
    testRandomAccessRenameDeleteAndMultiSessionPersistence();
    testCorruptedBinaryFiles();
    std::cout << "ALL SPRINT 5 MASTER DATA TESTS PASSED.\n";
    return 0;
}
