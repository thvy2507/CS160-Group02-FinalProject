# Phân Công Công Việc — Sprint 5: Feature Completion, Quality Assurance & Demo Preparation

> **Mục tiêu:** Hoàn thiện toàn bộ yêu cầu bắt buộc trong đề Final Project — Personal Finance Manager, xử lý các công việc còn tồn đọng từ Sprint 4, kiểm thử bản tích hợp và chuẩn bị kịch bản demo cho từng chức năng.
>
> **Demo checkpoint:** Clean build từ main, mở ứng dụng và tự động generate recurring transactions đủ điều kiện, hiển thị Dashboard, thực hiện các chức năng và tự quay về Dashboard, lưu/khôi phục dữ liệu chính xác, chạy thử toàn bộ kịch bản video.

## Quy trình Git của cả team

```text
main
├── feat/core-setup                 ← Vy
├── feat/master-data-models         ← Khôi
├── feat/binary-persistence         ← Uyên
└── feat/statistics-design          ← Tân
```
- Đồng bộ với main trước khi implement; kiểm tra local changes trước khi merge.
- TV2 xử lý PR #37 hoặc tạo PR thay thế từ baseline mới, giữ lịch sử đóng góp cũ và liên kết issue #32.
- Tuân thủ CODING_RULES.md, FILE_STRUCTURE.md và docs/binary-format.md.
- Không tự ý sửa module của thành viên khác hoặc thay thế shared BinaryIO, DynamicArray và shared interfaces.
- Mỗi thành viên commit bằng tài khoản của mình, chia commits theo chức năng, gửi PR kèm test results để TV1 review.
- Không commit generated Binary files, build artifacts hoặc external libraries; giữ repository ở chế độ Private.

---

## Những gì đã chuẩn bị

**Implementation Baseline:** `5604ef5` — Merge PR #39 (Sprint 4).

**References:** Đề `Project - Personal Finance Manager.pdf` (trang 2–5: requirements; trang 6–8: submission), `WEEKLY_PLAN.md`, Sprint 4 Plan, Weekly Report 09 và hướng dẫn nộp bài bổ sung của giảng viên.

### Requirements Audit

| Requirement                                          | Trạng thái tại baseline Sprint 4                             | Owner           |
| ---------------------------------------------------- | ------------------------------------------------------------ | --------------- |
| Income & Expense Management                          | Đã có Add/View/Edit/Delete; cần kiểm tra dữ liệu và tên hiển thị | TV3             |
| Stored IDs & displayed names                         | Cần rà soát transaction output; giữ ID trong model và binary records | TV3             |
| Monthly recurring configuration                      | Đã có CRUD, start/end date và monthly generation             | TV3             |
| Automatic generation on startup                      | Chưa tích hợp vào application lifecycle                      | TV1 + TV3       |
| Duplicate prevention across sessions                 | Đã có persistence logic; cần test qua startup thực tế        | TV3             |
| Wallet, Income Source, Expense Category CRUD         | Đã có; cần kiểm tra toàn bộ CRUD và persistence              | TV2             |
| Time-based & Time/Wallet-based Statistics            | Đã có; cần acceptance tests                                  | TV4             |
| Annual Overview — one/multiple years                 | Đã có; cần acceptance tests                                  | TV4             |
| Annual Income Breakdown                              | Đã có breakdown theo source; thiếu hiển thị Total Income     | TV4             |
| Annual Expense Breakdown                             | Đã có breakdown theo category; thiếu hiển thị Total Expense  | TV4             |
| Binary Storage & Session Persistence                 | Đã tích hợp; cần final verification                          | TV1 + TV2 + TV3 |
| Dashboard — total & individual wallet balances       | Đã có Dashboard riêng                                        | TV4             |
| Dashboard as Main Screen                             | Chưa đáp ứng; hiện Dashboard là option 6                     | TV1 + TV4       |
| Automatic return to Dashboard                        | Chưa đáp ứng; submenus tiếp tục lặp sau thao tác             | TV1 + TV4       |
| C++, class/struct, custom DynamicArray, fstream, CLI | Kiến trúc hiện tại có các thành phần này; cần audit toàn bộ source | TV1 + cả nhóm   |

