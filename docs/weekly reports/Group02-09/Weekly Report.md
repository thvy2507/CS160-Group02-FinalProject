# Weekly Report — Week 09

### General Information

- **Group ID**: Group02
- **Project Name**: Personal Finance Manager
- **Course:** CS160-26A01
- **Date Range:** 28/11/2026 – 04/12/2026
- **GitHub Repository:** https://github.com/thvy2507/CS160-Group02-FinalProject

---

## Team Members

| Member | Name               | Responsibility                   |
| ------ | ------------------ | -------------------------------- |
| TV1    | Trần Hồng Vy       | Team Leader / Core & Integration |
| TV2    | Lê Thiện Khôi      | Master Data & Wallets            |
| TV3    | Dương Thị Nhã Uyên | Transactions & Recurring         |
| TV4    | Trần Nhật Tân      | Statistics & Dashboard           |

---

## Tasks Completed This Week

> This reporting period focused on **Sprint 4 — Full Statistics & Dashboard**, together with application-wide binary persistence and transaction editing/deletion. The completed modules were integrated, tested, and merged into `main`. The remaining Master Data improvements were deferred to Sprint 5.

### 1. Core Development & Integration — TV1

- Updated the shared binary format to Version 2 with a 20-byte header and persistent next IDs.
- Implemented shared random-access BinaryIO utilities using `seekg()` and `seekp()` and updated the persistence contracts.
- Introduced `ApplicationData` to centralise manager ownership and implemented `PersistenceManager` for application-wide save/load and staged snapshot replacement.
- Integrated automatic loading at startup and saving on exit or EOF, including first-run and failure handling.
- Integrated income and expense editing/deletion, Dashboard, and the complete Statistics menu into `FinanceManager`.
- Reviewed team Pull Requests and resolved interface, validation, and coding convention issues.
- Implemented the minimum Master Data APIs required for integration: three historical lookup methods and atomic wallet balance changes. Aligned Transaction and Statistics implementations with these APIs.
- Updated CMake, persistence documentation, and automated tests. Extended CLI integration coverage from 60 to 92 checks.
- Completed full regression testing on macOS with AddressSanitizer and UndefinedBehaviorSanitizer.
- Integrated the shared contracts and completed modules through [PR #35](https://github.com/thvy2507/CS160-Group02-FinalProject/pull/35) and [PR #39](https://github.com/thvy2507/CS160-Group02-FinalProject/pull/39).

### 2. Master Data & Wallet Management — TV2

- Developed a proposed implementation for random-access Rename/Delete operations and Name Pool updates.
- Worked on wallet balance overflow and underflow protection and coding convention improvements.
- Prepared a standalone Sprint 4 test program and reported local compilation and testing using MSYS2/MinGW.
- Submitted the changes through [PR #37](https://github.com/thvy2507/CS160-Group02-FinalProject/pull/37).
- The proposed implementation remained incompatible with the shared BinaryIO, DynamicArray, and manager contracts. PR #37 was therefore not merged.
- TV1 supplied only the historical lookup and atomic balance APIs necessary to unblock integration. Remaining Master Data improvements and their verification are deferred to Sprint 5.

### 3. Recurring Transactions — TV3

- Implemented binary save/load for `TransactionManager` and `RecurringTransactionManager` using fixed-size records and Description Pools.
- Preserved transaction IDs, next-ID state, recurring schedule data, and last-generated dates across sessions.
- Implemented transaction editing and deletion with wallet balance adjustment and failure handling.
- Added tests for persistence round-trips, corrupted files, historical references, ID restoration, invalid edits, and insufficient balances.
- Verified cross-session recurring duplicate prevention and missed-month generation through automated tests.
- Integrated [PR #38](https://github.com/thvy2507/CS160-Group02-FinalProject/pull/38) through PR #39, with atomic balance updates, shared historical lookups, and additional regression coverage completed by TV1.

### 4. Wallet-Based Statistics — TV4

- Implemented Annual Overview for selected years, Income by Source, and Expenses by Category.
- Implemented the Dashboard to display active wallet balances and total balance with consistent VND formatting.
- Integrated the new reports into `StatisticsMenu` and maintained read-only access to financial data.
- Prepared annual, breakdown, and Dashboard tests covering financial totals, invalid inputs, and overflow.
- Reported build and report verification on Windows.
- Integrated the module through [PR #36](https://github.com/thvy2507/CS160-Group02-FinalProject/pull/36), with interface standardisation, historical lookup integration, and additional CLI tests completed by TV1.

### 5. Shared Architecture & Integration

- Retained the shared DynamicArray, Date, signed 64-bit VND, and explicit binary field encoding conventions.
- Standardised the Version 2 record headers, persistent next IDs, and historical reference lookup contracts.
- Restored wallet balances without replaying existing transactions and preserved recurring generation state.
- Used atomic wallet balance changes for transaction editing and deletion to avoid invalid intermediate updates.
- Integrated the completed Sprint 4 modules into `main` through PRs #35, #36, #38, and #39. PR #37 remains open.
- Recorded 46 development-related commits reachable from `main` during Week 09, bringing the cumulative total to 134 commits.

### 6. Testing & Verification

The integrated application passed all 18 regression test suites on macOS with AddressSanitizer and UndefinedBehaviorSanitizer enabled before the final integration PR was merged. The final CMake build also passed.

| Test Suite                                  | Result                |
| ------------------------------------------- | --------------------- |
| CMake Application Build                     | PASS                  |
| Core Tests                                  | PASS                  |
| Binary I/O Tests                            | PASS                  |
| Master Data Tests                           | PASS                  |
| Master Data Persistence Tests               | PASS                  |
| Master Data Integration Tests               | 7/7 PASS              |
| Transaction Tests                           | PASS                  |
| Transaction Edit/Delete Tests               | 13/13 PASS            |
| Recurring Transaction Tests                 | PASS                  |
| Transaction & Recurring Persistence Tests   | 11/11 PASS            |
| Statistics Tests                            | PASS                  |
| Wallet Statistics Tests                     | PASS                  |
| Annual Statistics Tests                     | PASS                  |
| Breakdown Statistics Tests                  | PASS                  |
| Dashboard Tests                             | PASS                  |
| Statistics CLI Tests                        | 2/2 PASS              |
| CLI Integration Tests                       | 92/92 PASS            |
| Application Persistence Tests               | 7/7 PASS              |
| CLI Persistence Tests                       | 4/4 PASS              |
| **Full Regression (excluding CMake build)** | **18/18 suites PASS** |

### 7. Sprint 4 Demo Checkpoint

The automated integration and persistence tests verified:

- Application data restoration across multiple sessions and preservation of the original snapshot after failed saves.
- Transaction editing/deletion, atomic wallet balance adjustments, and rejection of invalid operations.
- Recurring transaction persistence and duplicate prevention after reload.
- Annual Overview, Income/Expense Breakdown, and Dashboard calculations.

**Statistics and persistence test scenario:**

| Financial Item         | Expected Result | Automated CLI Test |
| ---------------------- | --------------- | ------------------ |
| Initial Wallet Balance | 100,000 VND     | 100,000 VND        |
| Total Income (Salary)  | 50,000 VND      | 50,000 VND         |
| Total Expense (Food)   | 20,000 VND      | 20,000 VND         |
| Net Balance            | 30,000 VND      | 30,000 VND         |
| Final Wallet Balance   | 130,000 VND     | 130,000 VND        |

A separate executable smoke test confirmed that the Dashboard displayed 130,000 VND after restarting the application and that saving on exit succeeded. All ten binary dataset files were generated. The individual annual and breakdown report outputs after restart were not retained in the supplied evidence.

**Implementation Status:** Application-wide binary persistence, transaction editing/deletion, recurring persistence, full Statistics reports, and Dashboard integration are implemented and merged into `main` (merge commit `5604ef5`). Remaining Master Data random-access updates and broader wallet balance hardening are deferred to Sprint 5. Formal Friday demo completion and full integrated Windows verification have not been confirmed.

---

## AI Usage Declaration

- **TV1 — Trần Hồng Vy:** ChatGPT (OpenAI) was used for binary persistence, random-access utilities, CLI integration, code review, compatibility fixes, testing, Git management, and documentation.
- **TV2 — Lê Thiện Khôi:** Gemini (Google) was used for Master Data persistence, random-access updates, wallet overflow protection, and build troubleshooting.
- **TV3 — Dương Thị Nhã Uyên:** Claude (Anthropic) was used for transaction and recurring persistence, transaction edit/delete, wallet balance adjustment, testing, and Git troubleshooting.
- **TV4 — Trần Nhật Tân:** ChatGPT (OpenAI) was used for financial reports, Dashboard implementation, VND formatting, CLI integration, testing, and Git management.

Detailed AI usage and prompt logs are provided in the separate AI Usage Declaration.

---

## Tasks Planned for Next Week

The team plans to begin **Sprint 5**, focusing on outstanding Master Data requirements, application hardening, and final verification.

**TV1 — Trần Hồng Vy (Core & Integration)**

- Coordinate the remaining Master Data integration and review updated Pull Requests.
- Review persistence failure handling and snapshot recovery.
- Perform final cross-platform integration and regression testing.
- Update technical documentation and prepare the final project submission.

**TV2 — Lê Thiện Khôi (Master Data & Wallets)**

- Complete random-access Rename/Delete using the shared BinaryIO utilities and Version 2 format.
- Align Master Data operations with the existing shared interfaces and snapshot architecture.
- Complete wallet balance validation and overflow protection for remaining operations.
- Extend Master Data tests and resolve the compatibility issues in PR #37.

**TV3 — Dương Thị Nhã Uyên (Transactions & Recurring)**

- Verify transaction and recurring operations against the updated Master Data implementation.
- Review persistence and balance adjustment edge cases.
- Resolve remaining coding convention and compatibility issues and rerun module tests.

**TV4 — Trần Nhật Tân (Statistics & Dashboard)**

- Verify all reports using data restored from binary files.
- Review report and Dashboard output consistency.
- Complete cross-platform CLI verification and prepare demonstration evidence.

---

## Issues

### Issue 1: Master Data Compatibility and Integration Delay

The Sprint 4 Master Data implementation diverged from the shared interfaces and binary format, preventing direct integration.

**How Addressed:**

- Retained the existing compatible Master Data and shared Core implementations.
- Implemented the minimum historical lookup and atomic balance APIs required by dependent modules.
- Deferred the remaining Master Data changes and PR #37 to Sprint 5.

### Issue 2: Transaction Balance Consistency

Transaction editing and deletion required consistent wallet updates without invalid intermediate balances or partial changes.

**How Addressed:**

- Integrated atomic wallet balance updates with reference, insufficient balance, and overflow checks.
- Added tests for same-wallet and cross-wallet changes, invalid references, and valid final balances near monetary limits.
- Verified transaction and recurring operations through regression testing.

### Issue 3: Application Persistence and CLI Integration

Application-wide persistence required consistent module loading, snapshot preservation, and correct CLI navigation.

**How Addressed:**

- Implemented staged snapshot saving and temporary-state loading across the five managers.
- Corrected missing active-count implementations, main menu navigation, and test input/assertion errors identified during integration.
- Verified startup load failures, failed exit saves, multiple sessions, and EOF saving.
- Completed the final CMake build and all 18 regression test suites on macOS.
