/*
 * Problem 24: Employee-Task Assignment Optimization using Genetic Algorithm
 *
 * Problem Statement:
 * An IT company has 8 employees and 8 software development tasks. Each employee
 * has a different skill level, and each task has a specific skill requirement.
 * Assign one task to each employee to maximize overall productivity.
 *
 * Requirements:
 * - Permutation chromosome representing employee -> task assignment.
 * - Fitness based on employee-task compatibility matrix.
 * - Selection, permutation crossover (Order Crossover), swap mutation.
 * - Ensure every task is assigned to exactly one employee.
 */

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <numeric>
#include <random>
#include <iomanip>
#include <fstream>

static double computeProductivity(const std::vector<int>& chrom,
                                  const std::vector<std::vector<double>>& compat) {
    double sum = 0.0;
    for (size_t emp = 0; emp < chrom.size(); ++emp) {
        sum += compat[emp][chrom[emp]];
    }
    return sum;
}

static std::vector<int> oxCrossover(const std::vector<int>& p1,
                                    const std::vector<int>& p2,
                                    std::mt19937& rng) {
    int n = static_cast<int>(p1.size());
    std::uniform_int_distribution<int> dist(0, n - 1);
    int l = dist(rng), r = dist(rng);
    if (l > r) std::swap(l, r);

    std::vector<int> child(n, -1);
    std::vector<bool> used(n, false);
    for (int i = l; i <= r; ++i) {
        child[i] = p1[i];
        used[p1[i]] = true;
    }
    int pos = (r + 1) % n;
    for (int i = 0; i < n; ++i) {
        int val = p2[(r + 1 + i) % n];
        if (!used[val]) {
            child[pos] = val;
            used[val] = true;
            pos = (pos + 1) % n;
        }
    }
    return child;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : IT Employee-Task Assignment Optimization\n";
    std::cout << "Algorithm     : Genetic Algorithm\n";
    std::cout << "=================================================================\n\n";

    const int N = 8;
    std::vector<std::string> employees = {
        "Emp_1(Alex)", "Emp_2(Bina)", "Emp_3(Chetan)", "Emp_4(Divya)",
        "Emp_5(Evan)", "Emp_6(Farah)", "Emp_7(Gaurav)", "Emp_8(Hina)"
    };
    std::vector<std::string> tasks = {
        "T0_BackendAPI", "T1_FrontendUI", "T2_Database", "T3_ML_Model",
        "T4_DevOps",     "T5_Security",   "T6_Testing",  "T7_MobileApp"
    };

    // Compatibility/Productivity score matrix [employee][task]
    std::vector<std::vector<double>> compat = {
        {92, 65, 78, 70, 85, 74, 60, 55},
        {60, 95, 72, 64, 58, 68, 79, 88},
        {75, 68, 94, 71, 66, 80, 72, 62},
        {70, 60, 76, 96, 65, 73, 68, 59},
        {84, 58, 74, 67, 93, 86, 70, 61},
        {72, 66, 80, 75, 82, 95, 78, 64},
        {65, 74, 69, 63, 71, 77, 94, 72},
        {59, 89, 64, 60, 62, 69, 76, 93}
    };

    std::cout << "Problem Size: " << N << " Employees x " << N << " Software Tasks\n";
    std::cout << "Enter generations (0 for default 80): ";
    int generations = 80;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 1000) generations = inp;

    const int popSize = 50;
    std::mt19937 rng(101);
    std::vector<std::vector<int>> pop(popSize);
    std::vector<int> base(N);
    std::iota(base.begin(), base.end(), 0);
    for (int i = 0; i < popSize; ++i) {
        pop[i] = base;
        std::shuffle(pop[i].begin(), pop[i].end(), rng);
    }

    std::vector<int> bestChrom = pop[0];
    double bestFit = computeProductivity(bestChrom, compat);
    double initialFit = bestFit;

    std::ofstream csv("24_employee_task_ga.csv");
    csv << "Generation,BestProductivity\n";

    std::uniform_real_distribution<double> prob(0.0, 1.0);
    std::uniform_int_distribution<int> pDist(0, popSize - 1);
    std::uniform_int_distribution<int> gDist(0, N - 1);

    std::cout << "\n--- Generation Progress ---\n";
    for (int gen = 1; gen <= generations; ++gen) {
        std::vector<double> fitness(popSize);
        for (int i = 0; i < popSize; ++i) {
            fitness[i] = computeProductivity(pop[i], compat);
            if (fitness[i] > bestFit) {
                bestFit = fitness[i];
                bestChrom = pop[i];
            }
        }
        csv << gen << "," << bestFit << "\n";
        if (gen == 1 || gen % 10 == 0 || gen == generations) {
            std::cout << "  Gen " << std::setw(3) << gen
                      << " | Best Total Productivity: " << std::fixed << std::setprecision(1) << bestFit << "\n";
        }

        auto selectParent = [&]() -> const std::vector<int>& {
            int b = pDist(rng);
            for (int k = 0; k < 3; ++k) {
                int c = pDist(rng);
                if (fitness[c] > fitness[b]) b = c;
            }
            return pop[b];
        };

        std::vector<std::vector<int>> nextPop;
        nextPop.push_back(bestChrom);
        while (static_cast<int>(nextPop.size()) < popSize) {
            auto c = (prob(rng) < 0.85) ? oxCrossover(selectParent(), selectParent(), rng) : selectParent();
            if (prob(rng) < 0.2) {
                std::swap(c[gDist(rng)], c[gDist(rng)]);
            }
            nextPop.push_back(c);
        }
        pop = nextPop;
    }
    csv.close();

    std::cout << "\n================ OPTIMAL EMPLOYEE-TASK ALLOCATION ================\n";
    for (int e = 0; e < N; ++e) {
        int t = bestChrom[e];
        std::cout << "  " << std::setw(14) << std::left << employees[e]
                  << " -> " << std::setw(15) << tasks[t]
                  << " (Score: " << compat[e][t] << ")\n";
    }
    std::cout << "Initial Best Productivity : " << initialFit << "\n";
    std::cout << "Final Best Productivity   : " << bestFit << " / " << (N * 100.0) << "\n";
    std::cout << "Fitness CSV Saved         : 24_employee_task_ga.csv\n";
    std::cout << "==================================================================\n";

    return 0;
}
