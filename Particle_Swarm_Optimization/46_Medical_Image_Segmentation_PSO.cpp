/*
 * Problem 46: Medical Image Multi-Threshold Segmentation using PSO (Otsu's Criterion)
 *
 * Problem Statement:
 * A medical imaging application needs to segment an image into different regions
 * based on pixel intensity. Develop a PSO-based image segmentation system to
 * identify optimal intensity thresholds using Otsu's between-class variance.
 *
 * Self-contained image simulation: Generates a 16x16 medical phantom grayscale
 * image (background, soft tissue, bone/lesion regions) and saves original &
 * segmented PGM files plus console ASCII visualization.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

// Compute Otsu's multi-level between-class variance for 2 thresholds (3 regions)
static double otsuBetweenClassVariance(int t1, int t2,
                                       const std::vector<double>& prob,
                                       double globalMean) {
    if (t1 >= t2) return -1.0;

    double w0 = 0.0, mu0 = 0.0;
    for (int i = 0; i <= t1; ++i) { w0 += prob[i]; mu0 += i * prob[i]; }

    double w1 = 0.0, mu1 = 0.0;
    for (int i = t1 + 1; i <= t2; ++i) { w1 += prob[i]; mu1 += i * prob[i]; }

    double w2 = 0.0, mu2 = 0.0;
    for (int i = t2 + 1; i < 256; ++i) { w2 += prob[i]; mu2 += i * prob[i]; }

    if (w0 < 1e-9 || w1 < 1e-9 || w2 < 1e-9) return 0.0;

    mu0 /= w0;
    mu1 /= w1;
    mu2 /= w2;

    return w0 * (mu0 - globalMean) * (mu0 - globalMean)
         + w1 * (mu1 - globalMean) * (mu1 - globalMean)
         + w2 * (mu2 - globalMean) * (mu2 - globalMean);
}

static void savePGM(const std::string& filename, const std::vector<std::vector<int>>& img) {
    int h = static_cast<int>(img.size());
    int w = static_cast<int>(img[0].size());
    std::ofstream out(filename);
    out << "P2\n" << w << " " << h << "\n255\n";
    for (int r = 0; r < h; ++r) {
        for (int c = 0; c < w; ++c) {
            out << img[r][c] << (c + 1 < w ? " " : "");
        }
        out << "\n";
    }
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Medical Image Multi-Region Segmentation\n";
    std::cout << "Algorithm     : Particle Swarm Optimization (Otsu Variance)\n";
    std::cout << "=================================================================\n\n";

    // Generate 16x16 synthetic medical MRI/CT phantom (3 intensity classes + slight noise)
    const int H = 16, W = 16;
    std::mt19937 imgRng(512);
    std::normal_distribution<double> noise(0.0, 6.0);
    std::vector<std::vector<int>> image(H, std::vector<int>(W, 0));

    for (int r = 0; r < H; ++r) {
        for (int c = 0; c < W; ++c) {
            double dr = r - 7.5, dc = c - 7.5;
            double dist = std::sqrt(dr * dr + dc * dc);
            int base = 30;               // Dark background
            if (dist <= 6.2) base = 125; // Soft tissue region
            if (dist <= 2.6) base = 220; // Dense core / lesion
            int px = static_cast<int>(std::round(base + noise(imgRng)));
            image[r][c] = std::max(0, std::min(255, px));
        }
    }

    // Build normalized intensity histogram
    std::vector<double> prob(256, 0.0);
    double totalPixels = static_cast<double>(H * W);
    for (int r = 0; r < H; ++r)
        for (int c = 0; c < W; ++c)
            prob[image[r][c]] += 1.0 / totalPixels;

    double globalMean = 0.0;
    for (int i = 0; i < 256; ++i) globalMean += i * prob[i];

    std::cout << "Image Size: " << H << "x" << W << " (8-bit grayscale, 3 target regions, 2 thresholds)\n";
    std::cout << "Enter PSO iterations (0 for default 50): ";
    int maxIter = 50;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 300) maxIter = inp;

    const int swarmSize = 30;
    const double w = 0.72, c1 = 1.49, c2 = 1.49;

    std::mt19937 rng(42);
    std::uniform_real_distribution<double> tDist(10.0, 245.0), vDist(-10.0, 10.0), u01(0.0, 1.0);

    std::vector<std::vector<double>> pos(swarmSize, std::vector<double>(2));
    std::vector<std::vector<double>> vel(swarmSize, std::vector<double>(2));
    std::vector<std::vector<double>> pBest(swarmSize, std::vector<double>(2));
    std::vector<double> pBestVar(swarmSize, -1.0);

    std::vector<double> gBest(2, 0.0);
    double gBestVar = -1.0;

    auto evalPos = [&](const std::vector<double>& p) {
        int a = static_cast<int>(std::round(std::min(p[0], p[1])));
        int b = static_cast<int>(std::round(std::max(p[0], p[1])));
        return otsuBetweenClassVariance(a, b, prob, globalMean);
    };

    for (int i = 0; i < swarmSize; ++i) {
        pos[i][0] = tDist(rng);
        pos[i][1] = tDist(rng);
        if (pos[i][0] > pos[i][1]) std::swap(pos[i][0], pos[i][1]);
        vel[i][0] = vDist(rng);
        vel[i][1] = vDist(rng);
        pBest[i] = pos[i];
        pBestVar[i] = evalPos(pos[i]);
        if (pBestVar[i] > gBestVar) {
            gBestVar = pBestVar[i];
            gBest = pos[i];
        }
    }

    std::ofstream csv("46_image_seg_pso.csv");
    csv << "Iteration,gBestOtsuVariance,T1,T2\n";

    std::cout << "\n--- PSO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        for (int i = 0; i < swarmSize; ++i) {
            for (int d = 0; d < 2; ++d) {
                double r1 = u01(rng), r2 = u01(rng);
                vel[i][d] = w * vel[i][d] + c1 * r1 * (pBest[i][d] - pos[i][d])
                            + c2 * r2 * (gBest[d] - pos[i][d]);
                vel[i][d] = std::max(-20.0, std::min(20.0, vel[i][d]));
                pos[i][d] = std::max(1.0, std::min(254.0, pos[i][d] + vel[i][d]));
            }
            if (pos[i][0] > pos[i][1]) std::swap(pos[i][0], pos[i][1]);

            double v = evalPos(pos[i]);
            if (v > pBestVar[i]) {
                pBestVar[i] = v;
                pBest[i] = pos[i];
            }
            if (v > gBestVar) {
                gBestVar = v;
                gBest = pos[i];
            }
        }
        int t1 = static_cast<int>(std::round(gBest[0]));
        int t2 = static_cast<int>(std::round(gBest[1]));
        csv << it << "," << std::fixed << std::setprecision(2) << gBestVar << "," << t1 << "," << t2 << "\n";
        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | Thresholds: (" << t1 << ", " << t2
                      << ") | Otsu Variance: " << std::fixed << std::setprecision(2) << gBestVar << "\n";
        }
    }
    csv.close();

    int T1 = static_cast<int>(std::round(std::min(gBest[0], gBest[1])));
    int T2 = static_cast<int>(std::round(std::max(gBest[0], gBest[1])));

    std::vector<std::vector<int>> segmented(H, std::vector<int>(W, 0));
    int countR0 = 0, countR1 = 0, countR2 = 0;
    for (int r = 0; r < H; ++r) {
        for (int c = 0; c < W; ++c) {
            if (image[r][c] <= T1) { segmented[r][c] = 0; ++countR0; }
            else if (image[r][c] <= T2) { segmented[r][c] = 128; ++countR1; }
            else { segmented[r][c] = 255; ++countR2; }
        }
    }

    savePGM("46_original_medical.pgm", image);
    savePGM("46_segmented_medical.pgm", segmented);

    std::cout << "\n================ SEGMENTATION COMPARISON ================\n";
    std::cout << "Original Intensity Grid (Sampled) vs Segmented Regions (.=Bg, o=Tissue, @=Core):\n";
    for (int r = 0; r < H; ++r) {
        std::cout << "  ";
        for (int c = 0; c < W; ++c) {
            if (segmented[r][c] == 0) std::cout << ". ";
            else if (segmented[r][c] == 128) std::cout << "o ";
            else std::cout << "@ ";
        }
        std::cout << "\n";
    }
    std::cout << "\nOptimal Intensity Thresholds : T1 = " << T1 << ", T2 = " << T2 << "\n";
    std::cout << "Otsu Between-Class Variance  : " << std::fixed << std::setprecision(2) << gBestVar << "\n";
    std::cout << "Region Pixel Counts          : Background=" << countR0
              << ", Tissue=" << countR1 << ", Core=" << countR2 << "\n";
    std::cout << "Output Files                 : 46_original_medical.pgm, 46_segmented_medical.pgm, 46_image_seg_pso.csv\n";
    std::cout << "=========================================================\n";

    return 0;
}
