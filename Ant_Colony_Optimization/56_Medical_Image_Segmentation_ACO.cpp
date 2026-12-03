/*
 * Problem 56: Medical Image Multi-Region Segmentation using ACO
 *
 * Problem Statement:
 * A medical imaging application needs to segment an image into multiple regions
 * based on pixel intensity. Develop an ACO-based image segmentation system to
 * identify suitable intensity thresholds.
 *
 * Self-contained simulation: Generates a 16x16 medical phantom grayscale image,
 * applies ACO over threshold combinations maximizing Otsu's between-class variance,
 * writes original/segmented PGM files, and displays ASCII comparison.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

static double otsuVariance(int t1, int t2, const std::vector<double>& prob, double globalMean) {
    if (t1 >= t2) return -1.0;
    double w0 = 0.0, mu0 = 0.0, w1 = 0.0, mu1 = 0.0, w2 = 0.0, mu2 = 0.0;
    for (int i = 0; i <= t1; ++i) { w0 += prob[i]; mu0 += i * prob[i]; }
    for (int i = t1 + 1; i <= t2; ++i) { w1 += prob[i]; mu1 += i * prob[i]; }
    for (int i = t2 + 1; i < 256; ++i) { w2 += prob[i]; mu2 += i * prob[i]; }
    if (w0 < 1e-9 || w1 < 1e-9 || w2 < 1e-9) return 0.0;
    mu0 /= w0; mu1 /= w1; mu2 /= w2;
    return w0 * (mu0 - globalMean) * (mu0 - globalMean)
         + w1 * (mu1 - globalMean) * (mu1 - globalMean)
         + w2 * (mu2 - globalMean) * (mu2 - globalMean);
}

static void writePGM(const std::string& path, const std::vector<std::vector<int>>& img) {
    std::ofstream f(path);
    f << "P2\n" << img[0].size() << " " << img.size() << "\n255\n";
    for (size_t r = 0; r < img.size(); ++r) {
        for (size_t c = 0; c < img[r].size(); ++c) {
            f << img[r][c] << (c + 1 < img[r].size() ? " " : "");
        }
        f << "\n";
    }
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Medical Image Multi-Region Segmentation\n";
    std::cout << "Algorithm     : Ant Colony Optimization (ACO + Otsu Variance)\n";
    std::cout << "=================================================================\n\n";

    const int H = 16, W = 16;
    std::mt19937 imgRng(512);
    std::normal_distribution<double> noise(0.0, 6.0);
    std::vector<std::vector<int>> image(H, std::vector<int>(W, 0));
    for (int r = 0; r < H; ++r) {
        for (int c = 0; c < W; ++c) {
            double dist = std::sqrt((r - 7.5) * (r - 7.5) + (c - 7.5) * (c - 7.5));
            int base = 30;
            if (dist <= 6.2) base = 125;
            if (dist <= 2.6) base = 220;
            image[r][c] = std::max(0, std::min(255, static_cast<int>(std::round(base + noise(imgRng)))));
        }
    }

    std::vector<double> prob(256, 0.0);
    for (int r = 0; r < H; ++r)
        for (int c = 0; c < W; ++c)
            prob[image[r][c]] += 1.0 / (H * W);

    double globalMean = 0.0;
    for (int i = 0; i < 256; ++i) globalMean += i * prob[i];

    // Discretize threshold bins every 5 intensity levels (5..250 -> 50 bins) for clean ACO pheromone table
    const int BINS = 50;
    std::vector<int> binVal(BINS);
    for (int i = 0; i < BINS; ++i) binVal[i] = 5 + i * 5;

    std::vector<double> tauT1(BINS, 1.0), tauT2(BINS, 1.0);
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> u01(0.0, 1.0);

    int maxIter = 40;
    std::cout << "Enter ACO iterations (0 for default 40): ";
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 300) maxIter = inp;

    const int numAnts = 25;
    const double rho = 0.2;
    int bestT1 = 60, bestT2 = 160;
    double bestVar = -1.0;

    std::ofstream csv("56_image_seg_aco.csv");
    csv << "Iteration,BestOtsuVariance,T1,T2\n";

    std::cout << "\n--- ACO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        std::vector<int> antB1(numAnts), antB2(numAnts);
        std::vector<double> antVar(numAnts, 0.0);

        for (int a = 0; a < numAnts; ++a) {
            double sum1 = 0.0;
            for (int i = 0; i < BINS - 2; ++i) sum1 += tauT1[i];
            double r1 = u01(rng) * sum1, cum1 = 0.0;
            int b1 = 0;
            for (int i = 0; i < BINS - 2; ++i) {
                cum1 += tauT1[i];
                if (cum1 >= r1) { b1 = i; break; }
            }

            double sum2 = 0.0;
            for (int j = b1 + 2; j < BINS; ++j) sum2 += tauT2[j];
            double r2 = u01(rng) * sum2, cum2 = 0.0;
            int b2 = b1 + 2;
            for (int j = b1 + 2; j < BINS; ++j) {
                cum2 += tauT2[j];
                if (cum2 >= r2) { b2 = j; break; }
            }

            antB1[a] = b1;
            antB2[a] = b2;
            antVar[a] = otsuVariance(binVal[b1], binVal[b2], prob, globalMean);

            if (antVar[a] > bestVar) {
                bestVar = antVar[a];
                bestT1 = binVal[b1];
                bestT2 = binVal[b2];
            }
        }

        for (int i = 0; i < BINS; ++i) {
            tauT1[i] = std::max(0.05, (1.0 - rho) * tauT1[i]);
            tauT2[i] = std::max(0.05, (1.0 - rho) * tauT2[i]);
        }
        for (int a = 0; a < numAnts; ++a) {
            double dep = antVar[a] / 1000.0;
            tauT1[antB1[a]] += dep;
            tauT2[antB2[a]] += dep;
        }

        csv << it << "," << std::fixed << std::setprecision(2) << bestVar << "," << bestT1 << "," << bestT2 << "\n";
        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | Thresholds: (" << bestT1 << ", " << bestT2
                      << ") | Otsu Variance: " << std::fixed << std::setprecision(2) << bestVar << "\n";
        }
    }
    csv.close();

    std::vector<std::vector<int>> seg(H, std::vector<int>(W, 0));
    int c0 = 0, c1 = 0, c2 = 0;
    for (int r = 0; r < H; ++r) {
        for (int c = 0; c < W; ++c) {
            if (image[r][c] <= bestT1) { seg[r][c] = 0; ++c0; }
            else if (image[r][c] <= bestT2) { seg[r][c] = 128; ++c1; }
            else { seg[r][c] = 255; ++c2; }
        }
    }
    writePGM("56_original_medical.pgm", image);
    writePGM("56_segmented_medical.pgm", seg);

    std::cout << "\n================ SEGMENTATION RESULT ================\n";
    std::cout << "Segmented Region Map (.=Bg, o=Tissue, @=DenseCore):\n";
    for (int r = 0; r < H; ++r) {
        std::cout << "  ";
        for (int c = 0; c < W; ++c) {
            if (seg[r][c] == 0) std::cout << ". ";
            else if (seg[r][c] == 128) std::cout << "o ";
            else std::cout << "@ ";
        }
        std::cout << "\n";
    }
    std::cout << "\nOptimized Thresholds : T1 = " << bestT1 << ", T2 = " << bestT2 << "\n";
    std::cout << "Otsu Variance        : " << std::fixed << std::setprecision(2) << bestVar << "\n";
    std::cout << "Pixel Distribution   : Bg=" << c0 << ", Tissue=" << c1 << ", Core=" << c2 << "\n";
    std::cout << "Files Saved          : 56_original_medical.pgm, 56_segmented_medical.pgm, 56_image_seg_aco.csv\n";
    std::cout << "=====================================================\n";

    return 0;
}
