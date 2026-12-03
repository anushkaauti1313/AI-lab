/*
 * Problem 57: Telecom Communication Tower Placement using ACO
 *
 * Problem Statement:
 * A telecom company wants to install communication towers in a city to provide
 * maximum geographical coverage at minimum installation cost.
 * Develop an ACO-based tower placement system.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

struct TowerSite {
    std::string name;
    double x, y;
    double radius;
    double installCost;
};

struct TowerEval {
    double coveragePct;
    double totalCost;
    double fitness;
};

static TowerEval evaluateTowers(const std::vector<int>& selected,
                                const std::vector<TowerSite>& sites) {
    const int grid = 20;
    const double area = 100.0;
    double step = area / grid;
    int covered = 0;

    for (int gx = 0; gx < grid; ++gx) {
        double px = (gx + 0.5) * step;
        for (int gy = 0; gy < grid; ++gy) {
            double py = (gy + 0.5) * step;
            for (int sid : selected) {
                double dx = px - sites[sid].x, dy = py - sites[sid].y;
                if (dx * dx + dy * dy <= sites[sid].radius * sites[sid].radius) {
                    ++covered;
                    break;
                }
            }
        }
    }

    double covPct = 100.0 * static_cast<double>(covered) / (grid * grid);
    double cost = 0.0;
    for (int sid : selected) cost += sites[sid].installCost;
    // Maximize coverage percentage while minimizing installation cost
    double fit = covPct - 0.18 * cost;
    return {covPct, cost, fit};
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Telecom City Tower Placement Optimization\n";
    std::cout << "Algorithm     : Ant Colony Optimization (ACO)\n";
    std::cout << "=================================================================\n\n";

    std::vector<TowerSite> sites = {
        {"Site_01_NorthWest", 18.0, 82.0, 28.0, 35.0},
        {"Site_02_NorthEast", 80.0, 80.0, 28.0, 38.0},
        {"Site_03_SouthWest", 20.0, 20.0, 28.0, 32.0},
        {"Site_04_SouthEast", 82.0, 18.0, 28.0, 34.0},
        {"Site_05_Central",   50.0, 50.0, 32.0, 48.0},
        {"Site_06_MidNorth",  50.0, 82.0, 24.0, 30.0},
        {"Site_07_MidSouth",  50.0, 18.0, 24.0, 29.0},
        {"Site_08_MidWest",   18.0, 50.0, 24.0, 31.0},
        {"Site_09_MidEast",   82.0, 50.0, 24.0, 30.0},
        {"Site_10_Suburb",    38.0, 36.0, 25.0, 33.0}
    };
    const int N = static_cast<int>(sites.size());

    int budgetMaxTowers = 5;
    std::cout << "Candidate Tower Sites: " << N << " | Max Towers to Install (1..10, default 5): ";
    int inp = 5;
    if (std::cin >> inp && inp >= 1 && inp <= N) budgetMaxTowers = inp;

    const int numAnts = 20, maxIter = 50;
    const double rho = 0.25, Q = 2.0;
    std::vector<double> tau(N, 1.0);
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> u01(0.0, 1.0);
    std::uniform_int_distribution<int> cntDist(3, budgetMaxTowers);

    std::vector<int> bestTowers;
    TowerEval bestEval{0.0, 0.0, -1e9};

    std::ofstream csv("57_telecom_tower_aco.csv");
    csv << "Iteration,BestCoveragePct,InstallationCost,BestFitness\n";

    std::cout << "\n--- ACO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        std::vector<std::vector<int>> antSols(numAnts);
        std::vector<double> antFits(numAnts, 0.0);

        for (int a = 0; a < numAnts; ++a) {
            int kTowers = std::min(N, std::max(1, cntDist(rng)));
            std::vector<bool> picked(N, false);
            for (int step = 0; step < kTowers; ++step) {
                std::vector<int> cand;
                std::vector<double> wts;
                double sumW = 0.0;
                for (int s = 0; s < N; ++s) {
                    if (!picked[s]) {
                        double eta = (sites[s].radius * sites[s].radius) / sites[s].installCost;
                        double w = tau[s] * eta;
                        cand.push_back(s);
                        wts.push_back(w);
                        sumW += w;
                    }
                }
                double r = u01(rng) * sumW, cum = 0.0;
                int chosen = cand.back();
                for (size_t k = 0; k < cand.size(); ++k) {
                    cum += wts[k];
                    if (cum >= r) { chosen = cand[k]; break; }
                }
                picked[chosen] = true;
                antSols[a].push_back(chosen);
            }
            TowerEval ev = evaluateTowers(antSols[a], sites);
            antFits[a] = ev.fitness;
            if (ev.fitness > bestEval.fitness) {
                bestEval = ev;
                bestTowers = antSols[a];
            }
        }

        for (int s = 0; s < N; ++s) tau[s] = std::max(0.05, (1.0 - rho) * tau[s]);
        for (int a = 0; a < numAnts; ++a) {
            double dep = Q * std::max(0.1, antFits[a] / 50.0);
            for (int sid : antSols[a]) tau[sid] += dep;
        }

        csv << it << "," << std::fixed << std::setprecision(2) << bestEval.coveragePct
            << "," << bestEval.totalCost << "," << bestEval.fitness << "\n";
        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | Coverage: " << std::fixed << std::setprecision(2) << bestEval.coveragePct
                      << "% | Cost: $" << bestEval.totalCost << "k | Towers: " << bestTowers.size() << "\n";
        }
    }
    csv.close();

    std::cout << "\n================ OPTIMIZED TOWER PLACEMENT ================\n";
    for (int sid : bestTowers) {
        std::cout << "  " << std::setw(18) << std::left << sites[sid].name
                  << " (" << sites[sid].x << ", " << sites[sid].y
                  << "), R=" << sites[sid].radius << "m, Cost=$" << sites[sid].installCost << "k\n";
    }
    std::cout << "Total Towers Selected   : " << bestTowers.size() << "\n";
    std::cout << "Geographical Coverage   : " << std::fixed << std::setprecision(2) << bestEval.coveragePct << "%\n";
    std::cout << "Total Installation Cost : $" << bestEval.totalCost << "k\n";
    std::cout << "Fitness CSV Saved       : 57_telecom_tower_aco.csv\n";
    std::cout << "===========================================================\n";

    return 0;
}
