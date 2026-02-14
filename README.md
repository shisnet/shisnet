# C++ Employee Payroll Database Program

A console-based C++ program to:
- Store employee personal data, including **birth date**, **Social Security Number**, **tax withholding status**, and **hourly pay rate**.
- Import and store an employee photograph file path.
- Track employee timesheet entries.
- Produce payroll for a selected date range.
- Summarize taxes owed by employees (withholding) and employer (payroll taxes).

## Build

```bash
g++ -std=c++17 -O2 -Wall -Wextra payroll_system.cpp -o payroll_system
```

## Run

```bash
./payroll_system
```

## Main menu options

1. Add employee (includes DOB, SSN, withholding status, and photo import)
2. List employees
3. Log timesheet entry
4. Run payroll and tax summary
5. View employee details
6. Exit

## Tax withholding status

- `standard` → 12% federal withholding
- `reduced` → 8% federal withholding
- `exempt` → 0% federal withholding

Social Security + Medicare employee taxes still apply, and employer payroll taxes are calculated separately.

## Data files

The app stores data in local files created in the working directory:
- `employees.csv`
- `timesheets.csv`
- `employee_photos/` (copied imported images)

Payroll reports are exported as:
- `payroll_report_<start>_to_<end>.txt`
