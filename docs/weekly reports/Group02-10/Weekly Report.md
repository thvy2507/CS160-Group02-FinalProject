# Weekly Report — Week 10

### General Information

- **Group ID**: Group02
- **Project Name**: Personal Finance Manager
- **Course:** CS160-26A01
- **Date Range:** 05/12/2026 – 11/12/2026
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

> This reporting period focused on **Sprint 5 — Core Feature Completion & Final Integration**, including outstanding Master Data improvements, automatic recurring transaction generation, Dashboard-based navigation, persistence hardening, and final code review. All four members' Sprint 5 implementations were integrated into `main`, and the application passed all 21 regression test suites on macOS. Final Windows verification, follow-up edge-case fixes, documentation, and demonstration preparation remain outstanding.

### 1. Core Development & Integration — TV1

- Integrated automatic recurring transaction generation at application startup, preserving duplicate prevention across sessions.
- Completed Dashboard-based application navigation, including automatic return after successful operations, submenu recovery after failed operations, and EOF handling.
- Extended CLI validation for integer and monetary overflow, invalid references, and negative initial wallet balances.
- Implemented an automated regression test runner with strict compiler warnings, AddressSanitizer, and UndefinedBehaviorSanitizer.
- Hardened application-wide persistence to prevent overwriting corrupted snapshots, recover valid backup snapshots, and preserve abandoned staging and backup directories.
- Reviewed and integrated the remaining Master Data, Transaction, Recurring Transaction, and Statistics improvements.
- Added integer overflow protection for DynamicArray capacity growth and excluded archived application snapshots from version control.
- Conducted project-wide functional, memory management, and coding convention reviews.
- Standardised source comments, formatting, named constants, and include organisation without changing existing public interfaces or business logic.
- Completed the integrated macOS CMake build and all 21 regression test suites with AddressSanitizer and UndefinedBehaviorSanitizer.
- Integrated the completed Core improvements through [PR #45](https://github.com/thvy2507/CS160-Group02-FinalProject/pull/45), [PR #46](https://github.com/thvy2507/CS160-Group02-FinalProject/pull/46), and [PR #49](https://github.com/thvy2507/CS160-Group02-FinalProject/pull/49).
- Identified remaining model-level overflow and transaction edit exception-safety edge cases for follow-up by the responsible module owners.

### 2. Master Data & Wallet Management — TV2

- Resolved the outstanding compatibility issues in the Master Data implementation and aligned the managers with the shared BinaryIO Version 2 format and existing interfaces.
- Completed random-access Rename/Delete operations for wallets, income sources, and expense categories using fixed-size records and Name Pools.
- Improved name validation, duplicate-name detection, ID validation, and historical reference lookups.
- Strengthened wallet balance operations with overflow and underflow protection, including aggregate balance validation before wallet deletion.
- Preserved atomic wallet balance adjustments required by transaction editing and deletion.
- Extended Master Data regression tests to cover CRUD operations, monetary limits, random-access updates, persistence across sessions, and corrupted binary files.
- Documented that random-access binary operations are restricted to working copies and temporary snapshots to preserve the application-wide snapshot architecture.
- Resolved the outstanding review requirements and integrated the implementation through [PR #37](https://github.com/thvy2507/CS160-Group02-FinalProject/pull/37).
- Passed all 21 integrated regression test suites on macOS during TV1's integration review.

### 3. Transaction & Recurring Feature Completion — TV3

- Implemented a shared `TransactionFormatter` to standardise transaction and recurring transaction output.
- Replaced wallet, income source, and expense category IDs in displayed records with meaningful names while retaining IDs internally for processing and binary persistence.
- Preserved historical references after Master Data Rename/Delete and marked soft-deleted references accordingly.
- Standardised date formatting as DD/MM/YYYY and monetary formatting with thousands separators and VND.
- Improved recurring generation feedback by identifying failed schedules and their corresponding occurrence dates.
- Added tests for recurring schedule reactivation, missed-month generation, duplicate prevention, and transaction editing with deleted references.
- Improved exception safety in transaction creation and binary loading to preserve existing data and release allocated memory when allocation fails.
- Added allocation failure tests and updated existing CLI and CLI persistence assertions to match the new output format.
- Synchronised the implementation with the latest Statistics navigation changes.
- Successfully completed independent macOS CMake compilation and all 21 regression test suites with AddressSanitizer and UndefinedBehaviorSanitizer.
- Integrated the completed implementation through [PR #47](https://github.com/thvy2507/CS160-Group02-FinalProject/pull/47), merged on 11 December 2026.

### 4. Statistics & Dashboard Feature Completion — TV4

- Completed the remaining Statistics requirements by displaying aggregate Total Income and Total Expense in the corresponding annual breakdown reports.
- Implemented aggregate overflow protection when combining amounts across multiple income sources and expense categories.
- Updated Statistics navigation to return automatically to the Dashboard after successful report generation while retaining the Statistics menu after unsuccessful operations.
- Extended CLI integration tests to verify all five required reports, historical references, multiple-year selections, duplicate years, empty reports, invalid inputs, and aggregate overflow.
- Verified all five reports and Dashboard balances before and after restoring application data from binary files.
- Completed Windows verification with all eight recorded checks passing.
- Reported successful Linux regression testing of all 18 test suites with AddressSanitizer and UndefinedBehaviorSanitizer, with leak detection disabled.
- Successfully completed independent macOS CMake compilation and all 18 regression test suites before integration.
- Prepared demonstration scenarios, sample datasets, expected financial results, and verification logs in `docs/verification/sprint5-statistics/`.
- Integrated the completed implementation through [PR #48](https://github.com/thvy2507/CS160-Group02-FinalProject/pull/48), merged on 10 December 2026.

### 5. Shared Architecture & Integration

- Maintained the shared DynamicArray, Date, signed 64-bit VND, and Version 2 binary persistence conventions across all modules.
- Preserved existing manager interfaces, historical reference lookups, and atomic wallet balance adjustment contracts.
- Integrated automatic recurring transaction generation with application startup and Dashboard-based navigation.
- Strengthened application-wide snapshot persistence through corrupted-data protection, backup recovery, and preservation of abandoned snapshots.
- Restricted random-access binary updates to working copies and temporary snapshots to maintain consistency with the application-wide persistence architecture.
- Standardised transaction descriptions, historical names, date formatting, and monetary output across the relevant modules.
- Completed the integration of all four members' Sprint 5 implementations through PRs #37, #45, #46, #47, #48, and #49.
- Completed project-wide coding convention standardisation and verified the integrated application through all 21 regression test suites on macOS.
- Established the integrated Sprint 5 baseline on `main` at merge commit `6590682`.
- Recorded 40 development-related commits during Week 10, bringing the cumulative total to 174 commits.

### 6. Testing & Verification

The integrated application successfully passed the macOS CMake build and all 21 regression test suites with AddressSanitizer and UndefinedBehaviorSanitizer enabled. Regression testing was performed before and after project-wide coding convention standardisation.

| Test Suite                                  | Result                |
| ------------------------------------------- | --------------------- |
| CMake Application Build                     | PASS                  |
| Core Tests                                  | PASS                  |
| Binary I/O Tests                            | PASS                  |
| Master Data Tests                           | PASS                  |
| Master Data Persistence Tests               | PASS                  |
| Master Data Integration Tests               | PASS                  |
| Transaction Tests                           | PASS                  |
| Transaction Edit/Delete Tests               | PASS                  |
| Recurring Transaction Tests                 | PASS                  |
| Transaction & Recurring Persistence Tests   | PASS                  |
| Statistics Tests                            | PASS                  |
| Wallet Statistics Tests                     | PASS                  |
| Annual Statistics Tests                     | PASS                  |
| Breakdown Statistics Tests                  | PASS                  |
| Dashboard Tests                             | PASS                  |
| Statistics CLI Tests                        | PASS                  |
| CLI Integration Tests                       | PASS                  |
| Application Persistence Tests               | PASS                  |
| CLI Persistence Tests                       | PASS                  |
| Historical Name Display Tests               | PASS                  |
| Design Decision Tests                       | PASS                  |
| Exception Safety Tests                      | PASS                  |
| **Full Regression (excluding CMake build)** | **21/21 suites PASS** |

**Additional Verification:**

- Strict compiler warnings enabled with `-Wall`, `-Wextra`, `-Wpedantic`, and `-Werror`.
- No sanitizer errors reported during the completed regression runs.
- No prohibited STL container headers detected.
- No `using namespace std` declarations in header files.
- All source and header files contain the required documentation tags.
- No tracked build files or generated application data.
- Git whitespace validation passed.
- Statistics and persistence verification evidence was provided by TV4 on Windows.

**Remaining Verification:**

- Final cross-platform testing of the fully integrated application on Windows.
- Follow-up testing for model-level balance overflow and transaction edit exception-safety edge cases identified during the final code review.

### 7. Sprint 5 Demo Checkpoint

#### Statistics & Dashboard — TV4

The Statistics and Dashboard verification covered:

- All five financial reports before and after restarting the application.
- Consistent wallet balances and financial totals across multiple sessions.
- Historical references to renamed income sources and soft-deleted expense categories.
- Automatic return to the Dashboard after successful report generation.
- Invalid input handling and empty report results.

**Statistics and persistence verification scenario:**

| Financial Item            | Expected Result | Before Restart | After Restart |
| ------------------------- | --------------- | -------------- | ------------- |
| Cash Wallet Balance       | 1,300,000 VND   | PASS           | PASS          |
| Bank Wallet Balance       | 2,250,000 VND   | PASS           | PASS          |
| Dashboard Total Balance   | 3,550,000 VND   | PASS           | PASS          |
| Total Income (2025–2026)  | 800,000 VND     | PASS           | PASS          |
| Total Expense (2025–2026) | 250,000 VND     | PASS           | PASS          |

**Supporting Evidence:** [Sprint 5 Statistics and Dashboard Verification](https://github.com/thvy2507/CS160-Group02-FinalProject/tree/main/docs/verification/sprint5-statistics).

#### Transactions & Recurring — TV3

Automated regression tests verified:

- Transaction and recurring transaction display with meaningful Master Data names.
- Historical reference display after Rename/Delete.
- Consistent date and VND formatting.
- Recurring schedule reactivation and missed-month generation without duplicate transactions.
- Rejection of invalid transaction edits involving deleted references.
- Memory and data preservation under tested allocation failure scenarios.

**Supporting Evidence:** [PR #47 — Transaction & Recurring Feature Completion](https://github.com/thvy2507/CS160-Group02-FinalProject/pull/47).

---

## AI Usage Declaration

- **TV1 — Trần Hồng Vy:** ChatGPT (OpenAI) was used for automatic recurring transaction integration, Dashboard navigation, CLI validation, persistence hardening, automated regression testing, Pull Request reviews, project-wide coding convention standardisation, Git management, and documentation.
- **TV2 — Lê Thiện Khôi:** Gemini (Google) was used for Master Data compatibility fixes, BinaryIO Version 2 integration, random-access Rename/Delete operations, wallet balance overflow protection, regression test expansion, compilation troubleshooting, and Git merge conflict resolution.
- **TV3 — Dương Thị Nhã Uyên:** Claude (Anthropic) was used for requirements review, transaction and recurring transaction display formatting, historical reference handling, recurring generation review, design decisions, allocation-failure handling, test implementation, and Git and build troubleshooting.
- **TV4 — Trần Nhật Tân:** ChatGPT (OpenAI) was used for statistics breakdown totals, Dashboard navigation, overflow validation, CLI testing, Windows persistence verification, and demonstration preparation.

Further details of AI usage are provided in the separate AI Usage Declaration and individual member declarations.

---

## Tasks Planned for Next Week

The team will focus on final verification, documentation, demonstration preparation, and project submission.

**TV1 — Trần Hồng Vy (Core & Integration)**

- Coordinate the remaining edge-case fixes and final code freeze.
- Review the final integrated implementation and cross-platform verification results.
- Complete technical documentation, the final project report, and contribution records.
- Prepare the Core and Integration demonstration video.
- Coordinate final packaging and submission.

**TV2 — Lê Thiện Khôi (Master Data & Wallets)**

- Review model-level wallet overflow and underflow protection.
- Verify Master Data functionality against the final integrated application.
- Complete module documentation, testing evidence, and AI usage records.
- Record the Master Data and Wallet Management demonstration video.

**TV3 — Dương Thị Nhã Uyên (Transactions & Recurring)**

- Review exception safety during transaction editing.
- Verify transaction and recurring generation behaviour after final integration.
- Complete module documentation, testing evidence, and AI usage records.
- Record the Transaction and Recurring Transaction demonstration video.

**TV4 — Trần Nhật Tân (Statistics & Dashboard)**

- Verify all financial reports and Dashboard functionality against the final integrated application.
- Assist with final Windows build and regression verification.
- Complete module documentation, testing evidence, and AI usage records.
- Record the Statistics and Dashboard demonstration video.

**Team Milestones**

| Date          | Planned Milestone                               |
| ------------- | ----------------------------------------------- |
| 13/12/2026    | Final code freeze                               |
| 14–15/12/2026 | Demonstration recording and final documentation |
| 16/12/2026    | Internal submission deadline                    |
| 20/12/2026    | Official project submission deadline            |

---

## Issues

### Issue 1: Master Data Compatibility and Integration Delay

The outstanding Master Data changes from Sprint 4 required alignment with the shared manager interfaces, BinaryIO Version 2 format, and application-wide persistence architecture.

**How Addressed:**

- Resolved the compatibility issues in PR #37.
- Preserved historical reference lookups and atomic wallet balance adjustment contracts.
- Restricted random-access binary operations to working copies and temporary snapshots.
- Completed integration and passed all 21 regression test suites on macOS.

**Status:** Resolved.

### Issue 2: Application Snapshot Recovery and Data Protection

Interrupted saves and corrupted snapshots could prevent normal application startup or risk the loss of previously saved data.

**How Addressed:**

- Prevented overwriting corrupted application snapshots.
- Implemented recovery from valid backup snapshots when the current snapshot is missing.
- Preserved abandoned staging and backup directories without overwriting existing archives.
- Extended application and CLI persistence regression tests.

**Status:** Resolved within the supported single-instance application model.

### Issue 3: Remaining Functional Edge Cases

The final code review identified two additional edge cases involving model-level wallet arithmetic and transaction editing under memory allocation failure.

**Planned Actions:**

- TV2 will review overflow and underflow protection in direct wallet model operations.
- TV3 will review transaction edit exception safety to prevent partial updates when memory allocation fails.
- Additional targeted tests will be performed to verify the fixes.

**Status:** Pending follow-up by the responsible module owners.

### Issue 4: Final Cross-Platform Verification

The fully integrated application passed all 21 regression test suites on macOS. However, final Windows verification of the latest integrated revision has not yet been completed.

**Planned Actions:**

- Build and test the latest integrated revision on Windows.
- Record cross-platform verification results before final submission.

**Status:** Pending.
