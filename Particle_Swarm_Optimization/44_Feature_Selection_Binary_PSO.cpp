/*
 * Problem 44: Feature Selection using Binary Particle Swarm Optimization (BPSO)
 *
 * Problem Statement:
 * A machine learning dataset contains 20 features. Some features are irrelevant
 * or redundant. Develop a Binary PSO feature selection system to identify the
 * most useful subset of features.
 *
 * Algorithm: Binary PSO using sigmoid velocity transfer function P(x_id = 1) = 1 / (1 + exp(-v_id)).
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
    std::cout << "Problem Title : 20-Feature Selection for Machine Learning\n";
    std::cout << "Algorithm     : Binary Particle Swarm Optimization (BPSO)\n";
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

    std::cout << "Enter BPSO iterations (0 for default 30): ";
    int maxIter = 30;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 300) maxIter = inp;

    const int swarmSize = 24;
    const double w = 0.72, c1 = 1.49, c2 = 1.49;
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> u01(0.0, 1.0), vInit(-2.0, 2.0);
    std::uniform_int_distribution<int> bitD(0, 1);

    std::vector<std::vector<int>> pos(swarmSize, std::vector<int>(F));
    std::vector<std::vector<double>> vel(swarmSize, std::vector<double>(F));
    std::vector<std::vector<int>> pBest(swarmSize, std::vector<int>(F));
    std::vector<double> pBestFit(swarmSize, -1e9);

    auto fitnessFn = [&](const std::vector<int>& m, double& accOut, int& cntOut) {
        cntOut = 0;
        for (int b : m) cntOut += b;
        accOut = evalSubsetAcc(m, tr, te);
        return accOut - 0.015 * (static_cast<double>(cntOut) / F);
    };

    std::vector<int> gBest = allMask;
    double gBestAcc = allAcc;
    int gBestCnt = F;
    double gBestFit = fitnessFn(gBest, gBestAcc, gBestCnt);

    for (int i = 0; i < swarmSize; ++i) {
        for (int f = 0; f < F; ++f) {
            pos[i][f] = bitD(rng);
            vel[i][f] = vInit(rng);
            pBest[i][f] = pos[i][f];
        }
        double acc = 0.0;
        int cnt = 0;
        pBestFit[i] = fitnessFn(pos[i], acc, cnt);
        if (pBestFit[i] > gBestFit) {
            gBestFit = pBestFit[i];
            gBest = pos[i];
            gBestAcc = acc;
            gBestCnt = cnt;
        }
    }

    std::ofstream csv("44_feature_selection_bpso.csv");
    csv << "Iteration,gBestAccuracy,SelectedFeatures,gBestFitness\n";

    std::cout << "\n--- Binary PSO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        for (int i = 0; i < swarmSize; ++i) {
            for (int f = 0; f < F; ++f) {
                double r1 = u01(rng), r2 = u01(rng);
                vel[i][f] = w * vel[i][f]
                            + c1 * r1 * static_cast<double>(pBest[i][f] - pos[i][f])
                            + c2 * r2 * static_cast<double>(gBest[f] - pos[i][f]);
                vel[i][f] = std::max(-4.0, std::min(4.0, vel[i][f]));
                double probOne = sigmoid(vel[i][f]);
                pos[i][f] = (u01(rng) < probOne) ? 1 : 0;
            }
            double acc = 0.0;
            int cnt = 0;
            double fit = fitnessFn(pos[i], acc, cnt);
            if (fit > pBestFit[i]) {
                pBestFit[i] = fit;
                pBest[i] = pos[i];
            }
            if (fit > gBestFit) {
                gBestFit = fit;
                gBest = pos[i];
                gBestAcc = acc;
                gBestCnt = cnt;
            }
        }
        csv << it << "," << std::fixed << std::setprecision(4) << gBestAcc
            << "," << gBestCnt << "," << gBestFit << "\n";
        if (it == 1 || it % 5 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | Accuracy: " << std::fixed << std::setprecision(1) << (gBestAcc * 100.0)
                      << "% | Features: " << gBestCnt << "/20 | Fitness: "
                      << std::setprecision(4) << gBestFit << "\n";
        }
    }
    csv.close();

    std::cout << "\n================ FEATURE SELECTION RESULT ================\n";
    std::cout << "All 20 Features      : Accuracy = " << std::fixed << std::setprecision(1) << (allAcc * 100.0) << "% (20 features)\n";
    std::cout << "BPSO Selected Subset : Accuracy = " << (gBestAcc * 100.0) << "% (" << gBestCnt << " features)\n";
    std::cout << "Binary Vector        : ";
    for (int b : gBest) std::cout << b;
    std::cout << "\nSelected Feature IDs : ";
    for (int f = 0; f < F; ++f) if (gBest[f]) std::cout << "F" << f << " ";
    std::cout << "\nFitness CSV Saved    : 44_feature_selection_bpso.csv\n";
    std::cout << "==========================================================\n";

    return 0;
}
