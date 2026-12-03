/*
 * Problem 53: Electric Vehicle Route Planning with Charging Stations using ACO
 *
 * Problem Statement:
 * An electric vehicle must travel from its starting location to a destination
 * through a city with multiple charging stations. The vehicle has limited battery
 * capacity, and each charging station is located at a different distance.
 * Develop an ACO-based route planning system to minimize travelling distance
 * while ensuring sufficient battery availability.
 */

#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

struct EVEdge {
    int to;
    double distKm;
    double energyKWh;
};

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Electric Vehicle Routing with Charging Stations\n";
    std::cout << "Algorithm     : Ant Colony Optimization (ACO)\n";
    std::cout << "=================================================================\n\n";

    std::vector<std::string> nodes = {
        "Origin_Home",       // 0
        "Hub_A",             // 1
        "ChargeStation_1",   // 2 (Charging)
        "Junction_B",        // 3
        "ChargeStation_2",   // 4 (Charging)
        "Highway_C",         // 5
        "ChargeStation_3",   // 6 (Charging)
        "Destination_Office" // 7
    };
    const int N = static_cast<int>(nodes.size());
    std::vector<bool> isCharger = {false, false, true, false, true, false, true, false};

    std::vector<std::vector<EVEdge>> adj(N);
    auto addRoad = [&](int u, int v, double d) {
        double e = d * 0.25; // 0.25 kWh per km
        adj[u].push_back({v, d, e});
        adj[v].push_back({u, d, e});
    };
    addRoad(0, 1, 25.0);
    addRoad(0, 2, 30.0);
    addRoad(1, 3, 28.0);
    addRoad(1, 4, 35.0);
    addRoad(2, 3, 22.0);
    addRoad(2, 4, 40.0);
    addRoad(3, 5, 32.0);
    addRoad(3, 6, 36.0);
    addRoad(4, 5, 25.0);
    addRoad(4, 6, 30.0);
    addRoad(5, 7, 38.0);
    addRoad(6, 7, 26.0);

    double batteryCap = 22.0; // kWh (~88 km max range without recharge)
    std::cout << "Total Direct Distance > Single Charge Range! Battery Capacity = " << batteryCap << " kWh\n";
    std::cout << "Enter custom battery capacity in kWh (15..50, or 0 for default 22): ";
    double inpCap = 0.0;
    if (std::cin >> inpCap && inpCap >= 15.0 && inpCap <= 50.0) batteryCap = inpCap;

    const int start = 0, goal = 7;
    const int numAnts = 25, maxIter = 50;
    const double alpha = 1.0, beta = 2.5, rho = 0.25, Q = 100.0;

    std::vector<std::vector<double>> tau(N, std::vector<double>(N, 1.0));
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> u01(0.0, 1.0);

    std::vector<int> bestRoute;
    double bestDist = 1e18;
    int bestCharges = 0;

    std::ofstream csv("53_ev_routing_aco.csv");
    csv << "Iteration,BestFeasibleDistKm,ValidAnts\n";

    std::cout << "\n--- ACO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        std::vector<std::vector<int>> validRoutes;
        std::vector<double> validDists;

        for (int a = 0; a < numAnts; ++a) {
            std::vector<bool> vis(N, false);
            std::vector<int> route = {start};
            vis[start] = true;
            int cur = start;
            double remBat = batteryCap;
            double dSum = 0.0;
            int charges = 0;
            bool ok = false;

            for (int step = 0; step < N * 2; ++step) {
                if (cur == goal) { ok = true; break; }
                std::vector<EVEdge> cand;
                std::vector<double> wts;
                double sumW = 0.0;
                for (const auto& e : adj[cur]) {
                    if (!vis[e.to] && e.energyKWh <= remBat) {
                        double chargerBonus = isCharger[e.to] ? 1.25 : 1.0;
                        double eta = chargerBonus / e.distKm;
                        double w = std::pow(tau[cur][e.to], alpha) * std::pow(eta, beta);
                        cand.push_back(e);
                        wts.push_back(w);
                        sumW += w;
                    }
                }
                if (cand.empty()) break;

                double r = u01(rng) * sumW, cum = 0.0;
                EVEdge chosen = cand.back();
                for (size_t k = 0; k < cand.size(); ++k) {
                    cum += wts[k];
                    if (cum >= r) { chosen = cand[k]; break; }
                }

                remBat -= chosen.energyKWh;
                dSum += chosen.distKm;
                vis[chosen.to] = true;
                route.push_back(chosen.to);
                cur = chosen.to;

                if (isCharger[cur]) {
                    remBat = batteryCap;
                    ++charges;
                }
                if (cur == goal) { ok = true; break; }
            }

            if (ok) {
                validRoutes.push_back(route);
                validDists.push_back(dSum);
                if (dSum < bestDist) {
                    bestDist = dSum;
                    bestRoute = route;
                    bestCharges = charges;
                }
            }
        }

        for (int i = 0; i < N; ++i)
            for (int j = 0; j < N; ++j)
                tau[i][j] = std::max(0.05, (1.0 - rho) * tau[i][j]);

        for (size_t a = 0; a < validRoutes.size(); ++a) {
            double dep = Q / validDists[a];
            for (size_t k = 0; k + 1 < validRoutes[a].size(); ++k) {
                int u = validRoutes[a][k], v = validRoutes[a][k + 1];
                tau[u][v] += dep;
                tau[v][u] += dep;
            }
        }

        csv << it << "," << std::fixed << std::setprecision(2) << (bestDist < 1e17 ? bestDist : 0.0)
            << "," << validRoutes.size() << "\n";
        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | Best Feasible Distance: "
                      << (bestDist < 1e17 ? std::to_string(bestDist) : "NONE")
                      << " km | Feasible Ants: " << validRoutes.size() << "/" << numAnts << "\n";
        }
    }
    csv.close();

    std::cout << "\n================ OPTIMIZED EV ROUTE ================\n";
    if (!bestRoute.empty()) {
        std::cout << "Feasible Route : ";
        for (size_t i = 0; i < bestRoute.size(); ++i) {
            std::cout << nodes[bestRoute[i]] << (isCharger[bestRoute[i]] ? "[CHARGE]" : "")
                      << (i + 1 < bestRoute.size() ? " -> " : "");
        }
        std::cout << "\nTotal Distance : " << std::fixed << std::setprecision(2) << bestDist << " km\n";
        std::cout << "Charging Stops : " << bestCharges << "\n";
    } else {
        std::cout << "No battery-feasible route found for capacity " << batteryCap << " kWh.\n";
    }
    std::cout << "Fitness CSV    : 53_ev_routing_aco.csv\n";
    std::cout << "====================================================\n";

    return 0;
}
