## Windows installer build

See [START-HERE.txt](START-HERE.txt) for packaging and testing. The installed build uses a separate Windows profile folder for records. The instructions below describe the development build.

# Student Budget Management System (V5)

A beginner-friendly Windows desktop application written in C using raylib for the Structured Programming Using C capstone project.

## Download & Installation

[![Download for Windows](https://img.shields.io/badge/Download_for_Windows-28A745?style=for-the-badge)](https://github.com/TohaLabs-12/Student-Budget-Management-System/releases/download/v5.0.1-beta.1/StudentBudgetManagerSetup.exe)

**Version 5.0.1 Beta | Windows 11 (64-bit) | 2.82 MB**

Download and run the installer. No programming tools are required.

## Application Screenshots

| Dashboard | Monthly Budget |
|:---------:|:--------------:|
| ![Dashboard](screenshots/dashboard.jpeg) | ![Budget](screenshots/budget.jpeg) |

| Add Income | Add Expense |
|:----------:|:-----------:|
| ![Income](screenshots/income.jpeg) | ![Expense](screenshots/expense.jpeg) |

| Transaction History | 
|:-------------------:|:----------------:|
| ![Transactions](screenshots/transaction.jpeg) |

---

## Features

- Green-and-white dashboard with income, expenses and available balance.
- Record income and expenses, validate input and categorise spending.
- View transaction history.
- Save a separate budget for each month and year.
- View monthly, yearly, all-time and custom reports with category totals.
- Show warnings for negative balances and exceeded budgets without blocking valid expenses.
- Save records locally using CSV files.
- Clear Transactions and Reset All Data, with confirmation dialogs and automatic backups.

## Requirements

- Windows 11, GCC (MSYS2 UCRT64), raylib.
- The commands below use the default MSYS2 installation at C:\msys64.

## Run the project

Extract the whole ZIP. Open the extracted project folder in VS Code, then open its terminal. The root folder contains `main.c`, `include`, `src` and `data`.

Run:

```powershell
Test-Path .\main.c
Test-Path .\src\app.c
```

Both should return True. Compile from this folder:

```powershell
.\build.bat
```

Or compile directly:

```powershell
gcc main.c src\app.c src\dashboard.c src\income.c src\expenses.c src\transaction.c src\budget.c src\reports.c src\storage.c -Iinclude -IC:\msys64\ucrt64\include -LC:\msys64\ucrt64\lib -lraylib -lopengl32 -lgdi32 -lwinmm -lm -o budget_app.exe
```

Then run:

```powershell
.\budget_app.exe
```

Run the executable from the project root so the relative `data/` paths work.

## Upgrading from V4

This ZIP is a **complete standalone project**, not an upgrade-only patch. It doesn't contain your existing records. Keep your V4 folder as a backup.

- To run V5 separately, extract it into a fresh folder. If you'd like to carry over your records, close the application and copy your existing `data/transactions.csv` and `data/budget.csv` into the new data folder.
- If your original project already has a Git repository, copy the new `main.c`, `include/`, `src/`, `build.bat`, and README into that existing project instead. Preserve its data folder, Git history and any custom .gitignore rules. Add the following rules to .gitignore:
  ```
  data/*
  !data/.gitkeep
  ```
  A file previously tracked by Git is NOT automatically untracked by .gitignore; inspect `git status` before publishing.

## Report filters

Reports opens on the current month of the computer's local calendar. Click the date box once to replace its value. Results update automatically when the date is valid.

- Monthly accepts YYYY-MM. Use Previous and Next to move across months, including December to January.
- Yearly accepts YYYY. Previous and Next move by one year.
- All Time includes every recorded transaction.
- Custom Range takes two YYYY-MM-DD dates and includes both endpoints.

Net is income minus expenses for the chosen period. The dashboard shows the all-time balance and the last budget you saved. Enter a month and year in Monthly Budget to look up a saved limit. Saving a new limit for that month leaves the other months unchanged. Expenses are checked against their transaction month's limit.

V4 single-row budget files load directly. V5 stores one row per saved month in budget.csv with the last selected month first. Keep a separate V4 backup. V4 cannot read a multi-row V5 budget file. Only records still present in your V4 files can be imported.

## Data management

Open **Reports** and select one of the red buttons:

| Action | Income/expenses/history | Monthly budgets |
| --- | --- | --- |
| Clear Transactions | Cleared | Retained |
| Reset All Data | Cleared | Reset to unset |

Both actions cover all months regardless of the report filter and require confirmation. Cancel makes no changes. The report totals and balance are calculated from the stored records automatically.

Before clearing any data, the application makes a separate backup folder under `data/` named `backup-YYYYMMDD-HHMMSS-NNN`. The folder contains copies of both CSV files. Missing, never-created files are represented by empty default CSV files. Each backup gets a unique suffix. If the backup fails, the application does not clear anything.

To restore an earlier backup, close the application, copy your current data files somewhere safe, then copy the desired backup's `transactions.csv` and `budget.csv` back into the root data folder. Restart the app. Keep backups private; do not upload them to a public repository.

A reset of both files writes the budget first and then transactions. If the later save fails, it attempts to restore the previous budget. If restoration also fails or the computer unexpectedly shuts down in between file writes, use the independent backup to recover. The two-file reset is not a single atomic disk operation.

If a CSV file cannot be read or validated, clearing is disabled. Backup and repair that file before continuing. The app may show zero for unreadable records until repaired. Only run one app instance at a time.

## Validation and scope

- Dates must be real dates in YYYY-MM-DD format, between 2000 and 2100.
- Amounts accepted: NGN 0.01 to NGN 1,000,000,000.00, with up to two decimal places.
- Blank descriptions, commas, quotation marks, control characters and descriptions exceeding 49 characters are rejected.
- Standard categories: Food, Transportation, Accommodation, Education, Data and Internet, Personal Care, Entertainment, Others.
- Aliases such as Transport, Data and Other are accepted. Legacy unrecognised categories are listed under Others in reports.
- Dashboard balance, income and expenses are all-time totals. Reports follow their own selected dates.
- Each saved budget is keyed by year and month.
- Up to 1,000 transactions. Clearing starts new transaction IDs at 1.
- Data is local; no database server or bank integration.

## Quick manual tests (use a disposable sample-data project)

1. Start the app. Add income of NGN 10,000, a budget of NGN 5,000 and an expense of NGN 1,000 for the same month.
2. Open Reports, select Clear Transactions and click Cancel. All data must remain.
3. Confirm Clear Transactions. Dashboard totals and history should be empty; budget should still be NGN 5,000.
4. Restart the app. Verify the empty transaction history and retained budget.
5. Add another income and expense. Select Reset All Data, confirm, and verify that the budget is also unset. Restart again.
6. Check for the two unique backup folders under data. Restore one backup in a disposable test copy to verify that its records reload.
7. Confirm invalid amounts, dates and categories are still rejected, and negative balance warnings still work.

## Verification

GCC on Linux passed 68 validation and storage checks, 43 reset and simulated confirmation checks and 20 V5 checks using simulated raylib calls. The native Windows build and display have not been tested here.
