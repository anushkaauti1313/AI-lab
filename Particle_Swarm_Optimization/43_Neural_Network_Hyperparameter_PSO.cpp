/*
 * Problem 43: Neural Network Hyperparameter Optimization using PSO
 *
 * Problem Statement:
 * Improve the classification accuracy of a neural network by optimizing its
 * hyperparameters: learning rate, number of hidden neurons, batch size, and
 * number of hidden layers using PSO.
 *
 * Self-contained MLP: Trains and validates a multi-layer perceptron on synthetic
 * 2D concentric classification data.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

struct Sample {
    double x1, x2;
    int label;
};

struct NNParams {
    double lr;
    int neurons;
    int batchSize;
    int layers;
};

static double sigmoid(double z) {
    if (z > 20.0) return 1.0;
    if (z < -20.0) return 0.0;
    return 1.0 / (1.0 + std::exp(-z));
}

static double clampVal(double v, double lo, double hi) {
    return std::max(lo, std::min(hi, v));
}

static NNParams decodeParticle(const std::vector<double>& pos) {
    double lr = clampVal(pos[0], 0.005, 0.45);
    int neurons = static_cast<int>(std::round(clampVal(pos[1], 4.0, 16.0)));
    int batch = static_cast<int>(std::round(clampVal(pos[2], 4.0, 32.0)));
    int layers = (pos[3] >= 1.5) ? 2 : 1;
    return {lr, neurons, batch, layers};
}

static double evaluateNN(const NNParams& p,
                         const std::vector<Sample>& train,
                         const std::vector<Sample>& val) {
    std::mt19937 rng(7);
    std::normal_distribution<double> wInit(0.0, 0.4);

    int h = p.neurons;
    std::vector<std::vector<double>> W1(h, std::vector<double>(2));
    std::vector<double> b1(h, 0.0);
    for (int i = 0; i < h; ++i) {
        W1[i][0] = wInit(rng);
        W1[i][1] = wInit(rng);
    }

    std::vector<std::vector<double>> W2(h, std::vector<double>(h, 0.0));
    std::vector<double> b2(h, 0.0);
    if (p.layers == 2) {
        for (int i = 0; i < h; ++i)
            for (int j = 0; j < h; ++j) W2[i][j] = wInit(rng);
    }

    std::vector<double> Wout(h);
    double bout = 0.0;
    for (int i = 0; i < h; ++i) Wout[i] = wInit(rng);

    int nTrain = static_cast<int>(train.size());
    for (int ep = 0; ep < 25; ++ep) {
        for (int start = 0; start < nTrain; start += p.batchSize) {
            int end = std::min(nTrain, start + p.batchSize);
            int bsz = end - start;

            std::vector<std::vector<double>> gW1(h, std::vector<double>(2, 0.0));
            std::vector<double> gb1(h, 0.0);
            std::vector<std::vector<double>> gW2(h, std::vector<double>(h, 0.0));
            std::vector<double> gb2(h, 0.0);
            std::vector<double> gWout(h, 0.0);
            double gbout = 0.0;

            for (int idx = start; idx < end; ++idx) {
                double x0 = train[idx].x1, x1 = train[idx].x2;
                std::vector<double> a1(h), a2(h);
                for (int i = 0; i < h; ++i) {
                    a1[i] = std::tanh(W1[i][0] * x0 + W1[i][1] * x1 + b1[i]);
                }
                const std::vector<double>* last = &a1;
                if (p.layers == 2) {
                    for (int i = 0; i < h; ++i) {
                        double s = b2[i];
                        for (int j = 0; j < h; ++j) s += W2[i][j] * a1[j];
                        a2[i] = std::tanh(s);
                    }
                    last = &a2;
                }

                double zOut = bout;
                for (int i = 0; i < h; ++i) zOut += Wout[i] * (*last)[i];
                double dOut = sigmoid(zOut) - static_cast<double>(train[idx].label);
                gbout += dOut;

                std::vector<double> dLast(h, 0.0);
                for (int i = 0; i < h; ++i) {
                    gWout[i] += dOut * (*last)[i];
                    dLast[i] = dOut * Wout[i] * (1.0 - (*last)[i] * (*last)[i]);
                }

                if (p.layers == 2) {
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
                        gW1[i][0] += dt * x0;
                        gW1[i][1] += dt * x1;
                    }
                } else {
                    for (int i = 0; i < h; ++i) {
                        gb1[i] += dLast[i];
                        gW1[i][0] += dLast[i] * x0;
                        gW1[i][1] += dLast[i] * x1;
                    }
                }
            }

            double step = p.lr / static_cast<double>(bsz);
            bout -= step * gbout;
            for (int i = 0; i < h; ++i) {
                Wout[i] -= step * gWout[i];
                b1[i] -= step * gb1[i];
                W1[i][0] -= step * gW1[i][0];
                W1[i][1] -= step * gW1[i][1];
                if (p.layers == 2) {
                    b2[i] -= step * gb2[i];
                    for (int j = 0; j < h; ++j) W2[i][j] -= step * gW2[i][j];
                }
            }
        }
    }

    int correct = 0;
    for (const auto& s : val) {
        std::vector<double> a1(h), a2(h);
        for (int i = 0; i < h; ++i) a1[i] = std::tanh(W1[i][0] * s.x1 + W1[i][1] * s.x2 + b1[i]);
        const std::vector<double>* last = &a1;
        if (p.layers == 2) {
            for (int i = 0; i < h; ++i) {
                double sum = b2[i];
                for (int j = 0; j < h; ++j) sum += W2[i][j] * a1[j];
                a2[i] = std::tanh(sum);
            }
            last = &a2;
        }
        double zOut = bout;
        for (int i = 0; i < h; ++i) zOut += Wout[i] * (*last)[i];
        if ((sigmoid(zOut) >= 0.5 ? 1 : 0) == s.label) ++correct;
    }
    return static_cast<double>(correct) / static_cast<double>(val.size());
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Neural Network Hyperparameter Optimization (PSO)\n";
    std::cout << "Algorithm     : Particle Swarm Optimization\n";
    std::cout << "=================================================================\n\n";

    std::mt19937 dRng(404);
    std::uniform_real_distribution<double> uDist(-1.5, 1.5);
    auto genSamples = [&](int n) {
        std::vector<Sample> ds;
        for (int i = 0; i < n; ++i) {
            double x1 = uDist(dRng), x2 = uDist(dRng);
            ds.push_back({x1, x2, ((x1 * x1 + x2 * x2) < 1.15) ? 1 : 0});
        }
        return ds;
    };
    auto trainSet = genSamples(100);
    auto valSet = genSamples(60);

    NNParams baseline{0.005, 4, 32, 1};
    double baseAcc = evaluateNN(baseline, trainSet, valSet);

    std::cout << "Enter PSO iterations (0 for default 12): ";
    int maxIter = 12;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 100) maxIter = inp;

    const int swarmSize = 12;
    const double lo[4] = {0.005, 4.0, 4.0, 1.0};
    const double hi[4] = {0.45, 16.0, 32.0, 2.0};
    const double w = 0.72, c1 = 1.49, c2 = 1.49;

    std::mt19937 rng(42);
    std::uniform_real_distribution<double> u01(0.0, 1.0);

    std::vector<std::vector<double>> pos(swarmSize, std::vector<double>(4));
    std::vector<std::vector<double>> vel(swarmSize, std::vector<double>(4));
    std::vector<std::vector<double>> pBest(swarmSize, std::vector<double>(4));
    std::vector<double> pBestAcc(swarmSize, 0.0);

    std::vector<double> gBest(4);
    double gBestAcc = -1.0;

    for (int i = 0; i < swarmSize; ++i) {
        for (int d = 0; d < 4; ++d) {
            pos[i][d] = lo[d] + u01(rng) * (hi[d] - lo[d]);
            vel[i][d] = (u01(rng) - 0.5) * 0.2 * (hi[d] - lo[d]);
            pBest[i][d] = pos[i][d];
        }
        pBestAcc[i] = evaluateNN(decodeParticle(pos[i]), trainSet, valSet);
        if (pBestAcc[i] > gBestAcc) {
            gBestAcc = pBestAcc[i];
            gBest = pos[i];
        }
    }

    std::ofstream csv("43_nn_hyperparam_pso.csv");
    csv << "Iteration,gBestValAccuracy\n";

    std::cout << "\n--- PSO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        for (int i = 0; i < swarmSize; ++i) {
            for (int d = 0; d < 4; ++d) {
                double r1 = u01(rng), r2 = u01(rng);
                vel[i][d] = w * vel[i][d] + c1 * r1 * (pBest[i][d] - pos[i][d])
                            + c2 * r2 * (gBest[d] - pos[i][d]);
                pos[i][d] = clampVal(pos[i][d] + vel[i][d], lo[d], hi[d]);
            }
            double acc = evaluateNN(decodeParticle(pos[i]), trainSet, valSet);
            if (acc > pBestAcc[i]) {
                pBestAcc[i] = acc;
                pBest[i] = pos[i];
            }
            if (acc > gBestAcc) {
                gBestAcc = acc;
                gBest = pos[i];
            }
        }
        csv << it << "," << std::fixed << std::setprecision(4) << gBestAcc << "\n";
        NNParams bestP = decodeParticle(gBest);
        std::cout << "  Iter " << std::setw(2) << it
                  << " | gBest Val Acc: " << std::fixed << std::setprecision(1) << (gBestAcc * 100.0)
                  << "% (LR=" << std::setprecision(3) << bestP.lr << ", Neurons=" << bestP.neurons
                  << ", Batch=" << bestP.batchSize << ", Layers=" << bestP.layers << ")\n";
    }
    csv.close();

    NNParams bestP = decodeParticle(gBest);
    std::cout << "\n================ BEFORE vs AFTER PSO ================\n";
    std::cout << "Baseline Val Accuracy  : " << std::fixed << std::setprecision(1) << (baseAcc * 100.0) << "%\n";
    std::cout << "Optimized Val Accuracy : " << (gBestAcc * 100.0) << "%\n";
    std::cout << "Best Hyperparameters   : LR=" << std::setprecision(3) << bestP.lr
              << ", HiddenLayers=" << bestP.layers
              << ", Neurons=" << bestP.neurons
              << ", BatchSize=" << bestP.batchSize << "\n";
    std::cout << "Fitness CSV Saved      : 43_nn_hyperparam_pso.csv\n";
    std::cout << "=====================================================\n";

    return 0;
}
