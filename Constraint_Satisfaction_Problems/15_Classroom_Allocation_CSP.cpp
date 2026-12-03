/*
 * Problem 15: Classroom Allocation System using CSP
 *
 * Problem Statement:
 * A university has five classrooms and six courses that must be conducted during
 * the same time period. Each classroom has a different seating capacity, and each
 * course has a specified student strength.
 * Requirements:
 * - Define courses as variables.
 * - Define available classrooms as domains.
 * - Ensure that each course is allocated a classroom with sufficient capacity.
 * - Ensure that no classroom is allocated to more than one course simultaneously.
 * - Generate a valid classroom allocation.
 *
 * Note: Under the strict 5-classroom, 6-simultaneous-course setup, the AllDifferent
 * constraint makes the problem unsatisfiable (Pigeonhole Principle). This program
 * faithfully detects and reports unsatisfiability for the 5-classroom/6-course
 * instance, and also lets the user enter custom classroom/course counts (e.g. >=6 rooms)
 * to observe a valid allocation.
 */

#include <iostream>
#include <vector>
#include <string>
#include <limits>

struct Course {
    std::string name;
    int strength;
};

struct Classroom {
    std::string name;
    int capacity;
};

static bool backtrackAllocate(int courseIdx,
                              const std::vector<Course>& courses,
                              const std::vector<Classroom>& rooms,
                              std::vector<int>& assignment,
                              std::vector<bool>& roomUsed,
                              long long& nodesExplored) {
    ++nodesExplored;
    if (courseIdx == static_cast<int>(courses.size())) {
        return true;
    }
    for (int r = 0; r < static_cast<int>(rooms.size()); ++r) {
        if (!roomUsed[r] && rooms[r].capacity >= courses[courseIdx].strength) {
            roomUsed[r] = true;
            assignment[courseIdx] = r;
            if (backtrackAllocate(courseIdx + 1, courses, rooms, assignment, roomUsed, nodesExplored)) {
                return true;
            }
            roomUsed[r] = false;
            assignment[courseIdx] = -1;
        }
    }
    return false;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : University Classroom Allocation System (CSP)\n";
    std::cout << "Algorithm     : CSP Backtracking with Capacity & AllDifferent Constraints\n";
    std::cout << "=================================================================\n\n";

    std::cout << "Select scenario:\n"
              << "  1. Exact Problem Statement (5 classrooms, 6 simultaneous courses) [default]\n"
              << "  2. Feasible Demo (6 classrooms, 6 simultaneous courses)\n"
              << "  3. Custom classrooms and courses\n"
              << "Choice: ";
    int choice = 1;
    if (!(std::cin >> choice)) choice = 1;

    std::vector<Classroom> rooms;
    std::vector<Course> courses;

    if (choice == 2) {
        rooms = {
            {"Room_101", 40}, {"Room_102", 55}, {"Room_103", 70},
            {"Room_104", 85}, {"Room_105", 100}, {"Room_106", 60}
        };
        courses = {
            {"CS301_AI", 50}, {"CS302_CN", 65}, {"CS303_DBMS", 80},
            {"CS304_OS", 95}, {"CS305_ML", 35}, {"CS306_SE", 55}
        };
    } else if (choice == 3) {
        int rCount = 0, cCount = 0;
        std::cout << "Enter number of classrooms (>= 1): ";
        while (!(std::cin >> rCount) || rCount < 1) {
            std::cout << "Invalid input: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        rooms.resize(rCount);
        for (int i = 0; i < rCount; ++i) {
            std::cout << "Classroom " << (i + 1) << " (name capacity): ";
            while (!(std::cin >> rooms[i].name >> rooms[i].capacity) || rooms[i].capacity <= 0) {
                std::cout << "Invalid input: ";
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
        }
        std::cout << "Enter number of courses (>= 1): ";
        while (!(std::cin >> cCount) || cCount < 1) {
            std::cout << "Invalid input: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        courses.resize(cCount);
        for (int i = 0; i < cCount; ++i) {
            std::cout << "Course " << (i + 1) << " (name strength): ";
            while (!(std::cin >> courses[i].name >> courses[i].strength) || courses[i].strength <= 0) {
                std::cout << "Invalid input: ";
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
        }
    } else {
        // Exact problem statement: 5 classrooms and 6 courses simultaneously
        rooms = {
            {"Room_101", 40},
            {"Room_102", 55},
            {"Room_103", 70},
            {"Room_104", 85},
            {"Room_105", 100}
        };
        courses = {
            {"CS301_AI",   50},
            {"CS302_CN",   65},
            {"CS303_DBMS", 80},
            {"CS304_OS",   95},
            {"CS305_ML",   35},
            {"CS306_SE",   55}
        };
    }

    std::cout << "\n--- CSP Formulation ---\n";
    std::cout << "Variables (Courses):\n";
    for (const auto& c : courses) {
        std::cout << "  - " << c.name << " (Strength: " << c.strength << ")\n";
    }
    std::cout << "Domain (Classrooms):\n";
    for (const auto& r : rooms) {
        std::cout << "  - " << r.name << " (Capacity: " << r.capacity << ")\n";
    }
    std::cout << "Constraints:\n"
              << "  1. Room capacity >= Course student strength\n"
              << "  2. AllDifferent(Courses) -> No classroom assigned to >1 course simultaneously\n\n";

    std::vector<int> assignment(courses.size(), -1);
    std::vector<bool> roomUsed(rooms.size(), false);
    long long nodesExplored = 0;

    bool solved = false;
    if (courses.size() <= rooms.size()) {
        solved = backtrackAllocate(0, courses, rooms, assignment, roomUsed, nodesExplored);
    } else {
        // Run backtracking explicitly on first rooms.size() or full set to show CSP failure
        solved = backtrackAllocate(0, courses, rooms, assignment, roomUsed, nodesExplored);
    }

    std::cout << "================ FINAL RESULT ================\n";
    if (solved) {
        std::cout << "Valid Classroom Allocation Found:\n";
        for (size_t i = 0; i < courses.size(); ++i) {
            const auto& rm = rooms[assignment[i]];
            std::cout << "  " << courses[i].name << " (strength " << courses[i].strength
                      << ")  -->  " << rm.name << " (capacity " << rm.capacity << ")\n";
        }
    } else {
        std::cout << "NO VALID ALLOCATION EXISTS (CSP Unsatisfiable).\n";
        if (courses.size() > rooms.size()) {
            std::cout << "Reason: " << courses.size() << " courses cannot be assigned to "
                      << rooms.size() << " classrooms simultaneously without conflict (Pigeonhole Principle).\n"
                      << "Tip   : Run option [2] or [3] with >= " << courses.size()
                      << " classrooms (or split into 2 time slots) to obtain a valid allocation.\n";
        } else {
            std::cout << "Reason: Classroom seating capacities cannot satisfy all course strengths uniquely.\n";
        }
    }
    std::cout << "CSP Search States Explored: " << nodesExplored << "\n";
    std::cout << "==============================================\n";

    return 0;
}
