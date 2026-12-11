# AI Usage Declaration — Week 09

## 1. Declaration

**We used AI tools for this project during the reporting period.**

**25125049 - Trần Hồng Vy (TV1)**

I used ChatGPT (OpenAI) to assist with binary persistence, random-access utilities, transaction edit/delete, Statistics and Dashboard integration, code review, compatibility fixes, regression testing, Git management, and project documentation.

**26125041 - Lê Thiện Khôi (TV2)**

I used Gemini (Google) to assist with Master Data persistence, random-access record updates, wallet balance overflow protection, coding convention refactoring, and build and linker troubleshooting.

**26125089 - Dương Thị Nhã Uyên (TV3)**

I used Claude (Anthropic) to assist with Transaction and Recurring Transaction binary persistence, transaction editing and deletion, wallet balance adjustment and rollback, code implementation, testing, and Git troubleshooting.

**26125070 - Trần Nhật Tân (TV4)**

I used ChatGPT (OpenAI) to assist with financial reports, Dashboard implementation, VND formatting, CLI integration, testing, and Git management.

All members reviewed and adapted AI-assisted suggestions and took responsibility for their submitted work.

---

## 2. AI Tool Information

**25125049 - Trần Hồng Vy (TV1)**

| Item | Details |
|---|---|
| AI Tool      | ChatGPT                                                      |
| Provider     | OpenAI                                                       |
| Platform     | ChatGPT                                                      |
| Model        | GPT-6                                                        |
| Usage Period | 28/11/2026 – 04/12/2026 |
| Purposes     | Shared binary utilities, application persistence, CLI integration, code review, historical lookup and atomic balance APIs, debugging, automated testing, Git management, and documentation. |
| Evidence     | Summarized prompt log, Git commit history, PRs #35, #36 and #39, macOS build and test output, and binary snapshot verification. |

**26125041 - Lê Thiện Khôi (TV2)**

