/*
 * Problem 35: Traffic Signal Timing Optimization using Particle Swarm Optimization (PSO)
 *
 * Problem Statement:
 * A smart city has four interconnected traffic signals. Traffic density varies
 * throughout the day, resulting in different vehicle waiting times.
 * Develop a PSO-based optimization system to determine optimal green signal
 * durations to minimize average vehicle waiting time.
 *
 * Outputs: pBest, gBest, iteration-wise waiting time, and CSV fitness log.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

static double clampVal(double v, double lo, double hi) {
    return std::max(lo, std::min(hi, v));
}

static double evaluateWaitTime(const std::vector<double>& greens,
                               const std::vector<double>& arrivalRates) {
    const double cycle = 120.0;
    double totalWait = 0.0, totalFlow = 0.0;
    for (int i = 0; i < 4; ++i) {
        double g = greens[i];
        double satFlow = 0.50;
        double capRatio = std::min(0.95, arrivalRates[i] / (satFlow * (g / cycle)));
        double red = cycle - g;
        double delay = (red * red) / (2.0 * cycle * (1.0 - std::min(0.85, arrivalRates[i] / satFlow)))
                       + 12.0 * capRatio * capRatio;
        if (i > 0) delay += 0.15 * std::abs(greens[i] - greens[i - 1]);
        totalWait += delay * arrivalRates[i];
        totalFlow += arrivalRates[i];
    }
    return totalWait / totalFlow;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Smart City Traffic Signal Timing Optimization\n";
    std::cout << "Algorithm     : Particle Swarm Optimization (PSO)\n";
    std::cout << "=================================================================\n\n";

    const int D = 4;
    const double G_MIN = 15.0, G_MAX = 75.0;
    std::vector<double> arrivalRates = {0.24, 0.32, 0.20, 0.28};

    std::cout << "Signals: 4 | Green Bounds: [" << G_MIN << "s, " << G_MAX << "s]\n";
    std::cout << "Enter PSO iterations (0 for default 60): ";
    int maxIter = 60;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 500) maxIter = inp;

    const int swarmSize = 30;
    const double w = 0.72, c1 = 1.49, c2 = 1.49;

    std::mt19937 rng(42);
    std::uniform_real_distribution<double> posDist(G_MIN, G_MAX);
    std::uniform_real_distribution<double> velDist(-5.0, 5.0);
    std::uniform_real_distribution<double> rDist(0.0, 1.0);

    std::vector<std::vector<double>> pos(swarmSize, std::vector<double>(D));
    std::vector<std::vector<double>> vel(swarmSize, std::vector<double>(D));
    std::vector<std::vector<double>> pBest(swarmSize, std::vector<double>(D));
    std::vector<double> pBestVal(swarmSize, 1e18);

    std::vector<double> gBest(D, 30.0);
    double gBestVal = 1e18;

    for (int i = 0; i < swarmSize; ++i) {
        for (int d = 0; d < D; ++d) {
            pos[i][d] = posDist(rng);
            vel[i][d] = velDist(rng);
            pBest[i][d] = pos[i][d];
        }
        pBestVal[i] = evaluateWaitTime(pos[i], arrivalRates);
        if (pBestVal[i] < gBestVal) {
            gBestVal = pBestVal[i];
            gBest = pBest[i];
        }
    }

    double initialWait = evaluateWaitTime({30.0, 30.0, 30.0, 30.0}, arrivalRates);
    std::ofstream csv("35_traffic_signal_pso.csv");
    csv << "Iteration,gBestWaitSec,pBestParticle0\n";

    std::cout << "\n--- PSO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        for (int i = 0; i < swarmSize; ++i) {
            for (int d = 0; d < D; ++d) {
                double r1 = rDist(rng), r2 = rDist(rng);
                vel[i][d] = w * vel[i][d]
                            + c1 * r1 * (pBest[i][d] - pos[i][d])
                            + c2 * r2 * (gBest[d] - pos[i][d]);
                vel[i][d] = clampVal(vel[i][d], -10.0, 10.0);
                pos[i][d] = clampVal(pos[i][d] + vel[i][d], G_MIN, G_MAX);
            }
            double f = evaluateWaitTime(pos[i], arrivalRates);
            if (f < pBestVal[i]) {
                pBestVal[i] = f;
                pBest[i] = pos[i];
            }
            if (f < gBestVal) {
                gBestVal = f;
                gBest = pos[i];
            }
        }
        csv << it << "," << std::fixed << std::setprecision(4) << gBestVal
            << "," << pBestVal[0] << "\n";

        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | gBest Wait: " << std::fixed << std::setprecision(2) << gBestVal
                      << "s | Particle[0] pBest: " << pBestVal[0] << "s\n";
        }
    }
    csv.close();

    std::cout << "\n================ OPTIMIZED TRAFFIC SIGNAL TIMINGS ================\n";
    std::cout << "Default Uniform (30s each) Wait : " << std::fixed << std::setprecision(2) << initialWait << " sec\n";
    std::cout << "gBest Signal Green Durations    : [";
    for (int d = 0; d < D; ++d) std::cout << gBest[d] << "s" << (d + 1 < D ? ", " : "");
    std::cout << "]\nMinimum Average Waiting Time    : " << gBestVal << " sec\n";
    std::cout << "Fitness CSV Saved               : 35_traffic_signal_pso.csv\n";
    std::cout << "==================================================================\n";

    return 0;
}
