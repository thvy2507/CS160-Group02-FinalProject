# AI Usage Declaration — Week 08

## 1. Declaration

**We used AI tools for this project during the reporting period.**

**25125049 - Trần Hồng Vy (TV1)**

I used ChatGPT (OpenAI) to assist with binary persistence design and implementation, recurring CLI integration, code review, compatibility fixes, testing, and project documentation.

**26125041 - Lê Thiện Khôi (TV2)**

I used Gemini (Google) to assist with Master Data persistence implementation, Name Pool serialization, data restoration, and test development.

**26125089 - Dương Thị Nhã Uyên (TV3)**

I used Claude (Anthropic) to assist with recurring transaction implementation, code explanation, test preparation, and Git troubleshooting.

**26125070 - Trần Nhật Tân (TV4)**

I used ChatGPT (OpenAI) to assist with wallet-based statistics implementation, menu integration, and testing.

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
| Usage Period | 24/11/2026 – 27/11/2026 |
| Purposes     | Binary format design, Binary I/O, Master Data persistence fixes, recurring CLI integration, code review, testing, Git management, and documentation. |
| Evidence     | Summarized prompt log, Git commit history, PRs, and macOS test results. |

**26125041 - Lê Thiện Khôi (TV2)**

| Item         | Details                                                      |
| ------------ | ------------------------------------------------------------ |
| AI Tool      | Gemini                                                       |
| Provider     | Google                                                       |
| Platform     | Gemini Web App                                               |
| Model        | Gemini                                                       |
| Usage Period | 21/11/2026 – 27/11/2026                                      |
| Purposes     | Binary persistence, Name Pool serialization, fail-safe file loading, and integration tests. |
| Evidence     | Gemini conversation history, initial persistence code, mock BinaryIO, test driver, and feature branch commit history. |

**26125089 - Dương Thị Nhã Uyên (TV3)**

| Item         | Details                                                      |
| ------------ | ------------------------------------------------------------ |
| AI Tool      | Claude                                                       |
| Provider     | Anthropic                                                    |
| Platform     | Claude (web/mobile chat)                                     |
| Model        | Claude Sonnet 5.5                                            |
| Usage Period | 24/11/2026 – 27/11/2026                                      |
| Purposes     | Recurring transaction implementation guidance, code explanation, test writing, and Git troubleshooting. |
| Evidence     | Claude conversation history, `feat/recurring-transactions` commit history, and Pull Request. |

---

**26125070 - Trần Nhật Tân (TV4)**

| Item         | Details                                            |
| ------------ | -------------------------------------------------- |
| AI Tool      | ChatGPT                                            |
| Provider     | OpenAI                                             |
| Platform     | ChatGPT (web chat)                                 |
| Model        | GPT-6                                              |
| Usage Period | 25/11/2026 – 27/11/2026                            |
| Purposes     | Code and testing assistance for wallet statistics. |
| Evidence     | Windows test results and wallet report demo.       |

---

## 3. Prompt Log

**25125049 - Trần Hồng Vy (TV1)**

- **AI Tool:** ChatGPT (OpenAI)
- **Purpose 1: Sprint 3 Planning and Binary Persistence Design.**
  - **Prompt 1:** "Review my proposed Sprint 3 task allocation, implementation priorities, and module dependencies."
  - **Prompt 2:** "Discuss fixed-size binary records, compiler padding, byte order, and Name Pool design. What are the potential limitations of this storage format?"
  - **Prompt 3:** "Review the BinaryIO implementation and suggest additional boundary test cases."
- **Purpose 2: Code Review and Compatibility Fixes.**
  - **Prompt 4:** "Review the wallet statistics Pull Request. Separate actual logic errors from optional improvements and coding convention issues."
  - **Prompt 5:** "How should we handle missed months, duplicate prevention, and failed recurring generation under the shared contract?"
  - **Prompt 6:** "Compare the Master Data persistence Pull Request with our existing architecture. Which changes are incompatible?"
  - **Prompt 7:** "Restore the shared architecture and draft compatible persistence implementations for the three Master Data managers."
- **Purpose 3: Recurring CLI Integration.**
  - **Prompt 8:** "What should we consider when integrating the recurring menu into the existing FinanceManager structure?"
  - **Prompt 9:** "Let's implement the recurring CLI operations incrementally. Keep the changes in separate, logical commits."
- **Purpose 4: Testing and Regression.**
  - **Prompt 10:** "What additional recurring CLI test cases should we include for invalid inputs, duplicate prevention, and partial failures?"
  - **Prompt 11:** "Prepare Master Data persistence tests covering data restoration, corrupted files, ID stability, and boundary conditions."
  - **Prompt 12:** "Provide commands to run all regression tests. Check my test results before merging."

**26125041 - Lê Thiện Khôi (TV2)**

