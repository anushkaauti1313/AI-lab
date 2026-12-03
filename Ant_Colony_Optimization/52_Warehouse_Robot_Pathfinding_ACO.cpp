/*
 * Problem 52: Autonomous Warehouse Robot Pathfinding using ACO
 *
 * Problem Statement:
 * An automated robot operates in a warehouse and must transport packages between
 * storage locations while avoiding obstacles.
 * Develop an ACO-based pathfinding system to identify an efficient collision-free path.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

struct Cell {
    int r, c;
    bool operator==(const Cell& o) const { return r == o.r && c == o.c; }
};

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Warehouse Robot 2D Grid Pathfinding\n";
    std::cout << "Algorithm     : Ant Colony Optimization (ACO)\n";
    std::cout << "=================================================================\n\n";

    const int R = 8, C = 8;
    std::vector<std::vector<int>> grid = {
        {0, 0, 0, 1, 0, 0, 0, 0},
        {0, 1, 0, 1, 0, 1, 1, 0},
        {0, 1, 0, 0, 0, 0, 1, 0},
        {0, 0, 0, 1, 1, 0, 0, 0},
        {1, 1, 0, 0, 1, 0, 1, 0},
        {0, 0, 0, 1, 0, 0, 1, 0},
        {0, 1, 0, 0, 0, 1, 0, 0},
        {0, 0, 0, 1, 0, 0, 0, 0}
    };
    Cell start{0, 0}, goal{7, 7};

    std::cout << "Warehouse Grid (8x8): Start=(0,0), Goal=(7,7), #=Obstacle, .=Free\n";
    std::cout << "Enter ACO iterations (0 for default 60): ";
    int maxIter = 60;
    int inp = 0;
    if (std::cin >> inp && inp > 0 && inp <= 500) maxIter = inp;

    const int numAnts = 30;
    const double alpha = 1.0, beta = 2.5, rho = 0.25, Q = 30.0;
    std::vector<std::vector<double>> tau(R, std::vector<double>(C, 1.0));
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> u01(0.0, 1.0);

    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    std::vector<Cell> bestPath;
    int bestLen = 1000000;

    std::ofstream csv("52_warehouse_aco.csv");
    csv << "Iteration,BestPathSteps,SuccessfulAnts\n";

    std::cout << "\n--- ACO Iterations ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        std::vector<std::vector<Cell>> validPaths;

        for (int a = 0; a < numAnts; ++a) {
            std::vector<std::vector<bool>> vis(R, std::vector<bool>(C, false));
            std::vector<Cell> path = {start};
            vis[start.r][start.c] = true;
            Cell cur = start;
            bool reached = false;

            for (int step = 0; step < R * C; ++step) {
                if (cur == goal) { reached = true; break; }
                std::vector<Cell> cand;
                std::vector<double> wts;
                double sumW = 0.0;
                for (int k = 0; k < 4; ++k) {
                    int nr = cur.r + dr[k], nc = cur.c + dc[k];
                    if (nr < 0 || nr >= R || nc < 0 || nc >= C) continue;
                    if (grid[nr][nc] == 1 || vis[nr][nc]) continue;
                    double dGoal = std::sqrt(static_cast<double>((nr - goal.r) * (nr - goal.r) + (nc - goal.c) * (nc - goal.c)));
                    double eta = 1.0 / (0.5 + dGoal);
                    double w = std::pow(tau[nr][nc], alpha) * std::pow(eta, beta);
                    cand.push_back({nr, nc});
                    wts.push_back(w);
                    sumW += w;
                }
                if (cand.empty()) break;

                double r = u01(rng) * sumW, cum = 0.0;
                Cell nxt = cand.back();
                for (size_t k = 0; k < cand.size(); ++k) {
                    cum += wts[k];
                    if (cum >= r) { nxt = cand[k]; break; }
                }
                vis[nxt.r][nxt.c] = true;
                path.push_back(nxt);
                cur = nxt;
                if (cur == goal) { reached = true; break; }
            }

            if (reached) {
                validPaths.push_back(path);
                int steps = static_cast<int>(path.size()) - 1;
                if (steps < bestLen) {
                    bestLen = steps;
                    bestPath = path;
                }
            }
        }

        for (int r = 0; r < R; ++r)
            for (int c = 0; c < C; ++c)
                tau[r][c] = std::max(0.05, (1.0 - rho) * tau[r][c]);

        for (const auto& p : validPaths) {
            double dep = Q / static_cast<double>(p.size());
            for (const auto& cell : p) tau[cell.r][cell.c] += dep;
        }

        csv << it << "," << bestLen << "," << validPaths.size() << "\n";
        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | Best Path Steps: " << bestLen
                      << " | Ants Reaching Goal: " << validPaths.size() << "/" << numAnts << "\n";
        }
    }
    csv.close();

    std::cout << "\n================ OPTIMIZED WAREHOUSE PATH ================\n";
    if (!bestPath.empty()) {
        std::vector<std::vector<char>> disp(R, std::vector<char>(C, '.'));
        for (int r = 0; r < R; ++r)
            for (int c = 0; c < C; ++c)
                if (grid[r][c] == 1) disp[r][c] = '#';
        for (const auto& cell : bestPath) disp[cell.r][cell.c] = '*';
        disp[start.r][start.c] = 'S';
        disp[goal.r][goal.c] = 'G';

        for (int r = 0; r < R; ++r) {
            std::cout << "  ";
            for (int c = 0; c < C; ++c) std::cout << disp[r][c] << " ";
            std::cout << "\n";
        }
        std::cout << "\nRoute Coordinates: ";
        for (size_t i = 0; i < bestPath.size(); ++i) {
            std::cout << "(" << bestPath[i].r << "," << bestPath[i].c << ")"
                      << (i + 1 < bestPath.size() ? " -> " : "");
        }
        std::cout << "\nTotal Steps      : " << bestLen << "\n";
    } else {
        std::cout << "No collision-free path found.\n";
    }
    std::cout << "Fitness CSV Saved: 52_warehouse_aco.csv\n";
    std::cout << "==========================================================\n";

    return 0;
}
