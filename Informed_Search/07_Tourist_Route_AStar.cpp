/*
 * Problem 7: Tourist Route Recommendation System using A* Search
 *
 * Problem Statement:
 * A tourist wants to visit a destination in a city from their hotel. The city
 * contains multiple tourist locations connected by roads with different distances.
 * Develop a route recommendation system using A*. Show OPEN and CLOSED lists
 * after each iteration.
 */

#include <iostream>
#include <vector>
#include <string>
#include <limits>
#include <algorithm>
#include <iomanip>
#include <cmath>

struct Edge {
    int to;
    double dist;
};

struct Entry {
    int id;
    double g, h, f;
};

static void printOpenClosed(int iter,
                            const std::vector<Entry>& openList,
                            const std::vector<int>& closedOrder,
                            const std::vector<double>& gScore,
                            const std::vector<double>& fScore,
                            const std::vector<std::string>& places) {
    std::cout << "--- Iteration " << iter << " ---\n";
    std::vector<Entry> sortedOpen = openList;
    std::sort(sortedOpen.begin(), sortedOpen.end(), [](const Entry& a, const Entry& b) {
        return a.f < b.f;
    });
    std::cout << "  OPEN List  : ";
    if (sortedOpen.empty()) std::cout << "(empty)";
    for (size_t i = 0; i < sortedOpen.size(); ++i) {
        std::cout << places[sortedOpen[i].id] << "(g=" << std::fixed << std::setprecision(1)
                  << sortedOpen[i].g << ",h=" << sortedOpen[i].h << ",f=" << sortedOpen[i].f << ")";
        if (i + 1 < sortedOpen.size()) std::cout << ", ";
    }
    std::cout << "\n  CLOSED List: ";
    if (closedOrder.empty()) std::cout << "(empty)";
    for (size_t i = 0; i < closedOrder.size(); ++i) {
        int id = closedOrder[i];
        std::cout << places[id] << "(g=" << std::fixed << std::setprecision(1)
                  << gScore[id] << ",f=" << fScore[id] << ")";
        if (i + 1 < closedOrder.size()) std::cout << ", ";
    }
    std::cout << "\n";
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Tourist Route Recommendation System (A*)\n";
    std::cout << "Algorithm     : A* Search\n";
    std::cout << "=================================================================\n\n";

    std::cout << "Select input mode:\n"
              << "  1. Use built-in sample tourist city map (default)\n"
              << "  2. Enter custom tourist locations and roads\n"
              << "Choice: ";

    int choice = 1;
    if (!(std::cin >> choice)) choice = 1;

    std::vector<std::string> places;
    std::vector<double> h;
    std::vector<std::vector<Edge>> adj;
    int hotel = 0, dest = 0;

    if (choice == 2) {
        int n = 0, m = 0;
        std::cout << "Enter number of tourist locations (>= 2): ";
        while (!(std::cin >> n) || n < 2) {
            std::cout << "Invalid input: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        places.resize(n);
        h.assign(n, 0.0);
        adj.assign(n, std::vector<Edge>());
        for (int i = 0; i < n; ++i) {
            std::cout << "Location " << i << " (name heuristic_km_to_dest): ";
            while (!(std::cin >> places[i] >> h[i]) || h[i] < 0) {
                std::cout << "Invalid input: ";
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
        }
        std::cout << "Enter number of connecting roads: ";
        while (!(std::cin >> m) || m < 0) {
            std::cout << "Invalid input: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        for (int i = 0; i < m; ++i) {
            int u, v;
            double d;
            std::cout << "Road " << (i + 1) << " (u v distance_km): ";
            while (!(std::cin >> u >> v >> d) || u < 0 || u >= n || v < 0 || v >= n || d <= 0) {
                std::cout << "Invalid road: ";
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
            adj[u].push_back({v, d});
            adj[v].push_back({u, d});
        }
        std::cout << "Enter Hotel index (0.." << (n - 1) << "): ";
        while (!(std::cin >> hotel) || hotel < 0 || hotel >= n) {
            std::cout << "Invalid index: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        std::cout << "Enter Destination index (0.." << (n - 1) << "): ";
        while (!(std::cin >> dest) || dest < 0 || dest >= n) {
            std::cout << "Invalid index: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    } else {
        places = {
            "Grand_Hotel",     // 0 (Start)
            "Art_Museum",      // 1
            "Botanical_Park",  // 2
            "Old_Cathedral",   // 3
            "Lakeside_Pier",   // 4
            "Heritage_Fort",   // 5
            "Sunset_Tower"     // 6 (Destination)
        };
        h = {12.0, 9.0, 8.0, 6.0, 4.0, 5.0, 0.0};
        adj.assign(places.size(), std::vector<Edge>());
        auto addRoad = [&](int u, int v, double d) {
            adj[u].push_back({v, d});
            adj[v].push_back({u, d});
        };
        addRoad(0, 1, 3.5);
        addRoad(0, 2, 4.5);
        addRoad(1, 3, 4.0);
        addRoad(2, 3, 3.0);
        addRoad(2, 5, 5.0);
        addRoad(3, 4, 3.5);
        addRoad(4, 6, 4.5);
        addRoad(5, 6, 5.5);
        hotel = 0;
        dest = 6;
    }

    int n = static_cast<int>(places.size());
    std::cout << "\n--- Tourist Locations & Heuristic Distances ---\n";
    for (int i = 0; i < n; ++i) {
        std::cout << "  [" << i << "] " << std::setw(16) << std::left << places[i]
                  << " h=" << std::fixed << std::setprecision(1) << h[i] << " km\n";
    }
    std::cout << "Hotel: " << places[hotel] << " -> Destination: " << places[dest] << "\n\n";

    const double INF = std::numeric_limits<double>::infinity();
    std::vector<double> gScore(n, INF), fScore(n, INF);
    std::vector<int> parent(n, -1);
    std::vector<bool> closed(n, false);
    std::vector<int> closedOrder;
    std::vector<Entry> openList;

    gScore[hotel] = 0.0;
    fScore[hotel] = h[hotel];
    openList.push_back({hotel, 0.0, h[hotel], fScore[hotel]});

    int iter = 0;
    bool found = false;

    while (!openList.empty()) {
        ++iter;
        auto bestIt = std::min_element(openList.begin(), openList.end(),
            [](const Entry& a, const Entry& b) {
                if (std::abs(a.f - b.f) > 1e-9) return a.f < b.f;
                return a.h < b.h;
            });
        Entry cur = *bestIt;
        openList.erase(bestIt);
        if (closed[cur.id]) continue;

        closed[cur.id] = true;
        closedOrder.push_back(cur.id);
        std::cout << "Current Location: " << places[cur.id]
                  << " (g=" << cur.g << ", h=" << cur.h << ", f=" << cur.f << ")\n";

        if (cur.id == dest) {
            printOpenClosed(iter, openList, closedOrder, gScore, fScore, places);
            found = true;
            break;
        }

        for (const auto& e : adj[cur.id]) {
            if (closed[e.to]) continue;
            double tentG = gScore[cur.id] + e.dist;
            if (tentG < gScore[e.to]) {
                parent[e.to] = cur.id;
                gScore[e.to] = tentG;
                fScore[e.to] = tentG + h[e.to];
                bool updated = false;
                for (auto& op : openList) {
                    if (op.id == e.to) {
                        op.g = tentG;
                        op.h = h[e.to];
                        op.f = fScore[e.to];
                        updated = true;
                        break;
                    }
                }
                if (!updated) {
                    openList.push_back({e.to, tentG, h[e.to], fScore[e.to]});
                }
            }
        }
        printOpenClosed(iter, openList, closedOrder, gScore, fScore, places);
    }

    std::cout << "\n================ FINAL RESULT ================\n";
    if (found) {
        std::vector<int> route;
        for (int p = dest; p != -1; p = parent[p]) route.push_back(p);
        std::reverse(route.begin(), route.end());
        std::cout << "Recommended Route : ";
        for (size_t i = 0; i < route.size(); ++i) {
            std::cout << places[route[i]] << (i + 1 < route.size() ? " -> " : "");
        }
        std::cout << "\nTotal Distance    : " << std::fixed << std::setprecision(1) << gScore[dest] << " km\n";
    } else {
        std::cout << "No route available.\n";
    }
    std::cout << "Iterations        : " << iter << "\n";
    std::cout << "Nodes Explored    : " << closedOrder.size() << "\n";
    std::cout << "==============================================\n";

    return 0;
}
