/*
 * Problem 22: N-Queens Problem using Constraint Satisfaction Problem (CSP)
 *
 * Problem Statement:
 * Implement N-Queens problem using CSP.
 * Place N queens on an N x N chessboard such that no two queens attack each
 * other (no shared row, column, or diagonal).
 *
 * Algorithm: CSP Backtracking with Forward Checking (column & diagonal pruning)
 */

#include <iostream>
#include <vector>
#include <limits>

static void printChessboard(const std::vector<int>& colForRow) {
    int n = static_cast<int>(colForRow.size());
    std::cout << "\nChessboard Solution (" << n << "x" << n << "):\n";
    for (int r = 0; r < n; ++r) {
        std::cout << "  ";
        for (int c = 0; c < n; ++c) {
            std::cout << (colForRow[r] == c ? "Q " : ". ");
        }
        std::cout << "\n";
    }
}

static bool solveNQueensCSP(int row, int n,
                            std::vector<int>& colForRow,
                            std::vector<bool>& usedCol,
                            std::vector<bool>& usedDiag1,
                            std::vector<bool>& usedDiag2,
                            long long& backtracks) {
    if (row == n) return true;

    for (int col = 0; col < n; ++col) {
        int d1 = row - col + n - 1;
        int d2 = row + col;
        if (!usedCol[col] && !usedDiag1[d1] && !usedDiag2[d2]) {
            colForRow[row] = col;
            usedCol[col] = usedDiag1[d1] = usedDiag2[d2] = true;

            if (solveNQueensCSP(row + 1, n, colForRow, usedCol, usedDiag1, usedDiag2, backtracks)) {
                return true;
            }

            usedCol[col] = usedDiag1[d1] = usedDiag2[d2] = false;
            colForRow[row] = -1;
            ++backtracks;
        }
    }
    return false;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : N-Queens Problem\n";
    std::cout << "Algorithm     : CSP Backtracking with Constraint Checking\n";
    std::cout << "=================================================================\n\n";

    std::cout << "Enter board size N (default 8, valid N >= 1): ";
    int n = 8;
    if (!(std::cin >> n)) {
        n = 8;
    } else if (n < 1 || n > 20) {
        std::cout << "Out-of-range N (allowed 1..20). Using N = 8.\n";
        n = 8;
    }

    std::cout << "\n--- CSP Formulation ---\n";
    std::cout << "Variables   : Row_0, Row_1, ..., Row_" << (n - 1) << " (1 queen per row)\n";
    std::cout << "Domain      : {0, 1, ..., " << (n - 1) << "} (column positions)\n";
    std::cout << "Constraints : AllDifferent(cols), |r1 - r2| != |c1 - c2| (no diagonal attacks)\n";

    std::vector<int> colForRow(n, -1);
    std::vector<bool> usedCol(n, false);
    std::vector<bool> usedDiag1(2 * n - 1, false);
    std::vector<bool> usedDiag2(2 * n - 1, false);
    long long backtracks = 0;

    bool solved = solveNQueensCSP(0, n, colForRow, usedCol, usedDiag1, usedDiag2, backtracks);

    std::cout << "\n================ FINAL RESULT ================\n";
    if (solved) {
        std::cout << "Queen Positions (Row -> Col): ";
        for (int r = 0; r < n; ++r) {
            std::cout << "(" << r << "," << colForRow[r] << ")" << (r + 1 < n ? " " : "");
        }
        std::cout << "\n";
        printChessboard(colForRow);
    } else {
        std::cout << "No solution exists for N = " << n << " (N=2 and N=3 are unsatisfiable).\n";
    }
    std::cout << "\nBacktracks Required: " << backtracks << "\n";
    std::cout << "==============================================\n";

    return 0;
}
