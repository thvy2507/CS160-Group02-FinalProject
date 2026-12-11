/**
 * @file test_cli.cpp
 * @author TV1 (Vy)
 * @brief Tests integrated CLI workflows and input validation.
 */

#include <iostream>
#include <sstream>
#include <string>

#include "core/FinanceManager.h"

// Test Helpers
std::string runCli(const std::string& input) {
    std::istringstream inputStream(input);
    std::ostringstream outputStream;

    std::streambuf* oldInput = std::cin.rdbuf(inputStream.rdbuf());
    std::streambuf* oldOutput = std::cout.rdbuf(outputStream.rdbuf());

    FinanceManager manager;
    manager.run();

    std::cin.rdbuf(oldInput);
    std::cout.rdbuf(oldOutput);

    return outputStream.str();
}

bool expectContains(const std::string& output,
                    const std::string& expected,
                    const std::string& testName) {
    if (output.find(expected) == std::string::npos) {
        std::cout << "FAIL: " << testName << "\n";
        std::cout << "Expected: " << expected << "\n";
        return false;
    }

    std::cout << "PASS: " << testName << "\n";
    return true;
}


bool expectNextMenu(const std::string& output,
                    const std::string& after,
                    const std::string& expectedMenu,
                    const std::string& testName) {
    const auto position = output.find(after);
    bool passed = false;

    if (position != std::string::npos) {
        const auto nextMenu = output.find("\n===", position + after.size());
        passed = nextMenu != std::string::npos &&
                 output.compare(nextMenu + 1, expectedMenu.size(), expectedMenu) == 0;
    }

    std::cout << (passed ? "PASS: " : "FAIL: ") << testName << "\n";
    return passed;
}

// Integration Tests
bool testCompleteWorkflow() {
    const std::string input =
        "4\n1\nCash\n1000000\n"
        "1\n5\n1\nSalary\n"
        "1\n1\n1\n1\n500000\n01/11/2026\nMonthly salary\n"
        "1\n2\n"
        "2\n5\n1\nFood\n"
        "2\n1\n1\n1\n200000\n20/11/2026\nFood expense\n"
        "2\n2\n"
        "2\n1\n1\n1\n2000000\n"
        "0\n"
        "3\n1\n01/11/2026\n30/11/2026\n"
        "3\n1\n20/11/2026\n20/11/2026\n"
        "3\n1\n01/12/2026\n31/12/2026\n"
        "3\n1\n30/11/2026\n01/11/2026\n"
        "0\n"
        "4\n2\n"
        "0\n";

    const std::string output = runCli(input);
    bool passed = true;

    passed &= expectContains(output, "Wallet added successfully.", "Create wallet");
    passed &= expectContains(output, "Income source added successfully.", "Create income source");
    passed &= expectContains(output, "Expense category added successfully.", "Create expense category");
    passed &= expectContains(output, "Income added successfully.", "Add income");
    passed &= expectContains(output, "Current wallet balance: 1500000 VND", "Balance after income");
    passed &= expectContains(output, "Expense added successfully.", "Add expense");
    passed &= expectContains(output, "Current wallet balance: 1300000 VND", "Balance after expense");

    passed &= expectContains(output, "===== INCOME LIST =====\nID: 1 | Income", "View income");
    passed &= expectContains(output, "===== EXPENSE LIST =====\nID: 2 | Expense", "View expense");

    passed &= expectContains(output, "Insufficient wallet balance.", "Reject excessive expense");

    passed &= expectContains(output,
        "Total Income: 500,000 VND\n"
        "Total Expense: 200,000 VND\n"
        "Net Balance: 300,000 VND",
        "Monthly summary");

    passed &= expectContains(output,
        "Total Income: 0 VND\n"
        "Total Expense: 200,000 VND\n"
        "Net Balance: -200,000 VND",
        "Single-day summary");

    passed &= expectContains(output,
        "Total Income: 0 VND\n"
        "Total Expense: 0 VND\n"
        "Net Balance: 0 VND",
        "Empty date range");

    passed &= expectContains(output, "Unable to calculate summary.", "Reject reversed date range");
    passed &= expectNextMenu(output, "Unable to calculate summary.",
        "=== STATISTICS ===", "Stay in Statistics after a reversed date range");

    passed &= expectContains(output, "ID: 1 | Name: Cash | Balance: 1300000", "Final wallet balance");

    passed &= expectContains(output, "Goodbye!", "Exit application");

    passed &= expectNextMenu(output, "Wallet added successfully.",
        "=== DASHBOARD ===", "Return after adding wallet");
    passed &= expectNextMenu(output, "Income source added successfully.",
        "=== DASHBOARD ===", "Return after adding income source");
    passed &= expectNextMenu(output, "Expense category added successfully.",
        "=== DASHBOARD ===", "Return after adding expense category");
    passed &= expectNextMenu(output, "Income added successfully.",
        "=== DASHBOARD ===", "Return after adding income");
    passed &= expectNextMenu(output, "Expense added successfully.",
        "=== DASHBOARD ===", "Return after adding expense");
    passed &= expectNextMenu(output, "Insufficient wallet balance.",
        "===== EXPENSE MANAGEMENT =====", "Stay in expense menu after failure");

    return passed;
}

