/*
 * Problem 31: Communication Network Routing Optimization using Genetic Algorithm
 *
 * Problem Statement:
 * A communication network consists of 10 routers interconnected through multiple
 * links. Each link has a different transmission cost, and the objective is to
 * identify a low-cost valid connected path between a source and destination.
 *
 * Representation: Priority-key chromosome of length 10 (each router gets a priority
 * weight; valid simple path from source to destination is decoded along connected links).
 */

#include <iostream>
#include <vector>
#include <string>
#include <limits>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

struct Link {
    int to;
    double cost;
};

struct PathEval {
    bool valid;
    double totalCost;
    std::vector<int> path;
};

static PathEval decodeValidPath(const std::vector<double>& priorities,
                                int src, int dst,
                                const std::vector<std::vector<Link>>& adj) {
    int n = static_cast<int>(adj.size());
    std::vector<bool> visited(n, false);
    std::vector<int> path;
    int cur = src;
    visited[cur] = true;
    path.push_back(cur);
    double cost = 0.0;

    while (cur != dst) {
        int bestNext = -1;
        double bestScore = -1e18;
        double bestEdgeCost = 0.0;

        for (const auto& lk : adj[cur]) {
            if (visited[lk.to]) continue;
            if (lk.to == dst) {
                // Direct destination link gets strong boost if priority allows
                double score = priorities[lk.to] + 5.0 - 0.05 * lk.cost;
                if (score > bestScore) {
                    bestScore = score;
                    bestNext = lk.to;
                    bestEdgeCost = lk.cost;
                }
            } else {
                double score = priorities[lk.to] - 0.02 * lk.cost;
                if (score > bestScore) {
                    bestScore = score;
                    bestNext = lk.to;
                    bestEdgeCost = lk.cost;
                }
            }
        }
        if (bestNext == -1) {
            return {false, 1e9, path};
        }
        visited[bestNext] = true;
        path.push_back(bestNext);
        cost += bestEdgeCost;
        cur = bestNext;
    }
    return {true, cost, path};
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : 10-Router Communication Network Routing\n";
    std::cout << "Algorithm     : Genetic Algorithm (Priority-Based Path Encoding)\n";
    std::cout << "=================================================================\n\n";

    const int N = 10;
    std::vector<std::vector<Link>> adj(N);
    auto addLink = [&](int u, int v, double c) {
        adj[u].push_back({v, c});
        adj[v].push_back({u, c});
    };
    addLink(0, 1, 4.0); addLink(0, 2, 6.0); addLink(0, 3, 9.0);
    addLink(1, 3, 5.0); addLink(1, 4, 7.0);
    addLink(2, 3, 3.0); addLink(2, 5, 8.0);
    addLink(3, 4, 2.0); addLink(3, 6, 6.0);
    addLink(4, 6, 4.0); addLink(4, 7, 5.0);
    addLink(5, 6, 3.0); addLink(5, 8, 7.0);
    addLink(6, 7, 2.0); addLink(6, 8, 4.0);
    addLink(7, 9, 5.0); addLink(8, 9, 3.0);
    addLink(7, 8, 2.5);

    int src = 0, dst = 9;
    std::cout << "Routers: R0..R9 | Enter source (0..9, default 0) and destination (0..9, default 9): ";
    int uSrc = 0, uDst = 9;
    if (std::cin >> uSrc >> uDst && uSrc >= 0 && uSrc < N && uDst >= 0 && uDst < N && uSrc != uDst) {
        src = uSrc;
        dst = uDst;
    }

    const int popSize = 60;
    const int generations = 80;
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> prioDist(0.0, 10.0);
    std::uniform_real_distribution<double> prob(0.0, 1.0);
    std::normal_distribution<double> mutNoise(0.0, 1.5);
    std::uniform_int_distribution<int> pDist(0, popSize - 1);

    std::vector<std::vector<double>> pop(popSize, std::vector<double>(N));
    for (int i = 0; i < popSize; ++i) {
        for (int j = 0; j < N; ++j) pop[i][j] = prioDist(rng);
    }

    std::vector<double> bestChrom = pop[0];
    PathEval bestEval = decodeValidPath(bestChrom, src, dst, adj);

    std::ofstream csv("31_network_routing_ga.csv");
    csv << "Generation,BestCost\n";

    std::cout << "\n--- Generation Progress (R" << src << " -> R" << dst << ") ---\n";
    for (int gen = 1; gen <= generations; ++gen) {
        std::vector<PathEval> evals(popSize);
        for (int i = 0; i < popSize; ++i) {
            evals[i] = decodeValidPath(pop[i], src, dst, adj);
            if (evals[i].totalCost < bestEval.totalCost) {
                bestEval = evals[i];
                bestChrom = pop[i];
            }
        }
        csv << gen << "," << std::fixed << std::setprecision(2) << bestEval.totalCost << "\n";
        if (gen == 1 || gen % 10 == 0 || gen == generations) {
            std::cout << "  Gen " << std::setw(3) << gen
                      << " | Best Path Cost: " << (bestEval.valid ? std::to_string(bestEval.totalCost) : "INF") << "\n";
        }

        auto selectParent = [&]() -> const std::vector<double>& {
            int b = pDist(rng);
            for (int k = 0; k < 3; ++k) {
                int c = pDist(rng);
                if (evals[c].totalCost < evals[b].totalCost) b = c;
            }
            return pop[b];
        };

        std::vector<std::vector<double>> nextPop;
        nextPop.push_back(bestChrom);
        while (static_cast<int>(nextPop.size()) < popSize) {
            const auto& p1 = selectParent();
            const auto& p2 = selectParent();
            std::vector<double> child(N);
            for (int j = 0; j < N; ++j) {
                child[j] = (prob(rng) < 0.5) ? p1[j] : p2[j];
                if (prob(rng) < 0.2) {
                    child[j] = std::max(0.0, std::min(15.0, child[j] + mutNoise(rng)));
                }
            }
            nextPop.push_back(child);
        }
        pop = nextPop;
    }
    csv.close();

    std::cout << "\n================ OPTIMIZED NETWORK ROUTE ================\n";
    if (bestEval.valid) {
        std::cout << "Optimal Path       : ";
        for (size_t i = 0; i < bestEval.path.size(); ++i) {
            std::cout << "R" << bestEval.path[i] << (i + 1 < bestEval.path.size() ? " -> " : "");
        }
        std::cout << "\nTotal Routing Cost : " << std::fixed << std::setprecision(2) << bestEval.totalCost << "\n";
    } else {
        std::cout << "No valid connected path found.\n";
    }
    std::cout << "Fitness CSV Saved  : 31_network_routing_ga.csv\n";
    std::cout << "=========================================================\n";

    return 0;
}
