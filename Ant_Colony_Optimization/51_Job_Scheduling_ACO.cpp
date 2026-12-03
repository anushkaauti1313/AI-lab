/*
 * Problem 51: Manufacturing Job Scheduling using Ant Colony Optimization (ACO)
 *
 * Problem Statement:
 * A manufacturing company has five machines and ten production jobs. Each job
 * requires processing on specific machines, and the objective is to minimize
 * the total production time (makespan) while respecting job dependencies.
 */

#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

struct Job {
    int id;
    int machine;
    int procTime;
    std::vector<int> predecessors;
};

struct JobSchedule {
    int makespan;
    std::vector<int> startTimes;
    std::vector<int> endTimes;
};

static JobSchedule evaluateJobOrder(const std::vector<int>& order, const std::vector<Job>& jobs) {
    int n = static_cast<int>(jobs.size());
    std::vector<int> machFree(5, 0);
    std::vector<int> st(n, 0), en(n, 0);
    int makespan = 0;

    for (int jid : order) {
        int ready = machFree[jobs[jid].machine];
        for (int pred : jobs[jid].predecessors) {
            ready = std::max(ready, en[pred]);
        }
        st[jid] = ready;
        en[jid] = ready + jobs[jid].procTime;
        machFree[jobs[jid].machine] = en[jid];
        makespan = std::max(makespan, en[jid]);
    }
    return {makespan, st, en};
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : 10-Job 5-Machine Dependency-Constrained Scheduling\n";
    std::cout << "Algorithm     : Ant Colony Optimization (ACO)\n";
    std::cout << "=================================================================\n\n";

    std::vector<Job> jobs = {
        {0, 0, 5, {}},
        {1, 1, 4, {}},
        {2, 2, 6, {0}},
        {3, 0, 3, {1}},
        {4, 3, 7, {0, 1}},
        {5, 4, 4, {2}},
        {6, 1, 5, {3, 4}},
        {7, 2, 3, {4}},
        {8, 3, 6, {5, 6}},
        {9, 4, 5, {7, 8}}
    };
    const int N = static_cast<int>(jobs.size());

    std::cout << "Jobs: 10 | Machines: 5 (M0..M4) | Precedence DAG enforced.\n";
    std::cout << "Enter ACO iterations (0 for default 50): ";
    int maxIter = 50;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 500) maxIter = inp;

    const int numAnts = 20;
    const double alpha = 1.0, beta = 2.0, rho = 0.25, Q = 100.0;
    // tau[pos][job] = desirability of placing job at sequence position pos
    std::vector<std::vector<double>> tau(N, std::vector<double>(N, 1.0));
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> u01(0.0, 1.0);

    std::vector<int> bestOrder;
    JobSchedule bestSched{1000000, {}, {}};

    std::ofstream csv("51_job_scheduling_aco.csv");
    csv << "Iteration,BestMakespanHours\n";

    std::cout << "\n--- ACO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        std::vector<std::vector<int>> antOrders(numAnts);
        std::vector<int> antMakespans(numAnts);

        for (int a = 0; a < numAnts; ++a) {
            std::vector<bool> done(N, false);
            std::vector<int> order;
            for (int pos = 0; pos < N; ++pos) {
                std::vector<int> readyJobs;
                std::vector<double> wts;
                double sumW = 0.0;
                for (int j = 0; j < N; ++j) {
                    if (done[j]) continue;
                    bool predsOk = true;
                    for (int p : jobs[j].predecessors) {
                        if (!done[p]) { predsOk = false; break; }
                    }
                    if (!predsOk) continue;

                    double eta = 1.0 / static_cast<double>(jobs[j].procTime);
                    double w = std::pow(tau[pos][j], alpha) * std::pow(eta, beta);
                    readyJobs.push_back(j);
                    wts.push_back(w);
                    sumW += w;
                }
                double r = u01(rng) * sumW, cum = 0.0;
                int chosen = readyJobs.back();
                for (size_t k = 0; k < readyJobs.size(); ++k) {
                    cum += wts[k];
                    if (cum >= r) { chosen = readyJobs[k]; break; }
                }
                done[chosen] = true;
                order.push_back(chosen);
            }
            JobSchedule sc = evaluateJobOrder(order, jobs);
            antOrders[a] = order;
            antMakespans[a] = sc.makespan;
            if (sc.makespan < bestSched.makespan) {
                bestSched = sc;
                bestOrder = order;
            }
        }

        for (int p = 0; p < N; ++p)
            for (int j = 0; j < N; ++j)
                tau[p][j] = std::max(0.05, (1.0 - rho) * tau[p][j]);

        for (int a = 0; a < numAnts; ++a) {
            double dep = Q / static_cast<double>(antMakespans[a]);
            for (int p = 0; p < N; ++p) tau[p][antOrders[a][p]] += dep;
        }

        csv << it << "," << bestSched.makespan << "\n";
        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | Best Makespan: " << bestSched.makespan << " hours\n";
        }
    }
    csv.close();

    std::cout << "\n================ OPTIMIZED JOB SEQUENCE ================\n";
    std::cout << "Job Sequence: ";
    for (size_t i = 0; i < bestOrder.size(); ++i) {
        std::cout << "J" << (bestOrder[i] + 1) << (i + 1 < bestOrder.size() ? " -> " : "\n");
    }
    std::cout << "\nDetailed Schedule:\n";
    for (int j : bestOrder) {
        std::cout << "  Job_" << std::setw(2) << (j + 1) << " (Machine M" << jobs[j].machine
                  << ", Dur=" << jobs[j].procTime << "h) : ["
                  << std::setw(2) << bestSched.startTimes[j] << "h - "
                  << std::setw(2) << bestSched.endTimes[j] << "h]\n";
    }
    std::cout << "Minimum Total Production Time : " << bestSched.makespan << " hours\n";
    std::cout << "Fitness CSV Saved             : 51_job_scheduling_aco.csv\n";
    std::cout << "========================================================\n";

    return 0;
}