**Sprint 4 carry-over:** Shared random-access utilities và historical lookup/atomic balance APIs đã có. Master Data random-access Rename/Delete và các phần validation còn thiếu chưa hoàn thành; PR #37 chưa merge. Random-access là mục tiêu kỹ thuật nhóm đã cam kết, không phải yêu cầu riêng được nêu trong đề gốc.

**Testing baseline:** 18/18 regression test suites PASS trên macOS ở Sprint 4. Kết quả này không thay thế kiểm thử cuối Sprint 5 sau khi sửa code. Full integrated Windows verification chưa được xác nhận.

---

## Việc cần làm — Từng thành viên

### 🔴 TV1 (Vy) — Leader / Core & Final Integration

**Branch:** `feat/core-setup`

**Ưu tiên 1 — Hoàn thiện Application Lifecycle & Navigation**

- Tích hợp automatic recurring generation sau khi load thành công (hoặc xác nhận first-run) và trước khi hiển thị Dashboard.
- Sử dụng recurring logic hiện có của TV3; không replay transaction khi load, không generate nếu load thất bại.
- Xử lý thông báo khi một hoặc nhiều recurring transactions không thể generate; không đánh dấu generation thành công cho giao dịch thất bại. Giữ khả năng retry và không tạo trùng giao dịch đã thành công.
- Tích hợp `Dashboard::show()` vào main screen cùng navigation menu; bỏ option Dashboard riêng nếu không còn cần thiết.
- Sau khi hoàn thành Add/View/Edit/Delete, configuration hoặc report, tự động quay về Dashboard; cập nhật số dư trên main screen.
- Giữ khả năng Back, xử lý input không hợp lệ và EOF an toàn; thống nhất quy tắc navigation với TV4, tránh vòng lặp menu lồng nhau không cần thiết.
- Cập nhật CLI integration tests và scripted inputs theo navigation mới, không bỏ các assertions cũ chỉ vì menu thay đổi.

**Ưu tiên 2 — Persistence & Final Integration**

- Thống nhất contract random-access với TV2; giữ snapshot architecture và Binary Format V2.
- Review PR #37 hoặc PR thay thế và PRs của TV3/TV4; kiểm tra module dependencies, shared interfaces, validation, coding conventions và memory ownership.
- Kiểm tra first-run, missing/corrupted files, failed load/save, staging/backup và việc bảo toàn snapshot hợp lệ.
- Audit technology constraints: C++, class/struct, manual DynamicArray với `new`/`delete`, không dùng STL containers thay cho cấu trúc dữ liệu tự cài đặt, `std::string`, `fstream` và CLI.
- Clean build bằng CMake trên macOS và phối hợp kiểm tra Windows; chạy full regression và ASan/UBSan trên môi trường hỗ trợ.
- Cập nhật README, build/run/test instructions và các tài liệu kỹ thuật theo implementation cuối.

**Deliverable:**

- Automatic startup generation, Dashboard main screen và navigation flow đáp ứng đề bài.
- Bản tích hợp trên `main` hoạt động ổn định, có test evidence qua nhiều phiên chạy.
- Requirements checklist, test summary, kịch bản demo của TV1 và dàn ý final report.

### 🟢 TV2 (Khôi) — Master Data & Wallets

**Branch:** `feat/master-data-models`

**Ưu tiên 1 — Hoàn thiện Master Data & Sprint 4 carry-over**

- Đồng bộ với `main`; sử dụng Binary Format V2, shared DynamicArray, BinaryIO và các historical lookup/atomic balance APIs hiện có.
- Hoàn thiện và kiểm tra Add/View/Edit/Delete của Wallet, Income Source và Expense Category.
- Bảo toàn stable ID, persistent next ID, unique active names, soft-delete flags và historical references.
- Hoàn thiện random-access Rename/Delete theo contract đã thống nhất với TV1: Rename cập nhật offset/length và Name Pool; Delete cập nhật soft-delete flag.
- Chỉ áp dụng random-access trong working copy/staging theo thiết kế chung; không sửa trực tiếp `data/current` từ CRUD và không phá tính nhất quán giữa transactions, wallets và recurring state. Nếu cần thay đổi save strategy, thống nhất trước với TV1.
- Rà soát các wallet balance operations còn thiếu validation, overflow/underflow; giữ nguyên tính atomic của `applyBalanceChanges()`.

