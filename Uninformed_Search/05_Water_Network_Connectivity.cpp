/*
 * Problem 5: Municipal Water Supply Network Connectivity using DFS and BFS
 *
 * Problem Statement:
 * A municipal water supply network consists of several interconnected junctions.
 * The municipality wants to determine whether water can reach a particular
 * residential area from the main water reservoir.
 *
 * Requirements:
 * - Represent junctions and pipelines as a graph.
 * - Check whether a path exists.
 * - Display the path and visited junctions.
 * - Identify unreachable junctions.
 */

#include <iostream>
#include <vector>
#include <string>
#include <queue>
#include <algorithm>
#include <limits>

struct ConnectivityResult {
    bool reachable = false;
    std::vector<int> visitedOrder;
    std::vector<int> path;
    std::vector<bool> visitedMask;
};

static void dfsTraverse(const std::vector<std::vector<int>>& adj, int u,
                        std::vector<bool>& visited, std::vector<int>& parent,
                        std::vector<int>& order) {
    visited[u] = true;
    order.push_back(u);
    for (int v : adj[u]) {
        if (!visited[v]) {
            parent[v] = u;
            dfsTraverse(adj, v, visited, parent, order);
        }
    }
}

static ConnectivityResult checkDFS(const std::vector<std::vector<int>>& adj, int src, int dst) {
    int n = static_cast<int>(adj.size());
    ConnectivityResult res;
    res.visitedMask.assign(n, false);
    std::vector<int> parent(n, -1);

    dfsTraverse(adj, src, res.visitedMask, parent, res.visitedOrder);
    res.reachable = res.visitedMask[dst];

    if (res.reachable) {
        for (int cur = dst; cur != -1; cur = parent[cur]) {
            res.path.push_back(cur);
        }
        std::reverse(res.path.begin(), res.path.end());
    }
    return res;
}

static ConnectivityResult checkBFS(const std::vector<std::vector<int>>& adj, int src, int dst) {
    int n = static_cast<int>(adj.size());
    ConnectivityResult res;
    res.visitedMask.assign(n, false);
    std::vector<int> parent(n, -1);
    std::queue<int> q;

    res.visitedMask[src] = true;
    q.push(src);

    while (!q.empty()) {
        int u = q.front();
        q.pop();
        res.visitedOrder.push_back(u);
        for (int v : adj[u]) {
            if (!res.visitedMask[v]) {
                res.visitedMask[v] = true;
                parent[v] = u;
                q.push(v);
            }
        }
    }

    res.reachable = res.visitedMask[dst];
    if (res.reachable) {
        for (int cur = dst; cur != -1; cur = parent[cur]) {
            res.path.push_back(cur);
        }
        std::reverse(res.path.begin(), res.path.end());
    }
    return res;
}

