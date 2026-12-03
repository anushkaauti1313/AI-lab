/*
 * Problem 40: Manufacturing Production Allocation using PSO
 *
 * Problem Statement:
 * A manufacturing company produces multiple products using different machines.
 * Each machine has a limited operating capacity, and each product requires a
 * specific amount of processing time.
 * Develop a PSO-based optimization system to minimize total production cost
 * and completion time (makespan) while respecting machine capacity constraints.
 *
 * Representation: Continuous matrix flattened into particle vector (units of product p
 * routed to machine m) with demand satisfaction & machine time capacity constraints.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

struct ProdEval {
    double totalCost;
    double makespan;
    double penalty;
    double objective;
};

static double clampVal(double v, double lo, double hi) {
    return std::max(lo, std::min(hi, v));
}

// 4 products x 3 machines -> 12 variables: fraction of product p assigned to machine m
static ProdEval evaluateProduction(const std::vector<double>& pos,
                                   const std::vector<double>& prodDemand,
                                   const std::vector<double>& machCapHours,
                                   const std::vector<std::vector<double>>& timePerUnit,
                                   const std::vector<std::vector<double>>& costPerUnit,
                                   std::vector<std::vector<double>>& unitsOut) {
    const int P = 4, M = 3;
    unitsOut.assign(P, std::vector<double>(M, 0.0));
    std::vector<double> machHours(M, 0.0);
    double totalCost = 0.0;

    for (int p = 0; p < P; ++p) {
        double sumWeight = 0.0;
        for (int m = 0; m < M; ++m) sumWeight += std::max(0.0, pos[p * M + m]);
        if (sumWeight < 1e-9) sumWeight = 1.0;

        for (int m = 0; m < M; ++m) {
            double frac = std::max(0.0, pos[p * M + m]) / sumWeight;
            double units = prodDemand[p] * frac;
            unitsOut[p][m] = units;
            machHours[m] += units * timePerUnit[p][m];
            totalCost += units * costPerUnit[p][m];
        }
    }

    double makespan = 0.0;
    double penalty = 0.0;
    for (int m = 0; m < M; ++m) {
        makespan = std::max(makespan, machHours[m]);
        if (machHours[m] > machCapHours[m]) {
            penalty += 500.0 * (machHours[m] - machCapHours[m]);
        }
    }
    double objective = totalCost + 25.0 * makespan + penalty;
    return {totalCost, makespan, penalty, objective};
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Multi-Product Machine Allocation & Scheduling\n";
    std::cout << "Algorithm     : Particle Swarm Optimization (PSO)\n";
    std::cout << "=================================================================\n\n";

    const int P = 4, M = 3, DIM = P * M;
    std::vector<double> prodDemand = {100.0, 80.0, 120.0, 60.0};
    std::vector<double> machCapHours = {160.0, 180.0, 150.0};

    std::vector<std::vector<double>> timePerUnit = {
        {1.0, 1.4, 1.2},
        {1.3, 0.9, 1.5},
        {1.1, 1.2, 0.8},
        {1.6, 1.0, 1.3}
    };
    std::vector<std::vector<double>> costPerUnit = {
        {12.0, 15.0, 14.0},
        {18.0, 13.0, 17.0},
        {11.0, 14.0, 10.0},
        {20.0, 15.0, 16.0}
    };

    std::cout << "Products: 4 | Machines: 3 | Machine Capacity Limits: [160h, 180h, 150h]\n";
    std::cout << "Enter PSO iterations (0 for default 80): ";
    int maxIter = 80;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 500) maxIter = inp;

    const int swarmSize = 40;
    const double w = 0.72, c1 = 1.49, c2 = 1.49;

    std::mt19937 rng(42);
    std::uniform_real_distribution<double> u01(0.0, 1.0), velD(-0.2, 0.2);

    std::vector<std::vector<double>> pos(swarmSize, std::vector<double>(DIM));
    std::vector<std::vector<double>> vel(swarmSize, std::vector<double>(DIM));
    std::vector<std::vector<double>> pBest(swarmSize, std::vector<double>(DIM));
    std::vector<double> pBestObj(swarmSize, 1e18);

    std::vector<double> gBest(DIM);
    ProdEval gBestEval{0, 0, 0, 1e18};
    std::vector<std::vector<double>> tmpUnits;

    for (int i = 0; i < swarmSize; ++i) {
        for (int d = 0; d < DIM; ++d) {
            pos[i][d] = u01(rng);
            vel[i][d] = velD(rng);
            pBest[i][d] = pos[i][d];
        }
        ProdEval ev = evaluateProduction(pos[i], prodDemand, machCapHours, timePerUnit, costPerUnit, tmpUnits);
        pBestObj[i] = ev.objective;
        if (ev.objective < gBestEval.objective) {
            gBestEval = ev;
            gBest = pos[i];
        }
    }

    std::ofstream csv("40_production_pso.csv");
    csv << "Iteration,gBestObjective,TotalCost,MakespanHours\n";

    std::cout << "\n--- PSO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        for (int i = 0; i < swarmSize; ++i) {
            for (int d = 0; d < DIM; ++d) {
                double r1 = u01(rng), r2 = u01(rng);
                vel[i][d] = w * vel[i][d] + c1 * r1 * (pBest[i][d] - pos[i][d])
                            + c2 * r2 * (gBest[d] - pos[i][d]);
                vel[i][d] = clampVal(vel[i][d], -0.3, 0.3);
                pos[i][d] = clampVal(pos[i][d] + vel[i][d], 0.0, 1.0);
            }
            ProdEval ev = evaluateProduction(pos[i], prodDemand, machCapHours, timePerUnit, costPerUnit, tmpUnits);
            if (ev.objective < pBestObj[i]) {
                pBestObj[i] = ev.objective;
                pBest[i] = pos[i];
            }
            if (ev.objective < gBestEval.objective) {
                gBestEval = ev;
                gBest = pos[i];
            }
        }
        csv << it << "," << std::fixed << std::setprecision(2) << gBestEval.objective
            << "," << gBestEval.totalCost << "," << gBestEval.makespan << "\n";
        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | Cost: $" << std::fixed << std::setprecision(2) << gBestEval.totalCost
                      << " | Makespan: " << gBestEval.makespan << "h | pBest[0]: " << pBestObj[0] << "\n";
        }
    }
    csv.close();

    std::vector<std::vector<double>> bestUnits;
    gBestEval = evaluateProduction(gBest, prodDemand, machCapHours, timePerUnit, costPerUnit, bestUnits);

    std::cout << "\n================ OPTIMIZED PRODUCTION PLAN ================\n";
    std::vector<double> machHours(M, 0.0);
    for (int p = 0; p < P; ++p) {
        std::cout << "  Product_" << (p + 1) << " (Demand " << prodDemand[p] << "): ";
        for (int m = 0; m < M; ++m) {
            machHours[m] += bestUnits[p][m] * timePerUnit[p][m];
            std::cout << "M" << (m + 1) << "=" << std::fixed << std::setprecision(1) << bestUnits[p][m]
                      << " units" << (m + 1 < M ? ", " : "\n");
        }
    }
    std::cout << "\nMachine Utilization:\n";
    for (int m = 0; m < M; ++m) {
        std::cout << "  Machine_" << (m + 1) << " : " << std::fixed << std::setprecision(1)
                  << machHours[m] << " / " << machCapHours[m] << " hrs\n";
    }
    std::cout << "Total Production Cost : $" << std::setprecision(2) << gBestEval.totalCost << "\n";
    std::cout << "Total Makespan        : " << gBestEval.makespan << " hours\n";
    std::cout << "Fitness CSV Saved     : 40_production_pso.csv\n";
    std::cout << "===========================================================\n";

    return 0;
}