**Ưu tiên 2 — Module Testing**

- Kiểm tra CRUD, duplicate/empty names, invalid IDs, deleted records, rename và historical name lookup.
- Kiểm tra referenced records, số dư khi sửa/xóa giao dịch, invalid amounts, insufficient balance và arithmetic limits.
- Kiểm tra Name Pool, byte offsets, repeated rename/delete, failed operations và repeated save/load; không làm hỏng các records không liên quan.
- Build/test với source thực tế của nhóm; cung cấp expected/actual results và test evidence.
- Phối hợp TV3/TV4 chạy lại các test liên quan sau khi PR được merge.

**Deliverable:**

- Master Data CRUD và Binary Persistence đáp ứng yêu cầu; các phần carry-over được hoàn thành hoặc ghi rõ giới hạn thực tế.
- PR tương thích với `main`, module tests và kịch bản demo Wallet/Source/Category. Issue #32 chỉ đóng khi đạt acceptance criteria.

### 🔵 TV3 (Uyên) — Transactions & Recurring Completion

**Branch:** `feat/binary-persistence`

**Ưu tiên 1 — Transaction Display & Validation**

- Rà soát Income/Expense Add, View, Edit/Delete; bảo đảm đầy đủ Date, Amount, Description, Wallet và Source/Category.
- Hoàn thiện `TransactionManager` output để hiển thị Wallet Name và Income Source/Expense Category Name; không thay ID bằng tên trong model hoặc binary records.
- Dùng shared historical lookup APIs khi hiển thị transactions có referenced records đã soft-delete; kiểm tra tên sau rename và restart.
- Áp dụng hiển thị tên tương tự cho Recurring Transaction List để giao diện nhất quán.
- Kiểm tra invalid IDs, amounts, dates, references, insufficient balance, same-wallet/cross-wallet edits, overflow và rollback.
- Phối hợp TV1 để các thao tác CLI quay về Dashboard mà không cần Back thủ công.

**Ưu tiên 2 — Automatic Recurring Generation & Persistence**

- Xác nhận logic generation đáp ứng monthly basis, required Start Date và optional End Date.
- Phối hợp TV1 thống nhất thời điểm gọi generation trên startup và cách truyền ngày hiện tại; giữ logic generate riêng trong manager.
- Kiểm tra tháng hiện tại đủ/chưa đủ điều kiện, ngày 29–31, tháng ngắn, leap year, start/end dates, inactive schedules, missed months và failed generation.
- Bảo toàn quy tắc catch-up các tháng bỏ lỡ đã thống nhất; ghi rõ hành vi thực tế, không generate trùng current cycle.
- Test save → restart → automatic generation → save → restart lần nữa; đối chiếu số lượng transactions, wallet balances, IDs và last-generated state.
- Kiểm tra trường hợp giao dịch đã generate được sửa/xóa theo contract của nhóm; không tự tạo lại giao dịch đã xử lý nếu generation state vẫn đánh dấu kỳ đó.
- Dùng ngày xác định được trong tests để kết quả không phụ thuộc ngày chạy; kiểm tra failed load không dẫn đến generation.
- Chạy lại Transaction/Recurring tests sau khi TV2 merge.

**Deliverable:**

- Transaction output hiển thị đúng tên, recurring tự động hoạt động với startup integration.
- Module tests và multi-session evidence cho transaction/recurring persistence, rollback và duplicate prevention.
- Kịch bản demo Income, Expense và Recurring Transactions.

### 🟠 TV4 (Tân) — Statistics & Dashboard Completion

**Branch:** `feat/statistics-design`

**Ưu tiên 1 — Hoàn thiện Reporting Requirements**

