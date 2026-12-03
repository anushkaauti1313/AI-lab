/*
 * Problem 1: Emergency Ambulance Dispatch using Heuristic Search (A* Search)
 *
 * Problem Statement:
 * A city road network is represented as a weighted, undirected graph G = (V, E),
 * where vertices represent intersections with 2D GPS coordinates (xi, yi) and edges
 * represent roads with travel times w(u, v) in minutes. An ambulance stationed at
 * node S must reach an accident site at node G as quickly as possible.
 *
 * Algorithm: A* Search
 * Heuristic: Euclidean distance divided by max ambulance speed (admissible lower bound on time).
 * Displays OPEN and CLOSED lists after every iteration.
 */

#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <limits>
#include <algorithm>
#include <iomanip>
#include <sstream>

struct Node {
    int id;
    std::string name;
    double x;
    double y;
};

struct Edge {
    int to;
    double travelTime;
};

struct AStarEntry {
    int node;
    double g;
    double h;
    double f;
    int parent;
};

static double euclideanHeuristic(const Node& a, const Node& b, double maxSpeedKmPerMin) {
    double dx = a.x - b.x;
    double dy = a.y - b.y;
    double dist = std::sqrt(dx * dx + dy * dy);
    return dist / maxSpeedKmPerMin;
}

