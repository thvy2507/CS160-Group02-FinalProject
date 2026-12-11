/**
 * @file test_master_data.cpp
 * @author TV2 (Khoi)
 * @brief Regression and Sprint 5 tests for Master Data CRUD, wallet balances,
 *        aggregate overflow on delete, V2 binary snapshot persistence,
 *        random-access Rename/Delete on temporary snapshots, and BinaryIO.
 */

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>

#include "core/BinaryIO.h"
#include "managers/ExpenseCategoryManager.h"
#include "managers/IncomeSourceManager.h"
#include "managers/WalletManager.h"

namespace {

    void removeFile(const std::string& path) {
        std::remove(path.c_str());
    }

    uint64_t getDiskFileSize(const std::string& path) {
        std::ifstream file(path, std::ios::binary);
        assert(file.good());
        uint64_t size = 0;
        assert(BinaryIO::getFileSize(file, size));
        return size;
    }

    void testBinaryIORegression() {
        std::cout << "--- Testing BinaryIO Regression ---\n";
        const std::string path = "test_s5_binaryio.bin";
        const std::string poolPath = "test_s5_binaryio_pool.bin";
        removeFile(path);
        removeFile(poolPath);

        {
            std::ofstream out(path, std::ios::binary | std::ios::trunc);
            assert(out.good());
            assert(BinaryIO::writeHeader(out, BinaryIO::WALLET_MAGIC, BinaryIO::WALLET_RECORD_SIZE, 1, 2));
            assert(BinaryIO::writeInt32(out, 1));
            assert(BinaryIO::writeUInt32(out, 0));
            assert(BinaryIO::writeUInt32(out, 4));
            assert(BinaryIO::writeInt64(out, std::numeric_limits<int64_t>::max()));
            assert(BinaryIO::writeInt64(out, std::numeric_limits<int64_t>::min()));
            assert(BinaryIO::writeUInt8(out, 0));
        }

        {
            std::ifstream in(path, std::ios::binary);
            assert(in.good());
            uint64_t size = 0;
            BinaryIO::FileHeader header{};
            assert(BinaryIO::getFileSize(in, size));
            assert(size == BinaryIO::HEADER_SIZE + BinaryIO::WALLET_RECORD_SIZE);
            assert(BinaryIO::readHeader(in, header));
            assert(BinaryIO::validateHeader(header, BinaryIO::WALLET_MAGIC, BinaryIO::WALLET_RECORD_SIZE, size, 100));
            assert(BinaryIO::seekRecordForRead(in, header, 0));

            int32_t id = 0;
            uint32_t off = 0, len = 0;
            int64_t vMax = 0, vMin = 0;
            uint8_t del = 1;
            assert(BinaryIO::readInt32(in, id) && id == 1);
            assert(BinaryIO::readUInt32(in, off) && off == 0);
            assert(BinaryIO::readUInt32(in, len) && len == 4);
            assert(BinaryIO::readInt64(in, vMax) && vMax == std::numeric_limits<int64_t>::max());
            assert(BinaryIO::readInt64(in, vMin) && vMin == std::numeric_limits<int64_t>::min());
            assert(BinaryIO::readUInt8(in, del) && del == 0);
        }

        {
            std::ofstream poolOut(poolPath, std::ios::binary | std::ios::trunc);
            uint32_t off1 = 0, len1 = 0, off2 = 0, len2 = 0;
            assert(BinaryIO::appendString(poolOut, "Cash", off1, len1));
            assert(off1 == 0 && len1 == 4);
            assert(BinaryIO::appendString(poolOut, "Savings", off2, len2));
            assert(off2 == 4 && len2 == 7);
        }

        {
            std::ifstream poolIn(poolPath, std::ios::binary);
            uint64_t poolSize = 0;
            assert(BinaryIO::getFileSize(poolIn, poolSize) && poolSize == 11);
            std::string s1, s2;
            assert(BinaryIO::readString(poolIn, 0, 4, poolSize, s1) && s1 == "Cash");
            assert(BinaryIO::readString(poolIn, 4, 7, poolSize, s2) && s2 == "Savings");
            assert(!BinaryIO::isValidPoolReference(8, 5, poolSize));
        }

        removeFile(path);
        removeFile(poolPath);
        std::cout << "-> BinaryIO Regression Passed.\n\n";
    }