| Item         | Details                                                      |
| ------------ | ------------------------------------------------------------ |
| AI Tool      | Gemini                                                       |
| Provider     | Google                                                       |
| Platform     | Gemini Web App                                               |
| Model        | Gemini                                                       |
| Usage Period | 28/11/2026 – 04/12/2026                                      |
| Purposes     | Implementing random-access binary updates, wallet integer overflow protection, code convention refactoring, and build/linker debugging. |
| Evidence     | Gemini conversation history, updated `include/models/`, `src/models/`, `include/managers/`, `src/managers/`, `src/tests/test_sprint4.cpp`, and Git commit history on `feat/master-data-models` (PR #37, unmerged). |

**26125089 - Dương Thị Nhã Uyên (TV3)**

| Item         | Details                                                      |
| ------------ | ------------------------------------------------------------ |
| AI Tool      | Claude                                                       |
| Provider     | Anthropic                                                    |
| Platform     | Claude (web/mobile chat)                                     |
| Model        | Claude Sonnet 5.5                                            |
| Usage Period | 28/11/2026 – 04/12/2026                                      |
| Purposes     | Binary persistence, Description Pool handling, next-ID restoration, safe loading, transaction edit/delete, test writing, and Git troubleshooting. |
| Evidence     | Claude conversation history, `feat/binary-persistence` commit history, PR #38, and the reported Linux test runs. TV1's subsequent macOS verification is recorded separately in the integration evidence. |

---

**26125070 - Trần Nhật Tân (TV4)**

| Item         | Details                                                      |
| ------------ | ------------------------------------------------------------ |
| AI Tool      | ChatGPT                                                      |
| Provider     | OpenAI                                                       |
| Platform     | ChatGPT (web chat)                                           |
| Model        | GPT-6                                                        |
| Usage Period | 28/11/2026 – 04/12/2026                                      |
| Purposes     | Assistance with reports, the dashboard, CLI integration, and testing. |
| Evidence     | Windows build, test results, and CLI report checks, as reported by TV4; `feat/statistics-design` and PR #36. |

---

## 3. Prompt Log

**25125049 - Trần Hồng Vy (TV1)**

**25125049 - Trần Hồng Vy (TV1)**

- **AI Tool:** ChatGPT (OpenAI)
- **Purpose 1: Shared Architecture and Application Persistence.**
  - **Prompt 1:** Review the shared manager interfaces and Binary Format V2 contracts, including persistent next IDs and random-access record utilities.
  - **Prompt 2:** Help implement application-level ownership through `ApplicationData` and design `PersistenceManager` for consistent save/load across all managers.
  - **Prompt 3:** Review staged snapshot replacement, temporary-state loading, first-run detection, and handling of corrupted or incomplete datasets.
  - **Prompt 4:** Help integrate persistence into the application lifecycle and update the CMake configuration and entry point.
- **Purpose 2: CLI Integration and Code Review.**
  - **Prompt 5:** Guide me through implementing transaction selection, editing and deletion in `FinanceManager`, using separate logical commits.
  - **Prompt 6:** Review the Statistics and Dashboard branch against the team's coding rules and shared interfaces before merging.
  - **Prompt 7:** Check the Master Data and Transaction persistence PRs for compatibility with the latest shared architecture and binary format.
  - **Prompt 8:** Verify whether the reported missing BinaryIO, DynamicArray and StatisticsMenu APIs actually exist on `main`.
  - **Prompt 9:** Recheck the new Master Data commit and identify which changes block integration; limit the remaining work to the APIs required to finish TV3's integration.
- **Purpose 3: Shared API Compatibility Fixes.**
  - **Prompt 10:** Help implement historical lookups for Wallet, Income Source, and Expense Category while preserving soft-deleted records.
  - **Prompt 11:** Help implement atomic balance adjustments for one or two wallets; refactor the long `applyBalanceChanges()` function into smaller helpers.
  - **Prompt 12:** Resolve the unnecessary lambda-capture warning and prepare minimal tests for historical references, insufficient balances, and arithmetic overflow.
  - **Prompt 13:** Replace transaction edit/delete rollback helpers with the shared atomic API and align transaction, recurring and statistics historical lookups.
- **Purpose 4: Testing, Debugging and Regression.**
  - **Prompt 14:** Review transaction edit/delete and binary persistence test output, and provide commands to run tests with AddressSanitizer and UndefinedBehaviorSanitizer.
  - **Prompt 15:** Prepare application and CLI persistence tests for multiple sessions, failed startup loading, failed exit saving, and EOF.
  - **Prompt 16:** Diagnose undefined references to active wallet and Master Data count functions after integration.
  - **Prompt 17:** Investigate the failed CLI persistence test that unexpectedly entered the Statistics menu, and restore the main menu navigation.
  - **Prompt 18:** Check the failed-save test assertion against the expected preservation of the old snapshot.
  - **Prompt 19:** Fix the Statistics integration test's scripted menu inputs and verify the expected income, expense, and wallet balance.
  - **Prompt 20:** Provide an efficient command to run all 18 regression suites and verify the final CMake executable and saved binary files.
- **Purpose 5: Git Management and Documentation.**
  - **Prompt 21:** Help stage and commit related changes separately, amend the historical lookup commit, and check the working tree before pushing.
  - **Prompt 22:** Check the integration branch and PR statuses on GitHub, and prepare the final integration Pull Request without merging the incompatible Master Data branch.
  - **Prompt 23:** Update the cumulative Git Commit Log and the AI Usage Declaration for Week 09 using the previous reporting format and the individual declarations.

**26125041 - Lê Thiện Khôi (TV2)**

- **AI Tool:** Gemini (Google)
- **Purpose 1: Implement Random-Access Record Updates and Name Pool Integrity.**
  - **Prompt 1:** Extend our Sprint 3 binary persistence so that Rename and Delete operations update fixed-size records directly at their byte offsets without rewriting the entire file.
  - **Prompt 2:** Implement `appendStringWithOffset` and `writeRecordAtOffset` in BinaryIO so renamed entries append new strings to the Name Pool while preserving existing offsets and soft-delete flags.
- **Purpose 2: Add Integer Overflow Protection and Balance Synchronization.**
  - **Prompt 3:** Add integer overflow and underflow checks using `INT64_MAX` and `INT64_MIN` in `Wallet::deposit` and `Wallet::adjustBalance` so failed transactions leave balances unchanged.
  - **Prompt 4:** Synchronize WalletManager balance adjustments (deposit, withdraw, adjustBalance) with random-access file updates for TV3's TransactionManager integration.
- **Purpose 3: Refactor Code to Comply with Team Coding Rules and Resolve Build Issues.**
  - **Prompt 5:** Fix missing `<cstdint>` and `<fstream>` header compilation errors in BinaryIO.h and the Manager .cpp files under MinGW g++.
  - **Prompt 6:** Audit all Master Data header and source files against `CODING_RULES.md` and `FILE_STRUCTURE.md`, refactoring private members to use the `m_` prefix, sorting includes, and adding Doxygen header comments.
  - **Prompt 7:** Diagnose the undefined reference linker error for `StatisticsMenu::run` during full-project g++ compilation and verify the complete build command.

**26125089 - Dương Thị Nhã Uyên (TV3)**

- **AI Tool:** Claude (Anthropic)
- **Purpose 1: Understand the Week 4 task and which files to share.**
  - **Prompt 1:** “This is my task this week, which files do you need?” (Attached three screenshots of the Priority 1 — Binary Persistence, Priority 2 — Transaction Edit/Delete, Testing & Integration, Acceptance Criteria and Notes sections.)
  - **Prompt 2:** Uploaded `binary-format.md`, `CODING_RULES.md`, `BinaryIO.cpp`, `BinaryIO.h`, `DynamicArray.h`, `integration.md`, `statistics-design.md`, Transaction, Income, Expense, RecurringTransaction, TransactionManager and RecurringTransactionManager (.h and .cpp files), and `WalletManager.h`.
  - **Prompt 3:** Uploaded `test_recurring.exe`, Wallet.h/.cpp, WalletManager.cpp, the IncomeSource and ExpenseCategory model files, CMakeLists.txt, Date.h and Date.cpp, and said: “If anything is missing, just tell me.”
  - **Prompt 4:** Uploaded FinanceManager.h/.cpp, test_recurring.cpp, and the IncomeSourceManager and ExpenseCategoryManager files, and asked: “Is that enough?”
- **Purpose 2: Implement persistence and edit/delete, and plan the Git workflow.**
  - **Prompt 5:** “Agreed. Write it simply like before, don't make it complicated.” (Agreeing that editing or deleting a transaction of a deleted wallet is rejected.)
  - **Prompt 6:** “Continue.”
  - **Prompt 7:** “Now guide me step by step.”
  - **Prompt 8:** “Why do I have to overwrite the files? Is something wrong with the old ones?”
  - **Prompt 9:** “Now write the commits for me, one commit for each file I change.”
- **Purpose 3: Troubleshoot Git.**
  - **Prompt 10:** Attached a screenshot of the error from `git add`: “could not open directory 'data/include/managers/'”.
  - **Prompt 11:** Attached a screenshot of `git commit` saying that no changes were added to commit.
  - **Prompt 12:** Attached a screenshot of `git log --oneline` and the grep result for `saveToBinary`.
  - **Prompt 13:** Attached a screenshot of `git show --stat HEAD~1`, `git show --stat HEAD` and `git diff --stat`.
- **Purpose 4: Update to the new binary format and finish the tests.**
  - **Prompt 14:** “Now I want to copy the test in, but there is already one.” (Uploaded the team's existing `test_persistence.cpp`.)
  - **Prompt 15:** “Here.” (Uploaded `binary-format_1.md`, BinaryIO_1.h/.cpp and WalletManager_1.h/.cpp.)
  - **Prompt 16:** “What about the transaction edit test?”
- **Purpose 5: Write the AI declaration.**
  - **Prompt 17:** “Write the AI declaration for this week, in this format.” (Attached the Week 03 declaration as a sample.)

**26125070 - Trần Nhật Tân (TV4)**

- **AI Tool:** ChatGPT (OpenAI)
- **Purpose 1: Financial reports.**
  - **Prompt 1:** Help with annual summaries for one or more selected years.
  - **Prompt 2:** Help group income by source and expenses by category.
- **Purpose 2: Dashboard and statistics menu.**
  - **Prompt 3:** Help display active wallet balances with consistent VND formatting.
  - **Prompt 4:** Help connect the new reports to the Statistics menu.
- **Purpose 3: Testing and Git workflow.**
  - **Prompt 5:** Help check the expected report totals and Windows test results.
  - **Prompt 6:** Explain the Git commands for updating and submitting my work.