bool testMissingMasterData() {
    const std::string input =
        "1\n1\n0\n"
        "2\n1\n0\n"
        "4\n1\nCash\n1000000\n"
        "1\n1\n0\n"
        "2\n1\n0\n"
        "0\n";

    const std::string output = runCli(input);
    bool passed = true;

    passed &= expectContains(output, "Please create a wallet first.", "Missing wallet");
    passed &= expectContains(output, "Please create an income source first.", "Missing income source");
    passed &= expectContains(output, "Please create an expense category first.", "Missing expense category");

    return passed;
}

bool testInvalidInput() {
    const std::string input =
        "abc\n999\n"
        "4\n1\n\nCash\nabc\n1000000\n"
        "1\n5\n1\nSalary\n"
        "1\n"
        "1\n999\n"
        "1\n1\n999\n"
        "1\n1\n1\n0\n"
        "1\n1\n1\n-50000\n"
        "1\n1\n1\n500000\n31/11/2026\n1 11 2026\n01/11/2026\n\n"
        "0\n";

    const std::string output = runCli(input);
    bool passed = true;

    passed &= expectContains(output, "Invalid input. Please enter an integer.", "Reject non-integer input");
    passed &= expectContains(output, "Invalid option. Please try again.", "Reject invalid menu option");
    passed &= expectContains(output, "Input cannot be empty.", "Reject empty name");
    passed &= expectContains(output, "Invalid amount. Please enter an integer.", "Reject invalid money input");

    passed &= expectContains(output, "Wallet not found.", "Reject invalid wallet ID");
    passed &= expectContains(output, "Income source not found.", "Reject invalid income source ID");

    passed &= expectContains(output, "Amount must be greater than zero.", "Reject non-positive amount");
    passed &= expectContains(output, "Invalid date.", "Reject invalid date");
    passed &= expectContains(output, "Invalid format. Please use DD/MM/YYYY.", "Reject invalid date format");

    passed &= expectContains(output, "Income added successfully.", "Recover after invalid input");
    passed &= expectContains(output, "Current wallet balance: 1500000 VND", "Balance preserved after invalid input");

    return passed;
}

bool testEmptyTransactions() {
    const std::string input =
        "1\n2\n"
        "2\n2\n"
        "0\n";

    const std::string output = runCli(input);
    bool passed = true;

    passed &= expectContains(output,
        "===== INCOME LIST =====\n"
        "No transactions found.",
        "Empty income list");

    passed &= expectContains(output,
        "===== EXPENSE LIST =====\n"
        "No transactions found.",
        "Empty expense list");

    return passed;
}