    void testWalletOperations() {
        std::cout << "--- Testing WalletManager CRUD & Balances ---\n";
        WalletManager wm;

        int w1 = wm.addWallet("Tien mat", 500000);
        assert(w1 == 1);
        int w2 = wm.addWallet("The tin dung", 0);
        assert(w2 == 2);

        // Duplicate, empty, blank, negative initial balance
        assert(wm.addWallet("Tien mat", 100000) == Wallet::INVALID_ID);
        assert(wm.addWallet("", 100) == Wallet::INVALID_ID);
        assert(wm.addWallet("   \t ", 100) == Wallet::INVALID_ID);
        assert(wm.addWallet("Vi ao", -50) == Wallet::INVALID_ID);

        assert(wm.editWalletName(w1, "Tien mat (VND)"));
        assert(wm.getWalletName(w1) == "Tien mat (VND)");
        assert(!wm.editWalletName(w1, "The tin dung"));
        assert(!wm.editWalletName(w1, ""));
        assert(!wm.editWalletName(w1, "   "));
        assert(!wm.editWalletName(999, "Ghost"));

        assert(wm.deposit(w1, 100000));
        assert(wm.getWalletBalance(w1) == 600000);
        assert(!wm.deposit(w1, -50000));
        assert(!wm.deposit(w1, 0));

        assert(wm.withdraw(w1, 200000));
        assert(wm.getWalletBalance(w1) == 400000);

        assert(!wm.withdraw(w1, 900000));
        assert(wm.withdraw(w1, 900000, true));
        assert(wm.getWalletBalance(w1) == -500000);
        assert(wm.getTotalBalance() == -500000);

        assert(wm.deleteWallet(w1));
        assert(!wm.deleteWallet(w1));
        assert(!wm.exists(w1));
        assert(wm.getActiveWalletCount() == 1);

        // Historical reference preserved after delete
        const Wallet* stored = wm.getStoredWalletById(w1);
        assert(stored != nullptr && stored->isDeleted() && stored->getName() == "Tien mat (VND)");
        assert(!wm.editWalletName(w1, "CannotRenameDeleted"));

        int w3 = wm.addWallet("Vi moi", 0);
        assert(w3 == 3);

        std::cout << "-> WalletManager CRUD Passed.\n\n";
    }

    void testIncomeSourceAndExpenseCategoryCrud() {
        std::cout << "--- Testing IncomeSourceManager & ExpenseCategoryManager CRUD ---\n";
        IncomeSourceManager ism;
        ExpenseCategoryManager ecm;

        assert(ism.addIncomeSource("") == IncomeSource::INVALID_ID);
        assert(ism.addIncomeSource("   ") == IncomeSource::INVALID_ID);
        int s1 = ism.addIncomeSource("Luong");
        int s2 = ism.addIncomeSource("Thuong");
        assert(s1 == 1 && s2 == 2);
        assert(ism.addIncomeSource("Luong") == IncomeSource::INVALID_ID);
        assert(!ism.editIncomeSource(s1, "Thuong"));
        assert(!ism.editIncomeSource(999, "Khac"));
        assert(ism.editIncomeSource(s1, "Luong chinh"));
        assert(ism.getIncomeSourceName(s1) == "Luong chinh");
        assert(ism.deleteIncomeSource(s1));
        assert(!ism.exists(s1));
        assert(ism.getStoredIncomeSourceById(s1) != nullptr);
        assert(ism.getStoredIncomeSourceById(s1)->getName() == "Luong chinh");
        assert(ism.addIncomeSource("Luong chinh") == 3);

        assert(ecm.addExpenseCategory("") == ExpenseCategory::INVALID_ID);
        assert(ecm.addExpenseCategory("\t\n") == ExpenseCategory::INVALID_ID);
        int c1 = ecm.addExpenseCategory("An uong");
        int c2 = ecm.addExpenseCategory("Di lai");
        assert(c1 == 1 && c2 == 2);
        assert(ecm.addExpenseCategory("An uong") == ExpenseCategory::INVALID_ID);
        assert(!ecm.editExpenseCategory(c1, "Di lai"));
        assert(!ecm.editExpenseCategory(999, "Khac"));
        assert(ecm.editExpenseCategory(c1, "Am thuc"));
        assert(ecm.getExpenseCategoryName(c1) == "Am thuc");
        assert(ecm.deleteExpenseCategory(c1));
        assert(!ecm.exists(c1));
        assert(ecm.getActiveCount() == 1);
        assert(ecm.getStoredExpenseCategoryById(c1) != nullptr);
        assert(ecm.getStoredExpenseCategoryById(c1)->getName() == "Am thuc");
        assert(ecm.addExpenseCategory("Am thuc") == 3);

        std::cout << "-> IncomeSource & ExpenseCategory CRUD Passed.\n\n";
    }

