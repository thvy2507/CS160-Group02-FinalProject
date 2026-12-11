/**
 * @file test_exception_safety.cpp
 * @author TV3
 * @brief Tests that adding and loading transactions is safe when memory runs out
 * @note Week 5 - replaces operator new so that one chosen memory request fails.
 * After a failure the data must be unchanged and no memory may be leaked.
 */

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <new>
#include <string>

#include "core/Date.h"
#include "managers/ExpenseCategoryManager.h"
#include "managers/IncomeSourceManager.h"
#include "managers/TransactionManager.h"
#include "managers/WalletManager.h"
#include "models/Expense.h"
#include "models/Income.h"

// Memory Request Counter
namespace {

const int NEVER_FAIL = -1;

// Number of memory requests that still succeed before one fails (NEVER_FAIL = no failure)
int g_requestsUntilFailure = NEVER_FAIL;

// Number of memory blocks that are currently allocated (used to find leaks)
int g_liveBlocks = 0;

}  // namespace

// Replaces the global operator new so that tests can make one request fail
void* operator new(std::size_t size) {
    if (g_requestsUntilFailure == 0) {
        g_requestsUntilFailure = NEVER_FAIL;
        throw std::bad_alloc();
    }
    if (g_requestsUntilFailure > 0) {
        --g_requestsUntilFailure;
    }

    void* block = std::malloc(size);
    if (block == nullptr) {
        throw std::bad_alloc();
    }

    ++g_liveBlocks;
    return block;
}

void operator delete(void* block) noexcept {
    if (block != nullptr) {
        --g_liveBlocks;
        std::free(block);
    }
}

void operator delete(void* block, std::size_t) noexcept {
    operator delete(block);
}

void* operator new[](std::size_t size) {
    return operator new(size);
}

void operator delete[](void* block) noexcept {
    operator delete(block);
}

void operator delete[](void* block, std::size_t) noexcept {
    operator delete(block);
}

// Test Constants
namespace {

// Longer than the small-string buffer, so copying it needs a memory request
const std::string LONG_DESCRIPTION = "A description that is longer than the small string buffer";
const int MAX_FAIL_POINT = 40;
const int FILLED_COUNT = 4;  // The array starts with room for 4, so the next add must grow it
const std::string RECORD_FILE = "test_exception_records.bin";
const std::string POOL_FILE = "test_exception_pool.bin";

}  // namespace

// Test Context
struct SafetyTestContext {
    WalletManager wallets;
    IncomeSourceManager sources;
    ExpenseCategoryManager categories;
    TransactionManager transactions;

    int walletId;
    int sourceId;
    int categoryId;

    SafetyTestContext()
        : transactions(&wallets, &sources, &categories) {
        walletId = wallets.addWallet("Cash", 1000000);
        sourceId = sources.addIncomeSource("Salary");
        categoryId = categories.addExpenseCategory("Food");

        assert(walletId > 0 && sourceId > 0 && categoryId > 0);
    }

    // Fills the manager so that the next add has to make the array bigger
    void fillTransactions() {
        for (int i = 0; i < FILLED_COUNT; ++i) {
            assert(transactions.addIncome(
                Income(0, Date(1, 1, 2026), 1000, LONG_DESCRIPTION, walletId, sourceId)));
        }
    }
};

// Test Helpers
// Runs the operation while the memory request number 'failAt' fails.
// Returns true if the operation succeeded, false if it failed or threw bad_alloc.
template <typename Operation>
bool runWithFailingRequest(int failAt, Operation operation) {
    g_requestsUntilFailure = failAt;

    bool succeeded = false;
    try {
        succeeded = operation();
    } catch (const std::bad_alloc&) {
        succeeded = false;
    }

    g_requestsUntilFailure = NEVER_FAIL;
    return succeeded;
}

