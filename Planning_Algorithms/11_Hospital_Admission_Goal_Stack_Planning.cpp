/*
 * Problem 11: Hospital Patient Admission Planning using Goal Stack Planning
 *
 * Problem Statement:
 * A hospital needs to plan the admission of a patient. The patient must undergo
 * registration, medical examination, bed allocation and admission confirmation.
 * Design and implement a planning system using Goal Stack Planning to generate
 * a valid sequence of activities.
 */

#include <iostream>
#include <vector>
#include <string>
#include <set>
#include <algorithm>

struct Action {
    std::string name;
    std::vector<std::string> preconditions;
    std::vector<std::string> addList;
    std::vector<std::string> delList;
};

struct StackNode {
    enum Kind { GOAL, CONJUNCTION, ACTION } kind;
    std::string text;
    std::vector<std::string> goals;
    Action action;
};

static bool hasFact(const std::set<std::string>& st, const std::string& f) {
    return st.find(f) != st.end();
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Hospital Patient Admission Activity Planner\n";
    std::cout << "Algorithm     : Goal Stack Planning\n";
    std::cout << "=================================================================\n\n";

    std::cout << "Select patient status:\n"
              << "  1. New Walk-in Patient (unregistered, unexamined, no bed) [default]\n"
              << "  2. Pre-registered Patient (registration already complete)\n"
              << "Choice: ";
    int choice = 1;
    if (!(std::cin >> choice)) choice = 1;

    std::set<std::string> state = {
        "PatientArrived",
        "BedAvailable",
        "DoctorAvailable"
    };
    if (choice == 2) {
        state.insert("Registered");
    }

    std::vector<std::string> goals = {
        "Registered",
        "MedicallyExamined",
        "BedAllocated",
        "AdmissionConfirmed"
    };

    std::vector<Action> operators = {
        {
            "RegisterPatient",
            {"PatientArrived"},
            {"Registered"},
            {}
        },
        {
            "ConductMedicalExamination",
            {"Registered", "DoctorAvailable"},
            {"MedicallyExamined"},
            {}
        },
        {
            "AllocateHospitalBed",
            {"Registered", "MedicallyExamined", "BedAvailable"},
            {"BedAllocated"},
            {"BedAvailable"}
        },
        {
            "ConfirmAdmission",
            {"Registered", "MedicallyExamined", "BedAllocated"},
            {"AdmissionConfirmed"},
            {}
        }
    };

    std::cout << "\nInitial State: ";
    for (auto it = state.begin(); it != state.end(); ++it) {
        if (it != state.begin()) std::cout << ", ";
        std::cout << *it;
    }
    std::cout << "\nGoal State   : Registered, MedicallyExamined, BedAllocated, AdmissionConfirmed\n\n";

    std::vector<StackNode> stack;
    stack.push_back({StackNode::CONJUNCTION, "ADMISSION_GOALS", goals, {}});
    for (int i = static_cast<int>(goals.size()) - 1; i >= 0; --i) {
        stack.push_back({StackNode::GOAL, goals[i], {}, {}});
    }

    std::vector<std::string> plan;
    int step = 0;

    std::cout << "--- Goal Stack Trace ---\n";
    while (!stack.empty() && step < 100) {
        ++step;
        StackNode top = stack.back();
        stack.pop_back();

        if (top.kind == StackNode::CONJUNCTION) {
            bool allOk = true;
            for (const auto& g : top.goals) {
                if (!hasFact(state, g)) { allOk = false; break; }
            }
            if (!allOk) {
                stack.push_back(top);
                for (int i = static_cast<int>(top.goals.size()) - 1; i >= 0; --i) {
                    if (!hasFact(state, top.goals[i])) {
                        stack.push_back({StackNode::GOAL, top.goals[i], {}, {}});
                    }
                }
            } else {
                std::cout << "[Step " << step << "] Precondition/Goal set satisfied: " << top.text << "\n";
            }
        } else if (top.kind == StackNode::GOAL) {
            if (hasFact(state, top.text)) {
                std::cout << "[Step " << step << "] Already satisfied: " << top.text << "\n";
                continue;
            }
            for (const auto& op : operators) {
                if (std::find(op.addList.begin(), op.addList.end(), top.text) != op.addList.end()) {
                    std::cout << "[Step " << step << "] Subgoal '" << top.text
                              << "' -> Push Action: " << op.name << "\n";
                    stack.push_back({StackNode::ACTION, op.name, {}, op});
                    stack.push_back({StackNode::CONJUNCTION, "PRE(" + op.name + ")", op.preconditions, {}});
                    for (int i = static_cast<int>(op.preconditions.size()) - 1; i >= 0; --i) {
                        stack.push_back({StackNode::GOAL, op.preconditions[i], {}, {}});
                    }
                    break;
                }
            }
        } else {
            bool preOk = true;
            for (const auto& p : top.action.preconditions) {
                if (!hasFact(state, p)) preOk = false;
            }
            if (preOk) {
                for (const auto& d : top.action.delList) state.erase(d);
                for (const auto& a : top.action.addList) state.insert(a);
                plan.push_back(top.action.name);
                std::cout << "[Step " << step << "] EXECUTE ACTIVITY: " << top.action.name << "\n";
            }
        }
    }

    std::cout << "\n================ VALID ADMISSION SEQUENCE ================\n";
    for (size_t i = 0; i < plan.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << plan[i] << "\n";
    }
    std::cout << "Admission Confirmed : " << (hasFact(state, "AdmissionConfirmed") ? "YES" : "NO") << "\n";
    std::cout << "Total Activities    : " << plan.size() << "\n";
    std::cout << "==========================================================\n";

    return 0;
}
