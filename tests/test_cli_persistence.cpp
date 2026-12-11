/**
 * @file test_cli_persistence.cpp
 * @author TV1 (Vy)
 * @brief Tests CLI startup and exit persistence across sessions.
 */

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <cassert>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>

#include "core/Date.h"
#include "core/FinanceManager.h"

namespace fs = std::filesystem;

// Test Helpers
fs::path createTestDirectory() {
    const auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();

    const fs::path directory = fs::temp_directory_path() /
        ("pfm_cli_persistence_test_" + std::to_string(timestamp));

    assert(fs::create_directory(directory));

    return directory;
}

std::string runPersistentCli(const std::string& input, const fs::path& directory, bool& success) {
    std::istringstream inputStream(input);
    std::ostringstream outputStream;

    std::streambuf* oldInput = std::cin.rdbuf(inputStream.rdbuf());
    std::streambuf* oldOutput = std::cout.rdbuf(outputStream.rdbuf());

    {
        FinanceManager manager;
        success = manager.runWithPersistence(directory.string());
    }

    std::cin.rdbuf(oldInput);
    std::cout.rdbuf(oldOutput);

    return outputStream.str();
}

// CLI Persistence Tests
void testMultipleSessions(const fs::path& root) {
    const fs::path directory = root / "multiple_sessions";

    bool success = false;

    // Session 1: Create data and exit.
    const std::string firstOutput = runPersistentCli("4\n1\nCash\n100000\n"
                                                     "1\n5\n1\nSalary\n"
                                                     "1\n1\n1\n1\n50000\n01/11/2026\nSalary\n"
                                                     "0\n",
                                                     directory, success);

    assert(success);
    assert(firstOutput.find("No saved data found.") != std::string::npos);
    assert(firstOutput.find("Application data saved successfully.") != std::string::npos);
    assert(fs::is_directory(directory / "current"));

    // Session 2: Restore and modify the saved data.
    const std::string secondOutput = runPersistentCli("4\n2\n"
                                                      "1\n2\n"
                                                      "1\n1\n1\n1\n20000\n02/11/2026\nBonus\n"
                                                      "0\n",
                                                      directory, success);

    assert(success);
    assert(secondOutput.find("Application data loaded successfully.") != std::string::npos);
    assert(secondOutput.find("Balance: 150000") != std::string::npos);
    assert(secondOutput.find("Current wallet balance: 170000 VND") != std::string::npos);

    // Session 3: Verify the latest saved dataset.
    const std::string thirdOutput = runPersistentCli("4\n2\n"
                                                     "1\n2\n"
                                                     "0\n",
                                                     directory, success);

    assert(success);
    assert(thirdOutput.find("Balance: 170000") != std::string::npos);
    assert(thirdOutput.find("ID: 1 | Income | 01/11/2026") != std::string::npos);
    assert(thirdOutput.find("ID: 2 | Income | 02/11/2026") != std::string::npos);
}

void testStartupLoadFailure(const fs::path& root) {
    const fs::path directory = root / "load_failure";

    assert(fs::create_directories(directory / "current"));

    bool success = true;

    const std::string output = runPersistentCli("0\n", directory, success);

    assert(!success);

    assert(output.find("Unable to load application data.") != std::string::npos);
    assert(output.find("Existing data has been preserved.") != std::string::npos);
    assert(output.find("===== PERSONAL FINANCE MANAGER =====") == std::string::npos);
    assert(output.find("Application data saved successfully.") == std::string::npos);

    assert(fs::is_directory(directory / "current"));
    assert(fs::is_empty(directory / "current"));
    assert(!fs::exists(directory / "staging"));
}

void testExitSaveFailure(const fs::path& root) {
    const fs::path directory = root / "save_failure";

    bool success = false;
    runPersistentCli("4\n1\nCash\n100000\n0\n", directory, success);
    assert(success);

    // Inject a save obstruction after startup loading.
    class StagingFailureInput : public std::streambuf {
    public:
        explicit StagingFailureInput(const fs::path& directory)
            : m_directory(directory) {
            setg(m_input, m_input, m_input + sizeof(m_input) - 1);
        }

    protected:
        int_type underflow() override {
            if (m_injected) {
                return traits_type::eof();
            }

            assert(fs::create_directory(m_directory / "staging"));
            m_injected = true;

            setg(m_exit, m_exit, m_exit + sizeof(m_exit) - 1);

            return traits_type::to_int_type(*gptr());
        }

    private:
        fs::path m_directory;
        bool m_injected = false;

        char m_input[16] = "4\n1\nBank\n50000\n";
        char m_exit[3] = "0\n";
    };

    StagingFailureInput inputStream(directory);
    std::ostringstream outputStream;

    std::streambuf* oldInput = std::cin.rdbuf(&inputStream);
    std::streambuf* oldOutput = std::cout.rdbuf(outputStream.rdbuf());

    {
        FinanceManager manager;
        success = manager.runWithPersistence(directory.string());
    }

    std::cin.rdbuf(oldInput);
    std::cout.rdbuf(oldOutput);

    const std::string output = outputStream.str();

    assert(!success);

    assert(output.find("Application data loaded successfully.") != std::string::npos);
    assert(output.find("Wallet added successfully. ID: 2") != std::string::npos);
    assert(output.find("Unable to save application data.") != std::string::npos);
    assert(output.find("Application data saved successfully.") == std::string::npos);
    assert(fs::is_directory(directory / "staging"));

    // Remove the obstruction and verify the original snapshot.
    assert(fs::remove(directory / "staging"));

    const std::string restoredOutput = runPersistentCli("4\n2\n0\n", directory, success);

    assert(success);

    assert(restoredOutput.find("ID: 1 | Name: Cash | Balance: 100000") != std::string::npos);

    assert(restoredOutput.find("Name: Bank") == std::string::npos);
}

