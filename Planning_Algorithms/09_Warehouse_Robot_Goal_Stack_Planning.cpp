/*
 * Problem 9: Automated Warehouse Robot Task Planning using Goal Stack Planning
 *
 * Problem Statement:
 * An automated warehouse robot must collect a package from Storage Area A,
 * move it to the loading area, and place it on a delivery vehicle.
 * Implement Goal Stack Planning (STRIPS-style) to determine the sequence of actions.
 */

#include <iostream>
#include <vector>
#include <string>
#include <set>
#include <stack>
#include <algorithm>
#include <sstream>

struct Action {
    std::string name;
    std::vector<std::string> preconditions;
    std::vector<std::string> addList;
    std::vector<std::string> delList;
};

struct StackItem {
    enum Type { GOAL, CONJUNCTION, ACTION } type;
    std::string text;
    std::vector<std::string> goals;
    Action action;
};

static std::string joinSet(const std::set<std::string>& s) {
    std::string out;
    int idx = 0;
    for (const auto& item : s) {
        if (idx++ > 0) out += ", ";
        out += item;
    }
    return out.empty() ? "(empty)" : out;
}

static bool holds(const std::set<std::string>& state, const std::string& pred) {
    return state.find(pred) != state.end();
}

static void applyAction(std::set<std::string>& state, const Action& act) {
    for (const auto& d : act.delList) state.erase(d);
    for (const auto& a : act.addList) state.insert(a);
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Warehouse Robot Package Loading Planner\n";
    std::cout << "Algorithm     : Goal Stack Planning (STRIPS)\n";
    std::cout << "=================================================================\n\n";

    std::cout << "Select initial robot location:\n"
              << "  1. Robot starts at Dock / Home (default)\n"
              << "  2. Robot starts at Storage_A\n"
              << "Choice: ";
    int choice = 1;
    if (!(std::cin >> choice)) choice = 1;

    std::set<std::string> state;
    if (choice == 2) {
        state.insert("RobotAt(Storage_A)");
    } else {
        state.insert("RobotAt(Dock)");
    }
    state.insert("PackageAt(Storage_A)");
    state.insert("RobotEmpty");
    state.insert("VehicleAt(Loading_Area)");

    std::vector<std::string> goalState = {
        "PackageOn(Delivery_Vehicle)",
        "PackageAt(Loading_Area)"
    };

    // STRIPS Operator Schema Grounded for Warehouse Domain
    std::vector<Action> operators = {
        {
            "Move(Dock, Storage_A)",
            {"RobotAt(Dock)"},
            {"RobotAt(Storage_A)"},
            {"RobotAt(Dock)"}
        },
        {
            "Move(Loading_Area, Storage_A)",
            {"RobotAt(Loading_Area)"},
            {"RobotAt(Storage_A)"},
            {"RobotAt(Loading_Area)"}
        },
        {
            "PickUp(Package, Storage_A)",
            {"RobotAt(Storage_A)", "PackageAt(Storage_A)", "RobotEmpty"},
            {"Holding(Package)"},
            {"PackageAt(Storage_A)", "RobotEmpty"}
        },
        {
            "Carry(Storage_A, Loading_Area)",
            {"RobotAt(Storage_A)", "Holding(Package)"},
            {"RobotAt(Loading_Area)"},
            {"RobotAt(Storage_A)"}
        },
        {
            "Move(Storage_A, Loading_Area)",
            {"RobotAt(Storage_A)"},
            {"RobotAt(Loading_Area)"},
            {"RobotAt(Storage_A)"}
        },
        {
            "PlaceOnVehicle(Package, Loading_Area)",
            {"RobotAt(Loading_Area)", "Holding(Package)", "VehicleAt(Loading_Area)"},
            {"PackageOn(Delivery_Vehicle)", "PackageAt(Loading_Area)", "RobotEmpty"},
            {"Holding(Package)"}
        }
    };

    std::cout << "\nInitial World State : " << joinSet(state) << "\n";
    std::cout << "Goal Conditions     : ";
    for (size_t i = 0; i < goalState.size(); ++i) {
        std::cout << goalState[i] << (i + 1 < goalState.size() ? " AND " : "\n\n");
    }

    std::vector<StackItem> goalStack;
    goalStack.push_back({StackItem::CONJUNCTION, "ALL_GOALS", goalState, {}});
    for (int i = static_cast<int>(goalState.size()) - 1; i >= 0; --i) {
        goalStack.push_back({StackItem::GOAL, goalState[i], {}, {}});
    }

    std::vector<std::string> plan;
    int step = 0;
    const int MAX_STEPS = 100;

    std::cout << "--- Goal Stack Execution Trace ---\n";
    while (!goalStack.empty() && step < MAX_STEPS) {
        ++step;
        StackItem top = goalStack.back();
        goalStack.pop_back();

        if (top.type == StackItem::CONJUNCTION) {
            bool allSatisfied = true;
            for (const auto& g : top.goals) {
                if (!holds(state, g)) {
                    allSatisfied = false;
                    break;
                }
            }
            if (!allSatisfied) {
                goalStack.push_back(top);
                for (int i = static_cast<int>(top.goals.size()) - 1; i >= 0; --i) {
                    if (!holds(state, top.goals[i])) {
                        goalStack.push_back({StackItem::GOAL, top.goals[i], {}, {}});
                    }
                }
                std::cout << "[Step " << step << "] Re-queued unsatisfied compound goals.\n";
            } else {
                std::cout << "[Step " << step << "] Compound goal satisfied!\n";
            }
        } else if (top.type == StackItem::GOAL) {
            if (holds(state, top.text)) {
                std::cout << "[Step " << step << "] Goal already true: " << top.text << "\n";
                continue;
            }
            // Find an operator that adds this goal
            bool matched = false;
            for (const auto& op : operators) {
                if (std::find(op.addList.begin(), op.addList.end(), top.text) != op.addList.end()) {
                    std::cout << "[Step " << step << "] Subgoal '" << top.text
                              << "' -> Push Operator: " << op.name << "\n";
                    goalStack.push_back({StackItem::ACTION, op.name, {}, op});
                    goalStack.push_back({StackItem::CONJUNCTION, "PRE(" + op.name + ")", op.preconditions, {}});
                    for (int i = static_cast<int>(op.preconditions.size()) - 1; i >= 0; --i) {
                        goalStack.push_back({StackItem::GOAL, op.preconditions[i], {}, {}});
                    }
                    matched = true;
                    break;
                }
            }
            if (!matched) {
                std::cout << "[Step " << step << "] ERROR: No operator achieves " << top.text << "\n";
                break;
            }
        } else if (top.type == StackItem::ACTION) {
            bool preOk = true;
            for (const auto& p : top.action.preconditions) {
                if (!holds(state, p)) preOk = false;
            }
            if (preOk) {
                applyAction(state, top.action);
                plan.push_back(top.action.name);
                std::cout << "[Step " << step << "] EXECUTE ACTION: " << top.action.name << "\n";
                std::cout << "          New State: " << joinSet(state) << "\n";
            } else {
                std::cout << "[Step " << step << "] Preconditions missing for " << top.action.name << "\n";
            }
        }
    }

    std::cout << "\n================ FINAL GENERATED PLAN ================\n";
    for (size_t i = 0; i < plan.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << plan[i] << "\n";
    }
    std::cout << "Final World State : " << joinSet(state) << "\n";
    std::cout << "Total Actions     : " << plan.size() << "\n";
    std::cout << "Planning Steps    : " << step << "\n";
    std::cout << "======================================================\n";

    return 0;
}
