/*
 * Problem 45: Computer Network Routing Optimization using PSO
 *
 * Problem Statement:
 * A computer network consists of 10 routers interconnected through communication
 * links. Each link has a different transmission cost and delay.
 * Develop a PSO-based optimization system to find an efficient path between a
 * source router and destination router.
 *
 * Encoding: Node-priority vector of length 10; decoded greedily into a simple valid
 * connected path from source to destination.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

struct NetLink {
    int to;
    double cost;
    double delayMs;
};

struct NetPathEval {
    bool valid;
    double totalCost;
    double totalDelay;
    double fitness;
    std::vector<int> path;
};

static NetPathEval decodeNetPath(const std::vector<double>& priorities,
                                 int src, int dst,
                                 const std::vector<std::vector<NetLink>>& adj) {
    int n = static_cast<int>(adj.size());
    std::vector<bool> visited(n, false);
    std::vector<int> path;
    int cur = src;
    visited[cur] = true;
    path.push_back(cur);
    double sumCost = 0.0, sumDelay = 0.0;

    while (cur != dst) {
        int bestNext = -1;
        double bestScore = -1e18;
        double edgeCost = 0.0, edgeDelay = 0.0;

        for (const auto& lk : adj[cur]) {
            if (visited[lk.to]) continue;
            double linkPenalty = 0.03 * lk.cost + 0.02 * lk.delayMs;
            double score = priorities[lk.to] - linkPenalty + (lk.to == dst ? 4.0 : 0.0);
            if (score > bestScore) {
                bestScore = score;
                bestNext = lk.to;
                edgeCost = lk.cost;
                edgeDelay = lk.delayMs;
            }
        }
        if (bestNext == -1) {
            return {false, 1e9, 1e9, 1e9, path};
        }
        visited[bestNext] = true;
        path.push_back(bestNext);
        sumCost += edgeCost;
        sumDelay += edgeDelay;
        cur = bestNext;
    }
    // Combined weighted objective of transmission cost and delay
    double fit = sumCost + 0.5 * sumDelay;
    return {true, sumCost, sumDelay, fit, path};
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : 10-Router Network Path Optimization (Cost & Delay)\n";
    std::cout << "Algorithm     : Particle Swarm Optimization (PSO)\n";
    std::cout << "=================================================================\n\n";

    const int N = 10;
    std::vector<std::vector<NetLink>> adj(N);
    auto addLink = [&](int u, int v, double cost, double delay) {
        adj[u].push_back({v, cost, delay});
        adj[v].push_back({u, cost, delay});
    };
    addLink(0, 1, 5.0, 12.0); addLink(0, 2, 4.0, 18.0); addLink(0, 3, 9.0, 8.0);
    addLink(1, 3, 4.5, 10.0); addLink(1, 4, 7.0, 14.0);
    addLink(2, 3, 3.0, 11.0); addLink(2, 5, 6.0, 15.0);
    addLink(3, 4, 2.5,  7.0); addLink(3, 6, 5.5,  9.0);
    addLink(4, 6, 3.5,  6.0); addLink(4, 7, 4.0,  8.0);
    addLink(5, 6, 3.0, 10.0); addLink(5, 8, 6.5, 12.0);
    addLink(6, 7, 2.0,  5.0); addLink(6, 8, 4.5,  8.0);
    addLink(7, 9, 4.0,  7.0); addLink(8, 9, 3.0,  6.0);
    addLink(7, 8, 2.0,  4.0);

    int src = 0, dst = 9;
    std::cout << "Enter source router (0..9, default 0) and destination router (0..9, default 9): ";
    int uS = 0, uD = 9;
    if (std::cin >> uS >> uD && uS >= 0 && uS < N && uD >= 0 && uD < N && uS != uD) {
        src = uS;
        dst = uD;
    }

    const int swarmSize = 40, maxIter = 60;
    const double w = 0.72, c1 = 1.49, c2 = 1.49;

    std::mt19937 rng(42);
    std::uniform_real_distribution<double> pDist(0.0, 10.0), vDist(-2.0, 2.0), u01(0.0, 1.0);

    std::vector<std::vector<double>> pos(swarmSize, std::vector<double>(N));
    std::vector<std::vector<double>> vel(swarmSize, std::vector<double>(N));
    std::vector<std::vector<double>> pBest(swarmSize, std::vector<double>(N));
    std::vector<double> pBestFit(swarmSize, 1e18);

    std::vector<double> gBest(N);
    NetPathEval gBestEval{false, 1e9, 1e9, 1e9, {}};

    for (int i = 0; i < swarmSize; ++i) {
        for (int d = 0; d < N; ++d) {
            pos[i][d] = pDist(rng);
            vel[i][d] = vDist(rng);
            pBest[i][d] = pos[i][d];
        }
        NetPathEval ev = decodeNetPath(pos[i], src, dst, adj);
        pBestFit[i] = ev.fitness;
        if (ev.fitness < gBestEval.fitness) {
            gBestEval = ev;
            gBest = pos[i];
        }
    }

    std::ofstream csv("45_network_routing_pso.csv");
    csv << "Iteration,gBestObjective,TotalCost,TotalDelay_ms\n";

    std::cout << "\n--- PSO Iterations (R" << src << " -> R" << dst << ") ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        for (int i = 0; i < swarmSize; ++i) {
            for (int d = 0; d < N; ++d) {
                double r1 = u01(rng), r2 = u01(rng);
                vel[i][d] = w * vel[i][d] + c1 * r1 * (pBest[i][d] - pos[i][d])
                            + c2 * r2 * (gBest[d] - pos[i][d]);
                vel[i][d] = std::max(-3.0, std::min(3.0, vel[i][d]));
                pos[i][d] = std::max(0.0, std::min(12.0, pos[i][d] + vel[i][d]));
            }
            NetPathEval ev = decodeNetPath(pos[i], src, dst, adj);
            if (ev.fitness < pBestFit[i]) {
                pBestFit[i] = ev.fitness;
                pBest[i] = pos[i];
            }
            if (ev.fitness < gBestEval.fitness) {
                gBestEval = ev;
                gBest = pos[i];
            }
        }
        csv << it << "," << std::fixed << std::setprecision(2) << gBestEval.fitness
            << "," << gBestEval.totalCost << "," << gBestEval.totalDelay << "\n";
        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | gBest Obj: " << std::fixed << std::setprecision(2) << gBestEval.fitness
                      << " (Cost=" << gBestEval.totalCost << ", Delay=" << gBestEval.totalDelay << " ms)\n";
        }
    }
    csv.close();

    std::cout << "\n================ OPTIMIZED NETWORK ROUTE ================\n";
    if (gBestEval.valid) {
        std::cout << "Optimal Router Path : ";
        for (size_t i = 0; i < gBestEval.path.size(); ++i) {
            std::cout << "R" << gBestEval.path[i] << (i + 1 < gBestEval.path.size() ? " -> " : "");
        }
        std::cout << "\nTransmission Cost   : " << std::fixed << std::setprecision(2) << gBestEval.totalCost << "\n";
        std::cout << "End-to-End Delay    : " << gBestEval.totalDelay << " ms\n";
        std::cout << "Combined Score      : " << gBestEval.fitness << "\n";
    } else {
        std::cout << "No valid connected route found.\n";
    }
    std::cout << "Fitness CSV Saved   : 45_network_routing_pso.csv\n";
    std::cout << "=========================================================\n";

    return 0;
}