bool testEndOfInput() {
    const std::string output = runCli("4\n1\n");

    return expectContains(output, "Wallet name: ", "Handle end of input") &&
           output.find("=== DASHBOARD ===", output.find("Wallet name: ")) == std::string::npos;
}

bool testRecurringWorkflow() {
    const std::string input =
        "4\n1\nCash\n100000\n"
        "1\n5\n1\nSalary\n"
        "2\n5\n1\nRent\n"
        "5\n1\n1\n1\n1\n50000\n01/11/2026\n5\nSalary\n0\n"
        "5\n1\n2\n1\n1\n30000\n01/11/2026\n10\nRent\n0\n"
        "5\n5\n30/11/2026\n"
        "5\n3\n1\n1\n1\n70000\n01/11/2026\n15\nUpdated Salary\n0\n1\n"
        "5\n5\n30/11/2026\n"
        "5\n4\n2\n"
        "5\n5\n31/12/2026\n"
        "5\n2\n"
        "1\n2\n"
        "2\n2\n"
        "4\n2\n"
        "0\n";

    const std::string output = runCli(input);
    bool passed = true;

    passed &= expectContains(output,
        "Recurring transaction created successfully.",
        "Create recurring transaction");

    passed &= expectContains(output,
        "Generated transactions: 2\n"
        "Monthly transactions generated successfully.",
        "Generate recurring income and expense");

    passed &= expectContains(output,
        "Recurring transaction updated successfully.",
        "Edit generated schedule");

    passed &= expectContains(output,
        "Generated transactions: 0\n"
        "No recurring transactions are due.",
        "Prevent duplicate generation after editing");

    passed &= expectContains(output,
        "Recurring transaction deleted successfully.",
        "Delete generated schedule");

    passed &= expectContains(output,
        "Generated transactions: 1\n"
        "Monthly transactions generated successfully.",
        "Generate next monthly occurrence");

    passed &= expectContains(output,
        "ID: 1 | Income | Wallet: Cash | Source: Salary | "
        "70,000 VND | Updated Salary | Day 15 of each month | "
        "Start: 01/11/2026 | End: none | Last generated: 15/12/2026 | Active",
        "View updated recurring schedule");

    passed &= expectContains(output,
        "ID: 1 | Income | 05/11/2026 | Wallet: Cash | Source: Salary | 50,000 VND | Salary",
        "Preserve original generated income");

    passed &= expectContains(output,
        "ID: 2 | Expense | 10/11/2026 | Wallet: Cash | Category: Rent | 30,000 VND | Rent",
        "Preserve expense after deleting schedule");

    passed &= expectContains(output,
        "ID: 3 | Income | 15/12/2026 | Wallet: Cash | Source: Salary | 70,000 VND | Updated Salary",
        "Apply edited schedule to future occurrence");

    passed &= expectContains(output,
        "ID: 1 | Name: Cash | Balance: 190000",
        "Final balance after recurring workflow");

    passed &= expectNextMenu(output, "Recurring transaction created successfully.",
        "=== DASHBOARD ===", "Return after creating schedule");
    passed &= expectNextMenu(output, "Monthly transactions generated successfully.",
        "=== DASHBOARD ===", "Return after generation");
    passed &= expectNextMenu(output, "Recurring transaction updated successfully.",
        "=== DASHBOARD ===", "Return after editing schedule");
    passed &= expectNextMenu(output, "Recurring transaction deleted successfully.",
        "=== DASHBOARD ===", "Return after deleting schedule");

    return passed;
}

