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
    const std::string firstOutput = runPersistentCli("4\n1\nCash\n100000\n0\n"
                                                     "1\n5\n1\nSalary\n0\n"
                                                     "1\n1\n1\n50000\n01/11/2026\nSalary\n0\n"
                                                     "0\n",
                                                     directory, success);

    assert(success);
    assert(firstOutput.find("No saved data found.") != std::string::npos);
    assert(firstOutput.find("Application data saved successfully.") != std::string::npos);
    assert(fs::is_directory(directory / "current"));

    // Session 2: Restore and modify the saved data.
    const std::string secondOutput = runPersistentCli("4\n2\n0\n"
                                                      "1\n2\n"
                                                      "1\n1\n1\n20000\n02/11/2026\nBonus\n0\n"
                                                      "0\n",
                                                      directory, success);

    assert(success);
    assert(secondOutput.find("Application data loaded successfully.") != std::string::npos);
    assert(secondOutput.find("Balance: 150000") != std::string::npos);
    assert(secondOutput.find("Current wallet balance: 170000 VND") != std::string::npos);

    // Session 3: Verify the latest saved dataset.
    const std::string thirdOutput = runPersistentCli("4\n2\n0\n"
                                                     "1\n2\n0\n"
                                                     "0\n",
                                                     directory, success);

    assert(success);
    assert(thirdOutput.find("Balance: 170000") != std::string::npos);
    assert(thirdOutput.find("ID: 1 | Income | 1/11/2026") != std::string::npos);
    assert(thirdOutput.find("ID: 2 | Income | 2/11/2026") != std::string::npos);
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

    runPersistentCli("4\n1\nCash\n100000\n0\n"
                     "0\n",
                     directory, success);

    assert(success);

    // Block snapshot replacement.
    assert(fs::create_directory(directory / "staging"));

    const std::string output = runPersistentCli("4\n1\nBank\n50000\n0\n"
                                                "0\n",
                                                directory, success);

    assert(!success);

    assert(output.find("Application data loaded successfully.") != std::string::npos);
    assert(output.find("Unable to save application data.") != std::string::npos);
    assert(fs::is_directory(directory / "staging"));

    // Remove the obstruction and verify the original snapshot.
    assert(fs::remove(directory / "staging"));

    const std::string restoredOutput = runPersistentCli("4\n2\n0\n"
                                                        "0\n",
                                                        directory, success);

    assert(success);

    assert(restoredOutput.find("ID: 1 | Name: Cash | Balance: 100000") != std::string::npos);
    assert(restoredOutput.find("Name: Bank") == std::string::npos);
}

void testSaveOnEndOfInput(const fs::path& root) {
    const fs::path directory = root / "end_of_input";

    bool success = false;

    // No explicit exit option.
    const std::string output = runPersistentCli("4\n1\nCash\n100000\n0\n", directory, success);

    assert(success);

    assert(output.find("Application data saved successfully.") != std::string::npos);

    const std::string restoredOutput = runPersistentCli("4\n2\n0\n"
                                                        "0\n",
                                                        directory, success);

    assert(success);

    assert(restoredOutput.find("ID: 1 | Name: Cash | Balance: 100000") != std::string::npos);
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

    fs::remove_all(root);

    std::cout << "\nAll 4 CLI persistence test groups passed!\n";

    return 0;
}