    void testWalletOverflowAndAtomicity() {
        std::cout << "--- Testing Wallet Overflow, Delete Overflow & Atomic Balance Adjustments ---\n";
        const Money maxVal = std::numeric_limits<Money>::max();
        const Money minVal = std::numeric_limits<Money>::min();

        WalletManager wm;
        int w1 = wm.addWallet("Primary", maxVal - 100);
        int w2 = wm.addWallet("Secondary", 50);
        assert(w1 == 1 && w2 == 2);
        assert(wm.getTotalBalance() == maxVal - 50);

        // Total balance overflow on addWallet, deposit, adjustBalance
        assert(wm.addWallet("Overflow", 51) == Wallet::INVALID_ID);
        assert(!wm.deposit(w2, 51));
        assert(wm.getWalletBalance(w2) == 50);
        assert(!wm.adjustBalance(w2, 51));
        assert(wm.getWalletBalance(w2) == 50);

        // Exact limit succeeds
        assert(wm.deposit(w2, 50));
        assert(wm.getWalletBalance(w2) == 100);
        assert(wm.getTotalBalance() == maxVal);

        // Single wallet overflow fails and preserves balance
        assert(!wm.deposit(w1, 1));
        assert(!wm.adjustBalance(w1, 1));
        assert(wm.getWalletBalance(w1) == maxVal - 100);

        // Underflow checks on withdraw & adjustBalance
        WalletManager wmNeg;
        int n1 = wmNeg.addWallet("Neg1", 0);
        int n2 = wmNeg.addWallet("Neg2", 0);
        assert(wmNeg.withdraw(n1, maxVal, true)); // balance = minVal + 1
        assert(wmNeg.getWalletBalance(n1) == minVal + 1);
        assert(!wmNeg.withdraw(n1, 2, true)); // single wallet underflow
        assert(!wmNeg.adjustBalance(n1, -2));
        assert(wmNeg.getWalletBalance(n1) == minVal + 1);
        assert(!wmNeg.withdraw(n2, 2, true)); // total balance underflow
        assert(!wmNeg.adjustBalance(n2, -2));
        assert(wmNeg.getWalletBalance(n2) == 0);
        assert(wmNeg.withdraw(n2, 1, true));
        assert(wmNeg.getTotalBalance() == minVal);

        // Aggregate balance overflow when deleting a wallet with a negative balance
        {
            const std::string tmpRec = "test_s5_del_overflow.dat";
            const std::string tmpPool = "test_s5_del_overflow_names.dat";
            removeFile(tmpRec);
            removeFile(tmpPool);

            WalletManager wmDel;
            int wOffset = wmDel.addWallet("NegativeOffset", 0);
            assert(wmDel.withdraw(wOffset, 100, true)); // -100
            int wHigh = wmDel.addWallet("HighPositive", maxVal - 50);
            int wExtra = wmDel.addWallet("ExtraPositive", 100);
            assert(wOffset == 1 && wHigh == 2 && wExtra == 3);
            assert(wmDel.getTotalBalance() == maxVal - 50); // -100 + (MAX - 50) + 100 == MAX - 50

            // Deleting wOffset (-100) would push remaining sum to (MAX - 50) + 100 > MAX -> must fail!
            assert(!wmDel.deleteWallet(wOffset));
            assert(wmDel.exists(wOffset));
            assert(wmDel.getActiveWalletCount() == 3);
            assert(wmDel.getTotalBalance() == maxVal - 50);

            // Random-access delete on a temporary snapshot must also reject and leave disk intact
            assert(wmDel.saveToBinary(tmpRec, tmpPool));
            assert(!wmDel.deleteWalletInBinary(wOffset, tmpRec));
            assert(wmDel.exists(wOffset));

            WalletManager wmReload;
            assert(wmReload.loadFromBinary(tmpRec, tmpPool));
            assert(wmReload.exists(wOffset));
            assert(wmReload.getTotalBalance() == maxVal - 50);

            // Once wExtra is reduced by 50, remaining sum is exact MAX -> deletion must succeed
            assert(wmDel.withdraw(wExtra, 50));
            assert(wmDel.deleteWallet(wOffset));
            assert(!wmDel.exists(wOffset));
            assert(wmDel.getTotalBalance() == maxVal);

            removeFile(tmpRec);
            removeFile(tmpPool);
        }

        // Symmetric check: aggregate balance underflow when deleting a positive wallet offsetting negative wallets
        {
            WalletManager wmUnder;
            int wPos = wmUnder.addWallet("PositiveOffset", 100);
            int wLow = wmUnder.addWallet("LowNegative", 0);
            assert(wmUnder.withdraw(wLow, maxVal, true)); // minVal + 1
            int wExtraNeg = wmUnder.addWallet("ExtraNegative", 0);
            assert(wmUnder.withdraw(wExtraNeg, 50, true)); // -50
            assert(wmUnder.getTotalBalance() == minVal + 51);

            // Deleting wPos (+100) would push remaining sum to (minVal + 1) - 50 < minVal -> must fail!
            assert(!wmUnder.deleteWallet(wPos));
            assert(wmUnder.exists(wPos));
            assert(wmUnder.getTotalBalance() == minVal + 51);
        }

        // Atomic applyBalanceChanges (single wallet, same wallet net delta, two wallets)
        WalletManager wmAtom;
        int a = wmAtom.addWallet("WalletA", 1000);
        int b = wmAtom.addWallet("WalletB", 500);
        assert(a == 1 && b == 2);

        // Invalid second wallet or negative result must NOT mutate first wallet
        assert(!wmAtom.applyBalanceChanges(a, 200, b, -600));
        assert(wmAtom.getWalletBalance(a) == 1000 && wmAtom.getWalletBalance(b) == 500);

        assert(!wmAtom.applyBalanceChanges(a, 200, 999, 100));
        assert(wmAtom.getWalletBalance(a) == 1000);

        assert(!wmAtom.applyBalanceChanges(a, 100, 0, 50)); // invalid non-zero secondDelta when secondWalletId == 0
        assert(wmAtom.getWalletBalance(a) == 1000);

        // Valid 2-wallet atomic transfer/edit
        assert(wmAtom.applyBalanceChanges(a, -300, b, 300));
        assert(wmAtom.getWalletBalance(a) == 700 && wmAtom.getWalletBalance(b) == 800);

        // Same-wallet opposite-sign net delta
        assert(wmAtom.applyBalanceChanges(a, -200, a, 50));
        assert(wmAtom.getWalletBalance(a) == 550);

        // Deleted wallet cannot be modified via applyBalanceChanges
        assert(wmAtom.deleteWallet(a));
        assert(!wmAtom.applyBalanceChanges(a, 100));
        assert(wmAtom.getStoredWalletById(a)->getBalance() == 550);

        std::cout << "-> Wallet Overflow, Delete Overflow & Atomicity Passed.\n\n";
    }

