/*
 * Problem 34: Wireless Sensor Network Placement using Genetic Algorithm
 *
 * Problem Statement:
 * A wireless sensor network must cover a geographical area using a limited number
 * of sensor nodes. Each sensor has a specified communication and sensing range.
 * Identify suitable sensor positions that maximize coverage while minimizing the
 * number of sensors and avoiding unnecessary overlap.
 *
 * Representation: Up to K=8 candidate sensors, each with (activeFlag, x, y).
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

struct SensorGene {
    bool active;
    double x, y;
};

struct WSNStats {
    double coveragePct;
    int activeSensors;
    double overlapPenalty;
    double fitness;
};

static double clampVal(double v, double lo, double hi) {
    return std::max(lo, std::min(hi, v));
}

static WSNStats evaluateWSN(const std::vector<SensorGene>& sensors,
                            double areaSize, double sensingRadius) {
    const int gridRes = 25; // 25 x 25 = 625 sample points across area
    double step = areaSize / static_cast<double>(gridRes);
    int coveredPts = 0;
    int overlapCount = 0;
    double r2 = sensingRadius * sensingRadius;

    for (int gx = 0; gx < gridRes; ++gx) {
        double px = (gx + 0.5) * step;
        for (int gy = 0; gy < gridRes; ++gy) {
            double py = (gy + 0.5) * step;
            int hits = 0;
            for (const auto& s : sensors) {
                if (!s.active) continue;
                double dx = px - s.x, dy = py - s.y;
                if (dx * dx + dy * dy <= r2) ++hits;
            }
            if (hits >= 1) ++coveredPts;
            if (hits > 1) overlapCount += (hits - 1);
        }
    }

    int activeCount = 0;
    for (const auto& s : sensors) if (s.active) ++activeCount;

    double covPct = 100.0 * static_cast<double>(coveredPts) / (gridRes * gridRes);
    double overlapPct = 100.0 * static_cast<double>(overlapCount) / (gridRes * gridRes);
    // Maximize coverage while penalizing extra sensors and excessive overlap
    double fitness = covPct - 2.2 * activeCount - 0.35 * overlapPct;
    return {covPct, activeCount, overlapPct, fitness};
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Wireless Sensor Network Optimal Placement\n";
    std::cout << "Algorithm     : Genetic Algorithm\n";
    std::cout << "=================================================================\n\n";

    const double AREA_SIZE = 100.0; // 100m x 100m geographical area
    const double SENSING_RADIUS = 24.0;
    const int MAX_SENSORS = 8;

    std::cout << "Area: 100x100 m | Sensing Radius: " << SENSING_RADIUS
              << " m | Max Sensors: " << MAX_SENSORS << "\n";
    std::cout << "Enter generations (0 for default 80): ";
    int generations = 80;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 1000) generations = inp;

    const int popSize = 50;
    std::mt19937 rng(314);
    std::uniform_real_distribution<double> coordDist(5.0, AREA_SIZE - 5.0);
    std::uniform_real_distribution<double> prob(0.0, 1.0);
    std::normal_distribution<double> mutStep(0.0, 8.0);
    std::uniform_int_distribution<int> pDist(0, popSize - 1);

    std::vector<std::vector<SensorGene>> pop(popSize, std::vector<SensorGene>(MAX_SENSORS));
    for (int i = 0; i < popSize; ++i) {
        for (int s = 0; s < MAX_SENSORS; ++s) {
            pop[i][s] = {prob(rng) < 0.75, coordDist(rng), coordDist(rng)};
        }
    }

    std::vector<SensorGene> bestChrom = pop[0];
    WSNStats bestStats = evaluateWSN(bestChrom, AREA_SIZE, SENSING_RADIUS);

    std::ofstream csv("34_wsn_placement_ga.csv");
    csv << "Generation,CoveragePct,ActiveSensors,Fitness\n";

    std::cout << "\n--- Generation Progress ---\n";
    for (int gen = 1; gen <= generations; ++gen) {
        std::vector<WSNStats> allStats(popSize);
        for (int i = 0; i < popSize; ++i) {
            allStats[i] = evaluateWSN(pop[i], AREA_SIZE, SENSING_RADIUS);
            if (allStats[i].fitness > bestStats.fitness) {
                bestStats = allStats[i];
                bestChrom = pop[i];
            }
        }
        csv << gen << "," << std::fixed << std::setprecision(2) << bestStats.coveragePct
            << "," << bestStats.activeSensors << "," << bestStats.fitness << "\n";

        if (gen == 1 || gen % 10 == 0 || gen == generations) {
            std::cout << "  Gen " << std::setw(3) << gen
                      << " | Coverage: " << std::fixed << std::setprecision(2) << bestStats.coveragePct
                      << "% | Active Sensors: " << bestStats.activeSensors
                      << " | Fitness: " << bestStats.fitness << "\n";
        }

        auto selectParent = [&]() -> const std::vector<SensorGene>& {
            int b = pDist(rng);
            for (int k = 0; k < 3; ++k) {
                int c = pDist(rng);
                if (allStats[c].fitness > allStats[b].fitness) b = c;
            }
            return pop[b];
        };

        std::vector<std::vector<SensorGene>> nextPop;
        nextPop.push_back(bestChrom);
        while (static_cast<int>(nextPop.size()) < popSize) {
            const auto& p1 = selectParent();
            const auto& p2 = selectParent();
            std::vector<SensorGene> child(MAX_SENSORS);
            for (int s = 0; s < MAX_SENSORS; ++s) {
                child[s] = (prob(rng) < 0.5) ? p1[s] : p2[s];
                if (prob(rng) < 0.1) child[s].active = !child[s].active;
                if (prob(rng) < 0.25) {
                    child[s].x = clampVal(child[s].x + mutStep(rng), 0.0, AREA_SIZE);
                    child[s].y = clampVal(child[s].y + mutStep(rng), 0.0, AREA_SIZE);
                }
            }
            nextPop.push_back(child);
        }
        pop = nextPop;
    }
    csv.close();

    std::cout << "\n================ OPTIMIZED SENSOR POSITIONS ================\n";
    int idx = 0;
    for (int s = 0; s < MAX_SENSORS; ++s) {
        if (bestChrom[s].active) {
            ++idx;
            std::cout << "  Sensor " << idx << " : (" << std::fixed << std::setprecision(2)
                      << bestChrom[s].x << ", " << bestChrom[s].y << ")\n";
        }
    }
    std::cout << "Active Sensors Used  : " << bestStats.activeSensors << " / " << MAX_SENSORS << "\n";
    std::cout << "Geographical Coverage: " << bestStats.coveragePct << "%\n";
    std::cout << "Overlap Index        : " << bestStats.overlapPenalty << "%\n";
    std::cout << "Fitness CSV Saved    : 34_wsn_placement_ga.csv\n";
    std::cout << "============================================================\n";

    return 0;
}
