/*
 * Problem 55: Feature Selection using Ant Colony Optimization (ACO)
 *
 * Problem Statement:
 * A machine learning dataset contains 20 features. Some features are irrelevant
 * or redundant and increase model complexity.
 * Develop an ACO-based feature selection system to identify an optimal subset
 * of features maximizing classification accuracy while minimizing feature count.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

struct Dataset {
    std::vector<std::vector<double>> X;
    std::vector<int> y;
};

static double sigmoid(double z) {
    if (z > 20.0) return 1.0;
    if (z < -20.0) return 0.0;
    return 1.0 / (1.0 + std::exp(-z));
}

static double evalSubsetAcc(const std::vector<int>& mask, const Dataset& tr, const Dataset& te) {
    int d = static_cast<int>(mask.size());
    int cnt = 0;
    for (int b : mask) cnt += b;
    if (cnt == 0) return 0.0;

    std::vector<double> w(d, 0.0);
    double bias = 0.0;
    for (int ep = 0; ep < 35; ++ep) {
        for (size_t i = 0; i < tr.X.size(); ++i) {
            double z = bias;
            for (int j = 0; j < d; ++j) if (mask[j]) z += w[j] * tr.X[i][j];
            double err = sigmoid(z) - static_cast<double>(tr.y[i]);
            bias -= 0.12 * err;
            for (int j = 0; j < d; ++j) if (mask[j]) w[j] -= 0.12 * err * tr.X[i][j];
        }
    }
    int correct = 0;
    for (size_t i = 0; i < te.X.size(); ++i) {
        double z = bias;
        for (int j = 0; j < d; ++j) if (mask[j]) z += w[j] * te.X[i][j];
        if ((sigmoid(z) >= 0.5 ? 1 : 0) == te.y[i]) ++correct;
    }
    return static_cast<double>(correct) / static_cast<double>(te.X.size());
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : 20-Feature Machine Learning Feature Selection\n";
    std::cout << "Algorithm     : Ant Colony Optimization (ACO)\n";
    std::cout << "=================================================================\n\n";

    const int F = 20;
    std::mt19937 dRng(1234);
    std::normal_distribution<double> norm(0.0, 1.0);
    auto makeData = [&](int n) {
        Dataset ds;
        ds.X.assign(n, std::vector<double>(F, 0.0));
        ds.y.assign(n, 0);
        for (int i = 0; i < n; ++i) {
            for (int f = 0; f < F; ++f) ds.X[i][f] = norm(dRng);
            ds.X[i][5] = ds.X[i][0] + 0.2 * norm(dRng);
            ds.X[i][6] = ds.X[i][1] - 0.2 * norm(dRng);
            double s = 1.6 * ds.X[i][0] - 1.3 * ds.X[i][1] + 1.1 * ds.X[i][2]
                       + 0.9 * ds.X[i][3] - 1.0 * ds.X[i][4] + 0.25 * norm(dRng);
            ds.y[i] = (s > 0.0) ? 1 : 0;
        }
        return ds;
    };

    Dataset tr = makeData(100), te = makeData(50);
    std::vector<int> allMask(F, 1);
    double allAcc = evalSubsetAcc(allMask, tr, te);

    // Heuristic: absolute correlation of each feature with label on training set
    std::vector<double> eta(F, 0.1);
    for (int f = 0; f < F; ++f) {
        double meanX = 0.0, meanY = 0.0;
        for (size_t i = 0; i < tr.X.size(); ++i) {
            meanX += tr.X[i][f];
            meanY += tr.y[i];
        }
        meanX /= tr.X.size();
        meanY /= tr.X.size();
        double num = 0.0, denX = 0.0, denY = 0.0;
        for (size_t i = 0; i < tr.X.size(); ++i) {
            double dx = tr.X[i][f] - meanX, dy = tr.y[i] - meanY;
            num += dx * dy; denX += dx * dx; denY += dy * dy;
        }
        double corr = (denX > 1e-9 && denY > 1e-9) ? std::abs(num) / std::sqrt(denX * denY) : 0.0;
        eta[f] = 0.05 + corr;
    }

    std::cout << "Enter ACO iterations (0 for default 25): ";
    int maxIter = 25;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 200) maxIter = inp;

    const int numAnts = 16;
    const double rho = 0.2, Q = 1.0;
    std::vector<double> tau(F, 1.0);
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> u01(0.0, 1.0);
    std::uniform_int_distribution<int> kDist(3, 9);

    std::vector<int> bestMask = allMask;
    double bestAcc = allAcc;
    int bestCnt = F;
    double bestFit = allAcc - 0.015;

    std::ofstream csv("55_feature_selection_aco.csv");
    csv << "Iteration,BestAccuracy,SelectedFeatures,BestFitness\n";

    std::cout << "\n--- ACO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        std::vector<std::vector<int>> antMasks(numAnts, std::vector<int>(F, 0));
        std::vector<double> antFits(numAnts, 0.0);

        for (int a = 0; a < numAnts; ++a) {
            int subsetSize = kDist(rng);
            std::vector<bool> picked(F, false);
            for (int step = 0; step < subsetSize; ++step) {
                std::vector<int> cand;
                std::vector<double> wts;
                double sumW = 0.0;
                for (int f = 0; f < F; ++f) {
                    if (!picked[f]) {
                        double w = tau[f] * std::pow(eta[f], 1.5);
                        cand.push_back(f);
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
                picked[chosen] = true;
                antMasks[a][chosen] = 1;
            }
            double acc = evalSubsetAcc(antMasks[a], tr, te);
            double fit = acc - 0.015 * (static_cast<double>(subsetSize) / F);
            antFits[a] = fit;
            if (fit > bestFit) {
                bestFit = fit;
                bestAcc = acc;
                bestCnt = subsetSize;
                bestMask = antMasks[a];
            }
        }

        for (int f = 0; f < F; ++f) tau[f] = std::max(0.05, (1.0 - rho) * tau[f]);
        for (int a = 0; a < numAnts; ++a) {
            double dep = Q * std::max(0.0, antFits[a]);
            for (int f = 0; f < F; ++f) {
                if (antMasks[a][f]) tau[f] += dep;
            }
        }

        csv << it << "," << std::fixed << std::setprecision(4) << bestAcc
            << "," << bestCnt << "," << bestFit << "\n";
        if (it == 1 || it % 5 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | Accuracy: " << std::fixed << std::setprecision(1) << (bestAcc * 100.0)
                      << "% | Features: " << bestCnt << "/20 | Fitness: "
                      << std::setprecision(4) << bestFit << "\n";
        }
    }
    csv.close();

    std::cout << "\n================ FEATURE SELECTION COMPARISON ================\n";
    std::cout << "All 20 Features      : Accuracy = " << std::fixed << std::setprecision(1) << (allAcc * 100.0) << "% (20 features)\n";
    std::cout << "ACO Selected Subset  : Accuracy = " << (bestAcc * 100.0) << "% (" << bestCnt << " features)\n";
    std::cout << "Selected Feature IDs : ";
    for (int f = 0; f < F; ++f) if (bestMask[f]) std::cout << "F" << f << " ";
    std::cout << "\nFitness CSV Saved    : 55_feature_selection_aco.csv\n";
    std::cout << "==============================================================\n";

    return 0;
}
