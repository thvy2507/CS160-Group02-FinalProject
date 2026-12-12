# Phân Công Công Việc — Sprint 6: Final Verification, Documentation & Submission

> **Mục tiêu:** Hoàn thành các công việc còn tồn đọng từ Sprint 5, xác nhận toàn bộ yêu cầu bắt buộc, chốt phiên bản cuối của Personal Finance Manager, hoàn thiện tài liệu, video demonstration và hồ sơ nộp bài.
>
> **Sprint Duration:** 12/12/2026 – 20/12/2026.
>
> **Code Freeze:** 15/12/2026.
>
> **Internal Submission Deadline:** 17/12/2026, 23:59.
>
> **Official Submission Deadline:** 20/12/2026.

## Quy trình Git của cả team

- Đồng bộ với `main` trước khi thực hiện các thay đổi.
- Mỗi thành viên chịu trách nhiệm sửa lỗi trong module được phân công.
- Không tự ý sửa implementation của thành viên khác hoặc thay đổi shared interfaces.
- Các bug fixes phải có regression tests tương ứng và được TV1 review trước khi merge.
- Tuân thủ `CODING_RULES.md`, `FILE_STRUCTURE.md` và `docs/binary-format.md`.
- Commit bằng tài khoản cá nhân, giữ nguyên contribution history.
- Sau Code Freeze, chỉ thực hiện các thay đổi cần thiết cho documentation hoặc sửa lỗi blocking đã được cả nhóm thống nhất.
- Không commit generated binary files, build artifacts, external libraries hoặc dữ liệu tài chính cá nhân.
- Giữ GitHub repository ở chế độ Private.

## Những gì đã hoàn thành từ Sprint 5

**Implementation Baseline:** `6590682` — Merge PR #49.

| Component                              | Trạng thái  |
| -------------------------------------- | ----------- |
| Core & Shared Utilities                | Implemented |
| Master Data & Wallet Management        | Implemented |
| Income & Expense Management            | Implemented |
| Transaction Edit/Delete                | Implemented |
| Recurring Transaction Configuration    | Implemented |
| Automatic Recurring Generation         | Integrated  |
| Financial Reports                      | Implemented |
| Dashboard & Navigation                 | Integrated  |
| Binary Persistence & Snapshot Recovery | Integrated  |
| Project-wide Coding Conventions        | Reviewed    |
| macOS CMake Build                      | PASS        |
| macOS Regression & Sanitizer Tests     | 21/21 PASS  |
| Final Integrated Windows Verification  | Pending     |
| Final Documentation & Demo Videos      | Pending     |

**Integrated Pull Requests:** #37, #45, #46, #47, #48 và #49.

**Outstanding Functional Issues:**

- TV2: Model-level overflow/underflow protection trong các thao tác trực tiếp của Wallet.
- TV3: Exception safety khi chỉnh sửa Income/Expense và xảy ra memory allocation failure.
- Cả nhóm: Final acceptance testing trên phiên bản tích hợp cuối cùng.

Hai functional issues được phát hiện qua static code review và cần targeted tests để xác nhận trước khi sửa.

## Việc cần làm — Từng thành viên

### 🔴 TV1 (Vy) — Leader / Core & Final Integration

**Branch:** `feat/core-setup`

**Ưu tiên 1 — Final Verification & Code Freeze**

- Theo dõi và review các bug fixes còn lại của TV2 và TV3.
- Kiểm tra các thay đổi không ảnh hưởng shared interfaces, Binary Format V2 và snapshot persistence architecture.
- Đối chiếu toàn bộ chức năng với đề Final Project.
- Clean build bằng CMake và chạy full regression với AddressSanitizer và UndefinedBehaviorSanitizer trên macOS.
- Phối hợp TV2, TV3 và TV4 xác nhận final Windows build và test results.
- Kiểm tra first-run, startup generation, Dashboard navigation, EOF handling, failed load/save và snapshot recovery.
- Chốt final source revision sau khi hoàn thành acceptance criteria.
- Không thực hiện thêm project-wide styling hoặc refactoring nếu không có lý do kỹ thuật cần thiết.