bool testRecurringPartialFailure() {
    const std::string input =
        "4\n1\nCash\n10000\n"
        "1\n5\n1\nSalary\n"
        "2\n5\n1\nRent\n"
        "5\n1\n2\n1\n1\n30000\n01/11/2026\n5\nRent\n0\n"
        "5\n1\n1\n1\n1\n50000\n01/11/2026\n10\nSalary\n0\n"
        "5\n5\n30/11/2026\n"
        "5\n30/11/2026\n"
        "5\n5\n30/11/2026\n"
        "4\n2\n"
        "0\n";

    const std::string output = runCli(input);
    bool passed = true;

    passed &= expectContains(output,
        "Generated transactions: 1\n"
        "Some recurring transactions could not be generated.",
        "Report partial generation failure");

    passed &= expectContains(output,
        "Generated transactions: 1\n"
        "Monthly transactions generated successfully.",
        "Retry failed recurring expense");

    passed &= expectContains(output,
        "Generated transactions: 0\n"
        "No recurring transactions are due.",
        "Prevent duplicates after retry");

    passed &= expectContains(output,
        "ID: 1 | Name: Cash | Balance: 30000",
        "Final balance after retry");

    passed &= expectNextMenu(output, "Some recurring transactions could not be generated.",
        "===== RECURRING TRANSACTIONS =====", "Stay in recurring menu after partial failure");
    passed &= expectNextMenu(output, "No recurring transactions are due.",
        "=== DASHBOARD ===", "Return after successful no-op generation");

    return passed;
}

bool testRecurringInvalidInput() {
    const std::string input =
        "5\n1\n0\n"
        "4\n1\nCash\n100000\n"
        "5\n1\n1\n0\n"
        "1\n5\n1\nSalary\n"
        "5\n"
        "1\n9\n"
        "1\n1\n999\n"
        "1\n1\n1\n999\n"
        "1\n1\n1\n1\n-1000\n"
        "1\n1\n1\n1\n50000\n01/11/2026\n32\n"
        "1\n1\n1\n1\n50000\n01/11/2026\n5\nSalary\n9\n"
        "1\n1\n1\n1\n50000\n01/11/2026\n5\nSalary\n1\n31/10/2026\n"
        "2\n"
        "4\n2\n"
        "0\n";

    const std::string output = runCli(input);
    bool passed = true;

    passed &= expectContains(output, "Please create a wallet first.", "Reject recurring creation without wallet");

    passed &= expectContains(output, "Please create an income source first.", "Reject recurring creation without source");

    passed &= expectContains(output, "Invalid transaction type.", "Reject invalid recurring type");

    passed &= expectContains(output, "Wallet not found.", "Reject invalid recurring wallet");

    passed &= expectContains(output, "Income source not found.", "Reject invalid recurring source");

    passed &= expectContains(output, "Amount must be greater than zero.", "Reject invalid recurring amount");

    passed &= expectContains(output, "Invalid day of month.", "Reject invalid monthly day");

    passed &= expectContains(output, "Invalid option.", "Reject invalid end date option");

    passed &= expectContains(output, "End date cannot be before start date.", "Reject reversed recurring dates");

    passed &= expectContains(output, "No recurring transactions.", "Invalid inputs create no schedules");

    passed &= expectContains(output, "ID: 1 | Name: Cash | Balance: 100000", "Balance preserved after invalid recurring input");

    return passed;
}

bool testRecurringEndOfInput() {
    const std::string input =
        "4\n1\nCash\n100000\n"
        "1\n5\n1\nSalary\n"
        "5\n1\n1\n1\n1\n";

    const std::string output = runCli(input);

    return expectContains(output, "Amount (VND): ", "Handle end of input during recurring creation") &&
           output.find("=== DASHBOARD ===", output.find("Amount (VND): ")) == std::string::npos;
}

