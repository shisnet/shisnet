#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

struct Employee {
    int id{};
    std::string firstName;
    std::string lastName;
    std::string birthDate;           // YYYY-MM-DD
    std::string socialSecurityNumber;
    std::string withholdingStatus;   // standard | reduced | exempt
    std::string department;
    double hourlyRate{};
    std::string photoPath;
};

struct TimesheetEntry {
    int employeeId{};
    std::string workDate; // YYYY-MM-DD
    double hours{};
};

struct PayrollLine {
    int employeeId{};
    std::string fullName;
    std::string withholdingStatus;
    double totalHours{};
    double grossPay{};
    double employeeTaxes{};
    double employerTaxes{};
    double netPay{};
};

namespace TaxRates {
constexpr double FEDERAL_STANDARD = 0.12;
constexpr double FEDERAL_REDUCED = 0.08;
constexpr double FEDERAL_EXEMPT = 0.0;
constexpr double SOCIAL_SECURITY_EMPLOYEE = 0.062;
constexpr double SOCIAL_SECURITY_EMPLOYER = 0.062;
constexpr double MEDICARE_EMPLOYEE = 0.0145;
constexpr double MEDICARE_EMPLOYER = 0.0145;
constexpr double FUTA_EMPLOYER = 0.006;
constexpr double SUTA_EMPLOYER = 0.03;
}

bool isDateInRange(const std::string &date, const std::string &start, const std::string &end) {
    return date >= start && date <= end;
}

std::vector<std::string> splitCSVLine(const std::string &line) {
    std::vector<std::string> cells;
    std::stringstream ss(line);
    std::string cell;
    while (std::getline(ss, cell, ',')) {
        cells.push_back(cell);
    }
    return cells;
}

std::string normalizeWithholdingStatus(const std::string &raw) {
    if (raw == "standard" || raw == "reduced" || raw == "exempt") {
        return raw;
    }
    return "standard";
}

std::string maskSSN(const std::string &ssn) {
    if (ssn.size() < 4) {
        return "****";
    }
    return "***-**-" + ssn.substr(ssn.size() - 4);
}

double federalWithholdingRate(const std::string &status) {
    if (status == "reduced") {
        return TaxRates::FEDERAL_REDUCED;
    }
    if (status == "exempt") {
        return TaxRates::FEDERAL_EXEMPT;
    }
    return TaxRates::FEDERAL_STANDARD;
}

std::vector<Employee> loadEmployees(const std::string &path) {
    std::vector<Employee> employees;
    std::ifstream file(path);
    if (!file.good()) {
        return employees;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) {
            continue;
        }

        auto cells = splitCSVLine(line);
        Employee e;

        if (cells.size() == 6) {
            e.id = std::stoi(cells[0]);
            e.firstName = cells[1];
            e.lastName = cells[2];
            e.socialSecurityNumber = cells[3];
            e.department = cells[4];
            e.hourlyRate = std::stod(cells[5]);
            e.birthDate = "";
            e.withholdingStatus = "standard";
            e.photoPath = "";
            employees.push_back(e);
            continue;
        }

        if (cells.size() != 9) {
            continue;
        }

        e.id = std::stoi(cells[0]);
        e.firstName = cells[1];
        e.lastName = cells[2];
        e.birthDate = cells[3];
        e.socialSecurityNumber = cells[4];
        e.withholdingStatus = normalizeWithholdingStatus(cells[5]);
        e.department = cells[6];
        e.hourlyRate = std::stod(cells[7]);
        e.photoPath = cells[8];
        employees.push_back(e);
    }

    return employees;
}

void saveEmployees(const std::string &path, const std::vector<Employee> &employees) {
    std::ofstream file(path, std::ios::trunc);
    for (const auto &e : employees) {
        file << e.id << ',' << e.firstName << ',' << e.lastName << ',' << e.birthDate << ','
             << e.socialSecurityNumber << ',' << e.withholdingStatus << ',' << e.department << ','
             << std::fixed << std::setprecision(2) << e.hourlyRate << ',' << e.photoPath << '\n';
    }
}

std::vector<TimesheetEntry> loadTimesheets(const std::string &path) {
    std::vector<TimesheetEntry> entries;
    std::ifstream file(path);
    if (!file.good()) {
        return entries;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) {
            continue;
        }

        auto cells = splitCSVLine(line);
        if (cells.size() != 3) {
            continue;
        }

        TimesheetEntry t;
        t.employeeId = std::stoi(cells[0]);
        t.workDate = cells[1];
        t.hours = std::stod(cells[2]);
        entries.push_back(t);
    }

    return entries;
}

