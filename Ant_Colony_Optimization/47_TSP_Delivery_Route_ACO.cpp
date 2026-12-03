/*
 * Problem 47: Logistics Package Delivery TSP Route using Ant Colony Optimization (ACO)
 *
 * Problem Statement:
 * A logistics company has a central warehouse and 10 customer locations where
 * packages must be delivered. A delivery vehicle must visit every customer
 * exactly once and return to the warehouse.
 *
 * Algorithm: Ant Colony Optimization (Ant System)
 * Outputs: Transition probability selection, pheromone evaporation/deposition,
 *          best delivery route, minimum distance, and CSV plot data.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>
#include <string>

struct Location {
    std::string name;
    double x, y;
};

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Logistics Warehouse + 10 Customer Delivery (TSP)\n";
    std::cout << "Algorithm     : Ant Colony Optimization (ACO)\n";
    std::cout << "=================================================================\n\n";

    std::vector<Location> locs = {
        {"Warehouse", 50.0, 50.0},
        {"Cust_01",   12.0, 75.0}, {"Cust_02", 25.0, 90.0},
        {"Cust_03",   65.0, 88.0}, {"Cust_04", 85.0, 72.0},
        {"Cust_05",   92.0, 45.0}, {"Cust_06", 78.0, 18.0},
        {"Cust_07",   55.0, 10.0}, {"Cust_08", 30.0, 15.0},
        {"Cust_09",   15.0, 32.0}, {"Cust_10",  8.0, 55.0}
    };

    const int N = static_cast<int>(locs.size()); // 11 nodes (0=Warehouse, 1..10=Customers)
    std::vector<std::vector<double>> distMat(N, std::vector<double>(N, 0.0));
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            double dx = locs[i].x - locs[j].x, dy = locs[i].y - locs[j].y;
            distMat[i][j] = std::sqrt(dx * dx + dy * dy);
        }
    }

    const int numAnts = 22;
    const double alpha = 1.0, beta = 3.0, rho = 0.25, Q = 100.0;
    int maxIter = 80;
    std::cout << "Nodes: 11 (Warehouse + 10 Customers) | Ants: " << numAnts << "\n";
    std::cout << "Enter ACO iterations (0 for default 80): ";
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 500) maxIter = inp;

    std::vector<std::vector<double>> tau(N, std::vector<double>(N, 1.0));
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> u01(0.0, 1.0);

    std::vector<int> bestTour;
    double bestDist = 1e18;

    std::ofstream csv("47_tsp_delivery_aco.csv");
    csv << "Iteration,BestDistance,AvgPheromone\n";

    std::cout << "\n--- ACO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        std::vector<std::vector<int>> antTours(numAnts);
        std::vector<double> antDists(numAnts, 0.0);

        for (int a = 0; a < numAnts; ++a) {
            std::vector<bool> visited(N, false);
            std::vector<int> tour;
            int cur = 0; // Start at Warehouse
            visited[cur] = true;
            tour.push_back(cur);

            for (int step = 1; step < N; ++step) {
                std::vector<int> cand;
                std::vector<double> weights;
                double sumW = 0.0;
                for (int nxt = 0; nxt < N; ++nxt) {
                    if (!visited[nxt] && distMat[cur][nxt] > 1e-9) {
                        double eta = 1.0 / distMat[cur][nxt];
                        double w = std::pow(tau[cur][nxt], alpha) * std::pow(eta, beta);
                        cand.push_back(nxt);
                        weights.push_back(w);
                        sumW += w;
                    }
                }
                double r = u01(rng) * sumW;
                double cum = 0.0;
                int chosen = cand.back();
                for (size_t k = 0; k < cand.size(); ++k) {
                    cum += weights[k];
                    if (cum >= r) { chosen = cand[k]; break; }
                }
                antDists[a] += distMat[cur][chosen];
                visited[chosen] = true;
                tour.push_back(chosen);
                cur = chosen;
            }
            antDists[a] += distMat[cur][0]; // Return to Warehouse
            tour.push_back(0);
            antTours[a] = tour;

            if (antDists[a] < bestDist) {
                bestDist = antDists[a];
                bestTour = tour;
            }
        }

        // Evaporation
        for (int i = 0; i < N; ++i)
            for (int j = 0; j < N; ++j)
                tau[i][j] = std::max(0.01, (1.0 - rho) * tau[i][j]);

        // Pheromone deposition
        for (int a = 0; a < numAnts; ++a) {
            double delta = Q / antDists[a];
            for (size_t k = 0; k + 1 < antTours[a].size(); ++k) {
                int u = antTours[a][k], v = antTours[a][k + 1];
                tau[u][v] += delta;
                tau[v][u] += delta;
            }
        }

        double avgTau = 0.0;
        for (int i = 0; i < N; ++i)
            for (int j = i + 1; j < N; ++j) avgTau += tau[i][j];
        avgTau /= (N * (N - 1) / 2.0);

        csv << it << "," << std::fixed << std::setprecision(2) << bestDist
            << "," << std::setprecision(4) << avgTau << "\n";

        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | Best Distance: " << std::fixed << std::setprecision(2) << bestDist
                      << " | Avg Pheromone: " << std::setprecision(3) << avgTau << "\n";
        }
    }
    csv.close();

    std::cout << "\n================ OPTIMAL ACO DELIVERY ROUTE ================\n";
    std::cout << "Best Route          : ";
    for (size_t i = 0; i < bestTour.size(); ++i) {
        std::cout << locs[bestTour[i]].name << (i + 1 < bestTour.size() ? " -> " : "");
    }
    std::cout << "\nMinimum Distance    : " << std::fixed << std::setprecision(2) << bestDist << " units\n";
    std::cout << "Pheromone on Best Edges:\n";
    for (size_t i = 0; i + 1 < bestTour.size(); ++i) {
        int u = bestTour[i], v = bestTour[i + 1];
        std::cout << "  " << locs[u].name << " - " << locs[v].name
                  << " : tau=" << std::setprecision(3) << tau[u][v] << "\n";
    }
    std::cout << "Fitness CSV Saved   : 47_tsp_delivery_aco.csv\n";
    std::cout << "============================================================\n";

    return 0;
}