bool testTransactionEditDeleteWorkflow() {
    const std::string input =
        "4\n1\nCash\n100000\n"
        "1\n5\n1\nSalary\n"
        "1\n1\n1\n1\n50000\n01/11/2026\nSalary\n"
        "1\n3\n1\n1\n1\n80000\n02/11/2026\nUpdated Salary\n"
        "1\n2\n"
        "4\n2\n"
        "2\n5\n1\nFood\n"
        "2\n1\n1\n1\n30000\n03/11/2026\nFood\n"
        "2\n3\n2\n1\n1\n40000\n04/11/2026\nUpdated Food\n"
        "2\n2\n"
        "4\n2\n"
        "1\n4\n1\n1\n"
        "1\n2\n"
        "4\n2\n"
        "2\n4\n2\n1\n"
        "2\n2\n"
        "4\n2\n"
        "0\n";

    const std::string output = runCli(input);
    bool passed = true;

    passed &= expectContains(output, "Transaction updated successfully.", "Update transaction");

    passed &= expectContains(output,
                             "ID: 1 | Income | 02/11/2026 | Wallet: Cash | Source: Salary | 80,000 VND | Updated Salary",
                             "View updated income");

    passed &= expectContains(output,
                             "ID: 1 | Name: Cash | Balance: 180000",
                             "Balance after editing income");

    passed &= expectContains(output,
                             "ID: 2 | Expense | 04/11/2026 | Wallet: Cash | Category: Food | 40,000 VND | Updated Food",
                             "View updated expense");

    passed &= expectContains(output,
                             "ID: 1 | Name: Cash | Balance: 140000",
                             "Balance after editing expense");

    passed &= expectContains(output, "Transaction deleted successfully.", "Delete transaction");

    passed &= expectContains(output,
                             "===== INCOME LIST =====\n"
                             "No transactions found.",
                             "Income removed successfully");

    passed &= expectContains(output,
                             "ID: 1 | Name: Cash | Balance: 60000",
                             "Balance after deleting income");

    passed &= expectContains(output,
                             "===== EXPENSE LIST =====\n"
                             "No transactions found.",
                             "Expense removed successfully");

    passed &= expectContains(output,
                             "ID: 1 | Name: Cash | Balance: 100000",
                             "Restore original wallet balance");

    passed &= expectNextMenu(output, "Transaction updated successfully.",
        "=== DASHBOARD ===", "Return after transaction update");
    passed &= expectNextMenu(output, "Transaction deleted successfully.",
        "=== DASHBOARD ===", "Return after transaction deletion");

    return passed;
}

bool testTransactionEditDeleteInvalidInput() {
    const std::string input =
        "1\n3\n4\n0\n"
        "4\n1\nCash\n100000\n"
        "1\n5\n1\nSalary\n"
        "1\n1\n1\n1\n50000\n01/11/2026\nSalary\n"
        "2\n5\n1\nFood\n"
        "2\n1\n1\n1\n30000\n02/11/2026\nFood\n"
        "1\n"
        "3\n999\n"
        "3\n2\n"
        "4\n2\n"
        "3\n1\n1\n1\n-5000\n"
        "4\n1\n0\n"
        "4\n1\n9\n"
        "2\n"
        "2\n2\n"
        "4\n2\n"
        "0\n";

    const std::string output = runCli(input);
    bool passed = true;

    passed &= expectContains(output, "No transactions found.", "Reject operations on empty transaction list");
    passed &= expectContains(output, "Transaction not found.", "Reject invalid transaction ID or type");
    passed &= expectContains(output, "Amount must be greater than zero.", "Reject invalid updated amount");
    passed &= expectContains(output, "Deletion cancelled.", "Cancel transaction deletion");
    passed &= expectContains(output, "Invalid option.", "Reject invalid deletion confirmation");

    passed &= expectContains(output,
                             "ID: 1 | Income | 01/11/2026 | Wallet: Cash | Source: Salary | 50,000 VND | Salary",
                             "Preserve original income");

    passed &= expectContains(output,
                             "ID: 2 | Expense | 02/11/2026 | Wallet: Cash | Category: Food | 30,000 VND | Food",
                             "Preserve original expense");

    passed &= expectContains(output,
                             "ID: 1 | Name: Cash | Balance: 120000",
                             "Preserve balance after invalid operations");

    passed &= expectNextMenu(output, "Deletion cancelled.",
        "===== INCOME MANAGEMENT =====", "Stay in income menu after cancellation");

    return passed;
}

