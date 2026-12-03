/*
 * Problem 32: Feature Selection for Classification using Genetic Algorithm
 *
 * Problem Statement:
 * A machine learning dataset contains 20 input features. Some features are
 * irrelevant or redundant, and using all features may increase computational
 * complexity. Develop a GA to identify an optimal subset of features that
 * maximizes classification accuracy while minimizing the number of selected features.
 *
 * Self-contained simulation: Generates a 150-sample 20-feature binary dataset
 * (features 0..4 informative, 5..19 noisy/redundant) and trains a linear logistic
 * classifier to compare all 20 features vs GA-selected subset.
 */

#include <iostream>
#include <vector>
#include <cmath>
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

static double evaluateFeatureSubset(const std::vector<int>& mask,
                                      const Dataset& train,
                                      const Dataset& test) {
    int d = static_cast<int>(mask.size());
    int selected = 0;
    for (int f : mask) selected += f;
    if (selected == 0) return 0.0;

    std::vector<double> w(d, 0.0);
    double bias = 0.0;
    const double lr = 0.12;
    const int epochs = 40;

    for (int ep = 0; ep < epochs; ++ep) {
        for (size_t i = 0; i < train.X.size(); ++i) {
            double z = bias;
            for (int j = 0; j < d; ++j) {
                if (mask[j]) z += w[j] * train.X[i][j];
            }
            double pred = sigmoid(z);
            double err = pred - static_cast<double>(train.y[i]);
            bias -= lr * err;
            for (int j = 0; j < d; ++j) {
                if (mask[j]) w[j] -= lr * err * train.X[i][j];
            }
        }
    }

    int correct = 0;
    for (size_t i = 0; i < test.X.size(); ++i) {
        double z = bias;
        for (int j = 0; j < d; ++j) {
            if (mask[j]) z += w[j] * test.X[i][j];
        }
        int predLabel = (sigmoid(z) >= 0.5) ? 1 : 0;
        if (predLabel == test.y[i]) ++correct;
    }
    return static_cast<double>(correct) / static_cast<double>(test.X.size());
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : 20-Feature Machine Learning Feature Selection\n";
    std::cout << "Algorithm     : Binary Genetic Algorithm\n";
    std::cout << "=================================================================\n\n";

    const int NUM_FEATURES = 20;
    const int TRAIN_N = 100;
    const int TEST_N = 50;

    // Generate synthetic dataset: true signal depends on features 0..4
    std::mt19937 dataRng(1234);
    std::normal_distribution<double> norm(0.0, 1.0);

    auto makeData = [&](int n) {
        Dataset ds;
        ds.X.assign(n, std::vector<double>(NUM_FEATURES, 0.0));
        ds.y.assign(n, 0);
        for (int i = 0; i < n; ++i) {
            for (int f = 0; f < NUM_FEATURES; ++f) ds.X[i][f] = norm(dataRng);
            // Features 5, 6 are redundant linear combinations; 7..19 are pure noise
            ds.X[i][5] = ds.X[i][0] + 0.2 * norm(dataRng);
            ds.X[i][6] = ds.X[i][1] - 0.2 * norm(dataRng);
            double score = 1.6 * ds.X[i][0] - 1.3 * ds.X[i][1] + 1.1 * ds.X[i][2]
                           + 0.9 * ds.X[i][3] - 1.0 * ds.X[i][4] + 0.25 * norm(dataRng);
            ds.y[i] = (score > 0.0) ? 1 : 0;
        }
        return ds;
    };

    Dataset trainDs = makeData(TRAIN_N);
    Dataset testDs = makeData(TEST_N);

    std::vector<int> allMask(NUM_FEATURES, 1);
    double allAcc = evaluateFeatureSubset(allMask, trainDs, testDs);

    std::cout << "Dataset: 20 Features (100 Train, 50 Test samples; simulated synthetic data)\n";
    std::cout << "Enter GA generations (0 for default 40): ";
    int generations = 40;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 500) generations = inp;

    const int popSize = 36;
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> bitDist(0, 1);
    std::uniform_int_distribution<int> popDist(0, popSize - 1);
    std::uniform_int_distribution<int> featDist(0, NUM_FEATURES - 1);
    std::uniform_real_distribution<double> prob(0.0, 1.0);

    std::vector<std::vector<int>> pop(popSize, std::vector<int>(NUM_FEATURES));
    for (int i = 0; i < popSize; ++i) {
        for (int f = 0; f < NUM_FEATURES; ++f) pop[i][f] = bitDist(rng);
    }

    auto calcFitness = [&](const std::vector<int>& mask, double& accOut, int& cntOut) {
        cntOut = 0;
        for (int b : mask) cntOut += b;
        accOut = evaluateFeatureSubset(mask, trainDs, testDs);
        return accOut - 0.015 * (static_cast<double>(cntOut) / NUM_FEATURES);
    };

    std::vector<int> bestChrom = allMask;
    double bestAcc = allAcc;
    int bestCnt = NUM_FEATURES;
    double bestFit = calcFitness(bestChrom, bestAcc, bestCnt);

    std::ofstream csv("32_feature_selection_ga.csv");
    csv << "Generation,BestAccuracy,SelectedFeatures,BestFitness\n";

    std::cout << "\n--- Generation Progress ---\n";
    for (int gen = 1; gen <= generations; ++gen) {
        std::vector<double> fits(popSize);
        for (int i = 0; i < popSize; ++i) {
            double acc = 0.0;
            int cnt = 0;
            fits[i] = calcFitness(pop[i], acc, cnt);
            if (fits[i] > bestFit) {
                bestFit = fits[i];
                bestAcc = acc;
                bestCnt = cnt;
                bestChrom = pop[i];
            }
        }
        csv << gen << "," << std::fixed << std::setprecision(4) << bestAcc
            << "," << bestCnt << "," << bestFit << "\n";

        if (gen == 1 || gen % 5 == 0 || gen == generations) {
            std::cout << "  Gen " << std::setw(2) << gen
                      << " | Accuracy: " << std::fixed << std::setprecision(1) << (bestAcc * 100.0)
                      << "% | Features: " << bestCnt << "/20 | Fitness: "
                      << std::setprecision(4) << bestFit << "\n";
        }

        auto selectParent = [&]() -> const std::vector<int>& {
            int b = popDist(rng);
            for (int k = 0; k < 3; ++k) {
                int c = popDist(rng);
                if (fits[c] > fits[b]) b = c;
            }
            return pop[b];
        };

        std::vector<std::vector<int>> nextPop;
        nextPop.push_back(bestChrom);
        while (static_cast<int>(nextPop.size()) < popSize) {
            const auto& p1 = selectParent();
            const auto& p2 = selectParent();
            std::vector<int> child = p1;
            if (prob(rng) < 0.8) {
                int cut = featDist(rng);
                for (int f = cut; f < NUM_FEATURES; ++f) child[f] = p2[f];
            }
            for (int f = 0; f < NUM_FEATURES; ++f) {
                if (prob(rng) < 0.08) child[f] = 1 - child[f];
            }
            nextPop.push_back(child);
        }
        pop = nextPop;
    }
    csv.close();

    std::cout << "\n================ FEATURE SELECTION COMPARISON ================\n";
    std::cout << "All 20 Features      : Accuracy = " << std::fixed << std::setprecision(1)
              << (allAcc * 100.0) << "% (20 features)\n";
    std::cout << "GA-Selected Subset   : Accuracy = " << (bestAcc * 100.0)
              << "% (" << bestCnt << " features)\n";
    std::cout << "Binary Chromosome    : ";
    for (int b : bestChrom) std::cout << b;
    std::cout << "\nSelected Feature IDs : ";
    for (int f = 0; f < NUM_FEATURES; ++f) {
        if (bestChrom[f]) std::cout << "F" << f << " ";
    }
    std::cout << "\nFitness CSV Saved    : 32_feature_selection_ga.csv\n";
    std::cout << "==============================================================\n";

    return 0;
}
