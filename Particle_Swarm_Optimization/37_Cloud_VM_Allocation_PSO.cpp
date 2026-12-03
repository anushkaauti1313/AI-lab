/*
 * Problem 37: Cloud VM Resource Allocation using Particle Swarm Optimization (PSO)
 *
 * Problem Statement:
 * A cloud service provider has 10 virtual machines and 20 incoming computational
 * tasks. Distribute tasks among VMs while minimizing load imbalance and resource
 * wastage, respecting VM CPU and memory capacity constraints.
 *
 * Representation: Continuous position x[t] in [0, 9.99] rounded/floored to VM id.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

struct VM { double cpuCap, memCap; };
struct Task { double cpuReq, memReq; };

struct AllocEval {
    double avgCpuUtil;
    double avgMemUtil;
    double imbalance;
    int overloads;
    double cost;
};

static std::vector<int> decodeVM(const std::vector<double>& pos, int numVMs) {
    std::vector<int> out(pos.size());
    for (size_t i = 0; i < pos.size(); ++i) {
        int id = static_cast<int>(std::floor(pos[i]));
        out[i] = std::max(0, std::min(numVMs - 1, id));
    }
    return out;
}

static AllocEval evaluateAlloc(const std::vector<int>& assign,
                               const std::vector<VM>& vms,
                               const std::vector<Task>& tasks) {
    int M = static_cast<int>(vms.size());
    std::vector<double> uCpu(M, 0.0), uMem(M, 0.0);
    for (size_t t = 0; t < assign.size(); ++t) {
        uCpu[assign[t]] += tasks[t].cpuReq;
        uMem[assign[t]] += tasks[t].memReq;
    }

    double sumCpu = 0.0, sumMem = 0.0, wastage = 0.0;
    int overloads = 0;
    std::vector<double> utils(M, 0.0);

    for (int i = 0; i < M; ++i) {
        double cu = uCpu[i] / vms[i].cpuCap;
        double mu = uMem[i] / vms[i].memCap;
        if (cu > 1.0 || mu > 1.0) {
            ++overloads;
            wastage += 50.0 * (std::max(0.0, cu - 1.0) + std::max(0.0, mu - 1.0));
        } else if (cu > 0.0 || mu > 0.0) {
            wastage += std::abs(cu - mu);
        }
        utils[i] = 0.5 * (cu + mu);
        sumCpu += cu; sumMem += mu;
    }

    double mean = 0.0;
    for (double u : utils) mean += u;
    mean /= M;
    double var = 0.0;
    for (double u : utils) var += (u - mean) * (u - mean);
    double imbalance = std::sqrt(var / M);

    double cost = overloads * 100.0 + imbalance * 20.0 + wastage * 2.0;
    return {sumCpu / M, sumMem / M, imbalance, overloads, cost};
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Cloud VM Task Allocation Optimization\n";
    std::cout << "Algorithm     : Particle Swarm Optimization (PSO)\n";
    std::cout << "=================================================================\n\n";

    const int NUM_VMS = 10, NUM_TASKS = 20;
    std::vector<VM> vms(NUM_VMS);
    for (int i = 0; i < NUM_VMS; ++i) vms[i] = {16.0 + (i % 3) * 4.0, 32.0 + (i % 2) * 16.0};

    std::mt19937 dRng(128);
    std::uniform_real_distribution<double> cD(2.0, 7.0), mD(4.0, 14.0);
    std::vector<Task> tasks(NUM_TASKS);
    for (int t = 0; t < NUM_TASKS; ++t) tasks[t] = {cD(dRng), mD(dRng)};

    std::vector<int> baseline(NUM_TASKS);
    for (int t = 0; t < NUM_TASKS; ++t) baseline[t] = t % NUM_VMS;
    AllocEval before = evaluateAlloc(baseline, vms, tasks);

    std::cout << "Enter PSO iterations (0 for default 80): ";
    int maxIter = 80;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 500) maxIter = inp;

    const int swarmSize = 40;
    const double w = 0.72, c1 = 1.49, c2 = 1.49;

    std::mt19937 rng(42);
    std::uniform_real_distribution<double> posD(0.0, NUM_VMS - 0.01), velD(-1.5, 1.5), u01(0.0, 1.0);

    std::vector<std::vector<double>> pos(swarmSize, std::vector<double>(NUM_TASKS));
    std::vector<std::vector<double>> vel(swarmSize, std::vector<double>(NUM_TASKS));
    std::vector<std::vector<double>> pBest(swarmSize, std::vector<double>(NUM_TASKS));
    std::vector<double> pBestCost(swarmSize, 1e18);

    std::vector<double> gBest(NUM_TASKS);
    AllocEval gBestEval;
    gBestEval.cost = 1e18;

    for (int i = 0; i < swarmSize; ++i) {
        for (int t = 0; t < NUM_TASKS; ++t) {
            pos[i][t] = posD(rng);
            vel[i][t] = velD(rng);
            pBest[i][t] = pos[i][t];
        }
        AllocEval ev = evaluateAlloc(decodeVM(pos[i], NUM_VMS), vms, tasks);
        pBestCost[i] = ev.cost;
        if (ev.cost < gBestEval.cost) {
            gBestEval = ev;
            gBest = pos[i];
        }
    }

    std::ofstream csv("37_cloud_vm_pso.csv");
    csv << "Iteration,gBestCost,LoadImbalance,Overloads\n";

    std::cout << "\n--- PSO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        for (int i = 0; i < swarmSize; ++i) {
            for (int t = 0; t < NUM_TASKS; ++t) {
                double r1 = u01(rng), r2 = u01(rng);
                vel[i][t] = w * vel[i][t] + c1 * r1 * (pBest[i][t] - pos[i][t])
                            + c2 * r2 * (gBest[t] - pos[i][t]);
                vel[i][t] = std::max(-2.5, std::min(2.5, vel[i][t]));
                pos[i][t] = std::max(0.0, std::min(NUM_VMS - 0.01, pos[i][t] + vel[i][t]));
            }
            AllocEval ev = evaluateAlloc(decodeVM(pos[i], NUM_VMS), vms, tasks);
            if (ev.cost < pBestCost[i]) {
                pBestCost[i] = ev.cost;
                pBest[i] = pos[i];
            }
            if (ev.cost < gBestEval.cost) {
                gBestEval = ev;
                gBest = pos[i];
            }
        }
        csv << it << "," << std::fixed << std::setprecision(4) << gBestEval.cost
            << "," << gBestEval.imbalance << "," << gBestEval.overloads << "\n";
        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | gBest Cost: " << std::fixed << std::setprecision(3) << gBestEval.cost
                      << " | Imbalance: " << gBestEval.imbalance
                      << " | Overloads: " << gBestEval.overloads << "\n";
        }
    }
    csv.close();

    auto bestAssign = decodeVM(gBest, NUM_VMS);
    std::cout << "\n================ BEFORE vs AFTER PSO OPTIMIZATION ================\n";
    std::cout << "Round-Robin Baseline : AvgCPU=" << std::fixed << std::setprecision(1) << (before.avgCpuUtil * 100.0)
              << "% | AvgMem=" << (before.avgMemUtil * 100.0) << "% | Imbalance="
              << std::setprecision(4) << before.imbalance << " | Overloads=" << before.overloads << "\n";
    std::cout << "PSO Optimized        : AvgCPU=" << std::setprecision(1) << (gBestEval.avgCpuUtil * 100.0)
              << "% | AvgMem=" << (gBestEval.avgMemUtil * 100.0) << "% | Imbalance="
              << std::setprecision(4) << gBestEval.imbalance << " | Overloads=" << gBestEval.overloads << "\n\n";
    std::cout << "Best Task-to-VM Assignment:\n";
    for (int t = 0; t < NUM_TASKS; ++t) {
        std::cout << "  T" << std::setw(2) << (t + 1) << "->VM" << (bestAssign[t] + 1)
                  << (t % 5 == 4 ? "\n" : "  ");
    }
    std::cout << "Fitness CSV Saved: 37_cloud_vm_pso.csv\n";
    std::cout << "==================================================================\n";

    return 0;
}