bool testTransactionEditDeleteInsufficientBalance() {
    const std::string input =
        "4\n1\nCash\n100000\n"
        "1\n5\n1\nSalary\n"
        "1\n1\n1\n1\n50000\n01/11/2026\nSalary\n"
        "2\n5\n1\nFood\n"
        "2\n1\n1\n1\n120000\n02/11/2026\nFood\n"
        "2\n3\n2\n1\n1\n160000\n02/11/2026\nUpdated Food\n"
        "2\n"
        "1\n4\n1\n1\n2\n"
        "4\n2\n"
        "0\n";

    const std::string output = runCli(input);
    bool passed = true;

    passed &= expectContains(output, "Unable to update transaction.", "Reject unaffordable expense update");
    passed &= expectContains(output, "Unable to delete transaction.", "Reject income deletion with insufficient balance");

    passed &= expectContains(output,
                             "ID: 2 | Expense | 02/11/2026 | Wallet: Cash | Category: Food | 120,000 VND | Food",
                             "Preserve expense after failed update");

    passed &= expectContains(output,
                             "ID: 1 | Income | 01/11/2026 | Wallet: Cash | Source: Salary | 50,000 VND | Salary",
                             "Preserve income after failed deletion");

    passed &= expectContains(output,
                             "ID: 1 | Name: Cash | Balance: 30000",
                             "Preserve balance after failed operations");

    return passed;
}

bool testDashboardIntegration() {
    const std::string input =
        "4\n1\nCash\n100000\n"
        "4\n1\nBank\n200000\n"
        "0\n";

    const std::string output = runCli(input);
    bool passed = true;

    passed &= expectContains(output,
        "=== DASHBOARD ===\n"
        "Total balance: 0 VND\n"
        "No wallets available.",
        "Display empty dashboard");

    passed &= expectContains(output,
        "Total balance: 100,000 VND",
        "Refresh dashboard after creating first wallet");

    passed &= expectContains(output,
        "Total balance: 300,000 VND",
        "Display total wallet balance");

    passed &= expectContains(output,
        "100,000 VND | Cash",
        "Display cash wallet");

    passed &= expectContains(output,
        "200,000 VND | Bank",
        "Display bank wallet");

    return passed;
}

bool testStatisticsIntegration() {
    const std::string input =
        "4\n1\nCash\n100000\n"
        "1\n5\n1\nSalary\n"
        "2\n5\n1\nFood\n"
        "1\n1\n1\n1\n50000\n01/11/2026\nSalary\n"
        "2\n1\n1\n1\n20000\n02/11/2026\nFood\n"
        "3\n1\n01/11/2026\n30/11/2026\n"
        "3\n2\n1\n01/11/2026\n30/11/2026\n"
        "3\n3\n2026\n"
        "3\n4\n2026\n"
        "3\n5\n2026\n"
        "0\n";

    const std::string output = runCli(input);
    bool passed = true;

    passed &= expectContains(output,
        "Year: 2026\n"
        "Total Income: 50,000 VND\n"
        "Total Expense: 20,000 VND\n"
        "Net Balance: 30,000 VND",
        "Access annual overview from main menu");

    passed &= expectContains(output, "Salary (ID 1): 50,000 VND", "Access income breakdown from main menu");
    passed &= expectContains(output, "Food (ID 1): 20,000 VND", "Access expense breakdown from main menu");
    passed &= expectNextMenu(output, "=== DATE-RANGE SUMMARY ===",
        "=== DASHBOARD ===", "Return to Dashboard after date-range report");
    passed &= expectNextMenu(output, "=== WALLET SUMMARY ===",
        "=== DASHBOARD ===", "Return to Dashboard after wallet report");
    passed &= expectNextMenu(output, "=== ANNUAL OVERVIEW ===",
        "=== DASHBOARD ===", "Return to Dashboard after annual overview");
    passed &= expectNextMenu(output, "=== INCOME BY SOURCE ===",
        "=== DASHBOARD ===", "Return to Dashboard after income breakdown");
    passed &= expectNextMenu(output, "=== EXPENSES BY CATEGORY ===",
        "=== DASHBOARD ===", "Return to Dashboard after expense breakdown");
    const auto reportPosition = output.find("Food (ID 1): 20,000 VND");
    passed &= expectContains(
        reportPosition == std::string::npos ? std::string() : output.substr(reportPosition),
        "Total balance: 130,000 VND", "Dashboard balance after viewing reports");

    return passed;
}