**Ưu tiên 2 — Final Project Documentation**

- Hoàn thiện `README.md`, build/run/test instructions và project overview.
- Đồng bộ `FILE_STRUCTURE.md`, architecture documentation và binary persistence documentation với implementation cuối.
- Chuẩn bị architecture diagram, class diagrams và application lifecycle.
- Tổng hợp nội dung technical documentation từ các thành viên.
- Hoàn thiện Project Report, Work Division, Git Commit Log và AI Usage Declaration.
- Tổng hợp contribution evidence, thống nhất contribution percentages với cả nhóm.
- Kiểm tra sự nhất quán giữa source code, documentation, test results và demonstration videos.

**Ưu tiên 3 — Demo & Submission**

- Chuẩn bị và quay các videos thuộc Core & Integration.
- Điều phối feature ownership và danh sách video của cả nhóm.
- Tổng hợp YouTube links, kiểm tra quyền xem và nội dung từng video.
- Kiểm tra full AI interaction logs của từng thành viên.
- Đóng gói final submission, kiểm tra archive và thực hiện nộp bài.

**Deliverable:**

- Final integrated source code và code freeze revision.
- Final requirements checklist và regression test evidence.
- README, architecture documentation và final project report.
- Work Division, cumulative Git Commit Log và consolidated AI Usage Declaration.
- Individual demonstration videos và full AI interaction logs.
- Final submission archive.

### 🟢 TV2 (Khôi) — Master Data & Wallet Finalization

**Branch:** `feat/master-data-models`

**Ưu tiên 1 — Remaining Functional Fixes**

- Đồng bộ với latest `main`.
- Rà soát trực tiếp `Wallet::deposit()`, `Wallet::withdraw()`, `Wallet::canWithdraw()` và `Wallet::adjustBalance()`.
- Xác nhận các trường hợp signed integer overflow/underflow được phát hiện trong final code review.
- Bổ sung targeted regression tests cho các arithmetic boundary conditions.
- Bảo đảm failed operations không thay đổi wallet balance.
- Giữ nguyên public interfaces và tính atomic của `WalletManager::applyBalanceChanges()`.
- Gửi PR kèm test results để TV1 review trước Code Freeze.

**Ưu tiên 2 — Final Module Verification**

- Kiểm tra Wallet, Income Source và Expense Category CRUD trên bản tích hợp cuối.
- Kiểm tra invalid IDs, duplicate names, empty names và historical references.
- Kiểm tra save/load, stable IDs, persistent next IDs và soft-delete flags.
- Xác nhận random-access Rename/Delete chỉ thao tác trên working copies hoặc temporary snapshots.
- Kiểm tra module trên Windows và lưu expected/actual test results.

**Ưu tiên 3 — Documentation & Demo**

- Viết phần Master Data & Wallet Management cho final technical documentation.
- Mô tả data models, CRUD, stable IDs, soft deletion, wallet balance operations và binary persistence.
- Ghi rõ random-access design và limitations.
- Chuẩn bị và quay các feature videos được phân công.
- Hoàn thiện individual AI Usage Declaration và full AI interaction logs trong toàn bộ project.

**Deliverable:**

- Wallet arithmetic fixes và targeted regression tests.
- Master Data final verification evidence.
- Master Data & Wallet technical documentation.
- Individual demonstration videos.
- Individual AI Usage Declaration và full AI interaction logs.

### 🔵 TV3 (Uyên) — Transactions & Recurring Finalization

**Branch:** `feat/transaction-display-names`

**Ưu tiên 1 — Remaining Functional Fixes**

- Đồng bộ với latest `main`.
- Rà soát exception safety trong `TransactionManager::editIncome()` và `TransactionManager::editExpense()`.
- Xác nhận trường hợp memory allocation failure có thể xảy ra khi cập nhật transaction description.
- Bảo đảm transaction data và wallet balances không bị cập nhật một phần nếu thao tác thất bại.
- Giữ nguyên validation, historical references và atomic balance adjustment contracts.
- Bổ sung targeted tests vào exception-safety regression suite.
- Gửi PR kèm test results để TV1 review trước Code Freeze.

