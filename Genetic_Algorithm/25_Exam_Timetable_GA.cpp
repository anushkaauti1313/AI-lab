/*
 * Problem 25: Examination Timetable Optimization using Genetic Algorithm
 *
 * Problem Statement:
 * A university needs to schedule examinations for 10 subjects across five days
 * with three available time slots per day (15 total slots). Some subjects have
 * common students and cannot be scheduled simultaneously.
 *
 * Requirements:
 * - Chromosome: vector of length 10 mapping each subject -> slot [0..14].
 * - Fitness penalizes simultaneous conflicts and clustered same-day exams.
 * - Selection, single-point crossover, random-reset mutation.
 */

#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <iomanip>
#include <fstream>
#include <cmath>

struct EvalStats {
    int conflicts;
    int sameDayPairs;
    double fitness;
};

static EvalStats evaluateTimetable(const std::vector<int>& chrom,
                                   const std::vector<std::vector<int>>& commonStudents) {
    int n = static_cast<int>(chrom.size());
    int conflicts = 0;
    int sameDay = 0;

    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (commonStudents[i][j] > 0) {
                if (chrom[i] == chrom[j]) {
                    conflicts += commonStudents[i][j];
                } else if ((chrom[i] / 3) == (chrom[j] / 3)) {
                    ++sameDay; // Soft penalty if common students write two exams same day
                }
            }
        }
    }
    double penalty = conflicts * 100.0 + sameDay * 2.0;
    double fitness = 1000.0 / (1.0 + penalty);
    return {conflicts, sameDay, fitness};
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : University 10-Subject Exam Timetable Optimization\n";
    std::cout << "Algorithm     : Genetic Algorithm\n";
    std::cout << "=================================================================\n\n";

    const int SUBS = 10;
    const int DAYS = 5;
    const int SLOTS_PER_DAY = 3;
    const int TOTAL_SLOTS = DAYS * SLOTS_PER_DAY;

    std::vector<std::string> subjects = {
        "CS101_Prog", "CS102_DSA", "CS201_DBMS", "CS202_OS", "CS203_CN",
        "CS301_AI",   "CS302_ML",  "CS303_SE",   "MA101_Math", "HS101_Ethics"
    };

    // Common student conflict matrix
    std::vector<std::vector<int>> common(SUBS, std::vector<int>(SUBS, 0));
    auto addShared = [&](int a, int b, int students) {
        common[a][b] = common[b][a] = students;
    };
    addShared(0, 1, 25); addShared(0, 8, 30); addShared(1, 2, 20);
    addShared(2, 3, 28); addShared(3, 4, 22); addShared(4, 5, 18);
    addShared(5, 6, 35); addShared(5, 7, 15); addShared(6, 8, 12);
    addShared(1, 5, 10); addShared(7, 9, 20); addShared(2, 7, 14);

    std::cout << "Subjects: 10 | Slots: " << DAYS << " days x " << SLOTS_PER_DAY << " slots = " << TOTAL_SLOTS << "\n";
    std::cout << "Enter generations (0 for default 120): ";
    int generations = 120;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 1000) generations = inp;

    const int popSize = 80;
    std::mt19937 rng(77);
    std::uniform_int_distribution<int> slotDist(0, TOTAL_SLOTS - 1);
    std::uniform_int_distribution<int> popDist(0, popSize - 1);
    std::uniform_int_distribution<int> subDist(0, SUBS - 1);
    std::uniform_real_distribution<double> prob(0.0, 1.0);

    std::vector<std::vector<int>> pop(popSize, std::vector<int>(SUBS));
    for (int i = 0; i < popSize; ++i) {
        for (int j = 0; j < SUBS; ++j) pop[i][j] = slotDist(rng);
    }

    std::vector<int> bestChrom = pop[0];
    EvalStats bestStats = evaluateTimetable(bestChrom, common);

    std::ofstream csv("25_exam_timetable_ga.csv");
    csv << "Generation,Conflicts,SameDayPairs,BestFitness\n";

    std::cout << "\n--- Generation Progress ---\n";
    for (int gen = 1; gen <= generations; ++gen) {
        std::vector<EvalStats> stats(popSize);
        for (int i = 0; i < popSize; ++i) {
            stats[i] = evaluateTimetable(pop[i], common);
            if (stats[i].fitness > bestStats.fitness) {
                bestStats = stats[i];
                bestChrom = pop[i];
            }
        }
        csv << gen << "," << bestStats.conflicts << "," << bestStats.sameDayPairs
            << "," << std::fixed << std::setprecision(4) << bestStats.fitness << "\n";

        if (gen == 1 || gen % 20 == 0 || gen == generations) {
            std::cout << "  Gen " << std::setw(3) << gen
                      << " | Conflicts: " << bestStats.conflicts
                      << " | Same-Day Pairs: " << bestStats.sameDayPairs
                      << " | Fitness: " << std::fixed << std::setprecision(2) << bestStats.fitness << "\n";
        }

        auto selectParent = [&]() -> const std::vector<int>& {
            int b = popDist(rng);
            for (int k = 0; k < 3; ++k) {
                int c = popDist(rng);
                if (stats[c].fitness > stats[b].fitness) b = c;
            }
            return pop[b];
        };

        std::vector<std::vector<int>> nextPop;
        nextPop.push_back(bestChrom);
        while (static_cast<int>(nextPop.size()) < popSize) {
            const auto& p1 = selectParent();
            const auto& p2 = selectParent();
            std::vector<int> child = p1;
            if (prob(rng) < 0.8) {
                int cut = subDist(rng);
                for (int i = cut; i < SUBS; ++i) child[i] = p2[i];
            }
            for (int i = 0; i < SUBS; ++i) {
                if (prob(rng) < 0.12) child[i] = slotDist(rng);
            }
            nextPop.push_back(child);
        }
        pop = nextPop;
    }
    csv.close();

    std::cout << "\n================ OPTIMIZED EXAM TIMETABLE ================\n";
    for (int i = 0; i < SUBS; ++i) {
        int day = (bestChrom[i] / SLOTS_PER_DAY) + 1;
        int slot = (bestChrom[i] % SLOTS_PER_DAY) + 1;
        std::cout << "  " << std::setw(14) << std::left << subjects[i]
                  << " -> Day " << day << ", Slot " << slot << "\n";
    }
    std::cout << "Simultaneous Conflicts : " << bestStats.conflicts << "\n";
    std::cout << "Same-Day Tight Pairs   : " << bestStats.sameDayPairs << "\n";
    std::cout << "Best Fitness Score     : " << std::fixed << std::setprecision(2) << bestStats.fitness << "\n";
    std::cout << "Fitness CSV Saved      : 25_exam_timetable_ga.csv\n";
    std::cout << "==========================================================\n";

    return 0;
}
