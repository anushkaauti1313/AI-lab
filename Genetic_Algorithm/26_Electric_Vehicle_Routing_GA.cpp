/*
 * Problem 26: Electric Vehicle Fleet Routing using Genetic Algorithm
 *
 * Problem Statement:
 * A delivery company operates 10 electric vehicles to deliver packages to 30
 * customers. Each vehicle has a limited battery capacity, and the delivery
 * locations have different energy requirements.
 * Develop a Genetic Algorithm to minimize total energy consumption while
 * satisfying vehicle capacity and battery constraints.
 *
 * Representation: Permutation of 30 customers split greedily into feasible EV routes
 * respecting package capacity and battery capacity (each EV starts/returns to depot).
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <numeric>
#include <random>
#include <iomanip>
#include <fstream>

struct Customer {
    int id;
    double x, y;
    double packageDemand;
    double extraDeliveryEnergy;
};

struct EVEval {
    double totalEnergy;
    int vehiclesUsed;
    int violations;
    std::vector<std::vector<int>> routes;
};

static double euclid(double x1, double y1, double x2, double y2) {
    double dx = x1 - x2, dy = y1 - y2;
    return std::sqrt(dx * dx + dy * dy);
}

static EVEval decodeRoutes(const std::vector<int>& perm,
                           const std::vector<Customer>& custs,
                           int maxVehicles,
                           double maxBattery,
                           double maxPayload) {
    // Depot is (50, 50), energy rate = 0.8 kWh per distance unit
    const double depotX = 50.0, depotY = 50.0;
    const double kWhPerUnit = 0.8;

    EVEval res;
    res.totalEnergy = 0.0;
    res.violations = 0;

    std::vector<int> curRoute;
    double curLoad = 0.0;
    double curEnergy = 0.0;
    double lastX = depotX, lastY = depotY;

    for (int cid : perm) {
        const Customer& c = custs[cid];
        double legEnergy = euclid(lastX, lastY, c.x, c.y) * kWhPerUnit + c.extraDeliveryEnergy;
        double returnEnergy = euclid(c.x, c.y, depotX, depotY) * kWhPerUnit;

        bool fitsLoad = (curLoad + c.packageDemand <= maxPayload);
        bool fitsBattery = (curEnergy + legEnergy + returnEnergy <= maxBattery);

        if (!curRoute.empty() && (!fitsLoad || !fitsBattery)) {
            res.totalEnergy += curEnergy + euclid(lastX, lastY, depotX, depotY) * kWhPerUnit;
            res.routes.push_back(curRoute);
            curRoute.clear();
            curLoad = 0.0;
            curEnergy = 0.0;
            lastX = depotX;
            lastY = depotY;
            legEnergy = euclid(lastX, lastY, c.x, c.y) * kWhPerUnit + c.extraDeliveryEnergy;
        }

        curRoute.push_back(cid);
        curLoad += c.packageDemand;
        curEnergy += legEnergy;
        lastX = c.x;
        lastY = c.y;
    }

    if (!curRoute.empty()) {
        res.totalEnergy += curEnergy + euclid(lastX, lastY, depotX, depotY) * kWhPerUnit;
        res.routes.push_back(curRoute);
    }

    res.vehiclesUsed = static_cast<int>(res.routes.size());
    if (res.vehiclesUsed > maxVehicles) {
        res.violations = res.vehiclesUsed - maxVehicles;
    }
    return res;
}

static std::vector<int> orderCrossover(const std::vector<int>& p1,
                                       const std::vector<int>& p2,
                                       std::mt19937& rng) {
    int n = static_cast<int>(p1.size());
    std::uniform_int_distribution<int> d(0, n - 1);
    int a = d(rng), b = d(rng);
    if (a > b) std::swap(a, b);

    std::vector<int> child(n, -1);
    std::vector<bool> used(n, false);
    for (int i = a; i <= b; ++i) {
        child[i] = p1[i];
        used[p1[i]] = true;
    }
    int pos = (b + 1) % n;
    for (int i = 0; i < n; ++i) {
        int val = p2[(b + 1 + i) % n];
        if (!used[val]) {
            child[pos] = val;
            used[val] = true;
            pos = (pos + 1) % n;
        }
    }
    return child;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Electric Vehicle Fleet Delivery Optimization\n";
    std::cout << "Algorithm     : Genetic Algorithm (Giant-Tour Split Encoding)\n";
    std::cout << "=================================================================\n\n";

    const int NUM_VEHICLES = 10;
    const int NUM_CUSTOMERS = 30;
    const double MAX_BATTERY = 180.0; // kWh per EV
    const double MAX_PAYLOAD = 100.0; // kg per EV

    // Deterministic synthetic 30-customer coordinates, demands, and delivery energies
    std::mt19937 dataRng(2026);
    std::uniform_real_distribution<double> coordDist(5.0, 95.0);
    std::uniform_real_distribution<double> demandDist(10.0, 28.0);
    std::uniform_real_distribution<double> extraEDist(2.0, 8.0);

    std::vector<Customer> customers(NUM_CUSTOMERS);
    for (int i = 0; i < NUM_CUSTOMERS; ++i) {
        customers[i] = {i, coordDist(dataRng), coordDist(dataRng), demandDist(dataRng), extraEDist(dataRng)};
    }

    std::cout << "Fleet: " << NUM_VEHICLES << " EVs (Battery=" << MAX_BATTERY
              << " kWh, Payload=" << MAX_PAYLOAD << " kg) | Customers: " << NUM_CUSTOMERS << "\n";
    std::cout << "Enter generations (0 for default 100): ";
    int generations = 100;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 1000) generations = inp;

    const int popSize = 60;
    std::mt19937 rng(55);
    std::vector<std::vector<int>> pop(popSize);
    std::vector<int> base(NUM_CUSTOMERS);
    std::iota(base.begin(), base.end(), 0);
    for (int i = 0; i < popSize; ++i) {
        pop[i] = base;
        std::shuffle(pop[i].begin(), pop[i].end(), rng);
    }

    EVEval initialEval = decodeRoutes(pop[0], customers, NUM_VEHICLES, MAX_BATTERY, MAX_PAYLOAD);
    std::vector<int> bestChrom = pop[0];
    EVEval bestEval = initialEval;
    auto objective = [](const EVEval& e) { return e.totalEnergy + e.violations * 500.0; };
    double bestObj = objective(bestEval);

    std::ofstream csv("26_ev_routing_ga.csv");
    csv << "Generation,BestEnergy_kWh,VehiclesUsed,Violations\n";

    std::uniform_real_distribution<double> prob(0.0, 1.0);
    std::uniform_int_distribution<int> pDist(0, popSize - 1);
    std::uniform_int_distribution<int> cDist(0, NUM_CUSTOMERS - 1);

    std::cout << "\n--- Generation Progress ---\n";
    for (int gen = 1; gen <= generations; ++gen) {
        std::vector<double> objs(popSize);
        for (int i = 0; i < popSize; ++i) {
            EVEval ev = decodeRoutes(pop[i], customers, NUM_VEHICLES, MAX_BATTERY, MAX_PAYLOAD);
            objs[i] = objective(ev);
            if (objs[i] < bestObj) {
                bestObj = objs[i];
                bestEval = ev;
                bestChrom = pop[i];
            }
        }
        csv << gen << "," << std::fixed << std::setprecision(2) << bestEval.totalEnergy
            << "," << bestEval.vehiclesUsed << "," << bestEval.violations << "\n";

        if (gen == 1 || gen % 20 == 0 || gen == generations) {
            std::cout << "  Gen " << std::setw(3) << gen
                      << " | Best Energy: " << std::fixed << std::setprecision(2) << bestEval.totalEnergy
                      << " kWh | EVs Used: " << bestEval.vehiclesUsed << "/" << NUM_VEHICLES << "\n";
        }

        auto selectParent = [&]() -> const std::vector<int>& {
            int b = pDist(rng);
            for (int k = 0; k < 3; ++k) {
                int c = pDist(rng);
                if (objs[c] < objs[b]) b = c;
            }
            return pop[b];
        };

        std::vector<std::vector<int>> nextPop;
        nextPop.push_back(bestChrom);
        while (static_cast<int>(nextPop.size()) < popSize) {
            auto child = (prob(rng) < 0.85) ? orderCrossover(selectParent(), selectParent(), rng) : selectParent();
            if (prob(rng) < 0.25) {
                std::swap(child[cDist(rng)], child[cDist(rng)]);
            }
            nextPop.push_back(child);
        }
        pop = nextPop;
    }
    csv.close();

    std::cout << "\n================ OPTIMIZED EV FLEET ROUTES ================\n";
    for (size_t v = 0; v < bestEval.routes.size(); ++v) {
        std::cout << "  EV_" << (v + 1) << ": Depot -> ";
        for (int cid : bestEval.routes[v]) std::cout << "C" << (cid + 1) << " -> ";
        std::cout << "Depot\n";
    }
    std::cout << "Initial Total Energy : " << std::fixed << std::setprecision(2) << initialEval.totalEnergy << " kWh\n";
    std::cout << "Optimized Energy     : " << bestEval.totalEnergy << " kWh\n";
    std::cout << "Vehicles Used        : " << bestEval.vehiclesUsed << " / " << NUM_VEHICLES << "\n";
    std::cout << "Fitness CSV Saved    : 26_ev_routing_ga.csv\n";
    std::cout << "===========================================================\n";

    return 0;
}
