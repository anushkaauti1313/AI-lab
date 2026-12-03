/*
 * Problem 48: Ambulance Emergency Route Optimization using ACO
 *
 * Problem Statement:
 * An ambulance service needs to transport patients from a hospital to different
 * emergency locations in a city. The road network consists of several intersections,
 * and each road has a different travelling time.
 * Develop an ACO-based route optimization system to identify the shortest-time
 * path from the hospital to an emergency location.
 */

#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

struct RoadEdge {
    int to;
    double timeMin;
};

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Emergency Ambulance Minimum-Time Routing\n";
    std::cout << "Algorithm     : Ant Colony Optimization (ACO)\n";
    std::cout << "=================================================================\n\n";

    std::vector<std::string> nodes = {
        "City_Hospital",     // 0
        "Signal_North",      // 1
        "Ring_Road_West",    // 2
        "Central_Cross",     // 3
        "Metro_Underpass",   // 4
        "Bridge_Plaza",      // 5
        "Industrial_Gate",   // 6
        "Emergency_Site_G"   // 7
    };
    const int N = static_cast<int>(nodes.size());
    std::vector<std::vector<RoadEdge>> adj(N);
    auto addRoad = [&](int u, int v, double t) {
        adj[u].push_back({v, t});
        adj[v].push_back({u, t});
    };
    addRoad(0, 1, 3.5); addRoad(0, 2, 5.0);
    addRoad(1, 3, 4.0); addRoad(1, 4, 6.5);
    addRoad(2, 3, 2.5); addRoad(2, 5, 4.5);
    addRoad(3, 4, 3.0); addRoad(3, 6, 5.5);
    addRoad(4, 7, 4.0);
    addRoad(5, 6, 3.0); addRoad(5, 7, 6.5);
    addRoad(6, 7, 2.5);

    int start = 0, goal = 7;
    std::cout << "Enter emergency destination node index (1..7, default 7): ";
    int inpGoal = 7;
    if (std::cin >> inpGoal && inpGoal >= 1 && inpGoal < N) goal = inpGoal;

    const int numAnts = 20, maxIter = 50;
    const double alpha = 1.0, beta = 2.5, rho = 0.25, Q = 20.0;

    std::vector<std::vector<double>> tau(N, std::vector<double>(N, 1.0));
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> u01(0.0, 1.0);

    std::vector<int> bestPath;
    double bestTime = 1e18;

    std::ofstream csv("48_ambulance_aco.csv");
    csv << "Iteration,BestTimeMinutes\n";

    std::cout << "\n--- ACO Iterations (" << nodes[start] << " -> " << nodes[goal] << ") ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        std::vector<std::vector<int>> paths;
        std::vector<double> times;

        for (int a = 0; a < numAnts; ++a) {
            std::vector<bool> vis(N, false);
            std::vector<int> path = {start};
            vis[start] = true;
            int cur = start;
            double tSum = 0.0;
            bool reached = false;

            for (int steps = 0; steps < N * 2; ++steps) {
                if (cur == goal) { reached = true; break; }
                std::vector<RoadEdge> cand;
                std::vector<double> weights;
                double sumW = 0.0;
                for (const auto& e : adj[cur]) {
                    if (!vis[e.to]) {
                        double eta = 1.0 / e.timeMin;
                        double w = std::pow(tau[cur][e.to], alpha) * std::pow(eta, beta);
                        cand.push_back(e);
                        weights.push_back(w);
                        sumW += w;
                    }
                }
                if (cand.empty()) break;

                double r = u01(rng) * sumW, cum = 0.0;
                RoadEdge chosen = cand.back();
                for (size_t k = 0; k < cand.size(); ++k) {
                    cum += weights[k];
                    if (cum >= r) { chosen = cand[k]; break; }
                }
                vis[chosen.to] = true;
                path.push_back(chosen.to);
                tSum += chosen.timeMin;
                cur = chosen.to;
                if (cur == goal) { reached = true; break; }
            }

            if (reached) {
                paths.push_back(path);
                times.push_back(tSum);
                if (tSum < bestTime) {
                    bestTime = tSum;
                    bestPath = path;
                }
            }
        }

        for (int i = 0; i < N; ++i)
            for (int j = 0; j < N; ++j)
                tau[i][j] = std::max(0.05, (1.0 - rho) * tau[i][j]);

        for (size_t a = 0; a < paths.size(); ++a) {
            double dep = Q / times[a];
            for (size_t k = 0; k + 1 < paths[a].size(); ++k) {
                int u = paths[a][k], v = paths[a][k + 1];
                tau[u][v] += dep;
                tau[v][u] += dep;
            }
        }

        csv << it << "," << std::fixed << std::setprecision(2) << bestTime << "\n";
        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | Best Travel Time: " << std::fixed << std::setprecision(2)
                      << bestTime << " min (Valid ants: " << paths.size() << "/" << numAnts << ")\n";
        }
    }
    csv.close();

    std::cout << "\n================ OPTIMIZED AMBULANCE ROUTE ================\n";
    std::cout << "Minimum-Time Route : ";
    for (size_t i = 0; i < bestPath.size(); ++i) {
        std::cout << nodes[bestPath[i]] << (i + 1 < bestPath.size() ? " -> " : "");
    }
    std::cout << "\nEstimated Time     : " << std::fixed << std::setprecision(2) << bestTime << " minutes\n";
    std::cout << "Pheromone Summary on Optimal Path:\n";
    for (size_t i = 0; i + 1 < bestPath.size(); ++i) {
        int u = bestPath[i], v = bestPath[i + 1];
        std::cout << "  " << nodes[u] << " -> " << nodes[v]
                  << " : tau=" << std::setprecision(3) << tau[u][v] << "\n";
    }
    std::cout << "Fitness CSV Saved  : 48_ambulance_aco.csv\n";
    std::cout << "===========================================================\n";

    return 0;
}
