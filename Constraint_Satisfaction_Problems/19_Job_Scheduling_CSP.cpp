/*
 * Problem 19: Job Shop Scheduling using CSP
 *
 * Problem Statement:
 * A manufacturing company has multiple machines and several jobs. Each job
 * consists of a sequence of operations, and each operation requires a specific
 * machine and processing time.
 * Requirements:
 * - Define job operations as variables.
 * - Define possible starting times as domains.
 * - Ensure that two operations do not use the same machine simultaneously.
 * - Maintain the precedence order of operations.
 * - Generate a valid schedule.
 */

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <limits>

struct Operation {
    int jobId;
    int opOrder;
    int machine;
    int duration;
    std::string label;
};

static bool isConsistent(int opIdx, int startTime,
                         const std::vector<Operation>& ops,
                         const std::vector<int>& startTimes) {
    const Operation& cur = ops[opIdx];
    int endTime = startTime + cur.duration;

    for (int i = 0; i < opIdx; ++i) {
        if (startTimes[i] == -1) continue;
        const Operation& prev = ops[i];
        int prevStart = startTimes[i];
        int prevEnd = prevStart + prev.duration;

        // Precedence constraint within same job
        if (prev.jobId == cur.jobId && prev.opOrder < cur.opOrder) {
            if (startTime < prevEnd) return false;
        }
        // Machine disjunctive constraint
        if (prev.machine == cur.machine) {
            bool overlap = !(endTime <= prevStart || prevEnd <= startTime);
            if (overlap) return false;
        }
    }
    return true;
}

static bool solveJobShopCSP(int opIdx, int horizon,
                            const std::vector<Operation>& ops,
                            std::vector<int>& startTimes,
                            long long& statesExplored) {
    ++statesExplored;
    if (opIdx == static_cast<int>(ops.size())) return true;

    int minStart = 0;
    for (int i = 0; i < opIdx; ++i) {
        if (ops[i].jobId == ops[opIdx].jobId && ops[i].opOrder < ops[opIdx].opOrder) {
            minStart = std::max(minStart, startTimes[i] + ops[i].duration);
        }
    }

    for (int t = minStart; t + ops[opIdx].duration <= horizon; ++t) {
        if (isConsistent(opIdx, t, ops, startTimes)) {
            startTimes[opIdx] = t;
            if (solveJobShopCSP(opIdx + 1, horizon, ops, startTimes, statesExplored)) {
                return true;
            }
            startTimes[opIdx] = -1;
        }
    }
    return false;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Manufacturing Job Shop Scheduling (CSP)\n";
    std::cout << "Algorithm     : CSP Backtracking with Precedence & Disjunctive Constraints\n";
    std::cout << "=================================================================\n\n";

    std::cout << "Enter scheduling horizon (default 20): ";
    int horizon = 20;
    if (!(std::cin >> horizon) || horizon < 5) horizon = 20;

    // 3 Jobs, 3 Machines (M0, M1, M2), ordered operations per job
    std::vector<Operation> ops = {
        {0, 0, 0, 3, "Job1_Op1(M0,3h)"},
        {0, 1, 1, 2, "Job1_Op2(M1,2h)"},
        {0, 2, 2, 2, "Job1_Op3(M2,2h)"},
        {1, 0, 1, 2, "Job2_Op1(M1,2h)"},
        {1, 1, 2, 4, "Job2_Op2(M2,4h)"},
        {1, 2, 0, 3, "Job2_Op3(M0,3h)"},
        {2, 0, 2, 3, "Job3_Op1(M2,3h)"},
        {2, 1, 0, 2, "Job3_Op2(M0,2h)"},
        {2, 2, 1, 3, "Job3_Op3(M1,3h)"}
    };

    std::cout << "\n--- CSP Formulation ---\n";
    std::cout << "Variables (Operations): " << ops.size() << "\n";
    std::cout << "Domain (Start Times)  : [0 .. " << horizon << "]\n";
    std::cout << "Constraints:\n"
              << "  1. Job Precedence: Op(k) start >= Op(k-1) end\n"
              << "  2. Machine Non-Overlap: No two operations on same machine overlap\n\n";

    std::vector<int> startTimes(ops.size(), -1);
    long long statesExplored = 0;

    bool solved = solveJobShopCSP(0, horizon, ops, startTimes, statesExplored);

    std::cout << "================ VALID JOB SCHEDULE ================\n";
    if (solved) {
        int makespan = 0;
        for (size_t i = 0; i < ops.size(); ++i) {
            int finish = startTimes[i] + ops[i].duration;
            makespan = std::max(makespan, finish);
            std::cout << "  " << ops[i].label << "  ->  Start: " << startTimes[i]
                      << "h, Finish: " << finish << "h (Machine M" << ops[i].machine << ")\n";
        }
        std::cout << "Total Schedule Makespan : " << makespan << " hours\n";
    } else {
        std::cout << "No valid schedule found within horizon " << horizon << ".\n";
    }
    std::cout << "CSP States Explored     : " << statesExplored << "\n";
    std::cout << "====================================================\n";

    return 0;
}
