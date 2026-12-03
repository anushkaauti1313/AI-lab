/*
 * Problem 61: College Timetable Generator using State-Space Search (BFS)
 *
 * Problem Statement:
 * A department must schedule five courses:
 *   AI   - Faculty A - Group 1
 *   CN   - Faculty B - Group 1
 *   DBMS - Faculty A - Group 2
 *   OS   - Faculty C - Group 2
 *   ML   - Faculty B - Group 3
 * There are 4 available time slots and 3 classrooms.
 * Same faculty member or student group cannot attend two courses simultaneously,
 * and no two courses can occupy the same (slot, classroom) pair.
 *
 * Algorithm: Breadth-First State-Space Search (BFS) over partial timetables.
 */

#include <iostream>
#include <vector>
#include <string>
#include <queue>
#include <iomanip>

struct Course {
    std::string name;
    std::string faculty;
    std::string group;
};

struct Placement {
    int slot;      // 0..3
    int classroom; // 0..2
};

struct SearchState {
    int nextCourse;
    std::vector<Placement> assigned;
};

static bool isPlacementValid(int courseIdx, int slot, int room,
                             const std::vector<Placement>& assigned,
                             const std::vector<Course>& courses) {
    for (int prev = 0; prev < courseIdx; ++prev) {
        if (assigned[prev].slot == slot) {
            if (assigned[prev].classroom == room) return false;
            if (courses[prev].faculty == courses[courseIdx].faculty) return false;
            if (courses[prev].group == courses[courseIdx].group) return false;
        }
    }
    return true;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : College Department Timetable Generator\n";
    std::cout << "Algorithm     : State-Space Search (Breadth-First Search)\n";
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
    const int N = static_cast<int>(courses.size());

    std::cout << "--- Input Courses & Constraints ---\n";
    for (const auto& c : courses) {
        std::cout << "  " << std::setw(5) << std::left << c.name
                  << " | " << c.faculty << " | " << c.group << "\n";
    }
    std::cout << "Resources: " << NUM_SLOTS << " Time Slots, " << NUM_ROOMS << " Classrooms\n\n";

    std::queue<SearchState> q;
    q.push({0, std::vector<Placement>(N, {-1, -1})});

    long long statesExpanded = 0;
    bool found = false;
    SearchState goalState;

    while (!q.empty()) {
        SearchState cur = q.front();
        q.pop();
        ++statesExpanded;

        if (cur.nextCourse == N) {
            goalState = cur;
            found = true;
            break;
        }

        int idx = cur.nextCourse;
        for (int s = 0; s < NUM_SLOTS; ++s) {
            for (int r = 0; r < NUM_ROOMS; ++r) {
                if (isPlacementValid(idx, s, r, cur.assigned, courses)) {
                    SearchState nxt = cur;
                    nxt.assigned[idx] = {s, r};
                    nxt.nextCourse = idx + 1;
                    q.push(nxt);
                }
            }
        }
    }

    std::cout << "================ VALID TIMETABLE (BFS SEARCH) ================\n";
    if (found) {
        for (int i = 0; i < N; ++i) {
            std::cout << "  " << std::setw(5) << std::left << courses[i].name
                      << " (" << courses[i].faculty << ", " << courses[i].group << ")"
                      << "  -->  Slot " << (goalState.assigned[i].slot + 1)
                      << ", Room R" << (goalState.assigned[i].classroom + 1) << "\n";
        }
    } else {
        std::cout << "No valid timetable found.\n";
    }
    std::cout << "BFS Search States Expanded : " << statesExpanded << "\n";
    std::cout << "==============================================================\n";

    return 0;
}
