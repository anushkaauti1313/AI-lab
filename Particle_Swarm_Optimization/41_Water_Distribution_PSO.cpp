/*
 * Problem 41: Municipal Water Distribution Optimization using PSO
 *
 * Problem Statement:
 * A municipality supplies water to five residential areas through a network of
 * pipelines and pumps. Each area has a different water demand, and pumping water
 * incurs energy costs. Minimize pumping energy while satisfying water demand
 * and pipeline capacity constraints.
 *
 * Topology: Two main pumping stations (Pump A and Pump B), each feeding 5 parallel
 * pipelines to Areas 1..5 (10 flow variables f_{pump, area}).
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

struct WaterEval {
    double pumpingEnergy;
    double demandPenalty;
    double objective;
};

static double clampVal(double v, double lo, double hi) {
    return std::max(lo, std::min(hi, v));
}

static WaterEval evaluateWaterFlows(const std::vector<double>& flows,
                                    const std::vector<double>& areaDemand,
                                    const std::vector<double>& pipeCap,
                                    const std::vector<double>& energyCoeff) {
    // flows[0..4] from Pump A to Areas 0..4; flows[5..9] from Pump B to Areas 0..4
    double energy = 0.0;
    double penalty = 0.0;
    for (int i = 0; i < 10; ++i) {
        double f = clampVal(flows[i], 0.0, pipeCap[i]);
        // Pumping energy scales nonlinearly with flow (head loss ~ f^2)
        energy += energyCoeff[i] * f + 0.04 * energyCoeff[i] * f * f;
        if (flows[i] > pipeCap[i]) {
            penalty += 500.0 * (flows[i] - pipeCap[i]);
        }
    }
    for (int a = 0; a < 5; ++a) {
        double supplied = flows[a] + flows[a + 5];
        if (supplied < areaDemand[a]) {
            double deficit = areaDemand[a] - supplied;
            penalty += 1000.0 * deficit * deficit;
        }
    }
    return {energy, penalty, energy + penalty};
}

static void repairDemand(std::vector<double>& flows,
                         const std::vector<double>& areaDemand,
                         const std::vector<double>& pipeCap) {
    for (int i = 0; i < 10; ++i) flows[i] = clampVal(flows[i], 0.0, pipeCap[i]);
    for (int a = 0; a < 5; ++a) {
        double sup = flows[a] + flows[a + 5];
        if (sup < areaDemand[a]) {
            double need = areaDemand[a] - sup;
            double addA = std::min(need * 0.5, pipeCap[a] - flows[a]);
            flows[a] += addA;
            need -= addA;
            double addB = std::min(need, pipeCap[a + 5] - flows[a + 5]);
            flows[a + 5] += addB;
            need -= addB;
            if (need > 0.0) {
                flows[a] = std::min(pipeCap[a], flows[a] + need);
            }
        }
    }
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Municipal Water Distribution Pumping Optimization\n";
    std::cout << "Algorithm     : Particle Swarm Optimization (PSO)\n";
    std::cout << "=================================================================\n\n";

    // Water demand (MLD - Million Liters per Day) for 5 residential areas
    std::vector<double> areaDemand = {18.0, 24.0, 15.0, 22.0, 20.0};
    // 10 pipeline capacities: [0..4] Pump A -> Area 1..5, [5..9] Pump B -> Area 1..5
    std::vector<double> pipeCap = {15.0, 18.0, 14.0, 16.0, 15.0, 16.0, 15.0, 12.0, 18.0, 16.0};
    // Energy cost coefficient (kWh per MLD) per pipeline
    std::vector<double> energyCoeff = {4.2, 5.5, 3.8, 6.0, 4.9, 5.1, 4.3, 4.7, 4.4, 5.8};

    std::cout << "Residential Areas: 5 | Total Minimum Water Demand: 99.0 MLD\n";
    std::cout << "Enter PSO iterations (0 for default 80): ";
    int maxIter = 80;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 500) maxIter = inp;

    const int D = 10, swarmSize = 40;
    const double w = 0.72, c1 = 1.49, c2 = 1.49;

    std::mt19937 rng(42);
    std::uniform_real_distribution<double> u01(0.0, 1.0), velD(-1.5, 1.5);

    std::vector<std::vector<double>> pos(swarmSize, std::vector<double>(D));
    std::vector<std::vector<double>> vel(swarmSize, std::vector<double>(D));
    std::vector<std::vector<double>> pBest(swarmSize, std::vector<double>(D));
    std::vector<double> pBestObj(swarmSize, 1e18);

    std::vector<double> gBest(D);
    WaterEval gBestEval{0, 0, 1e18};

    for (int i = 0; i < swarmSize; ++i) {
        for (int d = 0; d < D; ++d) {
            pos[i][d] = u01(rng) * pipeCap[d];
            vel[i][d] = velD(rng);
        }
        repairDemand(pos[i], areaDemand, pipeCap);
        pBest[i] = pos[i];
        WaterEval ev = evaluateWaterFlows(pos[i], areaDemand, pipeCap, energyCoeff);
        pBestObj[i] = ev.objective;
        if (ev.objective < gBestEval.objective) {
            gBestEval = ev;
            gBest = pos[i];
        }
    }

    std::ofstream csv("41_water_distribution_pso.csv");
    csv << "Iteration,gBestPumpingEnergy_kWh,pBestParticle0\n";

    std::cout << "\n--- PSO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        for (int i = 0; i < swarmSize; ++i) {
            for (int d = 0; d < D; ++d) {
                double r1 = u01(rng), r2 = u01(rng);
                vel[i][d] = w * vel[i][d] + c1 * r1 * (pBest[i][d] - pos[i][d])
                            + c2 * r2 * (gBest[d] - pos[i][d]);
                vel[i][d] = clampVal(vel[i][d], -3.0, 3.0);
                pos[i][d] = clampVal(pos[i][d] + vel[i][d], 0.0, pipeCap[d]);
            }
            repairDemand(pos[i], areaDemand, pipeCap);
            WaterEval ev = evaluateWaterFlows(pos[i], areaDemand, pipeCap, energyCoeff);
            if (ev.objective < pBestObj[i]) {
                pBestObj[i] = ev.objective;
                pBest[i] = pos[i];
            }
            if (ev.objective < gBestEval.objective) {
                gBestEval = ev;
                gBest = pos[i];
            }
        }
        csv << it << "," << std::fixed << std::setprecision(2) << gBestEval.pumpingEnergy
            << "," << pBestObj[0] << "\n";
        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | gBest Energy: " << std::fixed << std::setprecision(2) << gBestEval.pumpingEnergy
                      << " kWh | Particle[0] pBest: " << pBestObj[0] << "\n";
        }
    }
    csv.close();

    std::cout << "\n================ ENERGY-EFFICIENT WATER PLAN ================\n";
    for (int a = 0; a < 5; ++a) {
        double tot = gBest[a] + gBest[a + 5];
        std::cout << "  Area_" << (a + 1) << " (Demand " << std::setw(4) << areaDemand[a]
                  << " MLD) -> PumpA=" << std::fixed << std::setprecision(2) << gBest[a]
                  << " + PumpB=" << gBest[a + 5] << " = " << tot << " MLD\n";
    }
    std::cout << "Minimum Pumping Energy : " << gBestEval.pumpingEnergy << " kWh\n";
    std::cout << "Constraint Penalty     : " << gBestEval.demandPenalty << "\n";
    std::cout << "Fitness CSV Saved      : 41_water_distribution_pso.csv\n";
    std::cout << "=============================================================\n";

    return 0;
}
