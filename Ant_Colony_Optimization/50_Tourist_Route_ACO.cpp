/*
 * Problem 50: Tourist Route Recommendation System using ACO
 *
 * Problem Statement:
 * A tourist wants to visit eight tourist attractions in a city, starting and
 * ending at the hotel. The distances between tourist locations are different.
 * Develop an ACO-based tourist route recommendation system to minimize total
 * travelling distance.
 */

#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

struct Spot {
    std::string name;
    double x, y;
};

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : 8-Attraction Tourist Itinerary Optimizer\n";
    std::cout << "Algorithm     : Ant Colony Optimization (ACO)\n";
    std::cout << "=================================================================\n\n";

    std::vector<Spot> spots = {
        {"Hotel",            50.0, 50.0},
        {"City_Museum",      20.0, 80.0},
        {"Royal_Palace",     45.0, 90.0},
        {"Botanical_Garden", 82.0, 78.0},
        {"Science_Center",   88.0, 40.0},
        {"Lakeside_Pier",    70.0, 15.0},
        {"Heritage_Fort",    35.0, 12.0},
        {"Art_District",     15.0, 35.0},
        {"Skyline_Tower",    30.0, 60.0}
    };
    const int N = static_cast<int>(spots.size()); // Hotel + 8 attractions = 9 nodes

    std::vector<std::vector<double>> dist(N, std::vector<double>(N, 0.0));
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) {
            double dx = spots[i].x - spots[j].x, dy = spots[i].y - spots[j].y;
            dist[i][j] = std::sqrt(dx * dx + dy * dy);
        }

    int maxIter = 60;
    std::cout << "Starting Point: Hotel | Attractions to Visit: 8\n";
    std::cout << "Enter ACO iterations (0 for default 60): ";
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 500) maxIter = inp;

    const int numAnts = 20;
    const double alpha = 1.0, beta = 3.0, rho = 0.25, Q = 100.0;
    std::vector<std::vector<double>> tau(N, std::vector<double>(N, 1.0));
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> u01(0.0, 1.0);

    std::vector<int> bestTour;
    double bestLen = 1e18;

    std::ofstream csv("50_tourist_route_aco.csv");
    csv << "Iteration,BestItineraryDistance\n";

    std::cout << "\n--- ACO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        std::vector<std::vector<int>> tours(numAnts);
        std::vector<double> lens(numAnts, 0.0);

        for (int a = 0; a < numAnts; ++a) {
            std::vector<bool> vis(N, false);
            int cur = 0;
            vis[0] = true;
            tours[a].push_back(0);

            for (int step = 1; step < N; ++step) {
                std::vector<int> cand;
                std::vector<double> wts;
                double sumW = 0.0;
                for (int nxt = 0; nxt < N; ++nxt) {
                    if (!vis[nxt]) {
                        double w = std::pow(tau[cur][nxt], alpha) * std::pow(1.0 / dist[cur][nxt], beta);
                        cand.push_back(nxt);
                        wts.push_back(w);
                        sumW += w;
                    }
                }
                double r = u01(rng) * sumW, cum = 0.0;
                int chosen = cand.back();
                for (size_t k = 0; k < cand.size(); ++k) {
                    cum += wts[k];
                    if (cum >= r) { chosen = cand[k]; break; }
                }
                lens[a] += dist[cur][chosen];
                vis[chosen] = true;
                tours[a].push_back(chosen);
                cur = chosen;
            }
            lens[a] += dist[cur][0];
            tours[a].push_back(0);

            if (lens[a] < bestLen) {
                bestLen = lens[a];
                bestTour = tours[a];
            }
        }

        for (int i = 0; i < N; ++i)
            for (int j = 0; j < N; ++j)
                tau[i][j] = std::max(0.01, (1.0 - rho) * tau[i][j]);

        for (int a = 0; a < numAnts; ++a) {
            double dep = Q / lens[a];
            for (size_t k = 0; k + 1 < tours[a].size(); ++k) {
                int u = tours[a][k], v = tours[a][k + 1];
                tau[u][v] += dep;
                tau[v][u] += dep;
            }
        }

        csv << it << "," << std::fixed << std::setprecision(2) << bestLen << "\n";
        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | Shortest Distance: " << std::fixed << std::setprecision(2) << bestLen << " km\n";
        }
    }
    csv.close();

    std::cout << "\n================ OPTIMIZED TOURIST ITINERARY ================\n";
    for (size_t i = 0; i < bestTour.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << spots[bestTour[i]].name
                  << (i + 1 < bestTour.size() ? " (leg " + std::to_string(static_cast<int>(std::round(dist[bestTour[i]][bestTour[i + 1]]))) + " km)" : " (Return)") << "\n";
    }
    std::cout << "Total Travelling Distance : " << std::fixed << std::setprecision(2) << bestLen << " km\n";
    std::cout << "Fitness CSV Saved         : 50_tourist_route_aco.csv\n";
    std::cout << "=============================================================\n";

    return 0;
}