static void printOpenClosed(int iter,
                            const std::vector<AStarEntry>& openList,
                            const std::vector<int>& closedOrder,
                            const std::vector<double>& gScore,
                            const std::vector<double>& fScore,
                            const std::vector<Node>& nodes) {
    std::cout << "--- Iteration " << iter << " ---\n";
    std::cout << "  OPEN List  : ";
    if (openList.empty()) {
        std::cout << "(empty)";
    } else {
        std::vector<AStarEntry> sortedOpen = openList;
        std::sort(sortedOpen.begin(), sortedOpen.end(), [](const AStarEntry& a, const AStarEntry& b) {
            return a.f < b.f;
        });
        for (size_t i = 0; i < sortedOpen.size(); ++i) {
            const AStarEntry& e = sortedOpen[i];
            std::cout << nodes[e.node].name << "(g=" << std::fixed << std::setprecision(2) << e.g
                      << ",h=" << e.h << ",f=" << e.f << ")";
            if (i + 1 < sortedOpen.size()) std::cout << ", ";
        }
    }
    std::cout << "\n  CLOSED List: ";
    if (closedOrder.empty()) {
        std::cout << "(empty)";
    } else {
        for (size_t i = 0; i < closedOrder.size(); ++i) {
            int id = closedOrder[i];
            std::cout << nodes[id].name << "(g=" << std::fixed << std::setprecision(2) << gScore[id]
                      << ",f=" << fScore[id] << ")";
            if (i + 1 < closedOrder.size()) std::cout << ", ";
        }
    }
    std::cout << "\n";
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Emergency Ambulance Dispatch using Heuristic Search\n";
    std::cout << "Algorithm     : A* Search\n";
    std::cout << "=================================================================\n\n";

    std::cout << "Select input mode:\n"
              << "  1. Use built-in sample city road network (default)\n"
              << "  2. Enter custom city road network\n"
              << "Choice: ";

    int choice = 1;
    if (!(std::cin >> choice)) {
        choice = 1;
    }

    std::vector<Node> nodes;
    std::vector<std::vector<Edge>> adj;
    int startNode = 0;
    int goalNode = 0;
    double maxSpeedKmPerMin = 1.0; // Assumed 60 km/h = 1.0 km/min for admissible time heuristic

    if (choice == 2) {
        int n = 0, m = 0;
        std::cout << "Enter number of intersections (V >= 2): ";
        while (!(std::cin >> n) || n < 2) {
            std::cout << "Invalid input. Enter integer V >= 2: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        nodes.resize(n);
        adj.assign(n, std::vector<Edge>());

        for (int i = 0; i < n; ++i) {
            nodes[i].id = i;
            std::cout << "Intersection " << i << " (name x y): ";
            while (!(std::cin >> nodes[i].name >> nodes[i].x >> nodes[i].y)) {
                std::cout << "Invalid input. Re-enter (name x y): ";
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
        }

        std::cout << "Enter number of roads (E >= 0): ";
        while (!(std::cin >> m) || m < 0) {
            std::cout << "Invalid input. Enter E >= 0: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        for (int i = 0; i < m; ++i) {
            int u, v;
            double w;
            std::cout << "Road " << (i + 1) << " (u_index v_index travel_time_min): ";
            while (!(std::cin >> u >> v >> w) || u < 0 || u >= n || v < 0 || v >= n || w <= 0) {
                std::cout << "Invalid road. Indices 0.." << (n - 1) << ", weight > 0: ";
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
            adj[u].push_back({v, w});
            adj[v].push_back({u, w});
        }

        std::cout << "Enter start node index (0.." << (n - 1) << "): ";
        while (!(std::cin >> startNode) || startNode < 0 || startNode >= n) {
            std::cout << "Invalid index: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        std::cout << "Enter goal node index (0.." << (n - 1) << "): ";
        while (!(std::cin >> goalNode) || goalNode < 0 || goalNode >= n) {
            std::cout << "Invalid index: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }

        // Compute max implied speed from edges to guarantee heuristic admissibility
        double observedMaxSpeed = 1.0;
        for (int u = 0; u < n; ++u) {
            for (const auto& e : adj[u]) {
                double dx = nodes[u].x - nodes[e.to].x;
                double dy = nodes[u].y - nodes[e.to].y;
                double d = std::sqrt(dx * dx + dy * dy);
                if (e.travelTime > 0 && d / e.travelTime > observedMaxSpeed) {
                    observedMaxSpeed = d / e.travelTime;
                }
            }
        }
        maxSpeedKmPerMin = observedMaxSpeed;
    } else {
        // Sample city road network with GPS coordinates (in km) and travel times (in minutes)
        nodes = {
            {0, "S_Station",   0.0, 0.0},
            {1, "Junction_A",  2.0, 1.0},
            {2, "Junction_B",  1.5, 3.0},
            {3, "Hospital_C",  4.0, 2.0},
            {4, "Square_D",    4.5, 4.5},
            {5, "Bridge_E",    6.0, 1.5},
            {6, "G_Accident",  7.5, 4.0}
        };
        int n = static_cast<int>(nodes.size());
        adj.assign(n, std::vector<Edge>());
        auto addRoad = [&](int u, int v, double t) {
            adj[u].push_back({v, t});
            adj[v].push_back({u, t});
        };
        addRoad(0, 1, 3.0);
        addRoad(0, 2, 4.5);
        addRoad(1, 3, 3.2);
        addRoad(1, 2, 2.8);
        addRoad(2, 4, 4.2);
        addRoad(3, 4, 3.5);
        addRoad(3, 5, 2.8);
        addRoad(4, 6, 4.0);
        addRoad(5, 6, 3.8);
        startNode = 0;
        goalNode = 6;
        maxSpeedKmPerMin = 1.0; // 1 km/min ensures Euclidean distance <= actual travel time
    }

    int n = static_cast<int>(nodes.size());
    std::cout << "\n--- City Road Network Configuration ---\n";
    for (const auto& nd : nodes) {
        std::cout << "  [" << nd.id << "] " << std::setw(12) << std::left << nd.name
                  << " GPS=(" << nd.x << ", " << nd.y << ")"
                  << "  h=" << std::fixed << std::setprecision(2)
                  << euclideanHeuristic(nd, nodes[goalNode], maxSpeedKmPerMin) << " min\n";
    }
    std::cout << "Start: " << nodes[startNode].name << " | Goal: " << nodes[goalNode].name << "\n\n";

    const double INF = std::numeric_limits<double>::infinity();
    std::vector<double> gScore(n, INF);
    std::vector<double> fScore(n, INF);
    std::vector<int> parent(n, -1);
    std::vector<bool> closed(n, false);
    std::vector<int> closedOrder;
    std::vector<AStarEntry> openList;

    gScore[startNode] = 0.0;
    double hStart = euclideanHeuristic(nodes[startNode], nodes[goalNode], maxSpeedKmPerMin);
    fScore[startNode] = hStart;
    openList.push_back({startNode, 0.0, hStart, fScore[startNode], -1});

    int iteration = 0;
    int nodesExpanded = 0;
    bool found = false;

    while (!openList.empty()) {
        ++iteration;
        // Pick node in OPEN list with lowest f-score (tie-break by lower h)
        auto bestIt = std::min_element(openList.begin(), openList.end(),
            [](const AStarEntry& a, const AStarEntry& b) {
                if (std::abs(a.f - b.f) > 1e-9) return a.f < b.f;
                return a.h < b.h;
            });

        AStarEntry current = *bestIt;
        openList.erase(bestIt);

        if (closed[current.node]) {
            continue;
        }

        closed[current.node] = true;
        closedOrder.push_back(current.node);
        ++nodesExpanded;

        std::cout << "Selected Current Node: " << nodes[current.node].name
                  << " (g=" << std::fixed << std::setprecision(2) << current.g
                  << ", h=" << current.h << ", f=" << current.f << ")\n";

        if (current.node == goalNode) {
            printOpenClosed(iteration, openList, closedOrder, gScore, fScore, nodes);
            found = true;
            break;
        }

        for (const auto& edge : adj[current.node]) {
            int nbr = edge.to;
            if (closed[nbr]) continue;

            double tentativeG = gScore[current.node] + edge.travelTime;
            if (tentativeG < gScore[nbr]) {
                parent[nbr] = current.node;
                gScore[nbr] = tentativeG;
                double hVal = euclideanHeuristic(nodes[nbr], nodes[goalNode], maxSpeedKmPerMin);
                fScore[nbr] = tentativeG + hVal;

                bool updated = false;
                for (auto& entry : openList) {
                    if (entry.node == nbr) {
                        entry.g = tentativeG;
                        entry.h = hVal;
                        entry.f = fScore[nbr];
                        entry.parent = current.node;
                        updated = true;
                        break;
                    }
                }
                if (!updated) {
                    openList.push_back({nbr, tentativeG, hVal, fScore[nbr], current.node});
                }
            }
        }

        printOpenClosed(iteration, openList, closedOrder, gScore, fScore, nodes);
    }

    std::cout << "\n================ FINAL RESULT ================\n";
    if (found) {
        std::vector<int> path;
        for (int cur = goalNode; cur != -1; cur = parent[cur]) {
            path.push_back(cur);
        }
        std::reverse(path.begin(), path.end());

        std::cout << "Optimal Dispatch Route: ";
        for (size_t i = 0; i < path.size(); ++i) {
            std::cout << nodes[path[i]].name;
            if (i + 1 < path.size()) std::cout << " -> ";
        }
        std::cout << "\nTotal Travel Time     : " << std::fixed << std::setprecision(2)
                  << gScore[goalNode] << " minutes\n";
    } else {
        std::cout << "No route exists from " << nodes[startNode].name
                  << " to " << nodes[goalNode].name << ".\n";
    }
    std::cout << "Iterations Executed   : " << iteration << "\n";
    std::cout << "Nodes Expanded        : " << nodesExpanded << "\n";
    std::cout << "==============================================\n";

    return 0;
}
