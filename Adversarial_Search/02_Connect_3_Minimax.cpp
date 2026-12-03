/*
 * Problem 2: Connect-3 Game using Minimax Algorithm
 *
 * Problem Statement:
 * Connect-3 is a two-player deterministic, zero-sum, turn-based game played on a
 * 4 x 4 vertical grid. Player 1 (MAX, symbol 'X') and Player 2 (MIN, symbol 'O')
 * take turns dropping their pieces into one of the 4 columns. A piece falls to the
 * lowest available empty row in the chosen column. The first player to align 3 of
 * their pieces horizontally, vertically, or diagonally wins. If all 16 cells are
 * filled with no winner, the game is a draw.
 *
 * Algorithm: Minimax with Alpha-Beta Pruning & Depth-Limited Heuristic Evaluation
 */

#include <iostream>
#include <vector>
#include <limits>
#include <algorithm>

const int ROWS = 4;
const int COLS = 4;
const char EMPTY = '.';
const char MAX_SYM = 'X';
const char MIN_SYM = 'O';

struct MoveStats {
    int nodesEvaluated = 0;
};

static void printBoard(const std::vector<std::vector<char>>& board) {
    std::cout << "\n  0 1 2 3  (Columns)\n";
    std::cout << " +-------+\n";
    for (int r = 0; r < ROWS; ++r) {
        std::cout << r << "|";
        for (int c = 0; c < COLS; ++c) {
            std::cout << board[r][c] << (c + 1 < COLS ? " " : "");
        }
        std::cout << "|\n";
    }
    std::cout << " +-------+\n";
}

static bool isColumnPlayable(const std::vector<std::vector<char>>& board, int col) {
    return col >= 0 && col < COLS && board[0][col] == EMPTY;
}

static int dropPiece(std::vector<std::vector<char>>& board, int col, char sym) {
    for (int r = ROWS - 1; r >= 0; --r) {
        if (board[r][col] == EMPTY) {
            board[r][col] = sym;
            return r;
        }
    }
    return -1;
}

static void undoPiece(std::vector<std::vector<char>>& board, int row, int col) {
    board[row][col] = EMPTY;
}

static bool checkWin(const std::vector<std::vector<char>>& board, char sym) {
    // Horizontal 3-in-a-row
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c <= COLS - 3; ++c) {
            if (board[r][c] == sym && board[r][c + 1] == sym && board[r][c + 2] == sym)
                return true;
        }
    }
    // Vertical 3-in-a-row
    for (int r = 0; r <= ROWS - 3; ++r) {
        for (int c = 0; c < COLS; ++c) {
            if (board[r][c] == sym && board[r + 1][c] == sym && board[r + 2][c] == sym)
                return true;
        }
    }
    // Diagonal down-right
    for (int r = 0; r <= ROWS - 3; ++r) {
        for (int c = 0; c <= COLS - 3; ++c) {
            if (board[r][c] == sym && board[r + 1][c + 1] == sym && board[r + 2][c + 2] == sym)
                return true;
        }
    }
    // Diagonal down-left
    for (int r = 0; r <= ROWS - 3; ++r) {
        for (int c = 2; c < COLS; ++c) {
            if (board[r][c] == sym && board[r + 1][c - 1] == sym && board[r + 2][c - 2] == sym)
                return true;
        }
    }
    return false;
}

static bool isBoardFull(const std::vector<std::vector<char>>& board) {
    for (int c = 0; c < COLS; ++c) {
        if (board[0][c] == EMPTY) return false;
    }
    return true;
}

static int scoreWindow(char a, char b, char c) {
    int maxCount = (a == MAX_SYM) + (b == MAX_SYM) + (c == MAX_SYM);
    int minCount = (a == MIN_SYM) + (b == MIN_SYM) + (c == MIN_SYM);
    int emptyCount = (a == EMPTY) + (b == EMPTY) + (c == EMPTY);

    if (maxCount == 2 && emptyCount == 1) return 10;
    if (minCount == 2 && emptyCount == 1) return -10;
    if (maxCount == 1 && emptyCount == 2) return 2;
    if (minCount == 1 && emptyCount == 2) return -2;
    return 0;
}

static int evaluateHeuristic(const std::vector<std::vector<char>>& board) {
    int score = 0;
    // Prefer center columns
    for (int r = 0; r < ROWS; ++r) {
        if (board[r][1] == MAX_SYM) score += 2;
        if (board[r][2] == MAX_SYM) score += 2;
        if (board[r][1] == MIN_SYM) score -= 2;
        if (board[r][2] == MIN_SYM) score -= 2;
    }
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c <= COLS - 3; ++c)
            score += scoreWindow(board[r][c], board[r][c + 1], board[r][c + 2]);
    }
    for (int r = 0; r <= ROWS - 3; ++r) {
        for (int c = 0; c < COLS; ++c)
            score += scoreWindow(board[r][c], board[r + 1][c], board[r + 2][c]);
    }
    for (int r = 0; r <= ROWS - 3; ++r) {
        for (int c = 0; c <= COLS - 3; ++c)
            score += scoreWindow(board[r][c], board[r + 1][c + 1], board[r + 2][c + 2]);
    }
    for (int r = 0; r <= ROWS - 3; ++r) {
        for (int c = 2; c < COLS; ++c)
            score += scoreWindow(board[r][c], board[r + 1][c - 1], board[r + 2][c - 2]);
    }
    return score;
}