- Bổ sung **Total Income** cho Annual Income Breakdown và **Total Expense** cho Annual Expense Breakdown, đúng phạm vi các năm người dùng chọn.
- Giữ tổng chi tiết theo từng Income Source/Expense Category và hiển thị tên, bao gồm historical references.
- Kiểm tra overflow khi cộng toàn bộ breakdown groups, kể cả khi từng group không bị overflow; báo lỗi thay vì in kết quả sai.
- Xác nhận Annual Overview hiển thị Total Income, Total Expense và Net Balance cho một hoặc nhiều năm; ghi rõ cách trình bày kết quả từng năm và phạm vi cộng gộp ở các breakdown reports.
- Kiểm tra Date-range Statistics và Time & Wallet-based Statistics với nhiều ví, các ngày ở biên khoảng lọc, một/nhiều năm, duplicate years, empty datasets và invalid input.

**Ưu tiên 2 — Dashboard & UI Integration**

- Kiểm tra Dashboard hiển thị tổng số dư và số dư từng active wallet, nhất quán với cách tính của WalletManager.
- Chuẩn hóa VND formatting, bảng báo cáo và empty states; phối hợp TV1 đưa Dashboard lên main screen.
- Điều chỉnh StatisticsMenu để sau khi xem xong report tự quay về Dashboard, đồng bộ navigation contract của TV1.
- Không thay đổi dữ liệu hoặc wallet balances trong quá trình tính toán và hiển thị báo cáo.

**Ưu tiên 3 — Verification**

- Chuẩn bị dataset nhiều năm, nhiều ví, nguồn thu và danh mục; tính expected results độc lập.
- Kiểm tra đủ năm báo cáo và Dashboard trước/sau restart trên bản tích hợp; lưu actual outputs.
- Phối hợp clean build/test trên Windows; bổ sung các test cho tổng breakdown và overflow.
- Chuẩn bị kịch bản demo riêng cho từng loại báo cáo.

**Deliverable:**

- Đủ năm báo cáo bắt buộc, breakdown có tổng cộng, Dashboard chính xác và navigation đúng yêu cầu.
- Test results, evidence trước/sau restart và PR đã review; kịch bản demo của TV4.

---

## Thứ tự phối hợp trong tuần

| Ngày                  | Công việc                                                    | Checkpoint                                            |
| --------------------- | ------------------------------------------------------------ | ----------------------------------------------------- |
| 08/12 (Thứ Ba)        | Chốt requirements, shared contracts và tasks; đồng bộ branches; bắt đầu sửa các thiếu sót đã xác định | Mỗi thành viên có checklist và test plan              |
| 09/12 (Thứ Tư)        | TV1 sửa startup/navigation; TV2 sửa Master Data; TV3 sửa display/generation; TV4 bổ sung totals và UI | Các phần chính có implementation                      |
| 10/12 (Thứ Năm)       | Hoàn thành các yêu cầu bắt buộc, module testing; gửi PRs để review; lên demo scenarios | Feature PRs và test evidence, mục tiêu cuối ngày      |
| 11/12 (Thứ Sáu)       | Review/merge, integration, full regression; tổng hợp Weekly Report 10, commit log và AI declaration | Bản tích hợp, danh sách lỗi còn lại và kịch bản demo  |
| 12–13/12 (Cuối tuần)  | Sửa lỗi blocking, clean build macOS/Windows, chạy thử video, chuẩn bị datasets | Code freeze cuối 13/12; chốt commit hash dùng để quay |
| 14–15/12 (Thứ Hai–Ba) | Mỗi thành viên quay, tự thuyết minh, upload YouTube; hoàn thiện final report và hồ sơ | Videos, links và final documents                      |
| 16/12 (Thứ Tư)        | Kiểm tra toàn bộ hồ sơ, đóng gói và upload trực tiếp         | Mục tiêu nộp sớm                                      |
| 17–20/12              | Buffer xử lý lỗi hoặc thiếu hồ sơ                            | Nộp trước deadline 20/12                              |

---

## Integration Dependencies