**Ưu tiên 2 — Final Module Verification**

- Kiểm tra Income/Expense Add, View, Edit và Delete.
- Xác nhận ID được lưu trong model và binary records, tên được hiển thị trên CLI.
- Kiểm tra historical references sau Rename/Delete và restart.
- Kiểm tra recurring configuration, optional end dates, inactive schedules và missed-month generation.
- Xác nhận automatic startup generation không tạo duplicate transactions qua nhiều phiên chạy.
- Kiểm tra wallet balance consistency, failed generation và retry behaviour.
- Chạy lại Transaction, Recurring, Design Decisions và Exception Safety tests trên bản tích hợp cuối.

**Ưu tiên 3 — Documentation & Demo**

- Viết phần Transaction & Recurring Transaction Management cho final technical documentation.
- Mô tả inheritance, memory ownership, transaction validation, Edit/Delete và rollback.
- Document monthly generation, duplicate prevention, missed months và reactivation behaviour.
- Chuẩn bị và quay các feature videos được phân công.
- Hoàn thiện individual AI Usage Declaration, bổ sung các thông tin và evidence còn thiếu.
- Chuẩn bị full AI interaction logs trong toàn bộ project.

**Deliverable:**

- Transaction edit exception-safety fixes và targeted tests.
- Transaction & Recurring final verification evidence.
- Transaction & Recurring technical documentation.
- Individual demonstration videos.
- Individual AI Usage Declaration và full AI interaction logs.

### 🟠 TV4 (Tân) — Statistics, Dashboard & Windows Verification

**Branch:** `feat/statistics-design`

**Ưu tiên 1 — Final Windows Verification**

- Đồng bộ với latest `main` sau khi các bug fixes của TV2 và TV3 được merge.
- Clean build bằng CMake trên Windows.
- Chạy toàn bộ regression test suites bằng môi trường Windows phù hợp.
- Ghi rõ compiler, compiler version, build commands, test commands và kết quả thực tế.
- Không đánh dấu sanitizer tests là PASS nếu môi trường Windows không hỗ trợ hoặc chưa chạy.
- Báo cáo platform-specific issues cho TV1 và thành viên phụ trách module liên quan.

**Ưu tiên 2 — Statistics & Dashboard Acceptance Testing**

- Kiểm tra đủ năm financial reports trên final integrated revision.
- Đối chiếu expected/actual income, expense, net balance và breakdown totals.
- Kiểm tra date ranges, multiple years, multiple wallets, empty datasets và invalid inputs.
- Kiểm tra historical references và aggregate overflow protection.
- Xác nhận Dashboard hiển thị số dư chính xác sau financial operations và restart.
- Xác nhận reports tự động quay về Dashboard sau khi hoàn thành.
- Bảo đảm reporting operations không thay đổi transaction data hoặc wallet balances.

**Ưu tiên 3 — Documentation & Demo**

- Viết phần Statistics & Dashboard cho final technical documentation.
- Mô tả cách filtering, grouping, aggregation, overflow validation và NumberFormatter hoạt động.
- Cập nhật Windows verification evidence theo final integrated revision.
- Chuẩn bị và quay các feature videos được phân công.
- Hoàn thiện individual AI Usage Declaration và full AI interaction logs trong toàn bộ project.

**Deliverable:**

- Final Windows build và regression evidence.
- Statistics & Dashboard acceptance test results.
- Statistics & Dashboard technical documentation.
- Individual demonstration videos.
- Individual AI Usage Declaration và full AI interaction logs.

## Final Demo Assignment

Căn cứ theo hướng dẫn nộp bài của giảng viên và contribution thực tế, nhóm thống nhất phân công 16 demonstration videos như sau:

