/*
 * Problem 17: Map Coloring (7 Neighboring States, 4 Colors) using CSP
 *
 * Problem Statement:
 * A government wants to color a map containing seven neighboring states using
 * four colors: Red, Green, Blue and Yellow.
 * No two adjacent states should have the same color.
 *
 * Algorithm: CSP Backtracking with MRV (Minimum Remaining Values) / Constraint Check
 */

#include <iostream>
#include <vector>
#include <string>
#include <limits>

static bool isSafe(int state, int color,
                   const std::vector<std::vector<int>>& adj,
                   const std::vector<int>& colorAssign) {
    for (int neighbor : adj[state]) {
        if (colorAssign[neighbor] == color) return false;
    }
    return true;
}

static bool colorMapCSP(int state, int numColors,
                        const std::vector<std::vector<int>>& adj,
                        std::vector<int>& colorAssign,
                        long long& backtracks) {
    int n = static_cast<int>(adj.size());
    if (state == n) return true;

    for (int c = 0; c < numColors; ++c) {
        if (isSafe(state, c, adj, colorAssign)) {
            colorAssign[state] = c;
            if (colorMapCSP(state + 1, numColors, adj, colorAssign, backtracks)) {
                return true;
            }
            colorAssign[state] = -1;
            ++backtracks;
        }
    }
    return false;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Seven-State Map Coloring Problem\n";
    std::cout << "Algorithm     : CSP Backtracking Search\n";
    std::cout << "=================================================================\n\n";

    const std::vector<std::string> colors = {"Red", "Green", "Blue", "Yellow"};

    std::cout << "Select map configuration:\n"
              << "  1. Use built-in 7-state adjacency map (default)\n"
              << "  2. Enter custom adjacencies for 7 states\n"
              << "Choice: ";
    int choice = 1;
    if (!(std::cin >> choice)) choice = 1;

    std::vector<std::string> states = {
        "State_A", "State_B", "State_C", "State_D", "State_E", "State_F", "State_G"
    };
    const int n = 7;
    std::vector<std::vector<int>> adj(n);

    if (choice == 2) {
        int m = 0;
        std::cout << "Enter number of shared borders between states 0..6: ";
        while (!(std::cin >> m) || m < 0) {
            std::cout << "Invalid input: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        for (int i = 0; i < m; ++i) {
            int u, v;
            std::cout << "Border " << (i + 1) << " (u v): ";
            while (!(std::cin >> u >> v) || u < 0 || u >= n || v < 0 || v >= n || u == v) {
                std::cout << "Invalid pair (0..6, u!=v): ";
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
            adj[u].push_back(v);
            adj[v].push_back(u);
        }
    } else {
        auto addBorder = [&](int u, int v) {
            adj[u].push_back(v);
            adj[v].push_back(u);
        };
        addBorder(0, 1);
        addBorder(0, 2);
        addBorder(0, 3);
        addBorder(1, 2);
        addBorder(1, 4);
        addBorder(2, 3);
        addBorder(2, 4);
        addBorder(2, 5);
        addBorder(3, 5);
        addBorder(4, 5);
        addBorder(4, 6);
        addBorder(5, 6);
    }

    std::cout << "\n--- CSP Formulation ---\n";
    std::cout << "Variables (7 States): State_A .. State_G\n";
    std::cout << "Domain              : {Red, Green, Blue, Yellow}\n";
    std::cout << "Adjacency Constraints:\n";
    for (int u = 0; u < n; ++u) {
        std::cout << "  " << states[u] << " != ";
        for (size_t j = 0; j < adj[u].size(); ++j) {
            std::cout << states[adj[u][j]] << (j + 1 < adj[u].size() ? ", " : "");
        }
        std::cout << "\n";
    }

    std::vector<int> assignment(n, -1);
    long long backtracks = 0;
    bool solved = colorMapCSP(0, 4, adj, assignment, backtracks);

    std::cout << "\n================ FINAL MAP COLORING ================\n";
    if (solved) {
        bool valid = true;
        for (int i = 0; i < n; ++i) {
            std::cout << "  " << states[i] << "  -->  " << colors[assignment[i]] << "\n";
            for (int nb : adj[i]) {
                if (assignment[i] == assignment[nb]) valid = false;
            }
        }
        std::cout << "Constraint Verification : " << (valid ? "ALL PASSED" : "FAILED") << "\n";
    } else {
        std::cout << "Map cannot be 4-colored.\n";
    }
    std::cout << "Backtracks              : " << backtracks << "\n";
    std::cout << "====================================================\n";

    return 0;
}