void saveTimesheets(const std::string &path, const std::vector<TimesheetEntry> &entries) {
    std::ofstream file(path, std::ios::trunc);
    for (const auto &t : entries) {
        file << t.employeeId << ',' << t.workDate << ',' << std::fixed << std::setprecision(2) << t.hours << '\n';
    }
}

const Employee *findEmployeeById(const std::vector<Employee> &employees, int id) {
    for (const auto &e : employees) {
        if (e.id == id) {
            return &e;
        }
    }
    return nullptr;
}

int nextEmployeeId(const std::vector<Employee> &employees) {
    int maxId = 0;
    for (const auto &e : employees) {
        maxId = std::max(maxId, e.id);
    }
    return maxId + 1;
}

std::string importEmployeePhoto(int employeeId, const std::string &sourcePath) {
    if (sourcePath.empty() || sourcePath == "-") {
        return "";
    }

    std::filesystem::path source(sourcePath);
    if (!std::filesystem::exists(source)) {
        std::cout << "Photo file not found. Skipping photo import.\n";
        return "";
    }

    std::filesystem::path photoDir("employee_photos");
    std::filesystem::create_directories(photoDir);

    std::filesystem::path destination = photoDir / (std::to_string(employeeId) + "_" + source.filename().string());
    std::filesystem::copy_file(source, destination, std::filesystem::copy_options::overwrite_existing);
    return destination.string();
}

void addEmployee(std::vector<Employee> &employees, const std::string &path) {
    Employee e;
    e.id = nextEmployeeId(employees);

    std::cout << "First name: ";
    std::cin >> e.firstName;
    std::cout << "Last name: ";
    std::cin >> e.lastName;
    std::cout << "Birth date (YYYY-MM-DD): ";
    std::cin >> e.birthDate;
    std::cout << "Social Security Number (digits only): ";
    std::cin >> e.socialSecurityNumber;
    std::cout << "Withholding status (standard/reduced/exempt): ";
    std::cin >> e.withholdingStatus;
    e.withholdingStatus = normalizeWithholdingStatus(e.withholdingStatus);
    std::cout << "Department: ";
    std::cin >> e.department;
    std::cout << "Hourly pay rate: ";
    std::cin >> e.hourlyRate;

    std::string sourcePhotoPath;
    std::cout << "Photo file path to import (or - to skip): ";
    std::cin >> sourcePhotoPath;
    e.photoPath = importEmployeePhoto(e.id, sourcePhotoPath);

    employees.push_back(e);
    saveEmployees(path, employees);

    std::cout << "Added employee #" << e.id << " (" << e.firstName << ' ' << e.lastName << ")\n";
}

void listEmployees(const std::vector<Employee> &employees) {
    if (employees.empty()) {
        std::cout << "No employees in database.\n";
        return;
    }

    std::cout << "\nEmployees\n";
    std::cout << "-------------------------------------------------------------------------------------------------------------------\n";
    std::cout << std::left << std::setw(5) << "ID" << std::setw(18) << "Name" << std::setw(12) << "BirthDate"
              << std::setw(13) << "SSN" << std::setw(10) << "Status" << std::setw(14) << "Department"
              << std::right << std::setw(10) << "Rate" << "  Photo" << '\n';

    for (const auto &e : employees) {
        std::ostringstream name;
        name << e.firstName << ' ' << e.lastName;

        std::cout << std::left << std::setw(5) << e.id << std::setw(18) << name.str() << std::setw(12) << e.birthDate
                  << std::setw(13) << maskSSN(e.socialSecurityNumber) << std::setw(10) << e.withholdingStatus
                  << std::setw(14) << e.department << std::right << '$' << std::setw(9) << std::fixed
                  << std::setprecision(2) << e.hourlyRate << "  " << (e.photoPath.empty() ? "(none)" : e.photoPath)
                  << '\n';
    }
}

