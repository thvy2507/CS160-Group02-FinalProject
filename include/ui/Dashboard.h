/**
 * @file Dashboard.h
 * @author TV4
 * @brief Provides a read-only display of active wallet balances.
 */

#pragma once

class Wallet;
template <typename T> class DynamicArray;

class Dashboard {
public:
    // Returns false if the total is out of range or output fails.
    bool show(const DynamicArray<Wallet>& wallets) const;
    void showPreview() const;
};
