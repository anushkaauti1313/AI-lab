/*
 * Problem 4: Hospital Delivery Robot Route Finder using BFS and DFS
 *
 * Problem Statement:
 * A delivery robot operates inside a hospital and must transport medicines from the
 * pharmacy to a patient's room. The hospital consists of interconnected locations
 * such as wards, corridors, lifts and reception areas.
 *
 * Requirements:
 * - Model hospital locations as graph nodes.
 * - Implement BFS and DFS.
 * - Display the visited locations and final route.
 * - Compare the number of nodes explored by both algorithms.
 */

#include <iostream>
#include <vector>
#include <string>
#include <queue>
#include <stack>
#include <algorithm>
#include <limits>

struct RouteResult {
    bool found = false;
    std::vector<int> visitedSequence;
    std::vector<int> route;
};

static RouteResult runBFS(const std::vector<std::vector<int>>& adj, int start, int goal) {
    int n = static_cast<int>(adj.size());
    RouteResult res;
    std::vector<bool> visited(n, false);
    std::vector<int> parent(n, -1);
    std::queue<int> q;

    visited[start] = true;
    q.push(start);

    while (!q.empty()) {
        int u = q.front();
        q.pop();
        res.visitedSequence.push_back(u);
        if (u == goal) {
            res.found = true;
            break;
        }
        for (int v : adj[u]) {
            if (!visited[v]) {
                visited[v] = true;
                parent[v] = u;
                q.push(v);
            }
        }
    }

    if (res.found) {
        for (int cur = goal; cur != -1; cur = parent[cur]) {
            res.route.push_back(cur);
        }
        std::reverse(res.route.begin(), res.route.end());
    }
    return res;
}

static RouteResult runDFS(const std::vector<std::vector<int>>& adj, int start, int goal) {
    int n = static_cast<int>(adj.size());
    RouteResult res;
    std::vector<bool> visited(n, false);
    std::vector<int> parent(n, -1);
    std::stack<int> st;

    st.push(start);
    while (!st.empty()) {
        int u = st.top();
        st.pop();
        if (visited[u]) continue;

        visited[u] = true;
        res.visitedSequence.push_back(u);
        if (u == goal) {
            res.found = true;
            break;
        }
        // Push neighbors in reverse order so lower indices are explored first
        for (int i = static_cast<int>(adj[u].size()) - 1; i >= 0; --i) {
            int v = adj[u][i];
            if (!visited[v]) {
                if (parent[v] == -1 && v != start) {
                    parent[v] = u;
                }
                st.push(v);
            }
        }
    }

    if (res.found) {
        for (int cur = goal; cur != -1; cur = parent[cur]) {
            res.route.push_back(cur);
        }
        std::reverse(res.route.begin(), res.route.end());
    }
    return res;
}