void showEmployeeDetails(const std::vector<Employee> &employees) {
    std::cout << "Employee ID: ";
    int employeeId = 0;
    std::cin >> employeeId;

    const auto *employee = findEmployeeById(employees, employeeId);
    if (!employee) {
        std::cout << "Employee not found.\n";
        return;
    }

    std::cout << "\nEmployee Details\n";
    std::cout << "ID: " << employee->id << '\n';
    std::cout << "Name: " << employee->firstName << ' ' << employee->lastName << '\n';
    std::cout << "Birth date: " << employee->birthDate << '\n';
    std::cout << "Social Security Number: " << employee->socialSecurityNumber << '\n';
    std::cout << "Withholding status: " << employee->withholdingStatus << '\n';
    std::cout << "Department: " << employee->department << '\n';
    std::cout << "Hourly rate: $" << std::fixed << std::setprecision(2) << employee->hourlyRate << '\n';
    std::cout << "Photo: " << (employee->photoPath.empty() ? "(none)" : employee->photoPath) << '\n';
}

void logTimesheet(std::vector<TimesheetEntry> &entries, const std::vector<Employee> &employees, const std::string &path) {
    TimesheetEntry t;
    std::cout << "Employee ID: ";
    std::cin >> t.employeeId;

    const auto *employee = findEmployeeById(employees, t.employeeId);
    if (!employee) {
        std::cout << "Employee not found.\n";
        return;
    }

    std::cout << "Work date (YYYY-MM-DD): ";
    std::cin >> t.workDate;
    std::cout << "Hours worked: ";
    std::cin >> t.hours;

    entries.push_back(t);
    saveTimesheets(path, entries);
    std::cout << "Timesheet entry saved for " << employee->firstName << ' ' << employee->lastName << ".\n";
}

std::vector<PayrollLine> runPayroll(const std::vector<Employee> &employees,
                                    const std::vector<TimesheetEntry> &timesheets,
                                    const std::string &startDate,
                                    const std::string &endDate) {
    std::map<int, double> employeeHours;

    for (const auto &entry : timesheets) {
        if (isDateInRange(entry.workDate, startDate, endDate)) {
            employeeHours[entry.employeeId] += entry.hours;
        }
    }

    std::vector<PayrollLine> lines;
    for (const auto &[employeeId, totalHours] : employeeHours) {
        const auto *employee = findEmployeeById(employees, employeeId);
        if (!employee) {
            continue;
        }

        const double grossPay = totalHours * employee->hourlyRate;
        const double employeeTaxes = grossPay *
                                     (federalWithholdingRate(employee->withholdingStatus) +
                                      TaxRates::SOCIAL_SECURITY_EMPLOYEE + TaxRates::MEDICARE_EMPLOYEE);
        const double employerTaxes = grossPay *
                                     (TaxRates::SOCIAL_SECURITY_EMPLOYER + TaxRates::MEDICARE_EMPLOYER +
                                      TaxRates::FUTA_EMPLOYER + TaxRates::SUTA_EMPLOYER);

        PayrollLine line;
        line.employeeId = employeeId;
        line.fullName = employee->firstName + " " + employee->lastName;
        line.withholdingStatus = employee->withholdingStatus;
        line.totalHours = totalHours;
        line.grossPay = grossPay;
        line.employeeTaxes = employeeTaxes;
        line.employerTaxes = employerTaxes;
        line.netPay = grossPay - employeeTaxes;
        lines.push_back(line);
    }

    std::sort(lines.begin(), lines.end(), [](const PayrollLine &a, const PayrollLine &b) { return a.employeeId < b.employeeId; });
    return lines;
}

void printPayrollReport(const std::vector<PayrollLine> &lines, const std::string &startDate, const std::string &endDate) {
    if (lines.empty()) {
        std::cout << "No payable time found in selected period.\n";
        return;
    }

    double totalGross = 0.0;
    double totalEmployeeTaxes = 0.0;
    double totalEmployerTaxes = 0.0;
    double totalNet = 0.0;

    std::cout << "\nPayroll Report (" << startDate << " to " << endDate << ")\n";
    std::cout << "----------------------------------------------------------------------------------------------------------------\n";
    std::cout << std::left << std::setw(5) << "ID" << std::setw(20) << "Name" << std::setw(10) << "Status"
              << std::right << std::setw(8) << "Hours" << std::setw(12) << "Gross" << std::setw(12)
              << "EmpTax" << std::setw(12) << "ErTax" << std::setw(12) << "Net" << '\n';

    for (const auto &line : lines) {
        totalGross += line.grossPay;
        totalEmployeeTaxes += line.employeeTaxes;
        totalEmployerTaxes += line.employerTaxes;
        totalNet += line.netPay;

        std::cout << std::left << std::setw(5) << line.employeeId << std::setw(20) << line.fullName
                  << std::setw(10) << line.withholdingStatus << std::right << std::setw(8) << std::fixed
                  << std::setprecision(2) << line.totalHours << std::setw(12) << line.grossPay << std::setw(12)
                  << line.employeeTaxes << std::setw(12) << line.employerTaxes << std::setw(12) << line.netPay << '\n';
    }

    std::cout << "----------------------------------------------------------------------------------------------------------------\n";
    std::cout << std::left << std::setw(35) << "TOTALS" << std::right << std::setw(8) << " " << std::setw(12)
              << totalGross << std::setw(12) << totalEmployeeTaxes << std::setw(12) << totalEmployerTaxes
              << std::setw(12) << totalNet << "\n\n";

    std::cout << "Tax Summary: Employee taxes withheld = $" << std::fixed << std::setprecision(2)
              << totalEmployeeTaxes << ", Employer payroll taxes owed = $" << totalEmployerTaxes << "\n";
}