| Member | Feature Video                                | Main / Alternative Scenarios                                 |
| ------ | -------------------------------------------- | ------------------------------------------------------------ |
| TV1    | Application-wide Binary Persistence          | Save/load, restart, corrupted snapshots và backup recovery   |
| TV1    | Dashboard & Automatic Navigation             | Main screen, refreshed balances, automatic return, invalid inputs và failed operations |
| TV1    | Automatic Recurring Generation on Startup    | Startup generation, missed months, duplicate prevention và retry |
| TV2    | Wallet Management                            | Add/View/Rename/Delete, duplicate names và invalid operations |
| TV2    | Income Source Management                     | CRUD, stable IDs và historical references                    |
| TV2    | Expense Category Management                  | CRUD, stable IDs và historical references                    |
| TV2    | Random-access Binary Record Updates          | Rename/Delete trên temporary snapshots, Name Pool integrity và failed operations |
| TV3    | Income Management                            | Add/View, displayed names và input validation                |
| TV3    | Expense Management                           | Add/View, displayed names và insufficient balance            |
| TV3    | Transaction Edit/Delete & Balance Adjustment | Same-wallet/cross-wallet edits, balance consistency và rollback |
| TV3    | Recurring Transaction Configuration          | Create/View/Edit/Delete, start date, optional end date và invalid configuration |
| TV4    | Time-based Statistics                        | Date-range filtering, boundary dates và invalid ranges       |
| TV4    | Time & Wallet-based Statistics               | Multiple wallets, wallet filtering và invalid wallet IDs     |
| TV4    | Annual Overview                              | Single/multiple years và empty datasets                      |
| TV4    | Annual Income Breakdown                      | Total Income, source breakdown và overflow handling          |
| TV4    | Annual Expense Breakdown                     | Total Expense, category breakdown và overflow handling       |

### Video Distribution

| Member     | Number of Videos |
| ---------- | ---------------- |
| TV1 — Vy   | 3                |
| TV2 — Khôi | 4                |
| TV3 — Uyên | 4                |
| TV4 — Tân  | 5                |
| **Total**  | **16**           |

### Video Requirements

- Mỗi feature có một video riêng, không trùng lặp giữa các thành viên.
- Phân công dựa trên implementation và contribution thực tế; đối với shared features, nhóm thống nhất người phụ trách demonstration.
- Sử dụng final integrated revision sau Code Freeze ngày 15/12/2026.
- Demonstrate main success scenario và relevant alternative/error scenarios.
- Mỗi thành viên tự quay và thuyết minh bằng tiếng Anh hoặc tiếng Việt, sử dụng giọng thật của mình.
- Không sử dụng AI-generated narration.
- Upload từng video lên YouTube ở chế độ Unlisted hoặc Public.
- Kiểm tra quyền xem và đưa video links vào member summary trong final Git Commit Log.
- Không sử dụng dữ liệu tài chính cá nhân.
- Random-access Binary Record Updates phải được demonstrate trên working copies hoặc temporary snapshots, không thao tác trực tiếp trên live application data.

**Recording & Upload Deadline:** 16/12/2026, 23:59.

**Evaluation:** Số lượng và chất lượng features được demonstrate ảnh hưởng đến điểm cá nhân. Số lượng video không được sử dụng làm căn cứ duy nhất để tính contribution percentages.

## Thứ tự phối hợp trong tuần

| Ngày                        | Công việc                                                    | Checkpoint                           |
| --------------------------- | ------------------------------------------------------------ | ------------------------------------ |
| 12/12 (Thứ Bảy)             | Chốt Sprint 6 Plan và phân công GitHub Issues                | Task assignment                      |
| 13–14/12 (Chủ Nhật–Thứ Hai) | Xử lý remaining functional issues, bổ sung targeted tests và gửi PRs | Bug fixes và module verification     |
| 15/12 (Thứ Ba)              | Review/merge, final acceptance testing, macOS/Windows builds và full regression | Code Freeze                          |
| 16/12 (Thứ Tư)              | Quay demonstration videos, upload YouTube và kiểm tra links  | Completed feature videos             |
| 17/12 (Thứ Năm)             | Hoàn thiện final documentation, contribution records, AI interaction logs, đóng gói và nộp bài | Internal Submission Deadline — 23:59 |
| 18–20/12                    | Buffer xử lý vấn đề phát sinh nếu cần                        | Official Submission Deadline — 20/12 |

## Integration Dependencies

