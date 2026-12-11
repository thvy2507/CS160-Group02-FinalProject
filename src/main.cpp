
/**
 * @file main.cpp
 * @author TV1 (Vy)
 * @brief Entry point for Personal Finance Manager.
 */

#include "core/FinanceManager.h"

int main() {
    FinanceManager app;

    return app.runWithPersistence() ? 0 : 1;
}
