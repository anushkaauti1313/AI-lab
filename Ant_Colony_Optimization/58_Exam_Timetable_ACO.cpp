/*
 * Problem 58: Examination Timetable Optimization using ACO
 *
 * Problem Statement:
 * A university needs to schedule examinations for multiple subjects across
 * available time slots. Some subjects have common students and cannot be
 * conducted simultaneously.
 * Develop an ACO-based examination timetable optimization system to minimize conflicts.
 */

#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

static int countConflicts(const std::vector<int>& assign,
                          const std::vector<std::vector<int>>& common) {
    int n = static_cast<int>(assign.size());
    int conflicts = 0;
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (common[i][j] > 0 && assign[i] == assign[j]) {
                conflicts += common[i][j];
            }
        }
    }
    return conflicts;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : University Examination Timetable Optimization\n";
    std::cout << "Algorithm     : Ant Colony Optimization (ACO)\n";
    std::cout << "=================================================================\n\n";

    std::vector<std::string> subjects = {
        "AI", "CN", "DBMS", "OS", "ML", "DSA", "SE", "CyberSec"
    };
    const int SUBS = static_cast<int>(subjects.size());
    const int SLOTS = 6; // e.g., 3 days x 2 slots/day

    std::vector<std::vector<int>> common(SUBS, std::vector<int>(SUBS, 0));
    auto addConflict = [&](int a, int b, int students) {
        common[a][b] = common[b][a] = students;
    };
    addConflict(0, 1, 20); addConflict(0, 4, 30); addConflict(1, 2, 25);
    addConflict(2, 3, 22); addConflict(3, 4, 18); addConflict(4, 5, 15);
    addConflict(5, 6, 28); addConflict(6, 7, 24); addConflict(0, 7, 16);
    addConflict(1, 5, 14); addConflict(2, 6, 12);

    std::cout << "Subjects: " << SUBS << " | Available Time Slots: " << SLOTS << "\n";
    std::cout << "Enter ACO iterations (0 for default 60): ";
    int maxIter = 60;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 500) maxIter = inp;

    const int numAnts = 25;
    const double alpha = 1.0, beta = 2.5, rho = 0.2, Q = 10.0;
    std::vector<std::vector<double>> tau(SUBS, std::vector<double>(SLOTS, 1.0));
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> u01(0.0, 1.0);

    std::vector<int> bestAssign(SUBS, 0);
    int bestConflicts = 1000000;

    std::ofstream csv("58_exam_timetable_aco.csv");
    csv << "Iteration,BestConflicts\n";

    std::cout << "\n--- ACO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        std::vector<std::vector<int>> antAssigns(numAnts, std::vector<int>(SUBS, -1));
        std::vector<int> antConf(numAnts, 0);

        for (int a = 0; a < numAnts; ++a) {
            for (int s = 0; s < SUBS; ++s) {
                std::vector<double> wts(SLOTS, 0.0);
                double sumW = 0.0;
                for (int sl = 0; sl < SLOTS; ++sl) {
                    int localConf = 0;
                    for (int prev = 0; prev < s; ++prev) {
                        if (antAssigns[a][prev] == sl) localConf += common[s][prev];
                    }
                    double eta = 1.0 / (1.0 + static_cast<double>(localConf));
                    wts[sl] = std::pow(tau[s][sl], alpha) * std::pow(eta, beta);
                    sumW += wts[sl];
                }
                double r = u01(rng) * sumW, cum = 0.0;
                int chosen = SLOTS - 1;
                for (int sl = 0; sl < SLOTS; ++sl) {
                    cum += wts[sl];
                    if (cum >= r) { chosen = sl; break; }
                }
                antAssigns[a][s] = chosen;
            }
            antConf[a] = countConflicts(antAssigns[a], common);
            if (antConf[a] < bestConflicts) {
                bestConflicts = antConf[a];
                bestAssign = antAssigns[a];
            }
        }

        for (int s = 0; s < SUBS; ++s)
            for (int sl = 0; sl < SLOTS; ++sl)
                tau[s][sl] = std::max(0.05, (1.0 - rho) * tau[s][sl]);

        for (int a = 0; a < numAnts; ++a) {
            double dep = Q / (1.0 + static_cast<double>(antConf[a]));
            for (int s = 0; s < SUBS; ++s) tau[s][antAssigns[a][s]] += dep;
        }

        csv << it << "," << bestConflicts << "\n";
        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | Minimum Conflicts: " << bestConflicts << " students\n";
        }
    }
    csv.close();

    std::cout << "\n================ OPTIMIZED EXAMINATION TIMETABLE ================\n";
    for (int s = 0; s < SUBS; ++s) {
        int day = (bestAssign[s] / 2) + 1;
        int session = (bestAssign[s] % 2) + 1;
        std::cout << "  " << std::setw(10) << std::left << subjects[s]
                  << " -> Slot " << (bestAssign[s] + 1)
                  << " (Day " << day << ", Session " << session << ")\n";
    }
    std::cout << "Total Simultaneous Conflicts : " << bestConflicts << " students\n";
    std::cout << "Fitness CSV Saved            : 58_exam_timetable_aco.csv\n";
    std::cout << "=================================================================\n";

    return 0;
}