static int minimax(std::vector<std::vector<char>>& board, int depth, int maxDepth,
                   bool isMax, int alpha, int beta, MoveStats& stats) {
    ++stats.nodesEvaluated;

    if (checkWin(board, MAX_SYM)) return 1000 - depth;
    if (checkWin(board, MIN_SYM)) return -1000 + depth;
    if (isBoardFull(board)) return 0;
    if (depth >= maxDepth) return evaluateHeuristic(board);

    const int colOrder[4] = {1, 2, 0, 3}; // Center-first ordering improves pruning

    if (isMax) {
        int best = std::numeric_limits<int>::min();
        for (int idx = 0; idx < COLS; ++idx) {
            int c = colOrder[idx];
            if (!isColumnPlayable(board, c)) continue;
            int r = dropPiece(board, c, MAX_SYM);
            int val = minimax(board, depth + 1, maxDepth, false, alpha, beta, stats);
            undoPiece(board, r, c);
            best = std::max(best, val);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (int idx = 0; idx < COLS; ++idx) {
            int c = colOrder[idx];
            if (!isColumnPlayable(board, c)) continue;
            int r = dropPiece(board, c, MIN_SYM);
            int val = minimax(board, depth + 1, maxDepth, true, alpha, beta, stats);
            undoPiece(board, r, c);
            best = std::min(best, val);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

static int chooseBestMove(std::vector<std::vector<char>>& board, bool isMax, int maxDepth, MoveStats& stats) {
    const int colOrder[4] = {1, 2, 0, 3};
    int bestCol = -1;
    int bestVal = isMax ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();

    for (int idx = 0; idx < COLS; ++idx) {
        int c = colOrder[idx];
        if (!isColumnPlayable(board, c)) continue;
        int r = dropPiece(board, c, isMax ? MAX_SYM : MIN_SYM);
        int val = minimax(board, 1, maxDepth, !isMax,
                          std::numeric_limits<int>::min(),
                          std::numeric_limits<int>::max(), stats);
        undoPiece(board, r, c);

        if ((isMax && val > bestVal) || (!isMax && val < bestVal)) {
            bestVal = val;
            bestCol = c;
        }
    }
    return bestCol;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Connect-3 (4x4 Vertical Grid)\n";
    std::cout << "Algorithm     : Minimax with Alpha-Beta Pruning\n";
    std::cout << "=================================================================\n\n";

    std::cout << "Select game mode:\n"
              << "  1. AI vs AI Demonstration (default)\n"
              << "  2. Human (X - MAX) vs AI (O - MIN)\n"
              << "Choice: ";

    int mode = 1;
    if (!(std::cin >> mode)) {
        mode = 1;
    }

    std::vector<std::vector<char>> board(ROWS, std::vector<char>(COLS, EMPTY));
    const int searchDepth = 9; // Deep enough for strong Connect-3 play on 4x4 grid
    bool maxTurn = true;
    int totalMoves = 0;
    int totalNodesEvaluated = 0;

    std::cout << "\nInitial 4x4 Board (MAX='X', MIN='O'):";
    printBoard(board);

    while (true) {
        int chosenCol = -1;
        MoveStats stats;

        if (mode == 2 && maxTurn) {
            std::cout << "\nYour turn (Player X). Enter column (0-3): ";
            if (!(std::cin >> chosenCol)) {
                std::cout << "\nInput stream ended. Switching remaining turns to AI...\n";
                mode = 1;
                chosenCol = chooseBestMove(board, maxTurn, searchDepth, stats);
            } else {
                while (!isColumnPlayable(board, chosenCol)) {
                    std::cout << "Invalid or full column. Choose column (0-3): ";
                    std::cin.clear();
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    if (!(std::cin >> chosenCol)) {
                        chosenCol = -1;
                        break;
                    }
                }
                if (chosenCol == -1) break;
            }
        } else {
            chosenCol = chooseBestMove(board, maxTurn, searchDepth, stats);
            totalNodesEvaluated += stats.nodesEvaluated;
            std::cout << "\nAI (" << (maxTurn ? "MAX 'X'" : "MIN 'O'")
                      << ") selects column " << chosenCol
                      << " (evaluated " << stats.nodesEvaluated << " game states)\n";
        }

        if (!isColumnPlayable(board, chosenCol)) break;

        char sym = maxTurn ? MAX_SYM : MIN_SYM;
        dropPiece(board, chosenCol, sym);
        ++totalMoves;
        printBoard(board);

        if (checkWin(board, sym)) {
            std::cout << "\n================ FINAL RESULT ================\n";
            std::cout << "Winner               : Player " << (maxTurn ? "1 (MAX 'X')" : "2 (MIN 'O')") << "\n";
            std::cout << "Total Plies Played   : " << totalMoves << "\n";
            std::cout << "Total States Searched: " << totalNodesEvaluated << "\n";
            std::cout << "==============================================\n";
            return 0;
        }
        if (isBoardFull(board)) {
            std::cout << "\n================ FINAL RESULT ================\n";
            std::cout << "Outcome              : Draw (All 16 cells filled)\n";
            std::cout << "Total Plies Played   : " << totalMoves << "\n";
            std::cout << "Total States Searched: " << totalNodesEvaluated << "\n";
            std::cout << "==============================================\n";
            return 0;
        }

        maxTurn = !maxTurn;
    }

    return 0;
}
