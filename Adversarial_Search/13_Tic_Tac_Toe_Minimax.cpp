/*
 * Problem 13: Intelligent Tic-Tac-Toe Game using Minimax Algorithm
 *
 * Problem Statement:
 * Develop an intelligent Tic-Tac-Toe game in which a human player competes against
 * an AI agent. The AI agent must use the Minimax algorithm to select the best
 * possible move.
 *
 * Algorithm: Minimax (optimal play on 3x3 board)
 */

#include <iostream>
#include <vector>
#include <limits>
#include <algorithm>

const char HUMAN = 'X';
const char AI = 'O';
const char EMPTY = ' ';

static void printBoard(const std::vector<char>& b) {
    std::cout << "\n";
    for (int r = 0; r < 3; ++r) {
        std::cout << "  ";
        for (int c = 0; c < 3; ++c) {
            int idx = r * 3 + c;
            char display = (b[idx] == EMPTY) ? static_cast<char>('1' + idx) : b[idx];
            std::cout << " " << display << " ";
            if (c < 2) std::cout << "|";
        }
        std::cout << "\n";
        if (r < 2) std::cout << "  ---+---+---\n";
    }
    std::cout << "\n";
}

static char checkWinner(const std::vector<char>& b) {
    const int wins[8][3] = {
        {0, 1, 2}, {3, 4, 5}, {6, 7, 8},
        {0, 3, 6}, {1, 4, 7}, {2, 5, 8},
        {0, 4, 8}, {2, 4, 6}
    };
    for (int i = 0; i < 8; ++i) {
        if (b[wins[i][0]] != EMPTY &&
            b[wins[i][0]] == b[wins[i][1]] &&
            b[wins[i][1]] == b[wins[i][2]]) {
            return b[wins[i][0]];
        }
    }
    return EMPTY;
}

static bool hasMovesLeft(const std::vector<char>& b) {
    for (char c : b) {
        if (c == EMPTY) return true;
    }
    return false;
}

static int minimax(std::vector<char>& board, int depth, bool isAI, int& nodesEvaluated) {
    ++nodesEvaluated;
    char winner = checkWinner(board);
    if (winner == AI) return 10 - depth;
    if (winner == HUMAN) return depth - 10;
    if (!hasMovesLeft(board)) return 0;

    if (isAI) {
        int best = std::numeric_limits<int>::min();
        for (int i = 0; i < 9; ++i) {
            if (board[i] == EMPTY) {
                board[i] = AI;
                best = std::max(best, minimax(board, depth + 1, false, nodesEvaluated));
                board[i] = EMPTY;
            }
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (int i = 0; i < 9; ++i) {
            if (board[i] == EMPTY) {
                board[i] = HUMAN;
                best = std::min(best, minimax(board, depth + 1, true, nodesEvaluated));
                board[i] = EMPTY;
            }
        }
        return best;
    }
}

static int findBestMove(std::vector<char>& board, char playerSym, int& nodesEvaluated) {
    bool isAI = (playerSym == AI);
    int bestMove = -1;
    int bestVal = isAI ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();

    for (int i = 0; i < 9; ++i) {
        if (board[i] == EMPTY) {
            board[i] = playerSym;
            int val = minimax(board, 0, !isAI, nodesEvaluated);
            board[i] = EMPTY;
            if ((isAI && val > bestVal) || (!isAI && val < bestVal)) {
                bestVal = val;
                bestMove = i;
            }
        }
    }
    return bestMove;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Intelligent Tic-Tac-Toe (Human vs AI)\n";
    std::cout << "Algorithm     : Minimax Algorithm\n";
    std::cout << "=================================================================\n\n";

    std::cout << "Select mode:\n"
              << "  1. AI vs AI Optimal Play Demo (default)\n"
              << "  2. Human (X) vs AI (O)\n"
              << "Choice: ";
    int mode = 1;
    if (!(std::cin >> mode)) mode = 1;

    std::vector<char> board(9, EMPTY);
    bool humanTurn = true;
    int totalNodes = 0;

    std::cout << "Initial Board (positions 1-9):";
    printBoard(board);

    while (hasMovesLeft(board) && checkWinner(board) == EMPTY) {
        int move = -1;
        int evalNodes = 0;

        if (mode == 2 && humanTurn) {
            std::cout << "Your move (X). Enter cell (1-9): ";
            int cell = 0;
            if (!(std::cin >> cell)) {
                std::cout << "\nInput stream ended; completing game with Minimax AI...\n";
                mode = 1;
                move = findBestMove(board, HUMAN, evalNodes);
            } else {
                while (cell < 1 || cell > 9 || board[cell - 1] != EMPTY) {
                    std::cout << "Invalid or occupied cell. Enter 1-9: ";
                    std::cin.clear();
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    if (!(std::cin >> cell)) {
                        cell = -1;
                        break;
                    }
                }
                if (cell == -1) break;
                move = cell - 1;
            }
        } else {
            char sym = humanTurn ? HUMAN : AI;
            move = findBestMove(board, sym, evalNodes);
            totalNodes += evalNodes;
            std::cout << "AI (" << sym << ") chooses cell " << (move + 1)
                      << " (evaluated " << evalNodes << " Minimax nodes)\n";
        }

        if (move < 0 || move >= 9 || board[move] != EMPTY) break;
        board[move] = humanTurn ? HUMAN : AI;
        printBoard(board);
        humanTurn = !humanTurn;
    }

    char winner = checkWinner(board);
    std::cout << "================ FINAL RESULT ================\n";
    if (winner == HUMAN) {
        std::cout << "Winner               : Player X\n";
    } else if (winner == AI) {
        std::cout << "Winner               : AI Agent (O)\n";
    } else {
        std::cout << "Outcome              : Draw (Optimal Minimax Play)\n";
    }
    std::cout << "Total Minimax Nodes  : " << totalNodes << "\n";
    std::cout << "==============================================\n";

    return 0;
}