- **AI Tool:** Gemini (Google)
- **Purpose 1: Implement Binary Persistence (Save) using Name Pool.**
  - **Prompt 1:** “Based on TV1's shared binary format, implement saveToBinary() for WalletManager, IncomeSourceManager, and ExpenseCategoryManager using fixed-size structs.”
  - **Prompt 2:** “Write the C++ logic to extract variable-length strings from the models, append them to a continuous Name Pool string, and save both the .dat record file and the .pool string file.”
- **Purpose 2: Implement Fail-Safe Loading (Load) and ID Restoration.**
  - **Prompt 3:** “Implement loadFromBinary() to reconstruct Master Data models from the .dat and .pool files using the nameOffset and nameLength fields.”
  - **Prompt 4:** “Ensure the loading logic is fail-safe: it should load into a temporary DynamicArray first, handle invalid file sizes or out-of-bounds offsets, and only overwrite RAM data if successful.”
  - **Prompt 5:** “Write the logic to correctly restore the nextId_ counter by finding the maximum Object ID in the loaded records and adding 1, ignoring the physical record index.”
- **Purpose 3: Write Integration Tests and Verification.**
  - **Prompt 6:** “Write a mock BinaryIO namespace simulating TV1's writeBuffer and readBuffer functions so I can test my module independently.”
  - **Prompt 7:** “Create a test driver test_persistence.cpp that performs save/load round-trips for Wallets and Categories, ensuring balances, IDs, and names match after restoration.”
  - **Prompt 8:** “Add a test case to explicitly verify the fail-safe mechanism by attempting to load a corrupted .dat file and ensuring existing active data is not overwritten.”
  - **Prompt 9:** “Zip the updated .cpp, .h files, the mock BinaryIO, and the test driver for Sprint 3 so I can compile them with MinGW-w64 on my machine.”

**26125089 - Dương Thị Nhã Uyên (TV3)**

- **AI Tool:** Claude (Anthropic)
- **Purpose 1: Understand the Week 3 task and which files to share.**
  - **Prompt 1:** “This is this week's task, which files do you need me to upload?” (Attached the Priority 1 recurring implementation checklist.)
  - **Prompt 2:** Uploaded recurring and transaction headers, TransactionManager.cpp, Date and DynamicArray files, coding rules, file structure, project plans, and CMakeLists.txt, and asked: “Is this enough?”
  - **Prompt 3:** Uploaded the Master Data and transaction manager headers and asked for further explanation of how the recurring manager should access TransactionManager.
- **Purpose 2: Implement the recurring transaction model and manager, and plan the Git workflow.**
  - **Prompt 4:** “Why can't I see the RecurringTransactionManager file?”
  - **Prompt 5:** Asked why TV1 needs to be told about the new generate function and where it should be added.
  - **Prompt 6:** “OK, I understand. Now guide me step by step.” Then requested more detailed instructions.
  - **Prompt 7:** Asked how to divide the implementation into commits, eventually requesting about 10 commits.
  - **Prompt 8:** Asked whether TV1 needs to be notified after adding lines to CMakeLists.txt.
- **Purpose 3: Understand the code.**
  - **Prompt 9:** “Now explain the code to me, starting with RecurringTransaction.cpp.”
  - **Prompt 10:** “What is this file for, and how do you know the constructor is like that?”
  - **Prompt 11:** Asked why the default transaction type was EXPENSE rather than INCOME.
  - **Prompt 12:** Asked for another explanation of recurring transactions created using the full constructor.
  - **Prompt 13:** Asked for an explanation of the remaining model functions and RecurringTransactionManager.
  - **Prompt 14:** “What was added to RecurringTransactionManager.h?”
- **Purpose 4: Test and verify the work.**
  - **Prompt 15:** Uploaded test_transaction.cpp as the existing test file.
  - **Prompt 16:** Attached a screenshot of the error “./test_transaction is not recognized”.
  - **Prompt 17:** “I created a new file called test_recuring.”
  - **Prompt 18:** Shared the “./test_recurring is not recognized” error and undefined reference linker errors; identified the missing RecurringTransaction.cpp file.
- **Purpose 5: Troubleshoot Git and submit the work.**
  - **Prompt 19:** “I accidentally committed to main, what do I do?”
  - **Prompt 20:** Attached git status output and errors from `git switch -c feat/recurring-transactions` and `git branch -f main origin/main`.
  - **Prompt 21:** “I have committed everything now.”
  - **Prompt 22:** “Create the AI declaration for me.” (Attached the Week 02 declaration as a sample.)

**26125070 - Trần Nhật Tân (TV4)**

- **AI Tool:** ChatGPT (OpenAI)
- **Purpose 1: Wallet Statistics.**
  - **Prompt 1:** Suggest an approach to summarizing transactions for one wallet.
  - **Prompt 2:** Explain how to filter transactions by date range.
- **Purpose 2: Testing.**
  - **Prompt 3:** Suggest test cases for the wallet report.
  - **Prompt 4:** Help me check the expected report totals.
- **Purpose 3: Statistics Menu.**
  - **Prompt 5:** Provide guidance on connecting the report to the Statistics menu.
  - **Prompt 6:** Suggest how to verify that the report works in the Windows app.
