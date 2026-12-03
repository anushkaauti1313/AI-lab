/*
 * Problem 62: College Timetable Generator using Constraint Satisfaction Problem (CSP)
 *
 * Problem Statement:
 * A department must schedule five courses:
 *   AI   - Faculty A - Group 1
 *   CN   - Faculty B - Group 1
 *   DBMS - Faculty A - Group 2
 *   OS   - Faculty C - Group 2
 *   ML   - Faculty B - Group 3
 * There are 4 available time slots and 3 classrooms.
 * Same faculty member or student group cannot attend two courses simultaneously.
 *
 * Algorithm: CSP Backtracking with Forward Checking
 */

#include <iostream>
#include <vector>
#include <string>
#include <iomanip>

struct Course {
    std::string name;
    std::string faculty;
    std::string group;
};

struct DomainVal {
    int slot;
    int room;
};

static bool consistentWithPrev(int varIdx, const DomainVal& val,
                               const std::vector<DomainVal>& assign,
                               const std::vector<Course>& courses) {
    for (int i = 0; i < static_cast<int>(assign.size()); ++i) {
        if (assign[i].slot == -1) continue;
        if (assign[i].slot == val.slot) {
            if (assign[i].room == val.room) return false;
            if (courses[i].faculty == courses[varIdx].faculty) return false;
            if (courses[i].group == courses[varIdx].group) return false;
        }
    }
    return true;
}

static bool solveTimetableCSP(int varIdx,
                              const std::vector<Course>& courses,
                              const std::vector<DomainVal>& domain,
                              std::vector<DomainVal>& assign,
                              long long& backtracks,
                              long long& checks) {
    int n = static_cast<int>(courses.size());
    if (varIdx == n) return true;

    for (const auto& val : domain) {
        ++checks;
        if (consistentWithPrev(varIdx, val, assign, courses)) {
            assign[varIdx] = val;

            // Forward check: ensure every unassigned course retains >= 1 valid value
            bool fcOk = true;
            for (int future = varIdx + 1; future < n; ++future) {
                bool hasOption = false;
                for (const auto& fVal : domain) {
                    if (consistentWithPrev(future, fVal, assign, courses)) {
                        hasOption = true;
                        break;
                    }
                }
                if (!hasOption) { fcOk = false; break; }
            }

            if (fcOk && solveTimetableCSP(varIdx + 1, courses, domain, assign, backtracks, checks)) {
                return true;
            }
            assign[varIdx] = {-1, -1};
            ++backtracks;
        }
    }
    return false;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : College Department Timetable Generator\n";
    std::cout << "Algorithm     : CSP (Backtracking + Forward Checking)\n";
    std::cout << "=================================================================\n\n";

    std::vector<Course> courses = {
        {"AI",   "Faculty A", "Group 1"},
        {"CN",   "Faculty B", "Group 1"},
        {"DBMS", "Faculty A", "Group 2"},
        {"OS",   "Faculty C", "Group 2"},
        {"ML",   "Faculty B", "Group 3"}
    };
    const int NUM_SLOTS = 4;
    const int NUM_ROOMS = 3;

    std::vector<DomainVal> domain;
    for (int s = 0; s < NUM_SLOTS; ++s) {
        for (int r = 0; r < NUM_ROOMS; ++r) {
            domain.push_back({s, r});
        }
    }

    std::cout << "--- CSP Formulation ---\n";
    std::cout << "Variables   : AI, CN, DBMS, OS, ML\n";
    std::cout << "Domain Size : " << domain.size() << " (4 Time Slots x 3 Classrooms)\n";
    std::cout << "Constraints :\n"
              << "  1. No Faculty conflict in same slot (AI != DBMS; CN != ML)\n"
              << "  2. No Student Group conflict in same slot (AI != CN; DBMS != OS)\n"
              << "  3. No Classroom conflict in same slot (AllDifferent((slot, room)))\n\n";

    std::vector<DomainVal> assign(courses.size(), {-1, -1});
    long long backtracks = 0, checks = 0;

    bool solved = solveTimetableCSP(0, courses, domain, assign, backtracks, checks);

    std::cout << "================ VALID TIMETABLE (CSP) ================\n";
    if (solved) {
        for (size_t i = 0; i < courses.size(); ++i) {
            std::cout << "  " << std::setw(5) << std::left << courses[i].name
                      << " (" << courses[i].faculty << ", " << courses[i].group << ")"
                      << "  -->  Slot " << (assign[i].slot + 1)
                      << ", Classroom R" << (assign[i].room + 1) << "\n";
        }
    } else {
        std::cout << "No valid timetable exists.\n";
    }
    std::cout << "Constraint Checks : " << checks << "\n";
    std::cout << "Backtracks        : " << backtracks << "\n";
    std::cout << "=======================================================\n";

    return 0;
}
