# Phân Công Công Việc — Sprint 4: Full Statistics & Dashboard

> **Mục tiêu:** Hoàn thiện Binary Persistence toàn ứng dụng, Transaction Management, Full Statistics và Dashboard.
>
> **Demo checkpoint:** Khởi động ứng dụng, hiển thị Dashboard, thực hiện các giao dịch và báo cáo tài chính, thoát rồi mở lại chương trình mà dữ liệu vẫn được khôi phục chính xác.

## Quy trình Git của cả team

Tiếp tục sử dụng các feature branches hiện tại:

```text
main
├── feat/core-setup                 ← Vy
├── feat/master-data-models         ← Khôi
├── feat/recurring-transactions     ← Uyên
└── feat/statistics-design          ← Tân
```

Mỗi thành viên đồng bộ branch với `main` trước khi implement, chia commit theo chức năng, kiểm thử và tạo Pull Request để TV1 review.

- Tuân thủ `CODING_RULES.md` và `docs/binary-format.md`.
- Không tự ý thay đổi shared interfaces hoặc module của thành viên khác.
- Không thay thế shared BinaryIO và DynamicArray bằng implementation riêng.
- Không commit generated Binary files hoặc build artifacts.
- Không push trực tiếp implementation code vào `main`.

---

## Những gì đã chuẩn bị

| Hạng mục                             | Trạng thái               |
| ------------------------------------ | ------------------------ |
| Core Utilities & CLI                 | Hoàn thành               |
| Binary Format & BinaryIO             | Hoàn thành               |
| Master Data CRUD                     | Hoàn thành               |
| Master Data Binary Persistence       | Hoàn thành ở cấp Manager |
| Income/Expense Add, View, Search     | Hoàn thành               |
| Transaction Edit/Delete              | Chưa implement           |
| Transaction Binary Persistence       | Chưa implement           |
| Recurring CRUD & Monthly Generation  | Hoàn thành trong RAM     |
| Recurring Binary Persistence         | Chưa implement           |
| Date-range & Wallet-based Statistics | Hoàn thành               |
| Annual Overview & Breakdown          | Chưa implement           |
| Full Dashboard                       | Chưa implement           |

**Implementation Baseline:** `c5e5c70` — Merge PR #29.

---

## Việc cần làm — Từng thành viên

### 🔴 TV1 (Vy) — Leader / Core & Integration

**Branch:** `feat/core-setup`

**Thời gian dự kiến:** ~10–13 giờ

- Implement `PersistenceManager` để điều phối save/load toàn ứng dụng.
- Tích hợp data loading khi khởi động và data saving khi thoát chương trình.
- Xử lý first-run, missing files, corrupted files và failed save/load.
- Bảo đảm dữ liệu giữa các module được lưu và khôi phục nhất quán; không ghi đè dữ liệu hợp lệ bằng trạng thái load thất bại.
- Implement shared random-access utilities sử dụng `seekg()` và `seekp()` với fixed-size records.
- Phối hợp TV2/TV3 thống nhất ID restoration, reference validation và phương án lưu next ID khi có physical deletion.
- Tích hợp Transaction Edit/Delete, Dashboard và các báo cáo mới vào CLI.
- Review Pull Requests, cập nhật CMake và thực hiện integration/regression tests.

**Deliverable:**

- Application-wide Binary save/load hoạt động.
- Random-access operations được implement và kiểm thử.
- Các chức năng chính được tích hợp vào CLI.
- Có end-to-end persistence và regression tests.

### 🟢 TV2 (Khôi) — Master Data & Wallets

**Branch:** `feat/master-data-models`

**Thời gian dự kiến:** ~7–10 giờ

- Hoàn thiện Master Data persistence dựa trên implementation đã merge trong Sprint 3.
- Hoàn thiện Rename/Delete với fixed-size records và Name Pool, sử dụng random-access utilities theo contract của TV1.
- Bảo toàn IDs, soft-delete flags và historical references.
- Phối hợp TV3 xử lý Wallet, Income Source và Expense Category đang được tham chiếu.
- Kiểm tra balance operations, integer overflow và tính nhất quán số dư khi transaction được sửa hoặc xóa.
- Kiểm thử repeated save/load, rename, delete, invalid files và failed operations.

**Deliverable:**

- Master Data CRUD và Name Pool được lưu/khôi phục chính xác.
- Rename/Delete không làm hỏng records hoặc references.
- Có test cases cho balance operations và persistence.

### 🔵 TV3 (Uyên) — Transactions & Recurring Persistence

**Branch:** `feat/recurring-transactions`

**Thời gian dự kiến:** ~9–12 giờ, cần đánh giá lại do persistence còn pending từ Sprint 3.

**Ưu tiên 1 — Binary Persistence**

- Implement `saveToBinary()` và `loadFromBinary()` cho `TransactionManager` và `RecurringTransactionManager`.
- Sử dụng shared BinaryIO, fixed-size records và Description Pool theo `docs/binary-format.md`.
- Khôi phục transaction IDs, transaction types, dates, amounts, descriptions và referenced IDs.
- Khôi phục recurring schedules, optional end dates, active status và last generated dates.
- Load vào trạng thái tạm, giải phóng đúng dynamically allocated transactions khi xảy ra lỗi.
- Không gọi `addIncome()` hoặc `addExpense()` trong quá trình load để tránh cập nhật Wallet Balance hai lần.
- Kiểm thử round-trip, invalid files, historical references và cross-session duplicate prevention.

**Ưu tiên 2 — Transaction Edit/Delete**