```
Sprint 5 Integrated Baseline (6590682)
                    ↓
13–15/12: Functional Fixes & Verification
    ├── TV2: Wallet Arithmetic
    ├── TV3: Transaction Edit Exception Safety
    ├── TV4: Windows Verification
    └── TV1: Review, Integration & macOS Verification
                    ↓
15/12: Code Freeze
                    ↓
16/12: Individual Demo Videos
                    ↓
17/12: Final Documentation & Contribution Records
                    ↓
17/12: Packaging & Submission (23:59)
```

## Final Documentation & Submission Structure

### 1. Source Code

- Source files và header files.
- CMake build configuration.
- README và build/run/test instructions.
- Automated tests và relevant testing scripts.
- Required project assets nếu có.
- Không bao gồm build artifacts, external libraries hoặc generated application data.

### 2. Project Report

- Title Page.
- Project Overview.
- Requirements Specification.
- System Architecture & Design.
- Implementation Details.
- Testing & Verification.
- Known Issues & Limitations.
- Future Improvements.
- Demonstration Video Links.

### 3. Work Division

- Team members và responsibilities.
- Sprint plans và GitHub Issues.
- Individual implementation, testing, review và documentation contributions.
- Collaboration tools và workflow.
- Supporting evidence.

### 4. Git Commit Log

- Member summary theo format `StudentID_FullName_Username_NumberOfCommits`.
- Contribution percentages đã được cả nhóm xác nhận.
- Individual demonstration video links.
- Mô tả các công việc thực tế của từng thành viên.
- Cumulative commit history và commit evidence.
- Phân biệt merged development commits và branch-only commits.
- Không tự động quy đổi số lượng commits thành contribution percentages.

### 5. AI Usage Declaration

- Individual AI Usage Declaration của từng thành viên.
- AI tools, models, purposes và usage periods.
- Mô tả các công việc AI hỗ trợ và phần việc thành viên tự thực hiện.
- Verification và correction process.
- Full AI interaction logs liên quan đến project.
- Consolidated team AI Usage Declaration.

## Checklist Final Code Freeze

- TV2 hoàn thành targeted wallet arithmetic verification.
- TV3 hoàn thành targeted transaction edit exception-safety verification.
- Remaining functional fixes được review và merge.
- Toàn bộ mandatory requirements được đối chiếu với đề bài.
- Final macOS CMake build thành công.
- Final Windows CMake build thành công.
- Full regression tests pass trên các môi trường hỗ trợ.
- ASan/UBSan tests pass trên môi trường hỗ trợ.
- Automatic recurring generation và duplicate prevention được xác nhận.
- Dashboard, navigation và cả năm reports được xác nhận.
- Binary persistence và snapshot recovery được xác nhận.
- Không có blocking functional issues chưa xử lý.
- Final source revision được ghi nhận.

## Checklist Final Submission

- Final Project Report hoàn chỉnh.
- README và technical documentation đồng nhất với final source code.
- Work Division đầy đủ.
- Final Git Commit Log và contribution evidence đầy đủ.
- Contribution percentages được cả nhóm xác nhận, tổng 100%.
- Individual AI Usage Declarations đầy đủ.
- Full AI interaction logs của cả bốn thành viên đầy đủ.
- Mỗi feature có demonstration video tương ứng.
- YouTube links hoạt động và có quyền xem phù hợp.
- GitHub repository ở chế độ Private.
- Submission archive không chứa external libraries, build artifacts hoặc dữ liệu cá nhân.
- Đóng gói theo format `Group02_ZipTool.zip`, thay ZipTool bằng công cụ thực tế.
- Kiểm tra giới hạn 20 MB và quy định chia archive theo hướng dẫn giảng viên.
- Kiểm tra nội dung archive sau khi đóng gói.
- Upload trực tiếp lên Moodle và xác nhận nộp thành công.

> **Scope Boundary:** Sprint 6 chỉ tập trung vào remaining functional fixes, final verification, documentation, demonstration và submission. Không bổ sung advanced features hoặc thực hiện major refactoring. Các limitations chưa thể giải quyết trong phạm vi sprint phải được ghi nhận trung thực trong final report.
