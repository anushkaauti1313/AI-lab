/*
 * Problem 12: University Technical Symposium Planning using Partial Order Planning (POP)
 *
 * Problem Statement:
 * A university is organizing a technical symposium. Several tasks must be completed,
 * including venue booking, speaker confirmation, invitation distribution, equipment
 * installation and final event preparation.
 * Implement Partial Order Planning to generate an execution plan.
 *
 * Algorithm: Partial Order Planning (Causal Links, Ordering Constraints, Open Preconditions,
 * Threat Detection, and Topological Linearization).
 */

#include <iostream>
#include <vector>
#include <string>
#include <queue>
#include <set>
#include <algorithm>

struct StepOperator {
    std::string name;
    std::vector<std::string> preconditions;
    std::vector<std::string> effects;
    std::vector<std::string> negEffects;
};

struct CausalLink {
    int producerIdx;
    std::string condition;
    int consumerIdx;
};

struct OpenPrecondition {
    int stepIdx;
    std::string condition;
};

static bool reaches(int u, int target, const std::vector<std::vector<int>>& adj, std::vector<bool>& vis) {
    if (u == target) return true;
    vis[u] = true;
    for (int v : adj[u]) {
        if (!vis[v] && reaches(v, target, adj, vis)) return true;
    }
    return false;
}