```text
Binary Format V2 + shared APIs (existing main)
  ├── TV2: Master Data fixes & persistence
  ├── TV3: Transaction display & recurring verification
  ├── TV4: Reporting totals & Dashboard
  └── TV1: Application lifecycle & navigation
                    ↓
          Review / merge compatible PRs
                    ↓
       Dependent tests + full regression
                    ↓
       Cross-platform clean build / demo rehearsal
                    ↓
       Code freeze / recording / submission
```

**Application lifecycle:**

```text
Load all saved data (or first run)
    ↓
Check and generate due recurring transactions
    ↓
Dashboard + Navigation Menu
    ↓
Selected function / operation
    ↓
Return to refreshed Dashboard
    ↓
Save on exit
```

**Integration rules:**

- Load failure phải dừng startup; không generate hoặc save đè dữ liệu hợp lệ.
- Restore wallet balances trực tiếp từ saved records; không replay transactions trong quá trình load.
- Generation diễn ra sau khi restore thành công; cập nhật generation state chỉ khi transaction được tạo thành công.
- Giữ Binary Format V2 và tính nhất quán của staged snapshots; không tự ý thay đổi shared interfaces.
- Sau khi navigation thay đổi, cập nhật test inputs và kiểm tra đầy đủ kết quả; không bỏ các regression checks.
- Chỉ đánh dấu PASS khi có kết quả chạy thực tế trên baseline liên quan.

---

## Final Demo Preparation

Mỗi feature có một video riêng, không trùng feature giữa các thành viên. Phân công dự kiến dưới đây cần cả nhóm xác nhận theo contribution thực tế. Chỉ quay chức năng đã hoàn thành và kiểm thử; không trình bày carry-over chưa hoàn thành như đã hoạt động.

| Member | Feature video đề xuất               | Main / alternative scenarios                                 |
| ------ | ----------------------------------- | ------------------------------------------------------------ |
| TV1    | Application-wide Binary Persistence | First-run, save/restart, missing/corrupted dataset trên bản sao test |
| TV1    | Dashboard & Navigation Flow         | Main screen lúc mở app; thực hiện chức năng, tự quay về Dashboard |
| TV1    | Transaction Edit/Delete             | Sửa/xóa và kiểm tra số dư; rejected operation giữ nguyên state (thống nhất ownership với TV3) |
| TV2    | Wallet Management                   | Create/View/Rename/Delete, invalid/duplicate name, bảo toàn dữ liệu |
| TV2    | Income Source Management            | CRUD, stable IDs, historical references                      |
| TV2    | Expense Category Management         | CRUD, stable IDs, historical references                      |
| TV3    | Income Management                   | Add/View, tên hiển thị, invalid input/reference              |
| TV3    | Expense Management                  | Add/View, tên hiển thị, insufficient balance                 |
| TV3    | Recurring Configuration             | Create/View/Edit/Delete schedule, start date, optional end date |
| TV3    | Automatic Recurring Generation      | Startup generation, restart không trùng, invalid/inactive schedule hoặc failed generation |
| TV4    | Time-based Statistics               | Date range, income/expense/net, invalid range                |
| TV4    | Time & Wallet-based Statistics      | Hai ví, cùng khoảng thời gian, kiểm tra filter               |
| TV4    | Annual Overview                     | Một/nhiều năm, empty year                                    |
| TV4    | Annual Income Breakdown             | Total Income và group theo source, nhiều năm                 |
| TV4    | Annual Expense Breakdown            | Total Expense và group theo category, nhiều năm              |

Random-access Record Updates có thể là video riêng của TV2 nếu đã hoàn thành và có demo/test rõ ràng; không lặp lại nội dung CRUD. Phân công transaction edit/delete phải được TV1 và TV3 thống nhất trước khi quay.

**Quy định video:**

- Mỗi thành viên tự quay và thuyết minh bằng giọng thật của mình (tiếng Anh hoặc tiếng Việt); không dùng AI-generated narration.
- Mỗi video có main success scenario và alternative/error cases phù hợp; chuẩn bị input, expected output và lời giải thích.
- Upload từng video lên YouTube ở chế độ Unlisted hoặc Public; kiểm tra quyền xem và ghi link theo thành viên.
- Dùng cùng final commit, dataset riêng cho từng video; không thử phá dữ liệu trên bản demo chính.