void testSaveOnEndOfInput(const fs::path& root) {
    const fs::path directory = root / "end_of_input";

    bool success = false;

    // No explicit exit option.
    const std::string output = runPersistentCli("4\n1\nCash\n100000\n", directory, success);

    assert(success);

    assert(output.find("Application data saved successfully.") != std::string::npos);
    assert(output.find("Goodbye!") == std::string::npos);

    const std::string restoredOutput = runPersistentCli("4\n2\n"
                                                        "0\n",
                                                        directory, success);

    assert(success);

    assert(restoredOutput.find("ID: 1 | Name: Cash | Balance: 100000") != std::string::npos);
}


void testSaveOnNestedEndOfInput(const fs::path& root) {
    const fs::path directory = root / "nested_end_of_input";
    bool success = false;

    // Complete a wallet operation, then interrupt a nested source operation.
    const std::string output = runPersistentCli(
        "4\n1\nCash\n100000\n"
        "1\n5\n1\n", directory, success);

    assert(success);
    const auto promptPosition = output.find("Income source name: ");
    assert(promptPosition != std::string::npos);
    assert(output.find("=== DASHBOARD ===", promptPosition) == std::string::npos);
    assert(output.find("Income source added successfully.") == std::string::npos);
    assert(output.find("Goodbye!") == std::string::npos);
    assert(output.find("Application data saved successfully.") != std::string::npos);

    const std::string restoredOutput = runPersistentCli(
        "4\n2\n"
        "1\n1\n0\n"
        "0\n", directory, success);

    assert(success);
    assert(restoredOutput.find("ID: 1 | Name: Cash | Balance: 100000") != std::string::npos);
    assert(restoredOutput.find("Please create an income source first.") != std::string::npos);
    assert(restoredOutput.find("Goodbye!") != std::string::npos);
}

// Startup Recurring Tests
std::string formatTestDate(const Date& date) {
    return std::to_string(date.getDay()) + "/" +
           std::to_string(date.getMonth()) + "/" +
           std::to_string(date.getYear());
}

void createStartupRecurringData(const fs::path& directory, bool includeExpense) {
    const Date today;
    const std::string date = formatTestDate(today);
    const std::string day = std::to_string(today.getDay());

    std::string input = "4\n1\nCash\n100000\n"
                        "1\n5\n1\nSalary\n";

    if (includeExpense) {
        input += "2\n5\n1\nRent\n";

        // Create the expense first, so it fails before the income is generated.
        input += "5\n1\n2\n1\n1\n200000\n" + date + "\n" +
                 day + "\nMonthly rent\n1\n" + date + "\n";
    }

    // Limit the schedule to one occurrence, even if the test crosses midnight.
    input += "5\n1\n1\n1\n1\n50000\n" + date + "\n" +
             day + "\nMonthly salary\n1\n" + date + "\n0\n";

    bool success = false;
    const std::string output = runPersistentCli(input, directory, success);

    assert(success);
    const std::string created = "Recurring transaction created successfully.";
    const auto firstCreated = output.find(created);
    assert(firstCreated != std::string::npos);
    const auto secondCreated = output.find(created, firstCreated + created.size());
    assert((secondCreated != std::string::npos) == includeExpense);
    assert(output.find("Generated transactions:") == std::string::npos);
    assert(output.find("Application data saved successfully.") != std::string::npos);
}

