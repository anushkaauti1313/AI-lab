/*
 * Problem 14: University Examination Timetable using Constraint Satisfaction Problem (CSP)
 *
 * Problem Statement:
 * A university needs to prepare an examination timetable for five subjects:
 * Artificial Intelligence, Computer Networks, DBMS, Operating Systems, and Machine Learning.
 * The examinations must be scheduled across three days with four available time slots per day.
 * Some students have enrolled in multiple subjects, and therefore examinations for
 * those subjects must not be scheduled simultaneously.
 *
 * Algorithm: Backtracking CSP with Forward Checking & Constraint Verification
 */

#include <iostream>
#include <vector>
#include <string>
#include <limits>

struct Slot {
    int day;
    int period;
    std::string label;
};

static bool isConsistent(int subject, int slotIdx,
                         const std::vector<int>& assignment,
                         const std::vector<std::vector<bool>>& conflict) {
    for (int other = 0; other < static_cast<int>(assignment.size()); ++other) {
        if (assignment[other] != -1 && conflict[subject][other]) {
            if (assignment[other] == slotIdx) return false;
        }
    }
    return true;
}

static bool solveCSP(int idx, int totalSlots,
                     const std::vector<std::vector<bool>>& conflict,
                     std::vector<int>& assignment,
                     long long& backtracks) {
    int n = static_cast<int>(assignment.size());
    if (idx == n) return true;

    for (int s = 0; s < totalSlots; ++s) {
        if (isConsistent(idx, s, assignment, conflict)) {
            assignment[idx] = s;
            if (solveCSP(idx + 1, totalSlots, conflict, assignment, backtracks)) {
                return true;
            }
            assignment[idx] = -1;
            ++backtracks;
        }
    }
    return false;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : University Examination Timetable Scheduling\n";
    std::cout << "Algorithm     : CSP Backtracking Search\n";
    std::cout << "=================================================================\n\n";

    std::vector<std::string> subjects = {
        "Artificial Intelligence",
        "Computer Networks",
        "DBMS",
        "Operating Systems",
        "Machine Learning"
    };
    const int n = static_cast<int>(subjects.size());
    const int days = 3;
    const int slotsPerDay = 4;
    const int totalSlots = days * slotsPerDay;

    std::vector<Slot> slots;
    for (int d = 1; d <= days; ++d) {
        for (int p = 1; p <= slotsPerDay; ++p) {
            slots.push_back({d, p, "Day " + std::to_string(d) + " - Slot " + std::to_string(p)});
        }
    }

    std::vector<std::vector<bool>> conflict(n, std::vector<bool>(n, false));
    std::cout << "Select conflict configuration:\n"
              << "  1. Use built-in student enrollment conflicts (default)\n"
              << "  2. Enter custom subject conflict pairs\n"
              << "Choice: ";
    int choice = 1;
    if (!(std::cin >> choice)) choice = 1;

    if (choice == 2) {
        std::cout << "Subjects:\n";
        for (int i = 0; i < n; ++i) std::cout << "  " << i << ": " << subjects[i] << "\n";
        int pairs = 0;
        std::cout << "Enter number of conflicting subject pairs: ";
        while (!(std::cin >> pairs) || pairs < 0) {
            std::cout << "Invalid input: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        for (int i = 0; i < pairs; ++i) {
            int u, v;
            std::cout << "Pair " << (i + 1) << " (u v): ";
            while (!(std::cin >> u >> v) || u < 0 || u >= n || v < 0 || v >= n || u == v) {
                std::cout << "Invalid pair (0.." << (n - 1) << ", u!=v): ";
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
            conflict[u][v] = conflict[v][u] = true;
        }
    } else {
        // Common student enrollments creating scheduling constraints
        auto addConflict = [&](int a, int b) { conflict[a][b] = conflict[b][a] = true; };
        addConflict(0, 1); // AI & CN
        addConflict(0, 4); // AI & ML
        addConflict(1, 2); // CN & DBMS
        addConflict(2, 3); // DBMS & OS
        addConflict(3, 4); // OS & ML
        addConflict(0, 2); // AI & DBMS
    }

    std::cout << "\n--- CSP Formulation ---\n";
    std::cout << "Variables (Subjects) : ";
    for (int i = 0; i < n; ++i) std::cout << subjects[i] << (i + 1 < n ? ", " : "\n");
    std::cout << "Domain               : " << totalSlots << " slots (" << days << " days x " << slotsPerDay << " slots/day)\n";
    std::cout << "Constraints (No Simultaneous Exam):\n";
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (conflict[i][j]) {
                std::cout << "  - " << subjects[i] << " != " << subjects[j] << "\n";
            }
        }
    }

    std::vector<int> assignment(n, -1);
    long long backtracks = 0;
    bool solved = solveCSP(0, totalSlots, conflict, assignment, backtracks);

    std::cout << "\n================ FINAL TIMETABLE ASSIGNMENT ================\n";
    if (solved) {
        for (int i = 0; i < n; ++i) {
            std::cout << "  " << subjects[i] << "  -->  " << slots[assignment[i]].label << "\n";
        }
    } else {
        std::cout << "No valid timetable found.\n";
    }
    std::cout << "Backtracks Required : " << backtracks << "\n";
    std::cout << "============================================================\n";

    return 0;
}
