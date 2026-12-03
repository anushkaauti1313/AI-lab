/*
 * Problem 27: Manufacturing Production Scheduling (Makespan Minimization) using GA
 *
 * Problem Statement:
 * A manufacturing company produces five different products using three machines.
 * Each product requires a specific sequence of operations, and each machine has
 * limited availability.
 * Develop a Genetic Algorithm to minimize the total production time (makespan).
 *
 * Representation: Operation-based permutation chromosome (each of 5 products appears
 * 3 times, encoding precedence-safe job-shop operation order).
 */

#include <iostream>
#include <vector>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>
#include <string>

struct OpSpec {
    int machine;
    int duration;
};

struct ScheduledOp {
    int product;
    int opIdx;
    int machine;
    int start;
    int end;
};

static int decodeMakespan(const std::vector<int>& chrom,
                          const std::vector<std::vector<OpSpec>>& products,
                          const std::vector<int>& machineAvailStart,
                          std::vector<ScheduledOp>& scheduleOut) {
    int numProd = static_cast<int>(products.size());
    int numMach = static_cast<int>(machineAvailStart.size());
    std::vector<int> nextOp(numProd, 0);
    std::vector<int> prodReady(numProd, 0);
    std::vector<int> machFree = machineAvailStart;

    scheduleOut.clear();
    int makespan = 0;

    for (int p : chrom) {
        int op = nextOp[p]++;
        int m = products[p][op].machine;
        int dur = products[p][op].duration;
        int st = std::max(prodReady[p], machFree[m]);
        int en = st + dur;
        prodReady[p] = en;
        machFree[m] = en;
        makespan = std::max(makespan, en);
        scheduleOut.push_back({p, op, m, st, en});
    }
    (void)numMach;
    return makespan;
}

// Precedence-Preserving Order Crossover (POX) for job-shop operation chromosomes
static std::vector<int> poxCrossover(const std::vector<int>& p1,
                                     const std::vector<int>& p2,
                                     int numProd,
                                     std::mt19937& rng) {
    std::uniform_int_distribution<int> bitDist(0, 1);
    std::vector<bool> keepFromP1(numProd, false);
    for (int j = 0; j < numProd; ++j) keepFromP1[j] = (bitDist(rng) == 1);

    int len = static_cast<int>(p1.size());
    std::vector<int> child(len, -1);
    for (int i = 0; i < len; ++i) {
        if (keepFromP1[p1[i]]) child[i] = p1[i];
    }
    int idx = 0;
    for (int g : p2) {
        if (!keepFromP1[g]) {
            while (child[idx] != -1) ++idx;
            child[idx] = g;
        }
    }
    return child;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : 5-Product 3-Machine Production Scheduling\n";
    std::cout << "Algorithm     : Genetic Algorithm (Job-Shop Makespan Minimization)\n";
    std::cout << "=================================================================\n\n";

    // 5 products, each with 3 sequential operations on machines 0..2
    std::vector<std::vector<OpSpec>> products = {
        {{0, 4}, {1, 3}, {2, 5}}, // Product 1
        {{1, 5}, {0, 2}, {2, 4}}, // Product 2
        {{2, 3}, {1, 4}, {0, 3}}, // Product 3
        {{0, 2}, {2, 6}, {1, 3}}, // Product 4
        {{1, 4}, {2, 2}, {0, 5}}  // Product 5
    };
    // Machine initial availability offsets (hours)
    std::vector<int> machineAvailStart = {0, 1, 0};

    std::vector<int> base;
    for (int p = 0; p < 5; ++p) {
        for (int k = 0; k < 3; ++k) base.push_back(p);
    }

    std::cout << "Products: 5 | Machines: 3 (Avail starts: M0=0h, M1=1h, M2=0h)\n";
    std::cout << "Enter generations (0 for default 80): ";
    int generations = 80;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 1000) generations = inp;

    const int popSize = 50;
    std::mt19937 rng(33);
    std::vector<std::vector<int>> pop(popSize, base);
    for (int i = 0; i < popSize; ++i) {
        std::shuffle(pop[i].begin(), pop[i].end(), rng);
    }

    std::vector<ScheduledOp> bestSchedule, tmpSchedule;
    std::vector<int> bestChrom = pop[0];
    int bestMakespan = decodeMakespan(bestChrom, products, machineAvailStart, bestSchedule);
    int initialMakespan = bestMakespan;

    std::ofstream csv("27_production_ga.csv");
    csv << "Generation,BestMakespan\n";

    std::uniform_real_distribution<double> prob(0.0, 1.0);
    std::uniform_int_distribution<int> pDist(0, popSize - 1);
    std::uniform_int_distribution<int> gDist(0, static_cast<int>(base.size()) - 1);

    std::cout << "\n--- Generation Progress ---\n";
    for (int gen = 1; gen <= generations; ++gen) {
        std::vector<int> makespans(popSize);
        for (int i = 0; i < popSize; ++i) {
            makespans[i] = decodeMakespan(pop[i], products, machineAvailStart, tmpSchedule);
            if (makespans[i] < bestMakespan) {
                bestMakespan = makespans[i];
                bestChrom = pop[i];
                bestSchedule = tmpSchedule;
            }
        }
        csv << gen << "," << bestMakespan << "\n";
        if (gen == 1 || gen % 10 == 0 || gen == generations) {
            std::cout << "  Gen " << std::setw(3) << gen
                      << " | Best Makespan: " << bestMakespan << " hours\n";
        }

        auto selectParent = [&]() -> const std::vector<int>& {
            int b = pDist(rng);
            for (int k = 0; k < 3; ++k) {
                int c = pDist(rng);
                if (makespans[c] < makespans[b]) b = c;
            }
            return pop[b];
        };

        std::vector<std::vector<int>> nextPop;
        nextPop.push_back(bestChrom);
        while (static_cast<int>(nextPop.size()) < popSize) {
            auto child = (prob(rng) < 0.85) ? poxCrossover(selectParent(), selectParent(), 5, rng) : selectParent();
            if (prob(rng) < 0.25) {
                std::swap(child[gDist(rng)], child[gDist(rng)]);
            }
            nextPop.push_back(child);
        }
        pop = nextPop;
    }
    csv.close();

    std::cout << "\n================ OPTIMIZED PRODUCTION SCHEDULE ================\n";
    for (const auto& op : bestSchedule) {
        std::cout << "  Product_" << (op.product + 1) << " Op_" << (op.opIdx + 1)
                  << " on M" << op.machine << " : [" << std::setw(2) << op.start
                  << "h - " << std::setw(2) << op.end << "h]\n";
    }
    std::cout << "Initial Makespan   : " << initialMakespan << " hours\n";
    std::cout << "Optimized Makespan : " << bestMakespan << " hours\n";
    std::cout << "Fitness CSV Saved  : 27_production_ga.csv\n";
    std::cout << "===============================================================\n";

    return 0;
}
