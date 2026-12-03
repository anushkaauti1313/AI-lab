/*
 * Problem 6: Smart City Navigation System using A* Search
 *
 * Problem Statement:
 * A smart city navigation system must find the optimal route between a source
 * location and a destination. Several roads connect different locations, and each
 * road has a specific travel distance. The system also has estimated straight-line
 * distances from each location to the destination.
 *
 * Algorithm: A* Search (f(n) = g(n) + h(n))
 * Output: OPEN and CLOSED lists after each iteration, optimal route, and total distance.
 */

#include <iostream>
#include <vector>
#include <string>
#include <limits>
#include <algorithm>
#include <iomanip>
#include <cmath>

struct Road {
    int to;
    double distance;
};

struct AStarNode {
    int id;
    double g;
    double h;
    double f;
};

static void printLists(int iter,
                       const std::vector<AStarNode>& openList,
                       const std::vector<int>& closedOrder,
                       const std::vector<double>& gScore,
                       const std::vector<double>& fScore,
                       const std::vector<std::string>& names) {
    std::cout << "--- Iteration " << iter << " ---\n";
    std::vector<AStarNode> sortedOpen = openList;
    std::sort(sortedOpen.begin(), sortedOpen.end(), [](const AStarNode& a, const AStarNode& b) {
        return a.f < b.f;
    });

    std::cout << "  OPEN List  : ";
    if (sortedOpen.empty()) std::cout << "(empty)";
    for (size_t i = 0; i < sortedOpen.size(); ++i) {
        std::cout << names[sortedOpen[i].id] << "(g=" << std::fixed << std::setprecision(1)
                  << sortedOpen[i].g << ",h=" << sortedOpen[i].h << ",f=" << sortedOpen[i].f << ")";
        if (i + 1 < sortedOpen.size()) std::cout << ", ";
    }
    std::cout << "\n  CLOSED List: ";
    if (closedOrder.empty()) std::cout << "(empty)";
    for (size_t i = 0; i < closedOrder.size(); ++i) {
        int id = closedOrder[i];
        std::cout << names[id] << "(g=" << std::fixed << std::setprecision(1) << gScore[id]
                  << ",f=" << fScore[id] << ")";
        if (i + 1 < closedOrder.size()) std::cout << ", ";
    }
    std::cout << "\n";
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Smart City Navigation System\n";
    std::cout << "Algorithm     : A* Search\n";
    std::cout << "=================================================================\n\n";

    std::cout << "Select input mode:\n"
              << "  1. Use built-in sample smart city map (default)\n"
              << "  2. Enter custom locations, roads, and straight-line heuristics\n"
              << "Choice: ";

    int choice = 1;
    if (!(std::cin >> choice)) choice = 1;

    std::vector<std::string> names;
    std::vector<double> h;
    std::vector<std::vector<Road>> adj;
    int start = 0, goal = 0;

    if (choice == 2) {
        int n = 0, m = 0;
        std::cout << "Enter number of locations (>= 2): ";
        while (!(std::cin >> n) || n < 2) {
            std::cout << "Invalid input: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        names.resize(n);
        h.assign(n, 0.0);
        adj.assign(n, std::vector<Road>());
        for (int i = 0; i < n; ++i) {
            std::cout << "Location " << i << " (name straight_line_dist_to_goal): ";
            while (!(std::cin >> names[i] >> h[i]) || h[i] < 0) {
                std::cout << "Invalid input (name h>=0): ";
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
        }
        std::cout << "Enter number of roads: ";
        while (!(std::cin >> m) || m < 0) {
            std::cout << "Invalid input: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        for (int i = 0; i < m; ++i) {
            int u, v;
            double d;
            std::cout << "Road " << (i + 1) << " (u v distance): ";
            while (!(std::cin >> u >> v >> d) || u < 0 || u >= n || v < 0 || v >= n || d <= 0) {
                std::cout << "Invalid road: ";
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
            adj[u].push_back({v, d});
            adj[v].push_back({u, d});
        }
        std::cout << "Enter source index (0.." << (n - 1) << "): ";
        while (!(std::cin >> start) || start < 0 || start >= n) {
            std::cout << "Invalid index: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        std::cout << "Enter destination index (0.." << (n - 1) << "): ";
        while (!(std::cin >> goal) || goal < 0 || goal >= n) {
            std::cout << "Invalid index: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    } else {
        names = {
            "City_Center",   // 0 (Start)
            "Tech_Park",     // 1
            "Green_Avenue",  // 2
            "Metro_Hub",     // 3
            "River_Bridge",  // 4
            "Old_Market",    // 5
            "Airport_Gate"   // 6 (Goal)
        };
        // Admissible straight-line estimates (km) to Airport_Gate
        h = {14.0, 10.0, 11.0, 7.0, 5.0, 8.0, 0.0};
        adj.assign(names.size(), std::vector<Road>());
        auto addRoad = [&](int u, int v, double d) {
            adj[u].push_back({v, d});
            adj[v].push_back({u, d});
        };
        addRoad(0, 1, 5.0);
        addRoad(0, 2, 4.0);
        addRoad(1, 3, 4.0);
        addRoad(2, 3, 5.0);
        addRoad(2, 5, 4.5);
        addRoad(3, 4, 3.0);
        addRoad(4, 6, 5.5);
        addRoad(5, 4, 4.0);
        addRoad(5, 6, 9.0);
        start = 0;
        goal = 6;
    }

    int n = static_cast<int>(names.size());
    std::cout << "\n--- Smart City Road Network ---\n";
    for (int i = 0; i < n; ++i) {
        std::cout << "  [" << i << "] " << std::setw(14) << std::left << names[i]
                  << " h=" << std::fixed << std::setprecision(1) << h[i] << " km\n";
    }
    std::cout << "Source: " << names[start] << " -> Destination: " << names[goal] << "\n\n";

    const double INF = std::numeric_limits<double>::infinity();
    std::vector<double> gScore(n, INF), fScore(n, INF);
    std::vector<int> parent(n, -1);
    std::vector<bool> closed(n, false);
    std::vector<int> closedOrder;
    std::vector<AStarNode> openList;

    gScore[start] = 0.0;
    fScore[start] = h[start];
    openList.push_back({start, 0.0, h[start], fScore[start]});

    int iter = 0;
    bool found = false;

    while (!openList.empty()) {
        ++iter;
        auto bestIt = std::min_element(openList.begin(), openList.end(),
            [](const AStarNode& a, const AStarNode& b) {
                if (std::abs(a.f - b.f) > 1e-9) return a.f < b.f;
                return a.h < b.h;
            });

        AStarNode cur = *bestIt;
        openList.erase(bestIt);
        if (closed[cur.id]) continue;

        closed[cur.id] = true;
        closedOrder.push_back(cur.id);
        std::cout << "Current Node: " << names[cur.id]
                  << " (g=" << cur.g << ", h=" << cur.h << ", f=" << cur.f << ")\n";

        if (cur.id == goal) {
            printLists(iter, openList, closedOrder, gScore, fScore, names);
            found = true;
            break;
        }

        for (const auto& road : adj[cur.id]) {
            if (closed[road.to]) continue;
            double tentG = gScore[cur.id] + road.distance;
            if (tentG < gScore[road.to]) {
                parent[road.to] = cur.id;
                gScore[road.to] = tentG;
                fScore[road.to] = tentG + h[road.to];

                bool updated = false;
                for (auto& entry : openList) {
                    if (entry.id == road.to) {
                        entry.g = tentG;
                        entry.h = h[road.to];
                        entry.f = fScore[road.to];
                        updated = true;
                        break;
                    }
                }
                if (!updated) {
                    openList.push_back({road.to, tentG, h[road.to], fScore[road.to]});
                }
            }
        }
        printLists(iter, openList, closedOrder, gScore, fScore, names);
    }

    std::cout << "\n================ FINAL RESULT ================\n";
    if (found) {
        std::vector<int> path;
        for (int p = goal; p != -1; p = parent[p]) path.push_back(p);
        std::reverse(path.begin(), path.end());
        std::cout << "Optimal Route  : ";
        for (size_t i = 0; i < path.size(); ++i) {
            std::cout << names[path[i]] << (i + 1 < path.size() ? " -> " : "");
        }
        std::cout << "\nTotal Distance : " << std::fixed << std::setprecision(1) << gScore[goal] << " km\n";
    } else {
        std::cout << "No route found between " << names[start] << " and " << names[goal] << ".\n";
    }
    std::cout << "Iterations     : " << iter << "\n";
    std::cout << "Nodes Closed   : " << closedOrder.size() << "\n";
    std::cout << "==============================================\n";

    return 0;
}