void savePayrollReportToFile(const std::vector<PayrollLine> &lines,
                             const std::string &startDate,
                             const std::string &endDate,
                             const std::string &path) {
    std::ofstream out(path, std::ios::trunc);
    out << "Payroll report for " << startDate << " to " << endDate << "\n\n";

    double totalGross = 0.0;
    double totalEmployeeTaxes = 0.0;
    double totalEmployerTaxes = 0.0;
    double totalNet = 0.0;

    for (const auto &line : lines) {
        out << line.employeeId << ", " << line.fullName << ", status=" << line.withholdingStatus
            << ", hours=" << std::fixed << std::setprecision(2) << line.totalHours << ", gross=$" << line.grossPay
            << ", employeeTaxes=$" << line.employeeTaxes << ", employerTaxes=$" << line.employerTaxes
            << ", net=$" << line.netPay << '\n';
        totalGross += line.grossPay;
        totalEmployeeTaxes += line.employeeTaxes;
        totalEmployerTaxes += line.employerTaxes;
        totalNet += line.netPay;
    }

    out << "\nTotals\n";
    out << "Gross Pay: $" << totalGross << '\n';
    out << "Employee Taxes: $" << totalEmployeeTaxes << '\n';
    out << "Employer Taxes: $" << totalEmployerTaxes << '\n';
    out << "Net Pay: $" << totalNet << '\n';
}

void printMenu() {
    std::cout << "\nEmployee Payroll Database Program\n";
    std::cout << "1) Add employee (with DOB, SSN, withholding status, and photo import)\n";
    std::cout << "2) List employees\n";
    std::cout << "3) Log timesheet entry\n";
    std::cout << "4) Run payroll and tax summary\n";
    std::cout << "5) View employee details\n";
    std::cout << "6) Exit\n";
    std::cout << "Select option: ";
}

int main() {
    const std::string employeesDb = "employees.csv";
    const std::string timesheetsDb = "timesheets.csv";

    auto employees = loadEmployees(employeesDb);
    auto timesheets = loadTimesheets(timesheetsDb);

    while (true) {
        printMenu();
        int option = 0;
        std::cin >> option;

        if (!std::cin.good()) {
            std::cout << "Invalid input. Exiting.\n";
            break;
        }

        switch (option) {
        case 1:
            addEmployee(employees, employeesDb);
            break;
        case 2:
            listEmployees(employees);
            break;
        case 3:
            logTimesheet(timesheets, employees, timesheetsDb);
            break;
        case 4: {
            std::string startDate;
            std::string endDate;

            std::cout << "Start date (YYYY-MM-DD): ";
            std::cin >> startDate;
            std::cout << "End date (YYYY-MM-DD): ";
            std::cin >> endDate;

            auto lines = runPayroll(employees, timesheets, startDate, endDate);
            printPayrollReport(lines, startDate, endDate);

            const std::string reportFile = "payroll_report_" + startDate + "_to_" + endDate + ".txt";
            savePayrollReportToFile(lines, startDate, endDate, reportFile);
            std::cout << "Saved report to " << reportFile << "\n";
            break;
        }
        case 5:
            showEmployeeDetails(employees);
            break;
        case 6:
            std::cout << "Goodbye.\n";
            return 0;
        default:
            std::cout << "Unknown option.\n";
            break;
        }
    }

    return 0;
}
