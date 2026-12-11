/**
 * @file test_dashboard.cpp
 * @author TV4
 * @brief Tests VND formatting and the read-only wallet dashboard.
 */

#include <iostream>
#include <limits>
#include <sstream>
#include <string>

#include "core/DynamicArray.h"
#include "models/Wallet.h"
#include "statistics/NumberFormatter.h"
#include "ui/Dashboard.h"

namespace {

bool check(bool passed, const char* name) {
    std::cout << (passed ? "PASS: " : "FAIL: ") << name << '\n';
    return passed;
}

bool formatsAs(long long amount, const char* expected) {
    std::string output;
    return NumberFormatter::formatMoney(amount, output) && output == expected;
}

bool captureDashboard(const DynamicArray<Wallet>& wallets, std::string& output) {
    std::ostringstream captured;
    auto* original = std::cout.rdbuf(captured.rdbuf());
    const bool success = Dashboard{}.show(wallets);
    std::cout.rdbuf(original);
    output = captured.str();
    return success;
}

bool testFormatting() {
    bool passed = check(formatsAs(1234567, "1,234,567 VND")
                        && formatsAs(-2345678, "-2,345,678 VND")
                        && formatsAs(0, "0 VND"),
                        "Format positive, negative and zero amounts");
    passed &= check(formatsAs(std::numeric_limits<long long>::max(), "9,223,372,036,854,775,807 VND")
                     && formatsAs(std::numeric_limits<long long>::min(), "-9,223,372,036,854,775,808 VND"),
                     "Format both signed limits");
    return passed;
}

bool testDashboard() {
    DynamicArray<Wallet> wallets;
    std::string output;
    bool passed = check(captureDashboard(wallets, output)
                        && output.find("Total balance: 0 VND") != std::string::npos
                        && output.find("No wallets available.") != std::string::npos,
                        "Show a zero total for an empty wallet list");

    wallets.add(Wallet(1, "Archived", 99000, 99000, true));
    passed &= check(captureDashboard(wallets, output)
                     && output.find("Total balance: 0 VND") != std::string::npos
                     && output.find("No wallets available.") != std::string::npos
                     && output.find("Archived") == std::string::npos,
                     "Show a zero total when every wallet is deleted");

    const std::string bankName = "Bank savings for monthly bills and emergencies";
    wallets.add(Wallet(2, "Cash", 500000, 740000));
    wallets.add(Wallet(3, bankName, 1000000, 2500000));
    wallets.add(Wallet(4, "Adjustments", 0, -500));
    passed &= check(captureDashboard(wallets, output)
                     && output.find("Total balance: 3,239,500 VND") != std::string::npos
                     && output.find("740,000 VND | Cash") != std::string::npos
                     && output.find("2,500,000 VND | " + bankName) != std::string::npos
                     && output.find("-500 VND | Adjustments") != std::string::npos
                     && output.find("Archived") == std::string::npos
                     && wallets[1].getBalance() == 740000 && wallets[3].getBalance() == -500,
                     "Use current active balances and show full names");
    return passed;
}

bool testOverflow() {
    DynamicArray<Wallet> wallets;
    wallets.add(Wallet(1, "Limit", 0, std::numeric_limits<Money>::max()));
    wallets.add(Wallet(2, "Extra", 0, 1));
    std::string output;
    bool passed = check(!captureDashboard(wallets, output) && output.empty(),
                        "Reject total balance overflow before displaying a report");

    wallets[0].setBalance(std::numeric_limits<Money>::min());
    wallets[1].setBalance(-1);
    passed &= check(!captureDashboard(wallets, output) && output.empty(),
                     "Reject total balance underflow before displaying a report");
    return passed;
}

} // namespace

int main() {
    const bool formattingPassed = testFormatting();
    const bool dashboardPassed = testDashboard();
    const bool overflowPassed = testOverflow();
    return formattingPassed && dashboardPassed && overflowPassed ? 0 : 1;
}