static void printList(const std::vector<int>& list, const std::vector<std::string>& names) {
    for (size_t i = 0; i < list.size(); ++i) {
        std::cout << names[list[i]];
        if (i + 1 < list.size()) std::cout << " -> ";
    }
    std::cout << "\n";
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Municipal Water Supply Network Connectivity\n";
    std::cout << "Algorithms    : Depth-First Search (DFS) & Breadth-First Search (BFS)\n";
    std::cout << "=================================================================\n\n";

    std::cout << "Select input mode:\n"
              << "  1. Use built-in sample municipal network (default)\n"
              << "  2. Enter custom junctions and pipelines\n"
              << "Choice: ";

    int choice = 1;
    if (!(std::cin >> choice)) choice = 1;

    std::vector<std::string> junctions;
    std::vector<std::vector<int>> adj;
    int reservoir = 0, target = 0;

    if (choice == 2) {
        int n = 0, m = 0;
        std::cout << "Enter number of junctions (>= 2): ";
        while (!(std::cin >> n) || n < 2) {
            std::cout << "Invalid input: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        junctions.resize(n);
        adj.assign(n, std::vector<int>());
        for (int i = 0; i < n; ++i) {
            std::cout << "Junction " << i << " name (no spaces): ";
            std::cin >> junctions[i];
        }
        std::cout << "Enter number of active pipelines: ";
        while (!(std::cin >> m) || m < 0) {
            std::cout << "Invalid input: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        for (int i = 0; i < m; ++i) {
            int u, v;
            std::cout << "Pipeline " << (i + 1) << " (u v): ";
            while (!(std::cin >> u >> v) || u < 0 || u >= n || v < 0 || v >= n) {
                std::cout << "Invalid indices: ";
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
            adj[u].push_back(v);
            adj[v].push_back(u);
        }
        std::cout << "Enter Main Reservoir index (0.." << (n - 1) << "): ";
        while (!(std::cin >> reservoir) || reservoir < 0 || reservoir >= n) {
            std::cout << "Invalid index: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        std::cout << "Enter Target Residential Area index (0.." << (n - 1) << "): ";
        while (!(std::cin >> target) || target < 0 || target >= n) {
            std::cout << "Invalid index: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    } else {
        // Sample network includes disconnected/isolated junctions due to maintenance
        junctions = {
            "Main_Reservoir",     // 0
            "Pump_Station_1",     // 1
            "North_Junction",     // 2
            "East_Valve",         // 3
            "Central_Tank",       // 4
            "Residential_Zone_A", // 5 (Target - reachable)
            "Old_Town_Isolated",  // 6 (Unreachable due to closed valve)
            "Hilltop_Isolated"    // 7 (Unreachable)
        };
        adj.assign(junctions.size(), std::vector<int>());
        auto addPipe = [&](int u, int v) {
            adj[u].push_back(v);
            adj[v].push_back(u);
        };
        addPipe(0, 1);
        addPipe(1, 2);
        addPipe(1, 3);
        addPipe(2, 4);
        addPipe(3, 4);
        addPipe(4, 5);
        addPipe(6, 7); // Disconnected component from main reservoir
        reservoir = 0;
        target = 5;
    }

    std::cout << "\n--- Water Network Configuration ---\n";
    std::cout << "Reservoir: " << junctions[reservoir] << " | Target Area: " << junctions[target] << "\n";
    for (size_t i = 0; i < junctions.size(); ++i) {
        std::cout << "  [" << i << "] " << junctions[i] << " -> ";
        if (adj[i].empty()) std::cout << "(no pipelines)";
        for (size_t j = 0; j < adj[i].size(); ++j) {
            std::cout << junctions[adj[i][j]] << (j + 1 < adj[i].size() ? ", " : "");
        }
        std::cout << "\n";
    }
    std::cout << "\n";

    ConnectivityResult dfs = checkDFS(adj, reservoir, target);
    ConnectivityResult bfs = checkBFS(adj, reservoir, target);

    std::cout << "--- DFS Connectivity Check ---\n";
    std::cout << "Water Reaches Target : " << (dfs.reachable ? "YES" : "NO") << "\n";
    std::cout << "Visited Junctions    : ";
    printList(dfs.visitedOrder, junctions);
    if (dfs.reachable) {
        std::cout << "Supply Path (DFS)    : ";
        printList(dfs.path, junctions);
    }

    std::cout << "\n--- BFS Connectivity Check ---\n";
    std::cout << "Water Reaches Target : " << (bfs.reachable ? "YES" : "NO") << "\n";
    std::cout << "Visited Junctions    : ";
    printList(bfs.visitedOrder, junctions);
    if (bfs.reachable) {
        std::cout << "Supply Path (BFS)    : ";
        printList(bfs.path, junctions);
    }

    std::cout << "\n================ UNREACHABLE JUNCTIONS ================\n";
    bool anyUnreachable = false;
    for (size_t i = 0; i < junctions.size(); ++i) {
        if (!bfs.visitedMask[i]) {
            std::cout << "  - [" << i << "] " << junctions[i] << "\n";
            anyUnreachable = true;
        }
    }
    if (!anyUnreachable) {
        std::cout << "  None (All junctions are connected to the reservoir).\n";
    }
    std::cout << "Total Reachable   : " << bfs.visitedOrder.size() << " / " << junctions.size() << "\n";
    std::cout << "=======================================================\n";

    return 0;
}
