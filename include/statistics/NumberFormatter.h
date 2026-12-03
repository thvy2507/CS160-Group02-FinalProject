/**
 * @file NumberFormatter.h
 * @author TV4
 * @brief Declares financial number formatting utilities.
 */

#pragma once

#include <string>

class NumberFormatter {
public:
    // Formatting Operations
    static bool formatMoney(long long amount, std::string& output);
};