// Tests
void testAddIncomeWhenMemoryRunsOut() {
    int failures = 0;
    bool finished = false;

    for (int failAt = 0; failAt < MAX_FAIL_POINT && !finished; ++failAt) {
        SafetyTestContext context;
        context.fillTransactions();

        const Income income(0, Date(2, 1, 2026), 5000, LONG_DESCRIPTION,
                            context.walletId, context.sourceId);
        const int countBefore = context.transactions.getTransactionCount();
        const Money balanceBefore = context.wallets.getWalletBalance(context.walletId);
        const int liveBefore = g_liveBlocks;

        const bool added = runWithFailingRequest(failAt, [&]() {
            return context.transactions.addIncome(income);
        });

        if (added) {
            assert(context.transactions.getTransactionCount() == countBefore + 1);
            assert(context.wallets.getWalletBalance(context.walletId) == balanceBefore + 5000);
            finished = true;
        } else {
            // A failed add changes nothing and leaks nothing
            ++failures;
            assert(context.transactions.getTransactionCount() == countBefore);
            assert(context.wallets.getWalletBalance(context.walletId) == balanceBefore);
            assert(g_liveBlocks == liveBefore);
        }
    }

    assert(failures > 0);
    assert(finished);

    std::cout << "PASS: addIncome keeps data and memory safe (" << failures
              << " failure points tested)\n";
}

void testAddExpenseWhenMemoryRunsOut() {
    int failures = 0;
    bool finished = false;

    for (int failAt = 0; failAt < MAX_FAIL_POINT && !finished; ++failAt) {
        SafetyTestContext context;
        context.fillTransactions();

        const Expense expense(0, Date(2, 1, 2026), 5000, LONG_DESCRIPTION,
                              context.walletId, context.categoryId);
        const int countBefore = context.transactions.getTransactionCount();
        const Money balanceBefore = context.wallets.getWalletBalance(context.walletId);
        const int liveBefore = g_liveBlocks;

        const bool added = runWithFailingRequest(failAt, [&]() {
            return context.transactions.addExpense(expense);
        });

        if (added) {
            assert(context.transactions.getTransactionCount() == countBefore + 1);
            assert(context.wallets.getWalletBalance(context.walletId) == balanceBefore - 5000);
            finished = true;
        } else {
            ++failures;
            assert(context.transactions.getTransactionCount() == countBefore);
            assert(context.wallets.getWalletBalance(context.walletId) == balanceBefore);
            assert(g_liveBlocks == liveBefore);
        }
    }

    assert(failures > 0);
    assert(finished);

    std::cout << "PASS: addExpense keeps data and memory safe (" << failures
              << " failure points tested)\n";
}

void testLoadWhenMemoryRunsOut() {
    SafetyTestContext context;

    // Save three transactions with long descriptions
    context.fillTransactions();
    assert(context.transactions.getTransactionCount() == FILLED_COUNT);
    assert(context.transactions.saveToBinary(RECORD_FILE, POOL_FILE));

    // A second manager with different data; loading must either replace it completely or not touch it
    TransactionManager target(&context.wallets, &context.sources, &context.categories);
    assert(target.addExpense(
        Expense(0, Date(3, 1, 2026), 2000, "Existing expense A", context.walletId, context.categoryId)));
    assert(target.addExpense(
        Expense(0, Date(4, 1, 2026), 3000, "Existing expense B", context.walletId, context.categoryId)));

    int failures = 0;
    bool finished = false;

    for (int failAt = 0; failAt < MAX_FAIL_POINT * 3 && !finished; ++failAt) {
        const int countBefore = target.getTransactionCount();
        const int firstIdBefore = target.getTransactionAt(0)->getId();
        const std::string firstDescriptionBefore = target.getTransactionAt(0)->getDescription();
        const int liveBefore = g_liveBlocks;

        const bool loaded = runWithFailingRequest(failAt, [&]() {
            return target.loadFromBinary(RECORD_FILE, POOL_FILE);
        });

        if (loaded) {
            assert(target.getTransactionCount() == FILLED_COUNT);
            assert(target.getTransactionAt(0)->getDescription() == LONG_DESCRIPTION);
            finished = true;
        } else {
            // The old data is kept and nothing is leaked
            ++failures;
            assert(target.getTransactionCount() == countBefore);
            assert(target.getTransactionAt(0)->getId() == firstIdBefore);
            assert(target.getTransactionAt(0)->getDescription() == firstDescriptionBefore);
            assert(g_liveBlocks == liveBefore);
        }
    }

    assert(failures > 0);
    assert(finished);

    std::remove(RECORD_FILE.c_str());
    std::remove(POOL_FILE.c_str());

    std::cout << "PASS: loadFromBinary keeps old data and memory safe (" << failures
              << " failure points tested)\n";
}

int main() {
    std::cout << "===== EXCEPTION SAFETY TESTS =====\n\n";

    testAddIncomeWhenMemoryRunsOut();
    testAddExpenseWhenMemoryRunsOut();
    testLoadWhenMemoryRunsOut();

    std::cout << "\nAll exception safety tests passed!\n";

    return 0;
}