/*
 * Problem 36: Electric Vehicle Fleet Delivery Optimization using PSO
 *
 * Problem Statement:
 * A logistics company operates 10 electric vehicles to deliver packages to 30
 * customers. Each vehicle has a limited battery capacity, and different routes
 * consume different amounts of energy. Minimize total energy consumption.
 *
 * Encoding: Random-key PSO vector of length 30 (sorting keys yields customer
 * visit permutation, split into feasible EV routes obeying battery & payload limits).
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
    double demand;
    double serviceEnergy;
};

struct FleetResult {
    double totalEnergy;
    int vehiclesUsed;
    double penalizedFitness;
    std::vector<std::vector<int>> routes;
};

static double euclid(double x1, double y1, double x2, double y2) {
    double dx = x1 - x2, dy = y1 - y2;
    return std::sqrt(dx * dx + dy * dy);
}

static FleetResult evaluateParticle(const std::vector<double>& keys,
                                    const std::vector<Customer>& custs,
                                    int maxEVs, double maxBattery, double maxPayload) {
    int n = static_cast<int>(keys.size());
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b) { return keys[a] < keys[b]; });

    const double depotX = 50.0, depotY = 50.0, rate = 0.8;
    FleetResult res;
    res.totalEnergy = 0.0;

    std::vector<int> curRoute;
    double load = 0.0, energy = 0.0, lx = depotX, ly = depotY;

    for (int cid : order) {
        const auto& c = custs[cid];
        double leg = euclid(lx, ly, c.x, c.y) * rate + c.serviceEnergy;
        double ret = euclid(c.x, c.y, depotX, depotY) * rate;
        if (!curRoute.empty() && (load + c.demand > maxPayload || energy + leg + ret > maxBattery)) {
            res.totalEnergy += energy + euclid(lx, ly, depotX, depotY) * rate;
            res.routes.push_back(curRoute);
            curRoute.clear();
            load = 0.0; energy = 0.0; lx = depotX; ly = depotY;
            leg = euclid(lx, ly, c.x, c.y) * rate + c.serviceEnergy;
        }
        curRoute.push_back(cid);
        load += c.demand;
        energy += leg;
        lx = c.x; ly = c.y;
    }
    if (!curRoute.empty()) {
        res.totalEnergy += energy + euclid(lx, ly, depotX, depotY) * rate;
        res.routes.push_back(curRoute);
    }

    res.vehiclesUsed = static_cast<int>(res.routes.size());
    int excess = std::max(0, res.vehiclesUsed - maxEVs);
    res.penalizedFitness = res.totalEnergy + excess * 400.0;
    return res;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Electric Vehicle Fleet Delivery Optimization\n";
    std::cout << "Algorithm     : Particle Swarm Optimization (Random-Key PSO)\n";
    std::cout << "=================================================================\n\n";

    const int NUM_EV = 10, NUM_CUST = 30;
    const double MAX_BAT = 180.0, MAX_LOAD = 100.0;

    std::mt19937 dataRng(2026);
    std::uniform_real_distribution<double> xy(5.0, 95.0), dem(10.0, 28.0), srv(2.0, 8.0);
    std::vector<Customer> customers(NUM_CUST);
    for (int i = 0; i < NUM_CUST; ++i) {
        customers[i] = {i, xy(dataRng), xy(dataRng), dem(dataRng), srv(dataRng)};
    }

    // Sequential baseline before optimization
    std::vector<double> baseKeys(NUM_CUST);
    for (int i = 0; i < NUM_CUST; ++i) baseKeys[i] = static_cast<double>(i) / NUM_CUST;
    FleetResult beforeRes = evaluateParticle(baseKeys, customers, NUM_EV, MAX_BAT, MAX_LOAD);

    std::cout << "Enter PSO iterations (0 for default 80): ";
    int maxIter = 80;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 500) maxIter = inp;

    const int swarmSize = 40;
    const double w = 0.72, c1 = 1.49, c2 = 1.49;

    std::mt19937 rng(77);
    std::uniform_real_distribution<double> u01(0.0, 1.0), vInit(-0.2, 0.2);

    std::vector<std::vector<double>> pos(swarmSize, std::vector<double>(NUM_CUST));
    std::vector<std::vector<double>> vel(swarmSize, std::vector<double>(NUM_CUST));
    std::vector<std::vector<double>> pBest(swarmSize, std::vector<double>(NUM_CUST));
    std::vector<double> pBestFit(swarmSize, 1e18);

    std::vector<double> gBest(NUM_CUST);
    FleetResult gBestRes;
    gBestRes.penalizedFitness = 1e18;

    for (int i = 0; i < swarmSize; ++i) {
        for (int d = 0; d < NUM_CUST; ++d) {
            pos[i][d] = u01(rng);
            vel[i][d] = vInit(rng);
            pBest[i][d] = pos[i][d];
        }
        FleetResult r = evaluateParticle(pos[i], customers, NUM_EV, MAX_BAT, MAX_LOAD);
        pBestFit[i] = r.penalizedFitness;
        if (r.penalizedFitness < gBestRes.penalizedFitness) {
            gBestRes = r;
            gBest = pos[i];
        }
    }

    std::ofstream csv("36_ev_delivery_pso.csv");
    csv << "Iteration,gBestEnergy_kWh,VehiclesUsed\n";

    std::cout << "\n--- PSO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        for (int i = 0; i < swarmSize; ++i) {
            for (int d = 0; d < NUM_CUST; ++d) {
                double r1 = u01(rng), r2 = u01(rng);
                vel[i][d] = w * vel[i][d] + c1 * r1 * (pBest[i][d] - pos[i][d])
                            + c2 * r2 * (gBest[d] - pos[i][d]);
                vel[i][d] = std::max(-0.35, std::min(0.35, vel[i][d]));
                pos[i][d] = std::max(0.0, std::min(1.0, pos[i][d] + vel[i][d]));
            }
            FleetResult r = evaluateParticle(pos[i], customers, NUM_EV, MAX_BAT, MAX_LOAD);
            if (r.penalizedFitness < pBestFit[i]) {
                pBestFit[i] = r.penalizedFitness;
                pBest[i] = pos[i];
            }
            if (r.penalizedFitness < gBestRes.penalizedFitness) {
                gBestRes = r;
                gBest = pos[i];
            }
        }
        csv << it << "," << std::fixed << std::setprecision(2) << gBestRes.totalEnergy
            << "," << gBestRes.vehiclesUsed << "\n";
        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | gBest Energy: " << std::fixed << std::setprecision(2) << gBestRes.totalEnergy
                      << " kWh | EVs Used: " << gBestRes.vehiclesUsed << "/" << NUM_EV
                      << " | pBest[0]: " << pBestFit[0] << "\n";
        }
    }
    csv.close();

    std::cout << "\n================ BEFORE vs AFTER PSO OPTIMIZATION ================\n";
    std::cout << "Initial Sequential Energy : " << std::fixed << std::setprecision(2)
              << beforeRes.totalEnergy << " kWh (EVs: " << beforeRes.vehiclesUsed << ")\n";
    std::cout << "PSO Optimized Energy      : " << gBestRes.totalEnergy
              << " kWh (EVs: " << gBestRes.vehiclesUsed << ")\n";
    std::cout << "Optimized EV Routes:\n";
    for (size_t v = 0; v < gBestRes.routes.size(); ++v) {
        std::cout << "  EV_" << (v + 1) << ": Depot -> ";
        for (int cid : gBestRes.routes[v]) std::cout << "C" << (cid + 1) << " -> ";
        std::cout << "Depot\n";
    }
    std::cout << "Fitness CSV Saved         : 36_ev_delivery_pso.csv\n";
    std::cout << "==================================================================\n";

    return 0;
}