static void printChain(const std::vector<int>& nodes, const std::vector<std::string>& names) {
    for (size_t i = 0; i < nodes.size(); ++i) {
        std::cout << names[nodes[i]];
        if (i + 1 < nodes.size()) std::cout << " -> ";
    }
    std::cout << "\n";
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Hospital Medicine Delivery Robot Navigation\n";
    std::cout << "Algorithms    : BFS and DFS\n";
    std::cout << "=================================================================\n\n";

    std::cout << "Select input mode:\n"
              << "  1. Use built-in sample hospital floor graph (default)\n"
              << "  2. Enter custom hospital graph\n"
              << "Choice: ";

    int choice = 1;
    if (!(std::cin >> choice)) choice = 1;

    std::vector<std::string> locations;
    std::vector<std::vector<int>> adj;
    int start = 0, goal = 0;

    if (choice == 2) {
        int n = 0, m = 0;
        std::cout << "Enter number of hospital locations (>= 2): ";
        while (!(std::cin >> n) || n < 2) {
            std::cout << "Invalid input. Enter integer >= 2: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        locations.resize(n);
        adj.assign(n, std::vector<int>());
        for (int i = 0; i < n; ++i) {
            std::cout << "Location " << i << " name (no spaces): ";
            std::cin >> locations[i];
        }
        std::cout << "Enter number of passages: ";
        while (!(std::cin >> m) || m < 0) {
            std::cout << "Invalid input: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        for (int i = 0; i < m; ++i) {
            int u, v;
            std::cout << "Passage " << (i + 1) << " (u v): ";
            while (!(std::cin >> u >> v) || u < 0 || u >= n || v < 0 || v >= n) {
                std::cout << "Invalid indices: ";
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
            adj[u].push_back(v);
            adj[v].push_back(u);
        }
        std::cout << "Enter Pharmacy node index (0.." << (n - 1) << "): ";
        while (!(std::cin >> start) || start < 0 || start >= n) {
            std::cout << "Invalid index: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        std::cout << "Enter Patient Room node index (0.." << (n - 1) << "): ";
        while (!(std::cin >> goal) || goal < 0 || goal >= n) {
            std::cout << "Invalid index: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    } else {
        locations = {
            "Pharmacy",         // 0
            "Reception",        // 1
            "Main_Corridor",    // 2
            "Lift_Lobby",       // 3
            "Emergency_Ward",   // 4
            "Ward_Corridor_2",  // 5
            "ICU_Junction",     // 6
            "Patient_Room_304"  // 7
        };
        adj.assign(locations.size(), std::vector<int>());
        auto connect = [&](int u, int v) {
            adj[u].push_back(v);
            adj[v].push_back(u);
        };
        connect(0, 1);
        connect(0, 2);
        connect(1, 3);
        connect(2, 4);
        connect(2, 3);
        connect(3, 5);
        connect(4, 6);
        connect(5, 7);
        connect(6, 7);
        start = 0;
        goal = 7;
    }

    std::cout << "\n--- Hospital Map ---\n";
    for (size_t i = 0; i < locations.size(); ++i) {
        std::cout << "  [" << i << "] " << locations[i] << "\n";
    }
    std::cout << "Start: " << locations[start] << " | Target: " << locations[goal] << "\n\n";

    RouteResult bfs = runBFS(adj, start, goal);
    RouteResult dfs = runDFS(adj, start, goal);

    std::cout << "--- BFS Results ---\n";
    std::cout << "Visited Locations : ";
    printChain(bfs.visitedSequence, locations);
    std::cout << "Final Route       : ";
    if (bfs.found) printChain(bfs.route, locations);
    else std::cout << "No route found.\n";
    std::cout << "Nodes Explored    : " << bfs.visitedSequence.size() << "\n\n";

    std::cout << "--- DFS Results ---\n";
    std::cout << "Visited Locations : ";
    printChain(dfs.visitedSequence, locations);
    std::cout << "Final Route       : ";
    if (dfs.found) printChain(dfs.route, locations);
    else std::cout << "No route found.\n";
    std::cout << "Nodes Explored    : " << dfs.visitedSequence.size() << "\n\n";

    std::cout << "================ PERFORMANCE COMPARISON ================\n";
    std::cout << "BFS Nodes Explored: " << bfs.visitedSequence.size()
              << (bfs.found ? " | Route Steps: " + std::to_string(bfs.route.size() - 1) : "") << "\n";
    std::cout << "DFS Nodes Explored: " << dfs.visitedSequence.size()
              << (dfs.found ? " | Route Steps: " + std::to_string(dfs.route.size() - 1) : "") << "\n";
    if (bfs.visitedSequence.size() < dfs.visitedSequence.size()) {
        std::cout << "BFS explored fewer nodes for this hospital layout.\n";
    } else if (dfs.visitedSequence.size() < bfs.visitedSequence.size()) {
        std::cout << "DFS explored fewer nodes for this hospital layout.\n";
    } else {
        std::cout << "Both algorithms explored the same number of nodes.\n";
    }
    std::cout << "========================================================\n";

    return 0;
}