bool testMasterDataNavigation() {
    const std::string input =
        "4\n1\nCash\n-1\n"              // Failure: stay in wallet menu.
        "1\nCash\n0\n"                 // Success: dashboard.
        "4\n3\n999\n"                 // Failure: stay in wallet menu.
        "3\n1\nBank\n"                // Success: dashboard.
        "4\n2\n"                      // View: dashboard.
        "4\n4\n1\n"                   // Delete: dashboard.
        "1\n5\n0\n0\n"                // Back to income, then dashboard.
        "1\n5\n1\nSalary\n"
        "1\n5\n3\n999\n"              // Failure: stay in source menu.
        "3\n1\nBonus\n"
        "1\n5\n2\n"
        "1\n5\n4\n1\n"
        "2\n5\n0\n0\n"                // Back to expense, then dashboard.
        "2\n5\n1\nFood\n"
        "2\n5\n3\n999\n"              // Failure: stay in category menu.
        "3\n1\nRent\n"
        "2\n5\n2\n"
        "2\n5\n4\n1\n"
        "0\n";

    const std::string output = runCli(input);
    bool passed = true;

    passed &= expectNextMenu(output, "Initial balance cannot be negative.",
        "===== WALLET MANAGEMENT =====", "Stay in wallet menu after invalid balance");
    passed &= expectNextMenu(output, "Wallet not found.",
        "===== WALLET MANAGEMENT =====", "Stay in wallet menu after invalid ID");
    passed &= expectNextMenu(output, "Wallet updated successfully.",
        "=== DASHBOARD ===", "Return after editing wallet");
    passed &= expectNextMenu(output, "Wallet deleted successfully.",
        "=== DASHBOARD ===", "Return after deleting wallet");
    passed &= expectNextMenu(output, "Income source not found.",
        "===== INCOME SOURCE MANAGEMENT =====", "Stay in source menu after invalid ID");
    passed &= expectNextMenu(output, "Income source updated successfully.",
        "=== DASHBOARD ===", "Return after editing income source");
    passed &= expectNextMenu(output, "Income source deleted successfully.",
        "=== DASHBOARD ===", "Return after deleting income source");
    passed &= expectNextMenu(output, "Expense category not found.",
        "===== EXPENSE CATEGORY MANAGEMENT =====", "Stay in category menu after invalid ID");
    passed &= expectNextMenu(output, "Expense category updated successfully.",
        "=== DASHBOARD ===", "Return after editing expense category");
    passed &= expectNextMenu(output, "Expense category deleted successfully.",
        "=== DASHBOARD ===", "Return after deleting expense category");
    passed &= expectContains(output, "Goodbye!", "Exit after master data navigation");

    const std::string backOutput = runCli("1\n5\n0\n0\n2\n5\n0\n0\n0\n");
    passed &= expectNextMenu(backOutput, "===== INCOME SOURCE MANAGEMENT =====",
        "===== INCOME MANAGEMENT =====", "Back from source to income menu");
    passed &= expectNextMenu(backOutput, "===== EXPENSE CATEGORY MANAGEMENT =====",
        "===== EXPENSE MANAGEMENT =====", "Back from category to expense menu");

    return passed;
}

