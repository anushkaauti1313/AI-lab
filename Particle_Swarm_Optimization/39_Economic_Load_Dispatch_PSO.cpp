/*
 * Problem 39: Economic Load Dispatch (5 Generators) using PSO
 *
 * Problem Statement:
 * A power generation company operates five generators with different generation
 * capacities and operating costs. Generate a specified amount of electricity while
 * minimizing total generation cost using PSO.
 *
 * Cost model: C_i(P_i) = a_i * P_i^2 + b_i * P_i + c_i
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

struct Generator {
    double pMin, pMax;
    double a, b, c;
};

static double clampVal(double v, double lo, double hi) {
    return std::max(lo, std::min(hi, v));
}

static void repairPower(std::vector<double>& p, const std::vector<Generator>& gens, double demand) {
    for (int iter = 0; iter < 20; ++iter) {
        double sum = 0.0;
        for (size_t i = 0; i < p.size(); ++i) {
            p[i] = clampVal(p[i], gens[i].pMin, gens[i].pMax);
            sum += p[i];
        }
        double diff = demand - sum;
        if (std::abs(diff) < 1e-4) break;
        double delta = diff / static_cast<double>(p.size());
        for (size_t i = 0; i < p.size(); ++i) {
            p[i] = clampVal(p[i] + delta, gens[i].pMin, gens[i].pMax);
        }
    }
}

static double computeCost(const std::vector<double>& p, const std::vector<Generator>& gens,
                          double demand, double& rawCost) {
    rawCost = 0.0;
    double totalP = 0.0;
    for (size_t i = 0; i < gens.size(); ++i) {
        rawCost += gens[i].a * p[i] * p[i] + gens[i].b * p[i] + gens[i].c;
        totalP += p[i];
    }
    double mismatch = std::abs(totalP - demand);
    return rawCost + 500.0 * mismatch * mismatch;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Economic Load Dispatch (5 Generators)\n";
    std::cout << "Algorithm     : Particle Swarm Optimization (PSO)\n";
    std::cout << "=================================================================\n\n";

    std::vector<Generator> gens = {
        {50.0, 200.0, 0.008, 12.0, 150.0},
        {40.0, 180.0, 0.010, 10.5, 120.0},
        {60.0, 250.0, 0.006, 13.5, 180.0},
        {30.0, 150.0, 0.012,  9.5, 100.0},
        {50.0, 220.0, 0.007, 11.5, 140.0}
    };

    double demand = 650.0;
    std::cout << "Enter electricity demand in MW (230..1000, default 650): ";
    double inp = 650.0;
    if (std::cin >> inp && inp >= 230.0 && inp <= 1000.0) demand = inp;

    const int D = 5, swarmSize = 40, maxIter = 100;
    const double w = 0.72, c1 = 1.49, c2 = 1.49;

    std::mt19937 rng(42);
    std::uniform_real_distribution<double> u01(0.0, 1.0), velD(-15.0, 15.0);

    std::vector<std::vector<double>> pos(swarmSize, std::vector<double>(D));
    std::vector<std::vector<double>> vel(swarmSize, std::vector<double>(D));
    std::vector<std::vector<double>> pBest(swarmSize, std::vector<double>(D));
    std::vector<double> pBestObj(swarmSize, 1e18);

    std::vector<double> gBest(D);
    double gBestObj = 1e18, gBestRaw = 0.0;

    for (int i = 0; i < swarmSize; ++i) {
        for (int d = 0; d < D; ++d) {
            std::uniform_real_distribution<double> pD(gens[d].pMin, gens[d].pMax);
            pos[i][d] = pD(rng);
            vel[i][d] = velD(rng);
        }
        repairPower(pos[i], gens, demand);
        pBest[i] = pos[i];
        double raw = 0.0;
        pBestObj[i] = computeCost(pos[i], gens, demand, raw);
        if (pBestObj[i] < gBestObj) {
            gBestObj = pBestObj[i];
            gBestRaw = raw;
            gBest = pos[i];
        }
    }

    std::ofstream csv("39_economic_load_pso.csv");
    csv << "Iteration,gBestCost,pBestParticle0\n";

    std::cout << "\n--- PSO Iterations (Demand = " << demand << " MW) ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        for (int i = 0; i < swarmSize; ++i) {
            for (int d = 0; d < D; ++d) {
                double r1 = u01(rng), r2 = u01(rng);
                vel[i][d] = w * vel[i][d] + c1 * r1 * (pBest[i][d] - pos[i][d])
                            + c2 * r2 * (gBest[d] - pos[i][d]);
                vel[i][d] = clampVal(vel[i][d], -25.0, 25.0);
                pos[i][d] = clampVal(pos[i][d] + vel[i][d], gens[d].pMin, gens[d].pMax);
            }
            repairPower(pos[i], gens, demand);
            double raw = 0.0;
            double obj = computeCost(pos[i], gens, demand, raw);
            if (obj < pBestObj[i]) {
                pBestObj[i] = obj;
                pBest[i] = pos[i];
            }
            if (obj < gBestObj) {
                gBestObj = obj;
                gBestRaw = raw;
                gBest = pos[i];
            }
        }
        csv << it << "," << std::fixed << std::setprecision(2) << gBestRaw << "," << pBestObj[0] << "\n";
        if (it == 1 || it % 20 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(3) << it
                      << " | gBest Cost: $" << std::fixed << std::setprecision(2) << gBestRaw
                      << " | Particle[0] pBest: $" << pBestObj[0] << "\n";
        }
    }
    csv.close();

    double totalGen = 0.0;
    std::cout << "\n================ OPTIMAL POWER DISTRIBUTION ================\n";
    for (int d = 0; d < D; ++d) {
        totalGen += gBest[d];
        std::cout << "  Generator " << (d + 1) << " : " << std::fixed << std::setprecision(2)
                  << std::setw(7) << gBest[d] << " MW (Range [" << gens[d].pMin
                  << ", " << gens[d].pMax << "])\n";
    }
    std::cout << "Total Generated Power : " << totalGen << " MW (Target: " << demand << " MW)\n";
    std::cout << "Minimum Total Cost    : $" << gBestRaw << " / hr\n";
    std::cout << "Fitness CSV Saved     : 39_economic_load_pso.csv\n";
    std::cout << "============================================================\n";

    return 0;
}