void testAutomaticRecurringStartup(const fs::path& root) {
    const fs::path directory = root / "recurring_startup";
    createStartupRecurringData(directory, false);

    bool success = false;
    const std::string output = runPersistentCli("4\n2\n0\n", directory, success);

    assert(success);
    assert(output.find("Application data loaded successfully.") != std::string::npos);

    const auto generationPosition = output.find("Generated transactions: 1\n");
    const auto menuPosition = output.find("===== PERSONAL FINANCE MANAGER =====");

    assert(generationPosition != std::string::npos);
    assert(menuPosition != std::string::npos);
    const auto dashboardPosition = output.find("=== DASHBOARD ===");
    const auto balancePosition = output.find("Total balance: 150,000 VND");
    assert(dashboardPosition != std::string::npos);
    assert(balancePosition != std::string::npos);
    assert(generationPosition < dashboardPosition);
    assert(dashboardPosition < balancePosition);
    assert(balancePosition < menuPosition);
    assert(output.find("Monthly transactions generated successfully.") != std::string::npos);
    assert(output.find("ID: 1 | Name: Cash | Balance: 150000") != std::string::npos);
    assert(output.find("Application data saved successfully.") != std::string::npos);
}

void testStartupDuplicatePrevention(const fs::path& root) {
    const fs::path directory = root / "recurring_duplicate";
    createStartupRecurringData(directory, false);

    bool success = false;
    const std::string firstOutput = runPersistentCli("0\n", directory, success);

    assert(success);
    assert(firstOutput.find("Generated transactions: 1\n") != std::string::npos);

    for (int i = 0; i < 2; ++i) {
        const std::string output = runPersistentCli("4\n2\n0\n", directory, success);

        assert(success);
        assert(output.find("Generated transactions: 0\n") != std::string::npos);
        assert(output.find("No recurring transactions are due.") != std::string::npos);
        assert(output.find("ID: 1 | Name: Cash | Balance: 150000") != std::string::npos);
    }
}

void testStartupGenerationFailureAndRetry(const fs::path& root) {
    const fs::path directory = root / "recurring_retry";
    createStartupRecurringData(directory, true);

    bool success = false;

    // The expense fails, but the income still succeeds.
    const std::string partialOutput = runPersistentCli("4\n2\n0\n", directory, success);

    assert(success);
    assert(partialOutput.find("Generated transactions: 1\n") != std::string::npos);
    assert(partialOutput.find("Some recurring transactions could not be generated.") != std::string::npos);
    assert(partialOutput.find("ID: 1 | Name: Cash | Balance: 150000") != std::string::npos);
    assert(partialOutput.find("Application data saved successfully.") != std::string::npos);

    // The expense still fails at startup. Add income to fund the next retry.
    const std::string date = formatTestDate(Date());
    const std::string fundingOutput = runPersistentCli(
        "1\n1\n1\n1\n100000\n" + date + "\nAdditional income\n0\n",
        directory, success);

    assert(success);
    assert(fundingOutput.find("Generated transactions: 0\n") != std::string::npos);
    assert(fundingOutput.find("Some recurring transactions could not be generated.") != std::string::npos);
    assert(fundingOutput.find("Current wallet balance: 250000 VND") != std::string::npos);

    // Retry the failed expense without generating the salary again.
    const std::string retryOutput = runPersistentCli("4\n2\n0\n", directory, success);

    assert(success);
    assert(retryOutput.find("Generated transactions: 1\n") != std::string::npos);
    assert(retryOutput.find("Monthly transactions generated successfully.") != std::string::npos);
    assert(retryOutput.find("ID: 1 | Name: Cash | Balance: 50000") != std::string::npos);

    // Both generated occurrences must remain recorded after saving.
    const std::string finalOutput = runPersistentCli("4\n2\n0\n", directory, success);

    assert(success);
    assert(finalOutput.find("Generated transactions: 0\n") != std::string::npos);
    assert(finalOutput.find("No recurring transactions are due.") != std::string::npos);
    assert(finalOutput.find("ID: 1 | Name: Cash | Balance: 50000") != std::string::npos);
}

int main() {
    const fs::path root = createTestDirectory();

    std::cout << "===== CLI PERSISTENCE TESTS =====\n";

    testMultipleSessions(root);
    std::cout << "PASS: Persistence across multiple CLI sessions\n";

    testStartupLoadFailure(root);
    std::cout << "PASS: Reject failed startup load\n";

    testExitSaveFailure(root);
    std::cout << "PASS: Preserve data after failed exit save\n";

    testSaveOnEndOfInput(root);
    std::cout << "PASS: Save application data on EOF\n";

    testSaveOnNestedEndOfInput(root);
    std::cout << "PASS: Save application data on nested EOF\n";

    testAutomaticRecurringStartup(root);
    std::cout << "PASS: Automatic recurring generation at startup\n";

    testStartupDuplicatePrevention(root);
    std::cout << "PASS: Prevent recurring duplicates across startups\n";

    testStartupGenerationFailureAndRetry(root);
    std::cout << "PASS: Startup generation failure and retry\n";

    fs::remove_all(root);

    std::cout << "\nAll 8 CLI persistence test groups passed!\n";

    return 0;
}