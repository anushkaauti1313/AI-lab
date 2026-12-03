/*
 * Problem 30: Economic Load Dispatch (5 Generators) using Genetic Algorithm
 *
 * Problem Statement:
 * A power generation company operates five generators with different generation
 * capacities and operating costs. Determine the generation output of each generator
 * to satisfy a specified electricity demand while minimizing total generation cost.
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
    double pMin;
    double pMax;
    double a, b, c; // Quadratic cost coefficients
};

static double clampVal(double v, double lo, double hi) {
    return std::max(lo, std::min(hi, v));
}

static void repairDemand(std::vector<double>& p,
                         const std::vector<Generator>& gens,
                         double demand) {
    for (int iter = 0; iter < 15; ++iter) {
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

static double evaluateCost(const std::vector<double>& p,
                           const std::vector<Generator>& gens,
                           double demand,
                           double& rawCostOut) {
    double cost = 0.0;
    double sumP = 0.0;
    for (size_t i = 0; i < gens.size(); ++i) {
        cost += gens[i].a * p[i] * p[i] + gens[i].b * p[i] + gens[i].c;
        sumP += p[i];
    }
    rawCostOut = cost;
    double mismatch = std::abs(sumP - demand);
    return cost + 500.0 * mismatch * mismatch;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Economic Load Dispatch (5 Generators)\n";
    std::cout << "Algorithm     : Genetic Algorithm\n";
    std::cout << "=================================================================\n\n";

    std::vector<Generator> gens = {
        {50.0,  200.0, 0.008, 12.0, 150.0},
        {40.0,  180.0, 0.010, 10.5, 120.0},
        {60.0,  250.0, 0.006, 13.5, 180.0},
        {30.0,  150.0, 0.012,  9.5, 100.0},
        {50.0,  220.0, 0.007, 11.5, 140.0}
    };

    double demand = 650.0;
    std::cout << "Enter target electricity demand in MW (range 230..1000, default 650): ";
    double inpDemand = 650.0;
    if (std::cin >> inpDemand && inpDemand >= 230.0 && inpDemand <= 1000.0) {
        demand = inpDemand;
    }

    const int popSize = 70;
    const int generations = 120;
    std::mt19937 rng(2024);
    std::uniform_real_distribution<double> prob(0.0, 1.0);
    std::normal_distribution<double> mutNoise(0.0, 10.0);
    std::uniform_int_distribution<int> pDist(0, popSize - 1);

    std::vector<std::vector<double>> pop(popSize, std::vector<double>(5));
    for (int i = 0; i < popSize; ++i) {
        for (int g = 0; g < 5; ++g) {
            std::uniform_real_distribution<double> gD(gens[g].pMin, gens[g].pMax);
            pop[i][g] = gD(rng);
        }
        repairDemand(pop[i], gens, demand);
    }

    std::vector<double> bestChrom = pop[0];
    double bestRawCost = 0.0;
    double bestObj = evaluateCost(bestChrom, gens, demand, bestRawCost);

    std::ofstream csv("30_economic_load_ga.csv");
    csv << "Generation,BestCost\n";

    std::cout << "\n--- Generation Progress (Demand = " << demand << " MW) ---\n";
    for (int gen = 1; gen <= generations; ++gen) {
        std::vector<double> objs(popSize);
        for (int i = 0; i < popSize; ++i) {
            double rawC = 0.0;
            objs[i] = evaluateCost(pop[i], gens, demand, rawC);
            if (objs[i] < bestObj) {
                bestObj = objs[i];
                bestRawCost = rawC;
                bestChrom = pop[i];
            }
        }
        csv << gen << "," << std::fixed << std::setprecision(2) << bestRawCost << "\n";
        if (gen == 1 || gen % 20 == 0 || gen == generations) {
            std::cout << "  Gen " << std::setw(3) << gen
                      << " | Best Generation Cost: $" << std::fixed << std::setprecision(2) << bestRawCost << "\n";
        }

        auto selectParent = [&]() -> const std::vector<double>& {
            int b = pDist(rng);
            for (int k = 0; k < 3; ++k) {
                int c = pDist(rng);
                if (objs[c] < objs[b]) b = c;
            }
            return pop[b];
        };

        std::vector<std::vector<double>> nextPop;
        nextPop.push_back(bestChrom);
        while (static_cast<int>(nextPop.size()) < popSize) {
            const auto& p1 = selectParent();
            const auto& p2 = selectParent();
            std::vector<double> child(5);
            double alpha = prob(rng);
            for (int g = 0; g < 5; ++g) {
                child[g] = alpha * p1[g] + (1.0 - alpha) * p2[g];
                if (prob(rng) < 0.25) child[g] += mutNoise(rng);
            }
            repairDemand(child, gens, demand);
            nextPop.push_back(child);
        }
        pop = nextPop;
    }
    csv.close();

    double totalGen = 0.0;
    std::cout << "\n================ OPTIMAL GENERATION SCHEDULE ================\n";
    for (int g = 0; g < 5; ++g) {
        totalGen += bestChrom[g];
        std::cout << "  Generator " << (g + 1) << " : " << std::fixed << std::setprecision(2)
                  << std::setw(7) << bestChrom[g] << " MW  (Limits: [" << gens[g].pMin
                  << ", " << gens[g].pMax << "])\n";
    }
    std::cout << "Total Power Generated : " << totalGen << " MW (Demand: " << demand << " MW)\n";
    std::cout << "Minimum Total Cost    : $" << bestRawCost << " / hr\n";
    std::cout << "Fitness CSV Saved     : 30_economic_load_ga.csv\n";
    std::cout << "=============================================================\n";

    return 0;
}