    void testRandomAccessAndMultiSessionPersistence() {
        std::cout << "--- Testing Random-Access Rename/Delete (Temporary Snapshots) & Multi-Session Save/Load ---\n";
        const std::string wRec = "test_s5_wallets.dat";
        const std::string wPool = "test_s5_wallet_names.dat";
        const std::string sRec = "test_s5_sources.dat";
        const std::string sPool = "test_s5_source_names.dat";
        const std::string cRec = "test_s5_categories.dat";
        const std::string cPool = "test_s5_category_names.dat";

        removeFile(wRec); removeFile(wPool);
        removeFile(sRec); removeFile(sPool);
        removeFile(cRec); removeFile(cPool);

        // Session 1: Create, snapshot save, then repeated random-access Rename/Delete on temporary snapshot copies
        {
            WalletManager wm;
            IncomeSourceManager ism;
            ExpenseCategoryManager ecm;

            assert(wm.addWallet("Cash", 1000) == 1);
            assert(wm.addWallet("Bank", 2000) == 2);
            assert(ism.addIncomeSource("Salary") == 1);
            assert(ism.addIncomeSource("Bonus") == 2);
            assert(ecm.addExpenseCategory("Food") == 1);
            assert(ecm.addExpenseCategory("Rent") == 2);

            assert(wm.saveToBinary(wRec, wPool));
            assert(ism.saveToBinary(sRec, sPool));
            assert(ecm.saveToBinary(cRec, cPool));

            const uint64_t wRecSize = getDiskFileSize(wRec);
            const uint64_t wPoolSize = getDiskFileSize(wPool);
            assert(wRecSize == BinaryIO::HEADER_SIZE + 2 * BinaryIO::WALLET_RECORD_SIZE);

            // Repeated in-place random-access renames + duplicate/invalid checks + delete
            assert(wm.renameWalletInBinary(1, "Cash V2", wRec, wPool));
            assert(wm.renameWalletInBinary(1, "Cash Final", wRec, wPool));
            assert(!wm.renameWalletInBinary(1, "Bank", wRec, wPool));
            assert(!wm.renameWalletInBinary(99, "Ghost", wRec, wPool));
            assert(wm.deleteWalletInBinary(2, wRec));
            assert(!wm.deleteWalletInBinary(2, wRec));
            assert(!wm.renameWalletInBinary(2, "DeletedEdit", wRec, wPool));

            // Record file stays fixed-size; Name Pool grows append-only
            assert(getDiskFileSize(wRec) == wRecSize);
            assert(getDiskFileSize(wPool) == wPoolSize + std::string("Cash V2").size() + std::string("Cash Final").size());

            assert(ism.renameIncomeSourceInBinary(1, "Base Salary", sRec, sPool));
            assert(ism.deleteIncomeSourceInBinary(2, sRec));
            assert(getDiskFileSize(sRec) == BinaryIO::HEADER_SIZE + 2 * BinaryIO::INCOME_SOURCE_RECORD_SIZE);

            assert(ecm.renameExpenseCategoryInBinary(1, "Groceries", cRec, cPool));
            assert(ecm.deleteExpenseCategoryInBinary(2, cRec));
            assert(getDiskFileSize(cRec) == BinaryIO::HEADER_SIZE + 2 * BinaryIO::EXPENSE_CATEGORY_RECORD_SIZE);
        }

        // Session 2: Reload after random-access edits, verify IDs/historical refs, add new records, snapshot save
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

            assert(ism.getIncomeSourceName(1) == "Base Salary");
            assert(!ism.exists(2));
            assert(ism.getStoredIncomeSourceById(2)->getName() == "Bonus");

            assert(ecm.getExpenseCategoryName(1) == "Groceries");
            assert(!ecm.exists(2));
            assert(ecm.getStoredExpenseCategoryById(2)->getName() == "Rent");

            // Next IDs restored (must be 3, never reusing deleted ID 2)
            assert(wm.addWallet("Savings", 5000) == 3);
            assert(ism.addIncomeSource("Freelance") == 3);
            assert(ecm.addExpenseCategory("Health") == 3);

            assert(wm.saveToBinary(wRec, wPool));
            assert(ism.saveToBinary(sRec, sPool));
            assert(ecm.saveToBinary(cRec, cPool));
        }

