/**
 * @file NumberFormatter.cpp
 * @author TV4
 * @brief Formats whole VND amounts for display.
 */

#include "statistics/NumberFormatter.h"

// Formatting Operations
bool NumberFormatter::formatMoney(long long amount, std::string& output) {
    constexpr std::string::size_type DIGITS_PER_GROUP = 3;
    std::string formatted = std::to_string(amount);
    const std::string::size_type firstDigit = amount < 0 ? 1 : 0;

    std::string::size_type position = formatted.size();
    while (position - firstDigit > DIGITS_PER_GROUP) {
        position -= DIGITS_PER_GROUP;
        formatted.insert(position, 1, ',');
    }

    formatted += " VND";
    output.swap(formatted);
    return true;
}
