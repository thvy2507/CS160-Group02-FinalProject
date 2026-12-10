# Sprint 5 Statistics and Dashboard Verification

TV4 verified commit `4a2fe8e` for issue #44 on Windows PowerShell 5.1 on 10 December 2026. The CMake/MinGW application build succeeded. The CLI was run twice in the same fresh directory, using only sample data. The first run saved the data on exit. The second run loaded it from binary files before displaying the Dashboard.

## Demo setup

Start with an empty data directory. In Wallet Management, add Cash with an opening balance of 1,000,000 VND and Bank with 2,000,000 VND. Create the Salary and Bonus income sources and the Food and Rent expense categories. Add the transactions below in the order shown. All dates are entered as `DD/MM/YYYY`.

| Date | Type | Wallet | Source or category | Amount (VND) |
| --- | --- | --- | --- | ---: |
| 01/01/2026 | Income | Cash | Salary | 500,000 |
| 31/12/2025 | Income | Bank | Bonus | 100,000 |
| 15/11/2026 | Income | Bank | Bonus | 200,000 |
| 20/11/2026 | Expense | Cash | Food | 200,000 |
| 31/12/2025 | Expense | Bank | Rent | 50,000 |

Rename Bonus to Project Bonus and delete the Food category after adding all transactions. This exercises historical references. The Dashboard should show Cash at 1,300,000 VND, Bank at 2,250,000 VND and a combined balance of 3,550,000 VND.

## Five report demos

From the Dashboard, choose **3. Reports and Statistics** for each scenario. The menu returns to the Dashboard after a successful report. In the table, each three-amount result is ordered as **Income / Expense / Net Balance**, in VND.

| Statistics option | Main demo and expected result | Alternative case and expected result |
| --- | --- | --- |
| 1. Summary by date range | Enter `01/01/2026` to `31/12/2026`. The result is `700,000 / 200,000 / 500,000`. The transaction on `01/01/2026` is included. | Reverse the start and end dates to see the date-range error. |
| 2. Summary by date and wallet | Select Cash (ID `1`) and enter the same date range. The result is `500,000 / 200,000 / 300,000`. | Select Bank (ID `2`) with the same range. Expect `200,000 / 0 / 200,000`. |
| 3. Annual overview | Enter `2026 2025 2026`. The report shows 2025 once with `100,000 / 50,000 / 50,000`, then 2026 once with `700,000 / 200,000 / 500,000`. | Enter `2025` alone to show just the 2025 row. Enter `abc` to see the invalid-year prompt. |
| 4. Income by source | Enter `2026 2025`. Total Income is `800,000`, grouped into Salary `500,000` and Project Bonus `300,000`. | Enter `2030` to see Total Income `0` and `No matching transactions.` |
| 5. Expenses by category | Enter `2026 2025`. Total Expense is `250,000`, grouped into Food `200,000` and Rent `50,000`. The historical Food transaction still appears after the category is deleted. | Enter `2026` alone. Expect Total Expense `200,000`, all in Food. |

Annual Overview produces a separate row per selected year. Each breakdown combines the selected years into one report with a grand total and a total per source or category. To show persistence, exit from the Dashboard with `0`, reopen the app from the same directory, and repeat the main report inputs.

## Recorded results

- The Windows verification passed all eight checks. The main scenario for each report matched the expected amounts and returned to the Dashboard before and after restart.
- Both sessions showed the expected wallet balances and historical references. The Windows run also checked binary save and restore, an invalid date range, invalid year input, and an empty report. Alternative scenarios in the table show additional inputs for the live demo.
- The Linux regression run passed all 18 test programs with AddressSanitizer and UndefinedBehaviorSanitizer enabled. Leak detection was disabled for that run. The statistics CLI regression covers overflow when the sum of valid breakdown groups exceeds the supported amount.

Windows evidence: [summary](summary.txt), [before restart](before-restart.txt), [after restart](after-restart.txt).