        // Session 3: Reload compacted snapshot and verify persistence across multiple sessions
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
            assert(ism.getStoredIncomeSourceById(2)->getName() == "Bonus");

            assert(ecm.getExpenseCategoryName(3) == "Health");
            assert(ecm.getStoredExpenseCategoryById(2)->getName() == "Rent");
        }

        removeFile(wRec); removeFile(wPool);
        removeFile(sRec); removeFile(sPool);
        removeFile(cRec); removeFile(cPool);
        std::cout << "-> Random-Access & Multi-Session Persistence Passed.\n\n";
    }

    void testCorruptedBinaryFiles() {
        std::cout << "--- Testing Invalid & Corrupted Binary Files ---\n";
        const std::string wRec = "test_s5_corrupt_w.dat";
        const std::string wPool = "test_s5_corrupt_wp.dat";
        removeFile(wRec);
        removeFile(wPool);

        WalletManager wm;
        assert(wm.addWallet("IntactWallet", 777) == 1);

        // 1. Missing files and identical paths
        assert(!wm.loadFromBinary(wRec, wPool));
        assert(!wm.loadFromBinary(wRec, wRec));
        assert(!wm.saveToBinary(wRec, wRec));

        // 2. Wrong magic
        {
            std::ofstream rec(wRec, std::ios::binary | std::ios::trunc);
            std::ofstream pool(wPool, std::ios::binary | std::ios::trunc);
            BinaryIO::writeHeader(rec, "XXXX", BinaryIO::WALLET_RECORD_SIZE, 0, 1);
        }
        assert(!wm.loadFromBinary(wRec, wPool));

        // 3. Wrong version (v1)
        {
            std::ofstream rec(wRec, std::ios::binary | std::ios::trunc);
            std::ofstream pool(wPool, std::ios::binary | std::ios::trunc);
            rec.write(BinaryIO::WALLET_MAGIC, 4);
            BinaryIO::writeUInt32(rec, 1); // wrong version
            BinaryIO::writeUInt32(rec, BinaryIO::WALLET_RECORD_SIZE);
            BinaryIO::writeUInt32(rec, 0);
            BinaryIO::writeInt32(rec, 1);
        }
        assert(!wm.loadFromBinary(wRec, wPool));

        // 4. Truncated record payload (claims 1 record, 0 record bytes present)
        {
            std::ofstream rec(wRec, std::ios::binary | std::ios::trunc);
            std::ofstream pool(wPool, std::ios::binary | std::ios::trunc);
            BinaryIO::writeHeader(rec, BinaryIO::WALLET_MAGIC, BinaryIO::WALLET_RECORD_SIZE, 1, 2);
        }
        assert(!wm.loadFromBinary(wRec, wPool));

        // 5. Out-of-bounds Name Pool reference
        {
            std::ofstream rec(wRec, std::ios::binary | std::ios::trunc);
            std::ofstream pool(wPool, std::ios::binary | std::ios::trunc);
            BinaryIO::writeHeader(rec, BinaryIO::WALLET_MAGIC, BinaryIO::WALLET_RECORD_SIZE, 1, 2);
            BinaryIO::writeInt32(rec, 1);
            BinaryIO::writeUInt32(rec, 50); // out of bounds
            BinaryIO::writeUInt32(rec, 4);
            BinaryIO::writeInt64(rec, 100);
            BinaryIO::writeInt64(rec, 100);
            BinaryIO::writeUInt8(rec, 0);
            pool.write("abc", 3);
        }
        assert(!wm.loadFromBinary(wRec, wPool));

        // 6. Corrupted deleted flag (> 1)
        {
            std::ofstream rec(wRec, std::ios::binary | std::ios::trunc);
            std::ofstream pool(wPool, std::ios::binary | std::ios::trunc);
            BinaryIO::writeHeader(rec, BinaryIO::WALLET_MAGIC, BinaryIO::WALLET_RECORD_SIZE, 1, 2);
            BinaryIO::writeInt32(rec, 1);
            BinaryIO::writeUInt32(rec, 0);
            BinaryIO::writeUInt32(rec, 4);
            BinaryIO::writeInt64(rec, 100);
            BinaryIO::writeInt64(rec, 100);
            BinaryIO::writeUInt8(rec, 2);
            pool.write("Cash", 4);
        }
        assert(!wm.loadFromBinary(wRec, wPool));

        // 7. Total balance overflow across loaded active records
        {
            std::ofstream rec(wRec, std::ios::binary | std::ios::trunc);
            std::ofstream pool(wPool, std::ios::binary | std::ios::trunc);
            BinaryIO::writeHeader(rec, BinaryIO::WALLET_MAGIC, BinaryIO::WALLET_RECORD_SIZE, 2, 3);
            const Money halfPlus = (std::numeric_limits<Money>::max() / 2) + 100;
            BinaryIO::writeInt32(rec, 1);
            BinaryIO::writeUInt32(rec, 0);
            BinaryIO::writeUInt32(rec, 2);
            BinaryIO::writeInt64(rec, 0);
            BinaryIO::writeInt64(rec, halfPlus);
            BinaryIO::writeUInt8(rec, 0);

            BinaryIO::writeInt32(rec, 2);
            BinaryIO::writeUInt32(rec, 2);
            BinaryIO::writeUInt32(rec, 2);
            BinaryIO::writeInt64(rec, 0);
            BinaryIO::writeInt64(rec, halfPlus);
            BinaryIO::writeUInt8(rec, 0);
            pool.write("W1W2", 4);
        }
        assert(!wm.loadFromBinary(wRec, wPool));

        // Existing RAM state must remain intact after every failed load
        assert(wm.getActiveWalletCount() == 1);
        assert(wm.getWalletName(1) == "IntactWallet");
        assert(wm.getWalletBalance(1) == 777);

        removeFile(wRec);
        removeFile(wPool);
        std::cout << "-> Corrupted Binary Files Passed.\n\n";
    }

} // namespace

int main() {
    std::cout << "=== SPRINT 5 MASTER DATA TESTS ===\n";
    testBinaryIORegression();
    testWalletOperations();
    testIncomeSourceAndExpenseCategoryCrud();
    testWalletOverflowAndAtomicity();
    testRandomAccessAndMultiSessionPersistence();
    testCorruptedBinaryFiles();
    std::cout << "All Sprint 5 master data tests passed!\n";
    return 0;
}