bool testValidationEdgeCases() {
    const std::string input =
        "99999999999999999999\n"
        "4\n1\nCash\n9223372036854775808\n100000\n"
        "1\n5\n1\nSalary\n"
        "1\n5\n3\n999\n2\n"
        "2\n5\n1\nFood\n"
        "2\n5\n3\n999\n2\n"
        "4\n1\nBank\n-1000\n"
        "1\nBank\n200000\n"
        "4\n3\n999\n2\n"
        "0\n";

    const std::string output = runCli(input);
    bool passed = true;

    passed &= expectContains(output,
        "Invalid input. Please enter an integer.",
        "Reject integer overflow");

    passed &= expectContains(output,
        "Invalid amount. Please enter an integer.",
        "Reject money overflow");

    passed &= expectNextMenu(output,
        "Income source not found.",
        "===== INCOME SOURCE MANAGEMENT =====",
        "Stay in source menu after invalid ID");

    passed &= expectNextMenu(output,
        "Expense category not found.",
        "===== EXPENSE CATEGORY MANAGEMENT =====",
        "Stay in category menu after invalid ID");

    passed &= expectNextMenu(output,
        "Initial balance cannot be negative.",
        "===== WALLET MANAGEMENT =====",
        "Stay in wallet menu after negative balance");

    passed &= expectNextMenu(output,
        "Wallet not found.",
        "===== WALLET MANAGEMENT =====",
        "Stay in wallet menu after invalid ID");

    passed &= expectContains(output,
        "100,000 VND | Cash",
        "Preserve cash balance");

    passed &= expectContains(output,
        "200,000 VND | Bank",
        "Create wallet after failed operation");

    passed &= expectContains(output,
        "Total balance: 300,000 VND",
        "Preserve total balance");

    passed &= expectContains(output,
        "Goodbye!",
        "Exit after validation recovery");

    return passed;
}

int main() {
    std::cout << "===== CLI INTEGRATION TESTS =====\n";

    bool passed = true;

    std::cout << "\n--- Complete Workflow ---\n";
    passed &= testCompleteWorkflow();

    std::cout << "\n--- Missing Master Data ---\n";
    passed &= testMissingMasterData();

    std::cout << "\n--- Input Validation ---\n";
    passed &= testInvalidInput();

    std::cout << "\n--- Empty Transactions ---\n";
    passed &= testEmptyTransactions();

    std::cout << "\n--- End of Input ---\n";
    passed &= testEndOfInput();

    std::cout << "\n--- Recurring Workflow ---\n";
    passed &= testRecurringWorkflow();

    std::cout << "\n--- Recurring Partial Failure ---\n";
    passed &= testRecurringPartialFailure();

    std::cout << "\n--- Recurring Input Validation ---\n";
    passed &= testRecurringInvalidInput();

    std::cout << "\n--- Recurring End of Input ---\n";
    passed &= testRecurringEndOfInput();

    std::cout << "\n--- Transaction Edit/Delete Workflow ---\n";
    passed &= testTransactionEditDeleteWorkflow();

    std::cout << "\n--- Transaction Edit/Delete Invalid Input ---\n";
    passed &= testTransactionEditDeleteInvalidInput();

    std::cout << "\n--- Transaction Edit/Delete Insufficient Balance ---\n";
    passed &= testTransactionEditDeleteInsufficientBalance();

    std::cout << "\n--- Dashboard Integration ---\n";
    passed &= testDashboardIntegration();

    std::cout << "\n--- Statistics Integration ---\n";
    passed &= testStatisticsIntegration();

    std::cout << "\n--- Master Data Navigation ---\n";
    passed &= testMasterDataNavigation();

    std::cout << "\n--- Validation Edge Cases ---\n";
    passed &= testValidationEdgeCases();

    if (!passed) {
        std::cout << "\nSome CLI integration tests failed.\n";
        return 1;
    }

    std::cout << "\nAll CLI integration tests passed!\n";

    return 0;
}