static bool canAddOrder(int a, int b, int n, const std::vector<std::pair<int, int>>& orders) {
    if (a == b) return false;
    std::vector<std::vector<int>> adj(n);
    for (const auto& e : orders) adj[e.first].push_back(e.second);
    std::vector<bool> vis(n, false);
    // Adding a -> b creates a cycle iff b already reaches a
    return !reaches(b, a, adj, vis);
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Technical Symposium Task Scheduler\n";
    std::cout << "Algorithm     : Partial Order Planning (POP)\n";
    std::cout << "=================================================================\n\n";

    std::cout << "Select scenario:\n"
              << "  1. Standard Full Symposium Plan (all tasks pending) [default]\n"
              << "  2. Venue already booked & Speaker already confirmed\n"
              << "Choice: ";
    int choice = 1;
    if (!(std::cin >> choice)) choice = 1;

    std::vector<std::string> initialEffects = {"BudgetApproved"};
    if (choice == 2) {
        initialEffects.push_back("VenueBooked");
        initialEffects.push_back("SpeakerConfirmed");
    }

    // Define available domain operators
    std::vector<StepOperator> domainOps = {
        {"Book_Venue",           {"BudgetApproved"},                              {"VenueBooked"},            {}},
        {"Confirm_Speakers",     {"BudgetApproved"},                              {"SpeakerConfirmed"},       {}},
        {"Distribute_Invitations",{"VenueBooked", "SpeakerConfirmed"},            {"InvitationsDistributed"}, {}},
        {"Install_Equipment",    {"VenueBooked"},                                 {"EquipmentInstalled"},     {}},
        {"Final_Event_Preparation",{"InvitationsDistributed", "EquipmentInstalled", "SpeakerConfirmed"},
                                                                                  {"EventReady"},             {}}
    };

    // POP Plan state: step 0 = Start, step 1 = Finish
    std::vector<StepOperator> planSteps;
    planSteps.push_back({"START", {}, initialEffects, {}});
    planSteps.push_back({"FINISH", {"VenueBooked", "SpeakerConfirmed", "InvitationsDistributed",
                                    "EquipmentInstalled", "EventReady"}, {}, {}});

    std::vector<std::pair<int, int>> orderingConstraints;
    orderingConstraints.push_back({0, 1}); // START < FINISH

    std::vector<CausalLink> causalLinks;
    std::vector<OpenPrecondition> agenda;
    for (const auto& pre : planSteps[1].preconditions) {
        agenda.push_back({1, pre});
    }

    auto findProducerInPlan = [&](const std::string& cond) -> int {
        for (size_t i = 0; i < planSteps.size(); ++i) {
            for (const auto& eff : planSteps[i].effects) {
                if (eff == cond) return static_cast<int>(i);
            }
        }
        return -1;
    };

    auto addOrderIfNew = [&](int u, int v) {
        for (const auto& p : orderingConstraints) {
            if (p.first == u && p.second == v) return;
        }
        if (canAddOrder(u, v, static_cast<int>(planSteps.size()), orderingConstraints)) {
            orderingConstraints.push_back({u, v});
        }
    };

    std::cout << "--- Partial Order Planning Construction ---\n";
    int iter = 0;
    while (!agenda.empty()) {
        ++iter;
        OpenPrecondition open = agenda.back();
        agenda.pop_back();

        int producerIdx = findProducerInPlan(open.condition);
        if (producerIdx == -1) {
            // Instantiate a new step from domain operators
            bool added = false;
            for (const auto& op : domainOps) {
                if (std::find(op.effects.begin(), op.effects.end(), open.condition) != op.effects.end()) {
                    producerIdx = static_cast<int>(planSteps.size());
                    planSteps.push_back(op);
                    addOrderIfNew(0, producerIdx);
                    addOrderIfNew(producerIdx, 1);
                    for (const auto& p : op.preconditions) {
                        agenda.push_back({producerIdx, p});
                    }
                    std::cout << "[POP Step " << iter << "] Added operator '" << op.name
                              << "' to achieve '" << open.condition << "'\n";
                    added = true;
                    break;
                }
            }
            if (!added) {
                std::cout << "ERROR: Cannot satisfy open precondition: " << open.condition << "\n";
                return 1;
            }
        } else {
            std::cout << "[POP Step " << iter << "] Reused existing step '"
                      << planSteps[producerIdx].name << "' for '" << open.condition << "'\n";
        }

        // Add causal link and ordering constraint producer < consumer
        causalLinks.push_back({producerIdx, open.condition, open.stepIdx});
        addOrderIfNew(producerIdx, open.stepIdx);

        // Threat resolution: if any step deletes a causal link's condition, promote/demote
        for (size_t k = 0; k < planSteps.size(); ++k) {
            int kid = static_cast<int>(k);
            for (const auto& link : causalLinks) {
                if (kid == link.producerIdx || kid == link.consumerIdx) continue;
                bool threatens = std::find(planSteps[kid].negEffects.begin(),
                                           planSteps[kid].negEffects.end(),
                                           link.condition) != planSteps[kid].negEffects.end();
                if (threatens) {
                    if (canAddOrder(link.consumerIdx, kid, static_cast<int>(planSteps.size()), orderingConstraints)) {
                        addOrderIfNew(link.consumerIdx, kid); // Promotion
                    } else if (canAddOrder(kid, link.producerIdx, static_cast<int>(planSteps.size()), orderingConstraints)) {
                        addOrderIfNew(kid, link.producerIdx); // Demotion
                    }
                }
            }
        }
    }

    // Print partial order structure
    std::cout << "\n--- Causal Links ---\n";
    for (const auto& cl : causalLinks) {
        std::cout << "  " << planSteps[cl.producerIdx].name << " --[" << cl.condition
                  << "]--> " << planSteps[cl.consumerIdx].name << "\n";
    }

    std::cout << "\n--- Partial Ordering Constraints ---\n";
    for (const auto& ord : orderingConstraints) {
        if (ord.first != 0 && ord.second != 1) {
            std::cout << "  " << planSteps[ord.first].name << " < " << planSteps[ord.second].name << "\n";
        }
    }

    // Topological sort to obtain a valid linear execution plan
    int n = static_cast<int>(planSteps.size());
    std::vector<std::vector<int>> dag(n);
    std::vector<int> indeg(n, 0);
    for (const auto& ord : orderingConstraints) {
        dag[ord.first].push_back(ord.second);
        ++indeg[ord.second];
    }

    std::queue<int> q;
    for (int i = 0; i < n; ++i) {
        if (indeg[i] == 0) q.push(i);
    }

    std::vector<int> linearPlan;
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        linearPlan.push_back(u);
        for (int v : dag[u]) {
            if (--indeg[v] == 0) q.push(v);
        }
    }

    std::cout << "\n================ LINEARIZED EXECUTION PLAN ================\n";
    int taskNum = 0;
    for (int id : linearPlan) {
        if (id == 0 || id == 1) continue;
        ++taskNum;
        std::cout << "  " << taskNum << ". " << planSteps[id].name << "\n";
    }
    std::cout << "Note: Independent tasks (e.g., Confirm_Speakers & Install_Equipment)\n"
              << "      may execute concurrently under the partial order.\n";
    std::cout << "Total Plan Tasks: " << taskNum << "\n";
    std::cout << "===========================================================\n";

    return 0;
}
