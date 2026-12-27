# College Management System

A complete C11 console implementation of the supplied college management algorithm. Uses singly linked lists in memory and a local text database between sessions.

## Run on Windows

Open this folder and double-click `college.exe`, or run it from PowerShell:

```powershell
.\college.exe
```

On first launch, create your administrator ID, name and password. There are no default credentials. Log in as administrator to add students and employees, assigning a password to each. Then use their IDs and passwords from the main menu.

The database is created in the current working directory. To choose its location:

```powershell
.\college.exe "C:\path\to\college.db"
```

Use `0` to leave a menu. Each completed change is saved immediately. Input ending midway through a form discards that unfinished change. Enter monetary amounts as integer cents: `125050` means 1,250.50 in your chosen currency. Use only fictitious data for this classroom prototype: passwords are visible during entry and stored as plain text.

## Build

Requires GCC or another C11 compiler; no third-party libraries.

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 main.c -o college.exe
```

On Linux/macOS, use `-o college` and run `./college`. The included executable was built for Windows x64.

## Features

| Role | Features |
|---|---|
| Administrator | Add/modify/archive/restore students; list and search by branch, year, both, or ID |
| Administrator | Add staff; search by ID/designation; list all staff |
| Administrator | Record bus/library/laboratory/exam payments; history by student, transaction or date; individual/all dues |
| Administrator | Add/update six subject and two laboratory marks; query by student or semester |
| Administrator | Record salaries; query by employee or month and calculate matching totals |
| Student | Own marks, backlog count, payment history, dues and profile |
| Staff | Own salary payments and profile |

Marks range from 0 to 100; a mark below 50 counts as a backlog, including laboratories. Years range from 1 to 8, semesters from 1 to 16. IDs accept letters, digits, underscores and hyphens and are unique within each role. Contacts require 7-15 digits. Names, branches and designations allow spaces. Record fields support up to 127 bytes and cannot contain `|`. Fees and salary components are capped at 100,000,000 cents each. Payment amounts must be positive and cannot exceed that category's outstanding balance.

## Design and deliberate corrections to the brief

- One `Record` struct and linked list represent all record types. Functions traverse and filter by record type and ID. Lookup is O(n); listing all dues is O(students × records).
- A single versioned `college.db` replaces the brief's separate text files. This keeps related student ID changes together. No separate record counters or student-ID list can become stale.
- Payments store actual transaction amounts and timestamps. Dues are initial assessments minus payment history. Transaction IDs increase across all stored payments.
- Starting fee assessments are entered when adding a student because the brief gives no default fee amounts.
- Student deletion archives the record and disables login. Records can be restored; historical payments and marks remain available. Changing a student ID also updates linked marks and payments.
- Each student/semester has one marks record, with explicit confirmation before replacement. Salary payment is unique per employee/month.
- Salary net = basic + HRA + TA - PF - loss of pay. Negative net payments are rejected. Monthly reports total only the chosen month.
- Dates include a year (`YYYY-MM-DD`), salaries use `YYYY-MM`, and invalid calendar dates are rejected.
- Staff have their own passwords, rather than using employee IDs as passwords. Profiles do not display passwords.
- Menu loops replace recursive menus; list traversal includes the last node and safely handles empty lists and missing IDs.
- The program writes a temporary database, keeps the previous version as `.bak`, and replaces the original. Failed replacement attempts restore the backup. This is a single-process classroom application: do not run simultaneous writers. The backup contains the previous state and is not an automatic recovery service.

## Source guide

`main.c` contains input validation; linked-list allocation and lookup; database loading/saving; student management; fee management; marks; staff/payroll; role login and main menus. It consolidates the brief's numerous headers into one compilable translation unit. `test.ps1` provides reproducible integration tests.

## Storage format

The first line is `COLLEGE1`. Each subsequent line contains a type letter and 14 pipe-separated fields; unused fields are empty. Field indices below start at zero.

| Type | Fields |
|---|---|
| A | 0 ID, 1 name, 3 password |
| S | 0 ID, 1 name, 2 branch, 3 password, 4 contact, 5 year, 6-9 initial fees, 10 archived flag |
| E | 0 ID, 1 name, 2 branch, 3 password, 4 designation, 5 basic salary |
| P | 0 student ID, 1 transaction ID, 2 category (0-3), 3 amount, 4 timestamp |
| M | 0 student ID, 1 semester, 2-7 subject marks, 8-9 laboratory marks |
| W | 0 employee ID, 1 month, 2 basic, 3 HRA, 4 TA, 5 PF, 6 loss, 7 net |

The file is application-managed. Structural errors are rejected at startup, but imported/manually edited data does not undergo the full interactive validation. This prototype does not provide password hashing, file encryption, access control against someone directly accessing the database, multiuser concurrency, or a production audit trail.

## Test

```powershell
powershell -ExecutionPolicy Bypass -File .\test.ps1
```

Tests use an isolated temporary database and check persistent records across process restarts; all three logins; incorrect credentials; overpayment rejection; missing IDs; marks validation and backlog calculation; duplicate salary rejection; monthly expense filtering; ID migration; and archive/restore. No real student or employee data is included.

## Suggested demonstration

1. Create the administrator account and sign in.
2. Add a student and set four initial fee assessments.
3. Record a partial fee payment and display the remaining dues.
4. Add marks for a semester, including one mark below 50.
5. Add an employee and record a monthly salary.
6. Log out and demonstrate each person's own portal.
7. Restart the application to show the records persist.