- Implement các interfaces hiện có: `editIncome()`, `editExpense()` và `deleteTransaction()`.
- Phối hợp TV2 xử lý hoàn tác ảnh hưởng của giao dịch cũ và cập nhật số dư theo giao dịch mới.
- Validate amounts, dates, references và balances trước khi commit thay đổi.
- Failed operations phải giữ nguyên transaction và wallet state.
- Thống nhất quy tắc sửa/xóa giao dịch được tạo từ recurring schedules.
- Kiểm thử Edit/Delete, insufficient balance, overflow và rollback.

**Deliverable:**

- Transactions và Recurring Transactions được lưu/khôi phục chính xác.
- Không tạo trùng recurring transactions sau khi restart.
- Transaction Edit/Delete cập nhật số dư chính xác.
- Có unit tests và persistence tests.

### 🟠 TV4 (Tân) — Full Statistics & Dashboard

**Branch:** `feat/statistics-design`

**Thời gian dự kiến:** ~13–17 giờ

- Implement Annual Overview cho một hoặc nhiều năm.
- Implement Income by Source và Expenses by Category.
- Hoàn thiện Dashboard hiển thị tổng số dư và số dư từng ví.
- Hoàn thiện `NumberFormatter` để trình bày số tiền VND nhất quán.
- Tích hợp các báo cáo mới vào `StatisticsMenu`.
- Xử lý empty datasets, invalid years, deleted references và integer overflow.
- Bảo đảm statistics chỉ đọc dữ liệu, không thay đổi transactions hoặc wallet balances.
- Kiểm thử báo cáo với dữ liệu mẫu và dữ liệu được khôi phục từ Binary files.

**Deliverable:**

- Annual Overview và Income/Expense Breakdown hoạt động chính xác.
- Dashboard hiển thị dữ liệu thực tế.
- Các báo cáo được truy cập từ CLI.
- Có test cases và expected results.

---

## Thứ tự phối hợp trong tuần

### Chủ Nhật – Thứ Hai (29–30/11): Interface Agreement

- TV1 thống nhất persistence orchestration, random-access interfaces và error-handling contracts.
- TV2/TV3 thống nhất reference validation, transaction balance updates và ID restoration.
- TV4 xác nhận các interfaces cần thiết cho Statistics và Dashboard.
- Cả nhóm đồng bộ `main`.

### Thứ Ba – Thứ Tư (01–02/12): Implementation

- TV1 implement PersistenceManager và shared utilities.
- TV2 hoàn thiện Master Data persistence và balance operations.
- TV3 ưu tiên hoàn thành Transaction/Recurring Persistence, sau đó implement Edit/Delete.
- TV4 implement Annual Overview, Breakdown và Dashboard.

**Checkpoint:** Các module chính có implementation và kết quả unit tests.

### Thứ Năm (03/12): Integration & Testing

- Hoàn thành các feature PRs.
- TV1 review và tích hợp các module đã pass tests.
- Kiểm tra application-wide save/load.
- Kiểm tra wallet balances và recurring generation sau khi restart.
- Chạy regression tests và xử lý integration issues.

### Thứ Sáu (04/12): Demo & Documentation

- Cả nhóm đồng bộ `main` và clean build.
- Kiểm thử đầy đủ workflow lưu/đọc dữ liệu qua nhiều phiên chạy.
- Kiểm tra Dashboard và tất cả Statistics reports.
- Tổng hợp Weekly Report, Git Commit Log, AI Usage Declaration và evidence.
- Ghi nhận các chức năng chưa hoàn thành hoặc chưa được kiểm thử.

---

## Integration Dependencies

```text
Application Persistence (TV1)
  ├── Master Data Persistence (TV2)
  └── Transaction & Recurring Persistence (TV3)

Transaction Edit/Delete (TV3)
  └── Wallet Balance Operations (TV2)

Statistics & Dashboard (TV4)
  ├── Master Data (read-only)
  └── Transactions (read-only)

FinanceManager (TV1)
  └── All Completed Modules
```

**Data loading order:**

```text
Wallets
    ↓
Income Sources
    ↓
Expense Categories
    ↓
Transactions
    ↓
Recurring State
    ↓
Application Ready
```

**Integration rules:**

- Restore wallet balances trực tiếp từ saved records, không replay transactions.
- Không generate recurring transactions trong quá trình load.
- Không sử dụng partially restored data như một dataset hợp lệ.
- Thống nhất cơ chế staging/commit dữ liệu trước khi thay thế saved dataset.
- Random-access updates phải bảo đảm tính nhất quán giữa records và string pools.
- Không thay đổi binary format version khi chưa thống nhất với cả nhóm.

Statistics và Dashboard có thể triển khai song song, không cần chờ hoàn thành persistence.

---

## Checklist cuối Sprint 4

- Application-wide Binary save/load hoạt động.
- Missing/corrupted files được xử lý an toàn.
- Random-access file operations hoạt động.
- Master Data Rename/Delete giữ đúng IDs và references.
- Transaction Binary Persistence hoạt động.
- Recurring Binary Persistence hoạt động.
- Wallet Balance không bị cập nhật trùng khi load.
- Recurring generation không tạo trùng sau khi restart.
- Transaction Edit/Delete hoạt động và cập nhật đúng số dư.
- Annual Overview hoạt động.
- Income by Source hoạt động.
- Expenses by Category hoạt động.
- Dashboard hiển thị tổng số dư và số dư từng ví.
- Number formatting nhất quán.
- Các chức năng đã hoàn thành được tích hợp vào CLI.
- CMake build và regression tests passed.
- Pull Requests được review và merge.
- Demo checkpoint và Weekly Report hoàn thành.

> **Scope boundary:** Ưu tiên hoàn thành các chức năng chính và tính nhất quán dữ liệu. Advanced crash recovery, performance optimisation, extensive cross-platform testing và final submission documentation được tiếp tục trong Sprint 5. Không đánh dấu hoàn thành các chức năng chưa implement hoặc chưa kiểm thử.
