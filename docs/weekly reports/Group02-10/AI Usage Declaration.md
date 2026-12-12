# AI Usage Declaration — Week 10

## 1. Declaration

**We used AI tools for this project during the reporting period.**

**25125049 - Trần Hồng Vy (TV1)**

I used ChatGPT (OpenAI) to assist with automatic recurring transaction integration, Dashboard-based navigation, CLI validation, application persistence hardening, snapshot recovery, automated regression testing, Pull Request reviews, project-wide coding convention standardisation, Git management, and project documentation.

**26125041 - Lê Thiện Khôi (TV2)**

I used Gemini (Google) to assist with resolving outstanding Master Data compatibility issues, integrating the shared BinaryIO Version 2 utilities, implementing random-access binary Rename/Delete operations, strengthening wallet balance overflow protection, expanding regression tests, resolving compilation issues, and managing Git merge conflicts.

**26125089 - Dương Thị Nhã Uyên (TV3)**

I used Claude (Anthropic) to assist with requirements review, transaction and recurring transaction display formatting, historical reference handling, recurring generation review, design decisions, allocation-failure handling, automated test implementation, and Git and build troubleshooting.

**26125070 - Trần Nhật Tân (TV4)**

I used ChatGPT (OpenAI) to assist with statistics breakdown totals, Dashboard navigation, overflow validation, CLI testing, Windows persistence verification, and demonstration preparation.

All members reviewed and adapted AI-assisted suggestions and took responsibility for their submitted work.

---

## 2. AI Tool Information

**25125049 - Trần Hồng Vy (TV1)**

| Item | Details |
|---|---|
| AI Tool      | ChatGPT                                                      |
| Provider     | OpenAI                                                       |
| Platform     | ChatGPT                                                      |
| Model        | GPT-6.2                                                      |
| Usage Period | 05/12/2026 – 11/12/2026 |
| Purposes     | Automatic recurring transaction integration, Dashboard navigation, CLI validation, persistence hardening, snapshot recovery, regression testing, code review, coding convention standardisation, Git management, and documentation. |
| Evidence     | Summarized prompt log, Git commit history, PRs #45, #46 and #49, macOS CMake build and 21/21 regression test results, and project-wide code review results. |

**26125041 - Lê Thiện Khôi (TV2)**

| Item         | Details                                                      |
| ------------ | ------------------------------------------------------------ |
| AI Tool      | Gemini                                                       |
| Provider     | Google                                                       |
| Platform     | Gemini Web App                                               |
| Model        | Gemini                                                       |
| Usage Period | 05/12/2026 – 11/12/2026                                      |
| Purposes     | Synchronising Master Data managers with shared BinaryIO Version 2 utilities, implementing random-access binary Rename/Delete, strengthening wallet balance overflow protection and atomic checks, expanding regression tests, and resolving compilation and Git merge conflicts. |
| Evidence     | Individual AI Usage Declaration, reported Gemini conversation history, updated Master Data manager files, `tests/test_master_data.cpp`, Git commit history on `feat/master-data-models`, and PR #37. |

**26125089 - Dương Thị Nhã Uyên (TV3)**

| Item         | Details                                                      |
| ------------ | ------------------------------------------------------------ |
| AI Tool      | Claude                                                       |
| Provider     | Anthropic                                                    |
| Platform     | Claude (claude.ai chat interface)                            |
| Model        | Claude Sonnet 5.5                                            |
| Usage Period | 09/12/2026 – 11/12/2026                                      |
| Purposes     | Requirements review, historical name display, transaction and recurring transaction formatting, recurring generation review, design decisions, allocation-failure handling, automated testing, and Git and build troubleshooting. |
| Evidence     | Individual AI Usage Declaration, `feat/transaction-display-names` commit history, PR #47, newly implemented test suites, and reported local test results. Full AI interaction log and individual test screenshots remain pending. |

---

**26125070 - Trần Nhật Tân (TV4)**

