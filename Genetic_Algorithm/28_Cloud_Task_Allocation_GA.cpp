/*
 * Problem 28: Cloud Task-to-VM Allocation using Genetic Algorithm
 *
 * Problem Statement:
 * A cloud service provider has 10 virtual machines and 20 incoming computational
 * tasks. Each task has different CPU and memory requirements.
 * Allocate tasks to VMs to minimize resource wastage and load imbalance while
 * penalizing overloaded virtual machines.
 *
 * Requirements:
 * - Chromosome: task-to-VM vector of length 20 (values 0..9).
 * - Fitness using CPU/memory utilization and load imbalance, penalizing overloads.
 * - Compare resource utilization before and after optimization.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <random>
#include <iomanip>
#include <fstream>

struct VM {
    double cpuCap;
    double memCap;
};

struct CloudTask {
    double cpuReq;
    double memReq;
};

struct CloudStats {
    double avgCpuUtil;
    double avgMemUtil;
    double imbalance;
    int overloads;
    double cost;
};

static CloudStats evaluateAllocation(const std::vector<int>& assign,
                                     const std::vector<VM>& vms,
                                     const std::vector<CloudTask>& tasks) {
    int M = static_cast<int>(vms.size());
    std::vector<double> usedCpu(M, 0.0), usedMem(M, 0.0);
    for (size_t t = 0; t < assign.size(); ++t) {
        int vm = assign[t];
        usedCpu[vm] += tasks[t].cpuReq;
        usedMem[vm] += tasks[t].memReq;
    }

    double sumCpuUtil = 0.0, sumMemUtil = 0.0;
    double wastage = 0.0;
    int overloads = 0;
    std::vector<double> utils(M, 0.0);

    for (int i = 0; i < M; ++i) {
        double cu = usedCpu[i] / vms[i].cpuCap;
        double mu = usedMem[i] / vms[i].memCap;
        if (cu > 1.0 || mu > 1.0) {
            ++overloads;
            wastage += 50.0 * (std::max(0.0, cu - 1.0) + std::max(0.0, mu - 1.0));
        } else {
            // Resource wastage: mismatch between CPU and Memory utilization on active VMs
            if (cu > 0.0 || mu > 0.0) {
                wastage += std::abs(cu - mu);
            }
        }
        utils[i] = 0.5 * (cu + mu);
        sumCpuUtil += cu;
        sumMemUtil += mu;
    }

    double meanUtil = 0.0;
    for (double u : utils) meanUtil += u;
    meanUtil /= M;

    double var = 0.0;
    for (double u : utils) var += (u - meanUtil) * (u - meanUtil);
    double imbalance = std::sqrt(var / M);

    double cost = overloads * 100.0 + imbalance * 20.0 + wastage * 2.0;
    return {sumCpuUtil / M, sumMemUtil / M, imbalance, overloads, cost};
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Cloud Computing Task-to-VM Resource Allocation\n";
    std::cout << "Algorithm     : Genetic Algorithm\n";
    std::cout << "=================================================================\n\n";

    const int NUM_VMS = 10;
    const int NUM_TASKS = 20;

    std::vector<VM> vms(NUM_VMS);
    for (int i = 0; i < NUM_VMS; ++i) {
        vms[i] = {16.0 + (i % 3) * 4.0, 32.0 + (i % 2) * 16.0}; // vCPUs, GB RAM
    }

    std::mt19937 dataRng(128);
    std::uniform_real_distribution<double> cpuDist(2.0, 7.0);
    std::uniform_real_distribution<double> memDist(4.0, 14.0);
    std::vector<CloudTask> tasks(NUM_TASKS);
    for (int t = 0; t < NUM_TASKS; ++t) {
        tasks[t] = {cpuDist(dataRng), memDist(dataRng)};
    }

    std::cout << "VMs: " << NUM_VMS << " | Incoming Tasks: " << NUM_TASKS << "\n";
    std::cout << "Enter generations (0 for default 100): ";
    int generations = 100;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 1000) generations = inp;

    const int popSize = 60;
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> vmDist(0, NUM_VMS - 1);
    std::uniform_int_distribution<int> popDist(0, popSize - 1);
    std::uniform_int_distribution<int> taskDist(0, NUM_TASKS - 1);
    std::uniform_real_distribution<double> prob(0.0, 1.0);

    std::vector<std::vector<int>> pop(popSize, std::vector<int>(NUM_TASKS));
    for (int i = 0; i < popSize; ++i) {
        for (int t = 0; t < NUM_TASKS; ++t) pop[i][t] = vmDist(rng);
    }

    // Baseline round-robin initial allocation for before/after comparison
    std::vector<int> baseline(NUM_TASKS);
    for (int t = 0; t < NUM_TASKS; ++t) baseline[t] = t % NUM_VMS;
    CloudStats beforeStats = evaluateAllocation(baseline, vms, tasks);

    std::vector<int> bestChrom = pop[0];
    CloudStats bestStats = evaluateAllocation(bestChrom, vms, tasks);

    std::ofstream csv("28_cloud_vm_ga.csv");
    csv << "Generation,Cost,LoadImbalance,Overloads\n";

    std::cout << "\n--- Generation Progress ---\n";
    for (int gen = 1; gen <= generations; ++gen) {
        std::vector<CloudStats> allStats(popSize);
        for (int i = 0; i < popSize; ++i) {
            allStats[i] = evaluateAllocation(pop[i], vms, tasks);
            if (allStats[i].cost < bestStats.cost) {
                bestStats = allStats[i];
                bestChrom = pop[i];
            }
        }
        csv << gen << "," << std::fixed << std::setprecision(4) << bestStats.cost
            << "," << bestStats.imbalance << "," << bestStats.overloads << "\n";

        if (gen == 1 || gen % 20 == 0 || gen == generations) {
            std::cout << "  Gen " << std::setw(3) << gen
                      << " | Cost: " << std::fixed << std::setprecision(3) << bestStats.cost
                      << " | Imbalance: " << bestStats.imbalance
                      << " | Overloads: " << bestStats.overloads << "\n";
        }

        auto selectParent = [&]() -> const std::vector<int>& {
            int b = popDist(rng);
            for (int k = 0; k < 3; ++k) {
                int c = popDist(rng);
                if (allStats[c].cost < allStats[b].cost) b = c;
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
                int cut = taskDist(rng);
                for (int t = cut; t < NUM_TASKS; ++t) child[t] = p2[t];
            }
            for (int t = 0; t < NUM_TASKS; ++t) {
                if (prob(rng) < 0.1) child[t] = vmDist(rng);
            }
            nextPop.push_back(child);
        }
        pop = nextPop;
    }
    csv.close();

    std::cout << "\n================ BEFORE vs AFTER OPTIMIZATION ================\n";
    std::cout << "Baseline (Round-Robin): AvgCPU=" << std::fixed << std::setprecision(1) << (beforeStats.avgCpuUtil * 100.0)
              << "% | AvgMem=" << (beforeStats.avgMemUtil * 100.0)
              << "% | Imbalance=" << std::setprecision(4) << beforeStats.imbalance
              << " | Overloads=" << beforeStats.overloads << "\n";
    std::cout << "GA Optimized          : AvgCPU=" << std::setprecision(1) << (bestStats.avgCpuUtil * 100.0)
              << "% | AvgMem=" << (bestStats.avgMemUtil * 100.0)
              << "% | Imbalance=" << std::setprecision(4) << bestStats.imbalance
              << " | Overloads=" << bestStats.overloads << "\n\n";
    std::cout << "Optimized Task-to-VM Mapping:\n";
    for (int t = 0; t < NUM_TASKS; ++t) {
        std::cout << "  Task_" << std::setw(2) << (t + 1) << " -> VM_" << (bestChrom[t] + 1)
                  << (t % 4 == 3 ? "\n" : " | ");
    }
    std::cout << "\nFitness CSV Saved: 28_cloud_vm_ga.csv\n";
    std::cout << "==============================================================\n";

    return 0;
}
