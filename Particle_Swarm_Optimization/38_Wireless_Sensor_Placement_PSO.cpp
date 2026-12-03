/*
 * Problem 38: Wireless Sensor Network Placement using PSO
 *
 * Problem Statement:
 * A wireless sensor network must monitor a geographical area using a limited
 * number of sensors. Each sensor has a fixed sensing radius, and the objective
 * is to maximize the geographical area covered by the sensors.
 *
 * Requirements:
 * - Each particle represents (x_i, y_i) coordinates of sensor nodes.
 * - Boundary constraints keep sensors within [0, AreaSize].
 * - Fitness = percentage of geographical area covered.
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

static double computeCoveragePct(const std::vector<double>& coords,
                                 int numSensors, double areaSize, double radius) {
    const int gridRes = 25;
    double step = areaSize / static_cast<double>(gridRes);
    double r2 = radius * radius;
    int covered = 0;

    for (int gx = 0; gx < gridRes; ++gx) {
        double px = (gx + 0.5) * step;
        for (int gy = 0; gy < gridRes; ++gy) {
            double py = (gy + 0.5) * step;
            for (int s = 0; s < numSensors; ++s) {
                double sx = coords[2 * s], sy = coords[2 * s + 1];
                double dx = px - sx, dy = py - sy;
                if (dx * dx + dy * dy <= r2) {
                    ++covered;
                    break;
                }
            }
        }
    }
    return 100.0 * static_cast<double>(covered) / (gridRes * gridRes);
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Wireless Sensor Placement for Maximum Coverage\n";
    std::cout << "Algorithm     : Particle Swarm Optimization (PSO)\n";
    std::cout << "=================================================================\n\n";

    const int NUM_SENSORS = 6;
    const int DIM = 2 * NUM_SENSORS;
    const double AREA_SIZE = 100.0;
    const double RADIUS = 25.0;

    std::cout << "Area: 100x100 m | Sensors: " << NUM_SENSORS << " | Sensing Radius: " << RADIUS << " m\n";
    std::cout << "Enter PSO iterations (0 for default 60): ";
    int maxIter = 60;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 500) maxIter = inp;

    const int swarmSize = 30;
    const double w = 0.72, c1 = 1.49, c2 = 1.49;

    std::mt19937 rng(2025);
    std::uniform_real_distribution<double> coordDist(0.0, AREA_SIZE), velDist(-6.0, 6.0), u01(0.0, 1.0);

    std::vector<std::vector<double>> pos(swarmSize, std::vector<double>(DIM));
    std::vector<std::vector<double>> vel(swarmSize, std::vector<double>(DIM));
    std::vector<std::vector<double>> pBest(swarmSize, std::vector<double>(DIM));
    std::vector<double> pBestCov(swarmSize, 0.0);

    std::vector<double> gBest(DIM);
    double gBestCov = -1.0;

    for (int i = 0; i < swarmSize; ++i) {
        for (int d = 0; d < DIM; ++d) {
            pos[i][d] = coordDist(rng);
            vel[i][d] = velDist(rng);
            pBest[i][d] = pos[i][d];
        }
        pBestCov[i] = computeCoveragePct(pos[i], NUM_SENSORS, AREA_SIZE, RADIUS);
        if (pBestCov[i] > gBestCov) {
            gBestCov = pBestCov[i];
            gBest = pos[i];
        }
    }

    double initialBestCov = gBestCov;
    std::ofstream csv("38_wsn_placement_pso.csv");
    csv << "Iteration,gBestCoveragePct,pBestParticle0\n";

    std::cout << "\n--- PSO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        for (int i = 0; i < swarmSize; ++i) {
            for (int d = 0; d < DIM; ++d) {
                double r1 = u01(rng), r2 = u01(rng);
                vel[i][d] = w * vel[i][d] + c1 * r1 * (pBest[i][d] - pos[i][d])
                            + c2 * r2 * (gBest[d] - pos[i][d]);
                vel[i][d] = clampVal(vel[i][d], -12.0, 12.0);
                pos[i][d] = clampVal(pos[i][d] + vel[i][d], 0.0, AREA_SIZE);
            }
            double cov = computeCoveragePct(pos[i], NUM_SENSORS, AREA_SIZE, RADIUS);
            if (cov > pBestCov[i]) {
                pBestCov[i] = cov;
                pBest[i] = pos[i];
            }
            if (cov > gBestCov) {
                gBestCov = cov;
                gBest = pos[i];
            }
        }
        csv << it << "," << std::fixed << std::setprecision(2) << gBestCov << "," << pBestCov[0] << "\n";
        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | gBest Coverage: " << std::fixed << std::setprecision(2) << gBestCov
                      << "% | Particle[0] pBest: " << pBestCov[0] << "%\n";
        }
    }
    csv.close();

    std::cout << "\n================ OPTIMIZED SENSOR LOCATIONS ================\n";
    for (int s = 0; s < NUM_SENSORS; ++s) {
        std::cout << "  Sensor " << (s + 1) << " : (" << std::fixed << std::setprecision(2)
                  << gBest[2 * s] << ", " << gBest[2 * s + 1] << ")\n";
    }
    std::cout << "Initial Best Coverage : " << initialBestCov << "%\n";
    std::cout << "Final Max Coverage    : " << gBestCov << "%\n";
    std::cout << "Fitness CSV Saved     : 38_wsn_placement_pso.csv\n";
    std::cout << "============================================================\n";

    return 0;
}
