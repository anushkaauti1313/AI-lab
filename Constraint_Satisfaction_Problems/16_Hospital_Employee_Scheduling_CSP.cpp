/*
 * Problem 16: Hospital Employee Shift Scheduling using CSP
 *
 * Problem Statement:
 * A hospital needs to assign employees to morning, afternoon and night shifts for
 * a particular day. Each employee has availability constraints, and every shift
 * requires a minimum number of employees.
 * Requirements:
 * - Define employees as variables.
 * - Define available shifts as domains.
 * - Ensure that employees are assigned only to available shifts.
 * - Ensure minimum staffing requirements are satisfied.
 * - Generate a valid shift schedule.
 */

#include <iostream>
#include <vector>
#include <string>
#include <limits>

struct Employee {
    std::string name;
    std::vector<int> availableShifts; // 0=Morning, 1=Afternoon, 2=Night
};

static bool canStillMeetMin(int empIdx, int totalEmp,
                            const std::vector<int>& shiftCount,
                            const std::vector<int>& minRequired) {
    int remaining = totalEmp - empIdx;
    int deficit = 0;
    for (int s = 0; s < 3; ++s) {
        if (shiftCount[s] < minRequired[s]) {
            deficit += (minRequired[s] - shiftCount[s]);
        }
    }
    return deficit <= remaining;
}

static bool solveShiftCSP(int empIdx,
                          const std::vector<Employee>& employees,
                          const std::vector<int>& minRequired,
                          std::vector<int>& assignment,
                          std::vector<int>& shiftCount,
                          long long& statesChecked) {
    ++statesChecked;
    int totalEmp = static_cast<int>(employees.size());
    if (!canStillMeetMin(empIdx, totalEmp, shiftCount, minRequired)) {
        return false; // Forward-checking pruning
    }
    if (empIdx == totalEmp) {
        for (int s = 0; s < 3; ++s) {
            if (shiftCount[s] < minRequired[s]) return false;
        }
        return true;
    }

    for (int shift : employees[empIdx].availableShifts) {
        assignment[empIdx] = shift;
        ++shiftCount[shift];
        if (solveShiftCSP(empIdx + 1, employees, minRequired, assignment, shiftCount, statesChecked)) {
            return true;
        }
        --shiftCount[shift];
        assignment[empIdx] = -1;
    }
    return false;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Hospital Employee Shift Scheduling (CSP)\n";
    std::cout << "Algorithm     : Backtracking CSP with Staffing Forward Check\n";
    std::cout << "=================================================================\n\n";

    const std::string shiftNames[3] = {"Morning", "Afternoon", "Night"};

    std::cout << "Select input mode:\n"
              << "  1. Use built-in sample hospital staff & shift requirements (default)\n"
              << "  2. Enter custom employees, availability, and minimum staffing\n"
              << "Choice: ";
    int choice = 1;
    if (!(std::cin >> choice)) choice = 1;

    std::vector<Employee> employees;
    std::vector<int> minRequired(3, 2);

    if (choice == 2) {
        int n = 0;
        std::cout << "Enter minimum staff required for Morning, Afternoon, Night: ";
        while (!(std::cin >> minRequired[0] >> minRequired[1] >> minRequired[2]) ||
               minRequired[0] < 0 || minRequired[1] < 0 || minRequired[2] < 0) {
            std::cout << "Invalid counts: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        std::cout << "Enter number of employees (>= 1): ";
        while (!(std::cin >> n) || n < 1) {
            std::cout << "Invalid input: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        employees.resize(n);
        for (int i = 0; i < n; ++i) {
            std::cout << "Employee " << (i + 1) << " name: ";
            std::cin >> employees[i].name;
            std::cout << "  Available for Morning Afternoon Night (3 ints: 1=yes, 0=no): ";
            int m, a, ni;
            while (!(std::cin >> m >> a >> ni) || (m != 0 && m != 1) || (a != 0 && a != 1) || (ni != 0 && ni != 1)) {
                std::cout << "Enter three 0/1 flags: ";
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
            if (m) employees[i].availableShifts.push_back(0);
            if (a) employees[i].availableShifts.push_back(1);
            if (ni) employees[i].availableShifts.push_back(2);
        }
    } else {
        minRequired = {3, 2, 2};
        employees = {
            {"Dr_Ananya",   {0, 1}},
            {"Nurse_Ravi",  {0, 2}},
            {"Nurse_Meera", {1, 2}},
            {"Tech_Karan",  {0, 1, 2}},
            {"Dr_Suresh",   {0, 2}},
            {"Nurse_Pooja", {1, 2}},
            {"Tech_Neha",   {0, 1}}
        };
    }

    std::cout << "\n--- CSP Configuration ---\n";
    std::cout << "Minimum Staffing: Morning=" << minRequired[0]
              << ", Afternoon=" << minRequired[1]
              << ", Night=" << minRequired[2] << "\n";
    std::cout << "Employee Domains:\n";
    for (const auto& emp : employees) {
        std::cout << "  - " << emp.name << ": {";
        for (size_t i = 0; i < emp.availableShifts.size(); ++i) {
            std::cout << shiftNames[emp.availableShifts[i]]
                      << (i + 1 < emp.availableShifts.size() ? ", " : "");
        }
        std::cout << "}\n";
    }

    std::vector<int> assignment(employees.size(), -1);
    std::vector<int> shiftCount(3, 0);
    long long statesChecked = 0;

    bool solved = solveShiftCSP(0, employees, minRequired, assignment, shiftCount, statesChecked);

    std::cout << "\n================ FINAL SHIFT SCHEDULE ================\n";
    if (solved) {
        for (size_t i = 0; i < employees.size(); ++i) {
            std::cout << "  " << employees[i].name << "  -->  " << shiftNames[assignment[i]] << " Shift\n";
        }
        std::cout << "\nStaff Count Per Shift:\n";
        for (int s = 0; s < 3; ++s) {
            std::cout << "  " << shiftNames[s] << ": " << shiftCount[s]
                      << " (Min required: " << minRequired[s] << ")\n";
        }
    } else {
        std::cout << "No valid shift schedule satisfies all availability and staffing constraints.\n";
    }
    std::cout << "Search States Checked: " << statesChecked << "\n";
    std::cout << "======================================================\n";

    return 0;
}
