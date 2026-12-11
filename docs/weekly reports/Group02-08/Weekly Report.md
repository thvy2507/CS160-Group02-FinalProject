# Weekly Report — Week 08

### General Information

- **Group ID**: Group02
- **Project Name**: Personal Finance Manager
- **Course:** CS160-26A01
- **Date Range:** 21/11/2026 – 27/11/2026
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

> This reporting period focused on **Sprint 3 — Persistence & Recurring Transactions**. The team established the shared binary persistence foundation, implemented Master Data save/load operations, monthly recurring transactions in memory, and wallet-based statistics.

### 1. Core Development & Integration — TV1

- Defined the Sprint 3 implementation plan and shared binary format, including fixed-size records, little-endian encoding, file headers, and Name Pool conventions.
- Implemented shared BinaryIO utilities and 12 test groups.
- Standardised persistence interfaces, module loading order, and recurring generation contracts.
- Reviewed team Pull Requests and resolved architecture, validation, and coding convention issues.
- Restored shared components and reimplemented Master Data persistence using the agreed binary format.
- Integrated recurring transaction CRUD and monthly generation into `FinanceManager`, including input validation and partial failure reporting.
- Extended CLI integration tests from 33 to 60 checks and standardised Master Data persistence tests.
- Updated CMake and completed integration and regression testing on macOS.
- Completed and merged [PR #25](https://github.com/thvy2507/CS160-Group02-FinalProject/pull/25) and [PR #29](https://github.com/thvy2507/CS160-Group02-FinalProject/pull/29).

### 2. Master Data & Wallet Management — TV2

- Developed the initial binary save/load implementation for Wallet, Income Source, and Expense Category.
- Implemented initial Name Pool storage, ID restoration, and temporary-state loading logic.
- Prepared standalone persistence tests.
- Submitted the implementation through [PR #28](https://github.com/thvy2507/CS160-Group02-FinalProject/pull/28).
- The persistence implementation was subsequently reworked by TV1 to comply with the shared BinaryIO and DynamicArray architecture. The final integrated module passed all 13 persistence test groups.

### 3. Recurring Transactions — TV3

- Implemented the recurring transaction model and manager.
- Added recurring schedule creation, viewing, editing, and deletion.
- Implemented monthly generation using `TransactionManager`, respecting start dates, optional end dates, active status, and month lengths.
- Added generation tracking to prevent duplicate transactions within the current session.
- Prepared recurring transaction tests.
- Integrated the module through [PR #27](https://github.com/thvy2507/CS160-Group02-FinalProject/pull/27), with contract alignment, validation fixes, and additional tests completed by TV1.

### 4. Wallet-Based Statistics — TV4

- Implemented wallet-based income, expense, and net balance summaries within an inclusive date range.
- Validated wallet IDs, active status, date ranges, and arithmetic limits.
- Preserved read-only access to transaction and wallet data.
- Integrated wallet-based reports into `StatisticsMenu`.
- Prepared 13 wallet statistics tests and reported successful verification on Windows.
- Integrated the module through [PR #26](https://github.com/thvy2507/CS160-Group02-FinalProject/pull/26), including additional date validation and coding convention fixes by TV1.

### 5. Shared Architecture & Integration

- Retained the shared DynamicArray, Date, and signed 64-bit VND conventions.
- Used explicit binary field encoding rather than native struct layouts.
- Preserved Master Data IDs, names, soft-delete flags, and wallet balances during restoration.
- Used `TransactionManager` for recurring transaction creation to avoid duplicate wallet balance updates.
- Merged all completed Sprint 3 implementation changes into `main` through PRs #25–#29.
- Recorded 35 development-related commits during Week 08, bringing the cumulative total to 88 commits.

### 6. Testing & Verification

The application build and all eight regression test suites passed on macOS before the final integration PR was merged.

| Test Suite                    | Result     |
| ----------------------------- | ---------- |
| CMake Application Build       | PASS       |
| Core Tests                    | PASS       |
| Binary I/O Tests              | 12/12 PASS |
| Transaction Tests             | 10/10 PASS |
| Statistics Tests              | 8/8 PASS   |
| Wallet Statistics Tests       | 13/13 PASS |
| CLI Integration Tests         | 60/60 PASS |
| Recurring Transaction Tests   | 12/12 PASS |
| Master Data Persistence Tests | 13/13 PASS |

### 7. Sprint 3 Demo Checkpoint

The automated integration and persistence tests verified:

- Master Data save/load round-trips and preservation of existing data after invalid loads.
- Monthly recurring income and expense generation, schedule editing, deletion, and duplicate prevention.
- Retrying failed recurring transactions without duplicating successful transactions.
- Wallet-based statistics with multiple wallets and date ranges.

**Recurring CLI test scenario:**

| Financial Item             | Expected Result | Actual Result |
| -------------------------- | --------------- | ------------- |
| Initial Wallet Balance     | 100,000 VND     | 100,000 VND   |
| November Recurring Income  | 50,000 VND      | 50,000 VND    |
| November Recurring Expense | 30,000 VND      | 30,000 VND    |
| December Recurring Income  | 70,000 VND      | 70,000 VND    |
| Final Wallet Balance       | 190,000 VND     | 190,000 VND   |

The schedule was edited after November generation, and the expense schedule was deleted without removing its previously generated transaction.

**Implementation Status:** Shared binary utilities, Master Data persistence at manager level, in-memory recurring transactions, and wallet-based statistics are implemented and integrated. Transaction and Recurring Transaction persistence, application-level save/load, cross-session duplicate prevention, and advanced persistence hardening remain pending. Formal Friday demo completion and full integrated Windows verification have not been confirmed.

---

## AI Usage Declaration

- **TV1 — Trần Hồng Vy:** ChatGPT (OpenAI) was used for technical discussions, code review, selected implementation tasks, debugging, testing, and documentation.
- **TV2 — Lê Thiện Khôi:** Gemini (Google) was used for the initial Master Data persistence implementation and testing.
- **TV3 — Dương Thị Nhã Uyên:** Claude (Anthropic) was used for recurring transaction implementation, code explanation, testing, and Git troubleshooting.
- **TV4 — Trần Nhật Tân:** ChatGPT (OpenAI) was used for wallet-based statistics, menu integration, and testing.

Detailed AI usage and prompt logs are provided in the separate AI Usage Declaration.

---

## Tasks Planned for Next Week

The team plans to begin **Sprint 4 — Full Statistics & Dashboard**, following `WEEKLY_PLAN.md`.

**TV1 — Trần Hồng Vy (Core & Integration)**

- Coordinate application-level binary save/load and module loading order.
- Integrate completed persistence operations and improve navigation.
- Develop random-access operations and persistence validation according to the project requirements.
- Review module compatibility and perform integration testing.

**TV2 — Lê Thiện Khôi (Master Data & Wallets)**

- Refine Master Data rename/delete operations with fixed-size records and Name Pool storage.
- Handle referenced records and wallet balance validation.
- Verify persistence across application sessions and strengthen error handling.

**TV3 — Dương Thị Nhã Uyên (Transactions & Recurring)**

- Implement binary persistence for Transactions and Recurring Transactions.
- Restore transaction and generation state without replaying wallet balance updates.
- Verify missed-month generation and cross-session duplicate prevention.
- Complete outstanding transaction operations and related tests.

**TV4 — Trần Nhật Tân (Statistics & Dashboard)**

- Implement Annual Overview and Income/Expense Breakdown.
- Complete the Dashboard and financial number formatting.
- Test report accuracy and coordinate CLI integration.

---

## Issues

### Issue 1: Binary Persistence Compatibility

The initial Master Data persistence implementation differed from the agreed binary format and shared architecture.

**How Addressed:**

- Restored shared BinaryIO, DynamicArray, models, and manager operations.
- Reimplemented save/load using explicit field encoding and temporary-state validation.
- Added tests for corrupted files, ID restoration, and balance overflow.

### Issue 2: Recurring Generation and Module Integration

Recurring generation required contract alignment, additional validation, and CMake integration.

**How Addressed:**

- Standardised the generation interface and failure-handling behaviour.
- Added transaction type validation and ID overflow protection.
- Integrated recurring operations into the CLI and expanded regression tests.

### Issue 3: Incomplete Application-Level Persistence

Transaction and Recurring Transaction persistence have not yet been implemented, preventing consistent restoration of the full application state.

**How Addressed:**

- Documented the required record formats, loading order, and balance restoration rules.
- Limited persistence verification to completed Master Data operations.
- Deferred application-level persistence and cross-session duplicate prevention to Sprint 4.
