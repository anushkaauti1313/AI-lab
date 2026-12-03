/*
 * Problem 33: Neural Network Hyperparameter Optimization using Genetic Algorithm
 *
 * Problem Statement:
 * Optimize hyperparameters of a neural network:
 * - learning rate
 * - number of hidden layers
 * - number of neurons
 * - batch size
 * Develop a Genetic Algorithm to identify an effective hyperparameter combination.
 *
 * Self-contained MLP: Implements a genuine feed-forward & backpropagation neural
 * network trained on a synthetic non-linear 2D classification dataset.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <random>
#include <iomanip>
#include <fstream>
#include <algorithm>

struct NNConfig {
    double learningRate;
    int hiddenLayers; // 1 or 2
    int hiddenNeurons;
    int batchSize;
};

struct Sample {
    double x1, x2;
    int label;
};

static double tanhAct(double z) { return std::tanh(z); }
static double sigmoid(double z) {
    if (z > 20.0) return 1.0;
    if (z < -20.0) return 0.0;
    return 1.0 / (1.0 + std::exp(-z));
}

// Train a small MLP and return validation accuracy
static double evaluateMLP(const NNConfig& cfg,
                          const std::vector<Sample>& train,
                          const std::vector<Sample>& val) {
    std::mt19937 rng(7);
    std::normal_distribution<double> wInit(0.0, 0.4);

    int h = cfg.hiddenNeurons;
    int L = cfg.hiddenLayers;

    // Layer 1: 2 -> h
    std::vector<std::vector<double>> W1(h, std::vector<double>(2));
    std::vector<double> b1(h, 0.0);
    for (int i = 0; i < h; ++i)
        for (int j = 0; j < 2; ++j) W1[i][j] = wInit(rng);

    // Optional Layer 2: h -> h
    std::vector<std::vector<double>> W2(h, std::vector<double>(h, 0.0));
    std::vector<double> b2(h, 0.0);
    if (L == 2) {
        for (int i = 0; i < h; ++i)
            for (int j = 0; j < h; ++j) W2[i][j] = wInit(rng);
    }

    // Output layer: h -> 1
    std::vector<double> Wout(h);
    double bout = 0.0;
    for (int i = 0; i < h; ++i) Wout[i] = wInit(rng);

    const int epochs = 25;
    int nTrain = static_cast<int>(train.size());

    for (int ep = 0; ep < epochs; ++ep) {
        for (int start = 0; start < nTrain; start += cfg.batchSize) {
            int end = std::min(nTrain, start + cfg.batchSize);
            int bsz = end - start;

            std::vector<std::vector<double>> gW1(h, std::vector<double>(2, 0.0));
            std::vector<double> gb1(h, 0.0);
            std::vector<std::vector<double>> gW2(h, std::vector<double>(h, 0.0));
            std::vector<double> gb2(h, 0.0);
            std::vector<double> gWout(h, 0.0);
            double gbout = 0.0;

            for (int idx = start; idx < end; ++idx) {
                double in[2] = {train[idx].x1, train[idx].x2};
                std::vector<double> a1(h), a2(h);
                for (int i = 0; i < h; ++i) {
                    a1[i] = tanhAct(W1[i][0] * in[0] + W1[i][1] * in[1] + b1[i]);
                }
                const std::vector<double>* lastH = &a1;
                if (L == 2) {
                    for (int i = 0; i < h; ++i) {
                        double s = b2[i];
                        for (int j = 0; j < h; ++j) s += W2[i][j] * a1[j];
                        a2[i] = tanhAct(s);
                    }
                    lastH = &a2;
                }

                double zOut = bout;
                for (int i = 0; i < h; ++i) zOut += Wout[i] * (*lastH)[i];
                double yHat = sigmoid(zOut);
                double dOut = yHat - static_cast<double>(train[idx].label);

                gbout += dOut;
                std::vector<double> dLast(h, 0.0);
                for (int i = 0; i < h; ++i) {
                    gWout[i] += dOut * (*lastH)[i];
                    dLast[i] = dOut * Wout[i] * (1.0 - (*lastH)[i] * (*lastH)[i]);
                }

                if (L == 2) {
                    std::vector<double> d1(h, 0.0);
                    for (int i = 0; i < h; ++i) {
                        gb2[i] += dLast[i];
                        for (int j = 0; j < h; ++j) {
                            gW2[i][j] += dLast[i] * a1[j];
                            d1[j] += dLast[i] * W2[i][j];
                        }
                    }
                    for (int i = 0; i < h; ++i) {
                        double dt = d1[i] * (1.0 - a1[i] * a1[i]);
                        gb1[i] += dt;
                        gW1[i][0] += dt * in[0];
                        gW1[i][1] += dt * in[1];
                    }
                } else {
                    for (int i = 0; i < h; ++i) {
                        gb1[i] += dLast[i];
                        gW1[i][0] += dLast[i] * in[0];
                        gW1[i][1] += dLast[i] * in[1];
                    }
                }
            }

            double step = cfg.learningRate / static_cast<double>(bsz);
            bout -= step * gbout;
            for (int i = 0; i < h; ++i) {
                Wout[i] -= step * gWout[i];
                b1[i] -= step * gb1[i];
                W1[i][0] -= step * gW1[i][0];
                W1[i][1] -= step * gW1[i][1];
                if (L == 2) {
                    b2[i] -= step * gb2[i];
                    for (int j = 0; j < h; ++j) W2[i][j] -= step * gW2[i][j];
                }
            }
        }
    }

    int correct = 0;
    for (const auto& s : val) {
        std::vector<double> a1(h), a2(h);
        for (int i = 0; i < h; ++i) {
            a1[i] = tanhAct(W1[i][0] * s.x1 + W1[i][1] * s.x2 + b1[i]);
        }
        const std::vector<double>* lastH = &a1;
        if (L == 2) {
            for (int i = 0; i < h; ++i) {
                double sum = b2[i];
                for (int j = 0; j < h; ++j) sum += W2[i][j] * a1[j];
                a2[i] = tanhAct(sum);
            }
            lastH = &a2;
        }
        double zOut = bout;
        for (int i = 0; i < h; ++i) zOut += Wout[i] * (*lastH)[i];
        int pred = (sigmoid(zOut) >= 0.5) ? 1 : 0;
        if (pred == s.label) ++correct;
    }
    return static_cast<double>(correct) / static_cast<double>(val.size());
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Neural Network Hyperparameter Optimization\n";
    std::cout << "Algorithm     : Genetic Algorithm\n";
    std::cout << "=================================================================\n\n";

    // Generate synthetic concentric non-linear classification data
    std::mt19937 dataRng(404);
    std::uniform_real_distribution<double> uDist(-1.5, 1.5);
    auto makeSamples = [&](int n) {
        std::vector<Sample> ds;
        for (int i = 0; i < n; ++i) {
            double x1 = uDist(dataRng), x2 = uDist(dataRng);
            int lbl = ((x1 * x1 + x2 * x2) < 1.15) ? 1 : 0;
            ds.push_back({x1, x2, lbl});
        }
        return ds;
    };
    auto trainSet = makeSamples(100);
    auto valSet = makeSamples(60);

    const std::vector<double> lrChoices = {0.005, 0.01, 0.05, 0.1, 0.25, 0.4};
    const std::vector<int> layerChoices = {1, 2};
    const std::vector<int> neuronChoices = {4, 6, 8, 12, 16};
    const std::vector<int> batchChoices = {4, 8, 16, 32};

    std::cout << "Search Space: LR(6) x HiddenLayers(2) x Neurons(5) x BatchSize(4)\n";
    std::cout << "Enter GA generations (0 for default 15): ";
    int generations = 15;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 200) generations = inp;

    const int popSize = 14;
    std::mt19937 rng(88);
    std::uniform_real_distribution<double> prob(0.0, 1.0);
    std::uniform_int_distribution<int> pDist(0, popSize - 1);

    auto randomConfig = [&]() {
        return NNConfig{
            lrChoices[std::uniform_int_distribution<int>(0, 5)(rng)],
            layerChoices[std::uniform_int_distribution<int>(0, 1)(rng)],
            neuronChoices[std::uniform_int_distribution<int>(0, 4)(rng)],
            batchChoices[std::uniform_int_distribution<int>(0, 3)(rng)]
        };
    };

    std::vector<NNConfig> pop(popSize);
    for (int i = 0; i < popSize; ++i) pop[i] = randomConfig();

    NNConfig baseline{0.005, 1, 4, 32};
    double baseAcc = evaluateMLP(baseline, trainSet, valSet);

    NNConfig bestCfg = baseline;
    double bestAcc = baseAcc;

    std::ofstream csv("33_nn_hyperparam_ga.csv");
    csv << "Generation,BestValAccuracy\n";

    std::cout << "\n--- Generation Progress ---\n";
    for (int gen = 1; gen <= generations; ++gen) {
        std::vector<double> accs(popSize);
        for (int i = 0; i < popSize; ++i) {
            accs[i] = evaluateMLP(pop[i], trainSet, valSet);
            if (accs[i] > bestAcc) {
                bestAcc = accs[i];
                bestCfg = pop[i];
            }
        }
        csv << gen << "," << std::fixed << std::setprecision(4) << bestAcc << "\n";
        std::cout << "  Gen " << std::setw(2) << gen
                  << " | Best Val Accuracy: " << std::fixed << std::setprecision(1)
                  << (bestAcc * 100.0) << "%  (LR=" << std::setprecision(3) << bestCfg.learningRate
                  << ", Layers=" << bestCfg.hiddenLayers << ", Neurons=" << bestCfg.hiddenNeurons
                  << ", Batch=" << bestCfg.batchSize << ")\n";

        auto selectParent = [&]() -> NNConfig {
            int b = pDist(rng);
            for (int k = 0; k < 2; ++k) {
                int c = pDist(rng);
                if (accs[c] > accs[b]) b = c;
            }
            return pop[b];
        };

        std::vector<NNConfig> nextPop;
        nextPop.push_back(bestCfg);
        while (static_cast<int>(nextPop.size()) < popSize) {
            NNConfig p1 = selectParent();
            NNConfig p2 = selectParent();
            NNConfig child = {
                (prob(rng) < 0.5) ? p1.learningRate : p2.learningRate,
                (prob(rng) < 0.5) ? p1.hiddenLayers : p2.hiddenLayers,
                (prob(rng) < 0.5) ? p1.hiddenNeurons : p2.hiddenNeurons,
                (prob(rng) < 0.5) ? p1.batchSize : p2.batchSize
            };
            if (prob(rng) < 0.25) child.learningRate = lrChoices[std::uniform_int_distribution<int>(0, 5)(rng)];
            if (prob(rng) < 0.20) child.hiddenLayers = layerChoices[std::uniform_int_distribution<int>(0, 1)(rng)];
            if (prob(rng) < 0.25) child.hiddenNeurons = neuronChoices[std::uniform_int_distribution<int>(0, 4)(rng)];
            if (prob(rng) < 0.25) child.batchSize = batchChoices[std::uniform_int_distribution<int>(0, 3)(rng)];
            nextPop.push_back(child);
        }
        pop = nextPop;
    }
    csv.close();

    std::cout << "\n================ BEST HYPERPARAMETERS ================\n";
    std::cout << "Baseline Val Accuracy  : " << std::fixed << std::setprecision(1) << (baseAcc * 100.0) << "%\n";
    std::cout << "Optimized Val Accuracy : " << (bestAcc * 100.0) << "%\n";
    std::cout << "Learning Rate          : " << std::setprecision(3) << bestCfg.learningRate << "\n";
    std::cout << "Hidden Layers          : " << bestCfg.hiddenLayers << "\n";
    std::cout << "Neurons per Layer      : " << bestCfg.hiddenNeurons << "\n";
    std::cout << "Batch Size             : " << bestCfg.batchSize << "\n";
    std::cout << "Fitness CSV Saved      : 33_nn_hyperparam_ga.csv\n";
    std::cout << "======================================================\n";

    return 0;
}
