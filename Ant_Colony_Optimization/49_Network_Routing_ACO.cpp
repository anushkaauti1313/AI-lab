/*
 * Problem 49: Communication Network Routing using ACO
 *
 * Problem Statement:
 * A communication network consists of 10 routers connected through multiple
 * communication links. Each link has a different transmission cost and delay.
 * Develop an ACO-based network routing system to identify an efficient path
 * between a source router and a destination router.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

struct Link {
    int to;
    double cost;
    double delayMs;
    double compositeWeight() const { return cost + 0.5 * delayMs; }
};

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : 10-Router Communication Network Routing\n";
    std::cout << "Algorithm     : Ant Colony Optimization (ACO)\n";
    std::cout << "=================================================================\n\n";

    const int N = 10;
    std::vector<std::vector<Link>> adj(N);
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
    std::cout << "Enter source (0..9, default 0) and destination router (0..9, default 9): ";
    int uS = 0, uD = 9;
    if (std::cin >> uS >> uD && uS >= 0 && uS < N && uD >= 0 && uD < N && uS != uD) {
        src = uS;
        dst = uD;
    }

    const int numAnts = 25, maxIter = 50;
    const double alpha = 1.0, beta = 2.5, rho = 0.2, Q = 40.0;

    std::vector<std::vector<double>> tau(N, std::vector<double>(N, 1.0));
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> u01(0.0, 1.0);

    std::vector<int> bestPath;
    double bestScore = 1e18, bestCost = 0.0, bestDelay = 0.0;

    std::ofstream csv("49_network_routing_aco.csv");
    csv << "Iteration,BestCompositeCost,BestTransmissionCost,BestDelay_ms\n";

    std::cout << "\n--- ACO Iterations (R" << src << " -> R" << dst << ") ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        std::vector<std::vector<int>> validPaths;
        std::vector<double> validScores;

        for (int a = 0; a < numAnts; ++a) {
            std::vector<bool> vis(N, false);
            std::vector<int> path = {src};
            vis[src] = true;
            int cur = src;
            double cSum = 0.0, dSum = 0.0;
            bool ok = false;

            while (cur != dst) {
                std::vector<Link> cand;
                std::vector<double> weights;
                double sumW = 0.0;
                for (const auto& lk : adj[cur]) {
                    if (!vis[lk.to]) {
                        double eta = 1.0 / lk.compositeWeight();
                        double w = std::pow(tau[cur][lk.to], alpha) * std::pow(eta, beta);
                        cand.push_back(lk);
                        weights.push_back(w);
                        sumW += w;
                    }
                }
                if (cand.empty()) break;

                double r = u01(rng) * sumW, cum = 0.0;
                Link chosen = cand.back();
                for (size_t k = 0; k < cand.size(); ++k) {
                    cum += weights[k];
                    if (cum >= r) { chosen = cand[k]; break; }
                }
                vis[chosen.to] = true;
                path.push_back(chosen.to);
                cSum += chosen.cost;
                dSum += chosen.delayMs;
                cur = chosen.to;
                if (cur == dst) ok = true;
            }
            if (ok) {
                double sc = cSum + 0.5 * dSum;
                validPaths.push_back(path);
                validScores.push_back(sc);
                if (sc < bestScore) {
                    bestScore = sc;
                    bestCost = cSum;
                    bestDelay = dSum;
                    bestPath = path;
                }
            }
        }

        for (int i = 0; i < N; ++i)
            for (int j = 0; j < N; ++j)
                tau[i][j] = std::max(0.05, (1.0 - rho) * tau[i][j]);

        for (size_t a = 0; a < validPaths.size(); ++a) {
            double dep = Q / validScores[a];
            for (size_t k = 0; k + 1 < validPaths[a].size(); ++k) {
                int u = validPaths[a][k], v = validPaths[a][k + 1];
                tau[u][v] += dep;
                tau[v][u] += dep;
            }
        }

        csv << it << "," << std::fixed << std::setprecision(2) << bestScore
            << "," << bestCost << "," << bestDelay << "\n";
        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | Best Score: " << std::fixed << std::setprecision(2) << bestScore
                      << " (Cost=" << bestCost << ", Delay=" << bestDelay << " ms)\n";
        }
    }
    csv.close();

    std::cout << "\n================ OPTIMIZED ACO ROUTING PATH ================\n";
    std::cout << "Best Path        : ";
    for (size_t i = 0; i < bestPath.size(); ++i) {
        std::cout << "R" << bestPath[i] << (i + 1 < bestPath.size() ? " -> " : "");
    }
    std::cout << "\nRouting Cost     : " << std::fixed << std::setprecision(2) << bestCost << "\n";
    std::cout << "Total Delay      : " << bestDelay << " ms\n";
    std::cout << "Composite Score  : " << bestScore << "\n";
    std::cout << "Fitness CSV Saved: 49_network_routing_aco.csv\n";
    std::cout << "============================================================\n";

    return 0;
}
