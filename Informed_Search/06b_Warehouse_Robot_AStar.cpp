/*
 * Additional Unnumbered Problem (between 6 and 7):
 * Autonomous Warehouse Robot Pathfinding using A* Search
 *
 * Problem Statement:
 * An autonomous robot in a warehouse must move from its starting position to a
 * target storage location while avoiding obstacles.
 * Implement A* search to find the shortest collision-free path.
 * Expected output: Grid representation with the optimal path. Show OPEN and CLOSED
 * lists after each iteration.
 *
 * Heuristic: Manhattan Distance |r1 - r2| + |c1 - c2| (admissible for 4-directional grid)
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <limits>
#include <string>

struct Cell {
    int r;
    int c;
};

struct GridAStarNode {
    int r, c;
    int g, h, f;
};

static int manhattan(int r1, int c1, int r2, int c2) {
    return std::abs(r1 - r2) + std::abs(c1 - c2);
}

static void printOpenClosed(int iter,
                            const std::vector<GridAStarNode>& openList,
                            const std::vector<GridAStarNode>& closedList) {
    std::cout << "--- Iteration " << iter << " ---\n";
    std::vector<GridAStarNode> sortedOpen = openList;
    std::sort(sortedOpen.begin(), sortedOpen.end(), [](const GridAStarNode& a, const GridAStarNode& b) {
        return a.f < b.f;
    });
    std::cout << "  OPEN List  : ";
    if (sortedOpen.empty()) std::cout << "(empty)";
    for (size_t i = 0; i < sortedOpen.size(); ++i) {
        std::cout << "(" << sortedOpen[i].r << "," << sortedOpen[i].c << ")[f=" << sortedOpen[i].f << "]";
        if (i + 1 < sortedOpen.size()) std::cout << ", ";
    }
    std::cout << "\n  CLOSED List: ";
    if (closedList.empty()) std::cout << "(empty)";
    for (size_t i = 0; i < closedList.size(); ++i) {
        std::cout << "(" << closedList[i].r << "," << closedList[i].c << ")[g=" << closedList[i].g << "]";
        if (i + 1 < closedList.size()) std::cout << ", ";
    }
    std::cout << "\n";
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Autonomous Warehouse Robot Collision-Free Path\n";
    std::cout << "Algorithm     : A* Search on 2D Occupancy Grid\n";
    std::cout << "=================================================================\n\n";

    std::cout << "Select input mode:\n"
              << "  1. Use built-in sample 6x8 warehouse grid (default)\n"
              << "  2. Enter custom warehouse grid\n"
              << "Choice: ";

    int choice = 1;
    if (!(std::cin >> choice)) choice = 1;

    int rows = 6, cols = 8;
    std::vector<std::vector<int>> grid;
    Cell start{0, 0}, goal{5, 7};

    if (choice == 2) {
        std::cout << "Enter grid rows and cols (each >= 2): ";
        while (!(std::cin >> rows >> cols) || rows < 2 || cols < 2) {
            std::cout << "Invalid dimensions: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        grid.assign(rows, std::vector<int>(cols, 0));
        std::cout << "Enter grid cells (0=free, 1=obstacle):\n";
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                while (!(std::cin >> grid[r][c]) || (grid[r][c] != 0 && grid[r][c] != 1)) {
                    std::cout << "Enter 0 or 1 for (" << r << "," << c << "): ";
                    std::cin.clear();
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                }
            }
        }
        std::cout << "Enter start row and col: ";
        while (!(std::cin >> start.r >> start.c) || start.r < 0 || start.r >= rows || start.c < 0 || start.c >= cols) {
            std::cout << "Invalid coordinates: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        std::cout << "Enter goal row and col: ";
        while (!(std::cin >> goal.r >> goal.c) || goal.r < 0 || goal.r >= rows || goal.c < 0 || goal.c >= cols) {
            std::cout << "Invalid coordinates: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        grid[start.r][start.c] = 0;
        grid[goal.r][goal.c] = 0;
    } else {
        grid = {
            {0, 0, 1, 0, 0, 0, 1, 0},
            {0, 1, 1, 0, 1, 0, 1, 0},
            {0, 0, 0, 0, 1, 0, 0, 0},
            {1, 1, 0, 1, 1, 1, 0, 1},
            {0, 0, 0, 0, 0, 1, 0, 0},
            {0, 1, 1, 0, 0, 0, 0, 0}
        };
        start = {0, 0};
        goal = {5, 7};
    }

    std::cout << "\n--- Warehouse Grid (S=Start, G=Goal, #=Obstacle, .=Free) ---\n";
    for (int r = 0; r < rows; ++r) {
        std::cout << "  ";
        for (int c = 0; c < cols; ++c) {
            if (r == start.r && c == start.c) std::cout << "S ";
            else if (r == goal.r && c == goal.c) std::cout << "G ";
            else if (grid[r][c] == 1) std::cout << "# ";
            else std::cout << ". ";
        }
        std::cout << "\n";
    }
    std::cout << "\n";

    const int INF = std::numeric_limits<int>::max() / 4;
    std::vector<std::vector<int>> gScore(rows, std::vector<int>(cols, INF));
    std::vector<std::vector<bool>> closed(rows, std::vector<bool>(cols, false));
    std::vector<std::vector<Cell>> parent(rows, std::vector<Cell>(cols, {-1, -1}));

    std::vector<GridAStarNode> openList;
    std::vector<GridAStarNode> closedList;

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
            [](const GridAStarNode& a, const GridAStarNode& b) {
                if (a.f != b.f) return a.f < b.f;
                return a.h < b.h;
            });

        GridAStarNode cur = *bestIt;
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
            int nr = cur.r + dr[k];
            int nc = cur.c + dc[k];
            if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) continue;
            if (grid[nr][nc] == 1 || closed[nr][nc]) continue;

            int tentG = cur.g + 1;
            if (tentG < gScore[nr][nc]) {
                gScore[nr][nc] = tentG;
                parent[nr][nc] = {cur.r, cur.c};
                int nh = manhattan(nr, nc, goal.r, goal.c);
                int nf = tentG + nh;

                bool updated = false;
                for (auto& e : openList) {
                    if (e.r == nr && e.c == nc) {
                        e.g = tentG;
                        e.h = nh;
                        e.f = nf;
                        updated = true;
                        break;
                    }
                }
                if (!updated) {
                    openList.push_back({nr, nc, tentG, nh, nf});
                }
            }
        }
        printOpenClosed(iter, openList, closedList);
    }

    std::cout << "\n================ FINAL RESULT ================\n";
    if (found) {
        std::vector<Cell> path;
        Cell cur = goal;
        while (cur.r != -1 && cur.c != -1) {
            path.push_back(cur);
            cur = parent[cur.r][cur.c];
        }
        std::reverse(path.begin(), path.end());

        std::vector<std::vector<char>> display(rows, std::vector<char>(cols, '.'));
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < cols; ++c)
                if (grid[r][c] == 1) display[r][c] = '#';
        for (const auto& cell : path) display[cell.r][cell.c] = '*';
        display[start.r][start.c] = 'S';
        display[goal.r][goal.c] = 'G';

        std::cout << "Optimal Path (* marks path):\n";
        for (int r = 0; r < rows; ++r) {
            std::cout << "  ";
            for (int c = 0; c < cols; ++c) {
                std::cout << display[r][c] << " ";
            }
            std::cout << "\n";
        }
        std::cout << "\nPath Coordinates: ";
        for (size_t i = 0; i < path.size(); ++i) {
            std::cout << "(" << path[i].r << "," << path[i].c << ")"
                      << (i + 1 < path.size() ? " -> " : "");
        }
        std::cout << "\nTotal Path Cost : " << gScore[goal.r][goal.c] << " steps\n";
    } else {
        std::cout << "No collision-free path found from Start to Goal.\n";
    }
    std::cout << "Iterations      : " << iter << "\n";
    std::cout << "Nodes Explored  : " << closedList.size() << "\n";
    std::cout << "==============================================\n";

    return 0;
}
