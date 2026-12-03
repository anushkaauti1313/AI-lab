/*
 * Problem 54: Municipal Water Distribution Network Design using ACO
 *
 * Problem Statement:
 * A municipality wants to establish a water distribution network connecting a
 * central reservoir to multiple residential areas. Different pipeline connections
 * have different installation costs.
 * Develop an ACO-based optimization system to identify a low-cost connected
 * network connecting all required locations (Minimum Spanning Tree construction).
 */

#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

struct PipeEdge {
    int u, v;
    double cost;
};

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Water Distribution Pipeline Network Design\n";
    std::cout << "Algorithm     : Ant Colony Optimization (Connected Tree ACO)\n";
    std::cout << "=================================================================\n\n";

    std::vector<std::string> nodes = {
        "Central_Reservoir", "Zone_North", "Zone_East", "Zone_South",
        "Zone_West", "Zone_Central", "Zone_Suburb"
    };
    const int N = static_cast<int>(nodes.size());

    std::vector<std::vector<double>> costMat(N, std::vector<double>(N, 1e9));
    auto addPipe = [&](int u, int v, double cost) {
        costMat[u][v] = costMat[v][u] = cost;
    };
    addPipe(0, 1, 14.0); addPipe(0, 2, 18.0); addPipe(0, 4, 16.0); addPipe(0, 5, 12.0);
    addPipe(1, 2, 10.0); addPipe(1, 5, 11.0);
    addPipe(2, 3, 13.0); addPipe(2, 5,  9.0);
    addPipe(3, 4, 15.0); addPipe(3, 5, 12.0); addPipe(3, 6, 11.0);
    addPipe(4, 5,  8.0); addPipe(4, 6, 17.0);
    addPipe(5, 6, 14.0);

    std::cout << "Locations: 7 (Central Reservoir + 6 Residential Zones)\n";
    std::cout << "Enter ACO iterations (0 for default 50): ";
    int maxIter = 50;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 500) maxIter = inp;

    const int numAnts = 20;
    const double alpha = 1.0, beta = 2.5, rho = 0.25, Q = 100.0;
    std::vector<std::vector<double>> tau(N, std::vector<double>(N, 1.0));
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> u01(0.0, 1.0);

    std::vector<PipeEdge> bestTree;
    double bestCost = 1e18;

    std::ofstream csv("54_water_network_aco.csv");
    csv << "Iteration,BestInstallationCost\n";

    std::cout << "\n--- ACO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        std::vector<std::vector<PipeEdge>> antTrees(numAnts);
        std::vector<double> antCosts(numAnts, 0.0);

        for (int a = 0; a < numAnts; ++a) {
            std::vector<bool> connected(N, false);
            connected[0] = true; // Start from Central Reservoir
            int connectedCount = 1;

            while (connectedCount < N) {
                std::vector<PipeEdge> frontier;
                std::vector<double> wts;
                double sumW = 0.0;
                for (int u = 0; u < N; ++u) {
                    if (!connected[u]) continue;
                    for (int v = 0; v < N; ++v) {
                        if (!connected[v] && costMat[u][v] < 1e8) {
                            double w = std::pow(tau[u][v], alpha) * std::pow(1.0 / costMat[u][v], beta);
                            frontier.push_back({u, v, costMat[u][v]});
                            wts.push_back(w);
                            sumW += w;
                        }
                    }
                }
                double r = u01(rng) * sumW, cum = 0.0;
                PipeEdge chosen = frontier.back();
                for (size_t k = 0; k < frontier.size(); ++k) {
                    cum += wts[k];
                    if (cum >= r) { chosen = frontier[k]; break; }
                }
                connected[chosen.v] = true;
                ++connectedCount;
                antTrees[a].push_back(chosen);
                antCosts[a] += chosen.cost;
            }
            if (antCosts[a] < bestCost) {
                bestCost = antCosts[a];
                bestTree = antTrees[a];
            }
        }

        for (int i = 0; i < N; ++i)
            for (int j = 0; j < N; ++j)
                tau[i][j] = std::max(0.05, (1.0 - rho) * tau[i][j]);

        for (int a = 0; a < numAnts; ++a) {
            double dep = Q / antCosts[a];
            for (const auto& e : antTrees[a]) {
                tau[e.u][e.v] += dep;
                tau[e.v][e.u] += dep;
            }
        }

        csv << it << "," << std::fixed << std::setprecision(2) << bestCost << "\n";
        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | Best Pipeline Network Cost: $" << std::fixed << std::setprecision(2)
                      << bestCost << "k\n";
        }
    }
    csv.close();

    std::cout << "\n================ OPTIMIZED PIPELINE NETWORK ================\n";
    for (const auto& e : bestTree) {
        std::cout << "  " << std::setw(18) << std::left << nodes[e.u]
                  << " <---> " << std::setw(14) << nodes[e.v]
                  << " | Cost: $" << std::fixed << std::setprecision(2) << e.cost << "k\n";
    }
    std::cout << "Total Installation Cost : $" << bestCost << "k\n";
    std::cout << "Connections Built       : " << bestTree.size() << " (connects all " << N << " nodes)\n";
    std::cout << "Fitness CSV Saved       : 54_water_network_aco.csv\n";
    std::cout << "============================================================\n";

    return 0;
}
