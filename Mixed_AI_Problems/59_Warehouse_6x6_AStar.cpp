/*
 * Problem 59: 6x6 Warehouse Autonomous Robot Navigation using A* Search
 *
 * Problem Statement:
 * An autonomous robot must transport a package from a storage location (S) to a
 * dispatch station (G) on a 6x6 warehouse grid (0=free, 1=obstacle).
 * Moves: up, down, left, right.
 * Implement an A* search-based navigation system to find a path from S to G.
 * Displays OPEN and CLOSED lists after each iteration and the grid with optimal path.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <limits>
#include <string>

struct Cell { int r, c; };
struct AStarCell { int r, c, g, h, f; };

static int manhattan(int r1, int c1, int r2, int c2) {
    return std::abs(r1 - r2) + std::abs(c1 - c2);
}

static void printOpenClosed(int iter,
                            const std::vector<AStarCell>& openList,
                            const std::vector<AStarCell>& closedList) {
    std::cout << "--- Iteration " << iter << " ---\n";
    std::vector<AStarCell> sOpen = openList;
    std::sort(sOpen.begin(), sOpen.end(), [](const AStarCell& a, const AStarCell& b) {
        return a.f < b.f;
    });
    std::cout << "  OPEN   : ";
    if (sOpen.empty()) std::cout << "(empty)";
    for (size_t i = 0; i < sOpen.size(); ++i) {
        std::cout << "(" << sOpen[i].r << "," << sOpen[i].c << ")[g=" << sOpen[i].g
                  << ",h=" << sOpen[i].h << ",f=" << sOpen[i].f << "]";
        if (i + 1 < sOpen.size()) std::cout << ", ";
    }
    std::cout << "\n  CLOSED : ";
    if (closedList.empty()) std::cout << "(empty)";
    for (size_t i = 0; i < closedList.size(); ++i) {
        std::cout << "(" << closedList[i].r << "," << closedList[i].c << ")[f=" << closedList[i].f << "]";
        if (i + 1 < closedList.size()) std::cout << ", ";
    }
    std::cout << "\n";
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : 6x6 Warehouse Robot Navigation (A* Search)\n";
    std::cout << "Algorithm     : A* Search (Manhattan Distance Heuristic)\n";
    std::cout << "=================================================================\n\n";

    const int N = 6;
    std::vector<std::vector<int>> grid(N, std::vector<int>(N, 0));
    Cell start{0, 0}, goal{5, 5};

    std::cout << "Select input mode:\n"
              << "  1. Use built-in 6x6 warehouse grid (default)\n"
              << "  2. Enter custom 6x6 grid (0/1), S, and G\n"
              << "Choice: ";
    int choice = 1;
    if (!(std::cin >> choice)) choice = 1;

    if (choice == 2) {
        std::cout << "Enter 6x6 grid values (0=free, 1=obstacle):\n";
        for (int r = 0; r < N; ++r)
            for (int c = 0; c < N; ++c)
                while (!(std::cin >> grid[r][c]) || (grid[r][c] != 0 && grid[r][c] != 1)) {
                    std::cout << "Enter 0 or 1: ";
                    std::cin.clear();
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                }
        std::cout << "Enter S (row col in 0..5): ";
        while (!(std::cin >> start.r >> start.c) || start.r < 0 || start.r >= N || start.c < 0 || start.c >= N) {
            std::cout << "Invalid S: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        std::cout << "Enter G (row col in 0..5): ";
        while (!(std::cin >> goal.r >> goal.c) || goal.r < 0 || goal.r >= N || goal.c < 0 || goal.c >= N) {
            std::cout << "Invalid G: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        grid[start.r][start.c] = 0;
        grid[goal.r][goal.c] = 0;
    } else {
        grid = {
            {0, 0, 1, 0, 0, 0},
            {0, 1, 1, 0, 1, 0},
            {0, 0, 0, 0, 1, 0},
            {1, 1, 0, 1, 0, 0},
            {0, 0, 0, 0, 0, 1},
            {0, 1, 0, 0, 0, 0}
        };
        start = {0, 0};
        goal = {5, 5};
    }

    std::cout << "\n--- Initial 6x6 Warehouse Grid ---\n";
    for (int r = 0; r < N; ++r) {
        std::cout << "  ";
        for (int c = 0; c < N; ++c) {
            if (r == start.r && c == start.c) std::cout << "S ";
            else if (r == goal.r && c == goal.c) std::cout << "G ";
            else std::cout << grid[r][c] << " ";
        }
        std::cout << "\n";
    }
    std::cout << "\n";

    const int INF = 1000000;
    std::vector<std::vector<int>> gScore(N, std::vector<int>(N, INF));
    std::vector<std::vector<bool>> closed(N, std::vector<bool>(N, false));
    std::vector<std::vector<Cell>> parent(N, std::vector<Cell>(N, {-1, -1}));

    std::vector<AStarCell> openList, closedList;
    int h0 = manhattan(start.r, start.c, goal.r, goal.c);
    gScore[start.r][start.c] = 0;
    openList.push_back({start.r, start.c, 0, h0, h0});

    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};
    int iter = 0;
    bool found = false;

    while (!openList.empty()) {
        ++iter;
        auto bestIt = std::min_element(openList.begin(), openList.end(),
            [](const AStarCell& a, const AStarCell& b) {
                if (a.f != b.f) return a.f < b.f;
                return a.h < b.h;
            });
        AStarCell cur = *bestIt;
        openList.erase(bestIt);
        if (closed[cur.r][cur.c]) continue;

        closed[cur.r][cur.c] = true;
        closedList.push_back(cur);
        std::cout << "Current Cell: (" << cur.r << "," << cur.c << ") g=" << cur.g
                  << " h=" << cur.h << " f=" << cur.f << "\n";

        if (cur.r == goal.r && cur.c == goal.c) {
            printOpenClosed(iter, openList, closedList);
            found = true;
            break;
        }

        for (int k = 0; k < 4; ++k) {
            int nr = cur.r + dr[k], nc = cur.c + dc[k];
            if (nr < 0 || nr >= N || nc < 0 || nc >= N) continue;
            if (grid[nr][nc] == 1 || closed[nr][nc]) continue;

            int tentG = cur.g + 1;
            if (tentG < gScore[nr][nc]) {
                gScore[nr][nc] = tentG;
                parent[nr][nc] = {cur.r, cur.c};
                int nh = manhattan(nr, nc, goal.r, goal.c);
                int nf = tentG + nh;
                bool updated = false;
                for (auto& op : openList) {
                    if (op.r == nr && op.c == nc) {
                        op.g = tentG; op.h = nh; op.f = nf;
                        updated = true;
                        break;
                    }
                }
                if (!updated) openList.push_back({nr, nc, tentG, nh, nf});
            }
        }
        printOpenClosed(iter, openList, closedList);
    }

    std::cout << "\n================ FINAL A* RESULT ================\n";
    if (found) {
        std::vector<Cell> path;
        Cell cur = goal;
        while (cur.r != -1 && cur.c != -1) {
            path.push_back(cur);
            cur = parent[cur.r][cur.c];
        }
        std::reverse(path.begin(), path.end());

        std::vector<std::vector<char>> disp(N, std::vector<char>(N, '0'));
        for (int r = 0; r < N; ++r)
            for (int c = 0; c < N; ++c)
                disp[r][c] = (grid[r][c] == 1) ? '1' : '0';
        for (const auto& cell : path) disp[cell.r][cell.c] = '*';
        disp[start.r][start.c] = 'S';
        disp[goal.r][goal.c] = 'G';

        std::cout << "Optimal Grid Path (* = Path, 1 = Obstacle):\n";
        for (int r = 0; r < N; ++r) {
            std::cout << "  ";
            for (int c = 0; c < N; ++c) std::cout << disp[r][c] << " ";
            std::cout << "\n";
        }
        std::cout << "\nPath Sequence  : ";
        for (size_t i = 0; i < path.size(); ++i) {
            std::cout << "(" << path[i].r << "," << path[i].c << ")"
                      << (i + 1 < path.size() ? " -> " : "");
        }
        std::cout << "\nOptimal Cost   : " << gScore[goal.r][goal.c] << " moves\n";
    } else {
        std::cout << "No path found from S to G.\n";
    }
    std::cout << "Iterations     : " << iter << "\n";
    std::cout << "Nodes Explored : " << closedList.size() << "\n";
    std::cout << "=================================================\n";

    return 0;
}
