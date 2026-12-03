/*
 * Problem 10: Smart Home Assistant Preparation using Goal Stack Planning
 *
 * Problem Statement:
 * A smart home assistant must prepare a house for a resident's arrival.
 * Required goal conditions:
 * - Lights must be switched ON.
 * - Air conditioning must be switched ON.
 * - Main door must be unlocked.
 * - Curtains must be opened.
 *
 * Algorithm: Goal Stack Planning (STRIPS)
 */

#include <iostream>
#include <vector>
#include <string>
#include <set>
#include <algorithm>

struct Operator {
    std::string name;
    std::vector<std::string> preconditions;
    std::vector<std::string> addList;
    std::vector<std::string> delList;
};

struct GSPItem {
    enum Kind { GOAL, CONJUNCTION, ACTION } kind;
    std::string label;
    std::vector<std::string> subgoals;
    Operator op;
};

static bool isTrue(const std::set<std::string>& state, const std::string& fact) {
    return state.find(fact) != state.end();
}

static void printState(const std::set<std::string>& state) {
    int idx = 0;
    for (const auto& s : state) {
        if (idx++ > 0) std::cout << ", ";
        std::cout << s;
    }
    std::cout << "\n";
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Smart Home Resident Arrival Preparation\n";
    std::cout << "Algorithm     : Goal Stack Planning\n";
    std::cout << "=================================================================\n\n";

    std::cout << "Select initial smart home state:\n"
              << "  1. Standard away mode (power standby, lights/AC off, door locked, curtains closed) [default]\n"
              << "  2. Custom initial device states\n"
              << "Choice: ";

    int choice = 1;
    if (!(std::cin >> choice)) choice = 1;

    std::set<std::string> state;
    if (choice == 2) {
        int lights = 0, ac = 0, door = 0, curtains = 0;
        std::cout << "Are Lights already ON? (1=Yes, 0=No): ";
        if (!(std::cin >> lights)) lights = 0;
        std::cout << "Is AC already ON? (1=Yes, 0=No): ";
        if (!(std::cin >> ac)) ac = 0;
        std::cout << "Is Main Door already UNLOCKED? (1=Yes, 0=No): ";
        if (!(std::cin >> door)) door = 0;
        std::cout << "Are Curtains already OPEN? (1=Yes, 0=No): ";
        if (!(std::cin >> curtains)) curtains = 0;

        state.insert(lights == 1 ? "Lights(ON)" : "Lights(OFF)");
        state.insert(ac == 1 ? "AC(ON)" : "AC(OFF)");
        state.insert(door == 1 ? "Door(UNLOCKED)" : "Door(LOCKED)");
        state.insert(curtains == 1 ? "Curtains(OPEN)" : "Curtains(CLOSED)");
        state.insert("PowerSupply(OFF)");
        state.insert("SecurityArmed");
    } else {
        state = {
            "PowerSupply(OFF)",
            "SecurityArmed",
            "Lights(OFF)",
            "AC(OFF)",
            "Door(LOCKED)",
            "Curtains(CLOSED)"
        };
    }

    std::vector<std::string> goals = {
        "Lights(ON)",
        "AC(ON)",
        "Door(UNLOCKED)",
        "Curtains(OPEN)"
    };

    std::vector<Operator> operators = {
        {
            "EnableMainPower()",
            {"PowerSupply(OFF)"},
            {"PowerSupply(ON)"},
            {"PowerSupply(OFF)"}
        },
        {
            "DisarmSecurity()",
            {"SecurityArmed"},
            {"SecurityDisarmed"},
            {"SecurityArmed"}
        },
        {
            "SwitchOnLights()",
            {"PowerSupply(ON)", "Lights(OFF)"},
            {"Lights(ON)"},
            {"Lights(OFF)"}
        },
        {
            "SwitchOnAC()",
            {"PowerSupply(ON)", "AC(OFF)"},
            {"AC(ON)"},
            {"AC(OFF)"}
        },
        {
            "UnlockMainDoor()",
            {"SecurityDisarmed", "Door(LOCKED)"},
            {"Door(UNLOCKED)"},
            {"Door(LOCKED)"}
        },
        {
            "OpenCurtains()",
            {"PowerSupply(ON)", "Curtains(CLOSED)"},
            {"Curtains(OPEN)"},
            {"Curtains(CLOSED)"}
        }
    };

    std::cout << "\nInitial State: ";
    printState(state);
    std::cout << "Goal State   : Lights(ON), AC(ON), Door(UNLOCKED), Curtains(OPEN)\n\n";

    std::vector<GSPItem> stack;
    stack.push_back({GSPItem::CONJUNCTION, "FINAL_GOALS", goals, {}});
    for (int i = static_cast<int>(goals.size()) - 1; i >= 0; --i) {
        stack.push_back({GSPItem::GOAL, goals[i], {}, {}});
    }

    std::vector<std::string> plan;
    int step = 0;
    const int MAX_STEPS = 100;

    std::cout << "--- Goal Stack Execution ---\n";
    while (!stack.empty() && step < MAX_STEPS) {
        ++step;
        GSPItem top = stack.back();
        stack.pop_back();

        if (top.kind == GSPItem::CONJUNCTION) {
            bool ok = true;
            for (const auto& g : top.subgoals) {
                if (!isTrue(state, g)) { ok = false; break; }
            }
            if (!ok) {
                stack.push_back(top);
                for (int i = static_cast<int>(top.subgoals.size()) - 1; i >= 0; --i) {
                    if (!isTrue(state, top.subgoals[i])) {
                        stack.push_back({GSPItem::GOAL, top.subgoals[i], {}, {}});
                    }
                }
            } else {
                std::cout << "[Step " << step << "] Conjunction satisfied: " << top.label << "\n";
            }
        } else if (top.kind == GSPItem::GOAL) {
            if (isTrue(state, top.label)) {
                std::cout << "[Step " << step << "] Fact already satisfied: " << top.label << "\n";
                continue;
            }
            bool foundOp = false;
            for (const auto& op : operators) {
                if (std::find(op.addList.begin(), op.addList.end(), top.label) != op.addList.end()) {
                    std::cout << "[Step " << step << "] Achieve '" << top.label
                              << "' using " << op.name << "\n";
                    stack.push_back({GSPItem::ACTION, op.name, {}, op});
                    stack.push_back({GSPItem::CONJUNCTION, "PRE(" + op.name + ")", op.preconditions, {}});
                    for (int i = static_cast<int>(op.preconditions.size()) - 1; i >= 0; --i) {
                        stack.push_back({GSPItem::GOAL, op.preconditions[i], {}, {}});
                    }
                    foundOp = true;
                    break;
                }
            }
            if (!foundOp) {
                std::cout << "[Step " << step << "] Unable to achieve: " << top.label << "\n";
                break;
            }
        } else {
            bool preOk = true;
            for (const auto& p : top.op.preconditions) {
                if (!isTrue(state, p)) preOk = false;
            }
            if (preOk) {
                for (const auto& d : top.op.delList) state.erase(d);
                for (const auto& a : top.op.addList) state.insert(a);
                plan.push_back(top.op.name);
                std::cout << "[Step " << step << "] EXECUTE: " << top.op.name << "\n";
            }
        }
    }

    std::cout << "\n================ FINAL ACTION PLAN ================\n";
    if (plan.empty()) {
        std::cout << "  No actions required (house is already prepared).\n";
    } else {
        for (size_t i = 0; i < plan.size(); ++i) {
            std::cout << "  " << (i + 1) << ". " << plan[i] << "\n";
        }
    }
    std::cout << "Final State  : ";
    printState(state);
    std::cout << "Total Actions: " << plan.size() << "\n";
    std::cout << "===================================================\n";

    return 0;
}