---

## Checklist cuối Sprint 5 (11/12; buffer đến 13/12)

- [ ] Income/Expense đầy đủ dữ liệu, stored IDs và displayed names.
- [ ] Master Data CRUD, stable IDs, historical references và save/load chính xác.
- [ ] Random-access Rename/Delete và wallet validation carry-over được xử lý; ghi rõ phần còn hạn chế nếu có.
- [ ] Recurring monthly configuration, required start date và optional end date hoạt động.
- [ ] Automatic recurring generation khi mở ứng dụng, không tạo trùng sau restart.
- [ ] Transaction Edit/Delete và rollback được kiểm thử.
- [ ] Time-based và Time & Wallet-based Statistics chính xác.
- [ ] Annual Overview hỗ trợ một/nhiều năm.
- [ ] Annual Income/Expense Breakdown hiển thị tổng và chi tiết theo nhóm.
- [ ] Dashboard là main screen, hiển thị số dư chính xác và navigation menu.
- [ ] Tự quay về Dashboard sau khi hoàn thành chức năng.
- [ ] Binary save/load toàn ứng dụng, failed save/load và data integrity được kiểm thử.
- [ ] Technology constraints được kiểm tra trên toàn bộ source.
- [ ] Clean CMake build macOS/Windows, full regression và sanitizer tests trên môi trường hỗ trợ.
- [ ] PRs được review; issues và Weekly Report 10 cập nhật đúng tiến độ.
- [ ] README, demo scenarios, expected results và phân công video được thống nhất.
- [ ] Code freeze và rehearsal trước 14/12.

## Checklist Finalization & Submission (mục tiêu 16/12)

- [ ] Source code, headers, CMake, README, test cases và project assets nếu có; loại bỏ external libraries, build artifacts và dữ liệu cá nhân.
- [ ] Project Report: Title Page, Overview, Requirements, Design, Implementation, Testing, Limitations, Future Improvements và demo links.
- [ ] Work Division: thành viên, trách nhiệm, GitHub Issues và Sprint Plans; evidence phân công.
- [ ] Git Commit Log: summary đầu file theo `StudentID_FullName_Username_NumberOfCommits`, contribution %, video links, mô tả công việc; full logs từng thành viên.
- [ ] Contribution percentages được cả nhóm xác nhận, tổng 100%; giải thích bằng commits, implementation, testing, review, integration và documentation. Phân biệt commits đã merge và branch-only commits.
- [ ] AI Usage Declaration từng thành viên, mô tả quy trình sử dụng AI và **full AI interaction logs** liên quan đến dự án; không chỉ nộp summarized prompt logs.
- [ ] Mỗi thành viên có videos theo features được phân công, giọng thật, YouTube Unlisted/Public và link đã kiểm tra.
- [ ] GitHub repository giữ Private.
- [ ] Đóng gói `Group02_ZipTool.zip` (thay ZipTool bằng công cụ thực tế); nếu vượt 20 MB, chia thành các phần ZIP nhỏ theo hướng dẫn giảng viên.
- [ ] Upload trực tiếp lên Moodle, không thay bằng cloud storage links; xác nhận nộp thành công.

> **Scope boundary:** Sprint 5 hiện chỉ ưu tiên các yêu cầu bắt buộc, các công việc đã cam kết từ Sprint 4, kiểm thử và chuẩn bị demo. Chưa đưa Budget Management, Wallet Transfer, Advanced Search/Filters, Password Protection, Clear All Data, Save Data riêng hoặc các tính năng nâng cao khác vào phạm vi sprint. Chỉ xem xét mở rộng sau khi toàn bộ acceptance criteria bắt buộc đạt yêu cầu, cả nhóm thống nhất và không ảnh hưởng code freeze. Không đánh dấu chức năng chưa implement hoặc chưa kiểm thử là hoàn thành.