| Item         | Details                                                      |
| ------------ | ------------------------------------------------------------ |
| AI Tool      | ChatGPT                                                      |
| Provider     | OpenAI                                                       |
| Platform     | ChatGPT (web chat)                                           |
| Model        | GPT-6                                                        |
| Usage Period | 05/12/2026 – 11/12/2026                                      |
| Purposes     | Statistics breakdown totals, Dashboard navigation, overflow validation, CLI testing, Windows persistence verification, and demonstration preparation. |
| Evidence     | Individual AI Usage Declaration, successful Windows build and eight passing CLI checks as reported by TV4, verification files in `docs/verification/sprint5-statistics/`, and Git commit history on `feat/statistics-design`(PR #48). |

---

## 3. Prompt Log

The following prompts are summarized and grouped by purpose.

**25125049 - Trần Hồng Vy (TV1)**

- **AI Tool:** ChatGPT (OpenAI)
- **Purpose 1: Core Feature Completion and CLI Navigation.**
  - **Prompt 1:** "Review the Sprint 5 Core and Integration issue and identify the remaining tasks."
  - **Prompt 2:** "Guide me through integrating automatic recurring transaction generation at application startup while preserving duplicate prevention."
  - **Prompt 3:** "Help integrate the Dashboard into the main application screen and automatically return to it after successful operations."
  - **Prompt 4:** "Review submenu navigation, operation results, failed operations, and EOF handling."
- **Purpose 2: CLI Validation and Automated Regression Testing.**
  - **Prompt 5:** "Help prepare an automated regression test runner with strict compiler warnings, AddressSanitizer, and UndefinedBehaviorSanitizer."
  - **Prompt 6:** "Extend CLI tests to cover integer and monetary overflow, invalid references, negative initial balances, and navigation recovery."
  - **Prompt 7:** "Review the regression results and verify that the existing application features remain compatible."
- **Purpose 3: Application Persistence Hardening.**
  - **Prompt 8:** "Review the existing snapshot persistence implementation and identify potential data-loss scenarios."
  - **Prompt 9:** "Help prevent corrupted application snapshots from being overwritten during saving."
  - **Prompt 10:** "Guide me through implementing backup recovery after interrupted snapshot replacement."
  - **Prompt 11:** "Help preserve abandoned staging and backup directories without overwriting existing archives."
  - **Prompt 12:** "Review persistence regression tests covering corrupted snapshots, interrupted saves, recovery, and failed-save handling."
  - **Prompt 13:** "Check DynamicArray capacity growth for integer overflow and update `.gitignore` to exclude archived snapshots."

**26125041 - Lê Thiện Khôi (TV2)**

- **AI Tool:** Gemini (Google)
- **Purpose 1: Align Master Data Implementation with Shared origin/main Contracts and Binary Format V2.**
  - **Prompt 1:** "Review `RecurringTransactionManager.cpp` and verify that Master Data updates only touch TV2’s responsibilities without modifying TV3’s code."
  - **Prompt 2:** "Align `WalletManager`, `IncomeSourceManager`, and `ExpenseCategoryManager` with the latest `origin/main` `BinaryIO.h`, `BinaryIO.cpp`, `DynamicArray.h`, and `toRecord` / `fromRecord` model contracts."
- **Purpose 2: Complete Random-Access Binary Operations and Tighten Wallet Balance Safety.**
  - **Prompt 3:** "Complete the Sprint 5 tasks (including Sprint 4 carry-over fixes) by implementing random-access Rename and Delete (`rename*InBinary`, `delete*InBinary`) using `seekg()` / `seekp()` through shared BinaryIO helpers while preserving RAM-only CRUD for snapshot compatibility."
  - **Prompt 4:** "Review wallet balance validation, add safe integer overflow/underflow checks for single-wallet and total-balance updates (`deposit`, `withdraw`, `canWithdraw`, `adjustBalance`), verify atomic `applyBalanceChanges`, and reject empty or whitespace-only names."
- **Purpose 3: Expand Regression Tests and Resolve Local Build Errors.**
  - **Prompt 5:** "Expand `tests/test_master_data.cpp` to cover BinaryIO regressions, CRUD and duplicate/invalid-input validation for all three Master Data types, wallet overflow and atomic balance changes, repeated random-access Rename/Delete across multiple save/load sessions, `nextId` restoration, and corrupted binary files."
  - **Prompt 6:** "Diagnose the `WalletRecord does not name a type` and `DynamicArray::size` compilation errors under MSYS2 `g++`, restore the official `origin/main` core and model files, and verify clean compilation and test execution."
- **Purpose 4: Resolve PR #37 Merge Conflicts and Organize Atomic Commits.**
  - **Prompt 7:** "Explain atomic commits and how to resolve merge conflicts (Accept Current Change vs Accept Incoming Change) in `IncomeSourceManager.h` and `BinaryIO.h` on PR #37."
  - **Prompt 8:** "Fix the PowerShell statement separator error and provide Git steps to merge `origin/main`, remove obsolete temporary/test files (`tests/test_sprint4.cpp`), split the changes into clean atomic commits, and push to `feat/master-data-models`."

**26125089 - Dương Thị Nhã Uyên (TV3)**

- **AI Tool:** Claude (Anthropic)
- **Purpose 1: Requirements and Implementation Review.**
  - **Prompt 1:** "Review the Week 5 issue checklist and existing Transaction and Recurring Transaction implementations to identify completed and outstanding requirements."
- **Purpose 2: Transaction and Recurring Transaction Display Formatting.**
  - **Prompt 2:** "Implement `TransactionFormatter.h` and `TransactionFormatter.cpp` to display wallet, income source, and expense category names instead of IDs."
  - **Prompt 3:** "Mark deleted references, standardise dates using DD/MM/YYYY, and use the shared `NumberFormatter` for monetary output."
- **Purpose 3: Recurring Generation and Design Decisions.**
  - **Prompt 4:** "Review recurring generation logic, including month lengths, leap years, missed months, duplicate prevention, and retry behaviour."
  - **Prompt 5:** "Add an informative message when recurring transaction generation fails."
  - **Prompt 6:** "Review the existing transaction edit/delete implementation and evaluate the behaviour of reactivated schedules and transactions with deleted sources or categories."
- **Purpose 4: Exception Safety and Regression Testing.**
  - **Prompt 7:** "Improve allocation-failure handling in `addIncome()`, `addExpense()`, and `loadFromBinary()` to prevent memory leaks and preserve existing data."
  - **Prompt 8:** "Prepare `test_display_names.cpp`, `test_design_decisions.cpp`, and `test_exception_safety.cpp`."
  - **Prompt 9:** "Update expected output strings in `test_cli.cpp` and `test_cli_persistence.cpp` to reflect the standardised transaction output."
- **Purpose 5: Git Management and Build Troubleshooting.**
  - **Prompt 10:** "Explain branch management, splitting and undoing commits, merging `main`, and checking GitHub contributions."
  - **Prompt 11:** "Provide g++ compilation commands and resolve PowerShell wildcard expansion issues."

**26125070 - Trần Nhật Tân (TV4)**

- **AI Tool:** ChatGPT (OpenAI)
- **Purpose 1: Statistics Reports and Dashboard Navigation.**
  - **Prompt 1:** "Help review `src/ui/StatisticsMenu.cpp` for the grand totals shown in the income and expense breakdowns."
  - **Prompt 2:** "Help review the checks in `tests/test_cli.cpp` that confirm all five reports return to the Dashboard."
- **Purpose 2: Windows Testing and Demo Preparation.**
  - **Prompt 3:** "Help review `tests/test_statistics_cli.cpp` for breakdown totals, the largest valid amount, and overflow when adding groups."
  - **Prompt 4:** "Help compare report outputs before and after reopening the app on Windows and summarize the results and demo steps in `docs/verification/sprint5-statistics/README.md`."

