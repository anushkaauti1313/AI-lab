/*
 * Problem 29: Traffic Signal Timing Optimization using Genetic Algorithm
 *
 * Problem Statement:
 * A city has four interconnected traffic signals. Each signal controls traffic
 * movement in different directions, and each direction experiences different
 * traffic volumes. Optimize green signal durations to minimize average vehicle
 * waiting time.
 *
 * Requirements:
 * - Real-valued chromosome of 4 green signal durations within [G_min, G_max].
 * - Fitness based on Webster-style average vehicle waiting time model.
 * - Compare initial and optimized signal timings.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

// Simulated average waiting time (seconds) across 4 interconnected intersections
// using Webster delay approximation + green-wave offset mismatch penalty
static double simulateAvgWaitTime(const std::vector<double>& greens,
                                  const std::vector<double>& arrivalRates) {
    const double cycle = 120.0;
    double totalWait = 0.0;
    double totalFlow = 0.0;

    for (int i = 0; i < 4; ++i) {
        double g = greens[i];
        double satFlow = 0.50; // vehicles/sec saturation flow
        double capRatio = std::min(0.95, arrivalRates[i] / (satFlow * (g / cycle)));
        double red = cycle - g;
        // Uniform delay + overflow delay term
        double delay = (red * red) / (2.0 * cycle * (1.0 - std::min(0.85, arrivalRates[i] / satFlow)))
                       + 12.0 * capRatio * capRatio;
        // Coordination penalty between adjacent signals
        if (i > 0) {
            delay += 0.15 * std::abs(greens[i] - greens[i - 1]);
        }
        totalWait += delay * arrivalRates[i];
        totalFlow += arrivalRates[i];
    }
    return totalWait / totalFlow;
}

static double clampVal(double v, double lo, double hi) {
    return std::max(lo, std::min(hi, v));
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Smart Traffic Signal Green-Time Optimization\n";
    std::cout << "Algorithm     : Real-Coded Genetic Algorithm\n";
    std::cout << "=================================================================\n\n";

    const double G_MIN = 15.0;
    const double G_MAX = 75.0;
    // Traffic arrival rates (vehicles/sec) at the 4 intersections
    std::vector<double> arrivalRates = {0.22, 0.30, 0.18, 0.26};

    std::cout << "Constraints: Green Duration in [" << G_MIN << "s, " << G_MAX << "s]\n";
    std::cout << "Enter generations (0 for default 80): ";
    int generations = 80;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 1000) generations = inp;

    std::vector<double> initialTimings = {30.0, 30.0, 30.0, 30.0};
    double initialWait = simulateAvgWaitTime(initialTimings, arrivalRates);

    const int popSize = 50;
    std::mt19937 rng(99);
    std::uniform_real_distribution<double> gDist(G_MIN, G_MAX);
    std::uniform_real_distribution<double> prob(0.0, 1.0);
    std::normal_distribution<double> mutNoise(0.0, 4.0);
    std::uniform_int_distribution<int> pDist(0, popSize - 1);

    std::vector<std::vector<double>> pop(popSize, std::vector<double>(4));
    for (int i = 0; i < popSize; ++i) {
        for (int j = 0; j < 4; ++j) pop[i][j] = gDist(rng);
    }

    std::vector<double> bestChrom = initialTimings;
    double bestWait = initialWait;

    std::ofstream csv("29_traffic_signal_ga.csv");
    csv << "Generation,BestAvgWaitSec\n";

    std::cout << "\n--- Generation Progress ---\n";
    for (int gen = 1; gen <= generations; ++gen) {
        std::vector<double> waits(popSize);
        for (int i = 0; i < popSize; ++i) {
            waits[i] = simulateAvgWaitTime(pop[i], arrivalRates);
            if (waits[i] < bestWait) {
                bestWait = waits[i];
                bestChrom = pop[i];
            }
        }
        csv << gen << "," << std::fixed << std::setprecision(4) << bestWait << "\n";
        if (gen == 1 || gen % 10 == 0 || gen == generations) {
            std::cout << "  Gen " << std::setw(3) << gen
                      << " | Min Avg Waiting Time: " << std::fixed << std::setprecision(2)
                      << bestWait << " sec\n";
        }

        auto selectParent = [&]() -> const std::vector<double>& {
            int b = pDist(rng);
            for (int k = 0; k < 3; ++k) {
                int c = pDist(rng);
                if (waits[c] < waits[b]) b = c;
            }
            return pop[b];
        };

        std::vector<std::vector<double>> nextPop;
        nextPop.push_back(bestChrom);
        while (static_cast<int>(nextPop.size()) < popSize) {
            const auto& p1 = selectParent();
            const auto& p2 = selectParent();
            std::vector<double> child(4);
            double alpha = prob(rng);
            for (int j = 0; j < 4; ++j) {
                child[j] = (prob(rng) < 0.85) ? (alpha * p1[j] + (1.0 - alpha) * p2[j]) : p1[j];
                if (prob(rng) < 0.25) child[j] += mutNoise(rng);
                child[j] = clampVal(child[j], G_MIN, G_MAX);
            }
            nextPop.push_back(child);
        }
        pop = nextPop;
    }
    csv.close();

    std::cout << "\n================ COMPARISON & OPTIMIZED TIMINGS ================\n";
    std::cout << "Initial Signal Timings   : [30.0s, 30.0s, 30.0s, 30.0s] -> Avg Wait: "
              << std::fixed << std::setprecision(2) << initialWait << " sec\n";
    std::cout << "Optimized Signal Timings : [";
    for (int j = 0; j < 4; ++j) {
        std::cout << bestChrom[j] << "s" << (j < 3 ? ", " : "");
    }
    std::cout << "] -> Avg Wait: " << bestWait << " sec\n";
    std::cout << "Waiting Time Reduction   : " << (initialWait - bestWait) << " sec ("
              << ((initialWait - bestWait) / initialWait * 100.0) << "%)\n";
    std::cout << "Fitness CSV Saved        : 29_traffic_signal_ga.csv\n";
    std::cout << "================================================================\n";

    return 0;
}
