/*
 * Problem 23: Logistics Package Delivery TSP Route using Genetic Algorithm
 *
 * Problem Statement:
 * A logistics company has to deliver packages to 10 different customer locations
 * from a central warehouse. The delivery vehicle must visit every customer exactly
 * once and return to the warehouse. The objective is to minimize total travelling distance.
 *
 * Requirements:
 * - Permutation chromosome of 10 customer locations.
 * - Initial population of random routes.
 * - Fitness based on total travelling distance.
 * - Tournament selection, Order Crossover (OX), Swap Mutation.
 * - Display best route and minimum distance.
 * - Export generation fitness data to CSV for Excel plotting.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <numeric>
#include <random>
#include <iomanip>
#include <fstream>
#include <string>

struct Point {
    std::string name;
    double x, y;
};

static double dist(const Point& a, const Point& b) {
    double dx = a.x - b.x;
    double dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

static double routeDistance(const std::vector<int>& route, const std::vector<Point>& pts) {
    // Warehouse is index 0; route contains permutation of customers 1..10
    double total = dist(pts[0], pts[route.front()]);
    for (size_t i = 0; i + 1 < route.size(); ++i) {
        total += dist(pts[route[i]], pts[route[i + 1]]);
    }
    total += dist(pts[route.back()], pts[0]);
    return total;
}

static std::vector<int> orderCrossover(const std::vector<int>& p1,
                                       const std::vector<int>& p2,
                                       std::mt19937& rng) {
    int n = static_cast<int>(p1.size());
    std::uniform_int_distribution<int> dis(0, n - 1);
    int a = dis(rng), b = dis(rng);
    if (a > b) std::swap(a, b);

    std::vector<int> child(n, -1);
    std::vector<bool> used(n + 1, false);
    for (int i = a; i <= b; ++i) {
        child[i] = p1[i];
        used[p1[i]] = true;
    }
    int idx = (b + 1) % n;
    for (int i = 0; i < n; ++i) {
        int gene = p2[(b + 1 + i) % n];
        if (!used[gene]) {
            child[idx] = gene;
            used[gene] = true;
            idx = (idx + 1) % n;
        }
    }
    return child;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Logistics 10-Customer Delivery Route (TSP)\n";
    std::cout << "Algorithm     : Genetic Algorithm (Order Crossover + Swap Mutation)\n";
    std::cout << "=================================================================\n\n";

    std::vector<Point> points = {
        {"Warehouse", 50.0, 50.0},
        {"Cust_01",   12.0, 75.0},
        {"Cust_02",   25.0, 90.0},
        {"Cust_03",   65.0, 88.0},
        {"Cust_04",   85.0, 72.0},
        {"Cust_05",   92.0, 45.0},
        {"Cust_06",   78.0, 18.0},
        {"Cust_07",   55.0, 10.0},
        {"Cust_08",   30.0, 15.0},
        {"Cust_09",   15.0, 32.0},
        {"Cust_10",    8.0, 55.0}
    };

    const int popSize = 80;
    const int generations = 120;
    const double crossoverRate = 0.85;
    const double mutationRate = 0.15;

    std::cout << "Configuration: PopSize=" << popSize << ", Generations=" << generations
              << ", CrossoverRate=" << crossoverRate << ", MutationRate=" << mutationRate << "\n";
    std::cout << "Enter custom generations (or 0 to use default 120): ";
    int userGen = 0;
    if (std::cin >> userGen && userGen > 0 && userGen <= 1000) {
        // Optional override respected via local variable
    } else {
        userGen = generations;
    }

    std::mt19937 rng(42);
    std::vector<std::vector<int>> population(popSize);
    std::vector<int> base(10);
    std::iota(base.begin(), base.end(), 1);

    for (int i = 0; i < popSize; ++i) {
        population[i] = base;
        std::shuffle(population[i].begin(), population[i].end(), rng);
    }

    std::ofstream csv("23_tsp_ga_fitness.csv");
    csv << "Generation,BestDistance,BestFitness\n";

    std::vector<int> globalBestRoute = population[0];
    double globalBestDist = routeDistance(globalBestRoute, points);

    std::cout << "\nInitial Best Distance: " << std::fixed << std::setprecision(2) << globalBestDist << "\n\n";
    std::cout << "--- Generation Progress ---\n";

    std::uniform_real_distribution<double> prob(0.0, 1.0);
    std::uniform_int_distribution<int> popDist(0, popSize - 1);
    std::uniform_int_distribution<int> geneDist(0, 9);

    for (int gen = 1; gen <= userGen; ++gen) {
        std::vector<double> dists(popSize);
        std::vector<double> fitness(popSize);
        for (int i = 0; i < popSize; ++i) {
            dists[i] = routeDistance(population[i], points);
            fitness[i] = 1000.0 / (1.0 + dists[i]);
            if (dists[i] < globalBestDist) {
                globalBestDist = dists[i];
                globalBestRoute = population[i];
            }
        }

        csv << gen << "," << std::fixed << std::setprecision(2) << globalBestDist
            << "," << std::setprecision(4) << (1000.0 / (1.0 + globalBestDist)) << "\n";

        if (gen == 1 || gen % 20 == 0 || gen == userGen) {
            std::cout << "  Gen " << std::setw(3) << gen
                      << " | Best Distance: " << std::fixed << std::setprecision(2) << globalBestDist
                      << " | Fitness: " << std::setprecision(4) << (1000.0 / (1.0 + globalBestDist)) << "\n";
        }

        auto tournamentSelect = [&]() -> const std::vector<int>& {
            int bestIdx = popDist(rng);
            for (int k = 0; k < 3; ++k) {
                int cand = popDist(rng);
                if (fitness[cand] > fitness[bestIdx]) bestIdx = cand;
            }
            return population[bestIdx];
        };

        std::vector<std::vector<int>> nextPop;
        nextPop.reserve(popSize);
        nextPop.push_back(globalBestRoute); // Elitism

        while (static_cast<int>(nextPop.size()) < popSize) {
            const auto& p1 = tournamentSelect();
            const auto& p2 = tournamentSelect();
            std::vector<int> child = (prob(rng) < crossoverRate) ? orderCrossover(p1, p2, rng) : p1;
            if (prob(rng) < mutationRate) {
                int i = geneDist(rng), j = geneDist(rng);
                std::swap(child[i], child[j]);
            }
            nextPop.push_back(child);
        }
        population = nextPop;
    }
    csv.close();

    std::cout << "\n================ FINAL RESULT ================\n";
    std::cout << "Best Delivery Route : Warehouse";
    for (int id : globalBestRoute) {
        std::cout << " -> " << points[id].name;
    }
    std::cout << " -> Warehouse\n";
    std::cout << "Minimum Distance    : " << std::fixed << std::setprecision(2) << globalBestDist << " units\n";
    std::cout << "Best Fitness        : " << std::setprecision(4) << (1000.0 / (1.0 + globalBestDist)) << "\n";
    std::cout << "Fitness Plot CSV    : 23_tsp_ga_fitness.csv\n";
    std::cout << "==============================================\n";

    return 0;
}
