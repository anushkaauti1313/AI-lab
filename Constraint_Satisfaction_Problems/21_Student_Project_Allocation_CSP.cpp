/*
 * Problem 21: Student Project Group Allocation using CSP
 *
 * Problem Statement:
 * A university needs to form student project groups based on students' skills
 * and project requirements. Each project requires specific skills, and students
 * can participate in only one project.
 * Requirements:
 * - Define projects as variables.
 * - Define eligible student groups as domains.
 * - Ensure that every project receives the required skills.
 * - Ensure that no student is assigned to multiple projects.
 * - Generate a valid project allocation.
 */

#include <iostream>
#include <vector>
#include <string>
#include <set>

struct Student {
    std::string name;
    std::set<std::string> skills;
};

struct Project {
    std::string title;
    std::set<std::string> requiredSkills;
    int groupSize;
};

struct GroupCandidate {
    std::vector<int> studentIndices;
};

static void generateEligibleGroups(int startIdx, int needed,
                                   const Project& proj,
                                   const std::vector<Student>& students,
                                   std::vector<int>& current,
                                   std::vector<GroupCandidate>& out) {
    if (static_cast<int>(current.size()) == needed) {
        std::set<std::string> covered;
        for (int sid : current) {
            covered.insert(students[sid].skills.begin(), students[sid].skills.end());
        }
        for (const auto& req : proj.requiredSkills) {
            if (covered.count(req) == 0) return;
        }
        out.push_back({current});
        return;
    }
    for (int i = startIdx; i < static_cast<int>(students.size()); ++i) {
        current.push_back(i);
        generateEligibleGroups(i + 1, needed, proj, students, current, out);
        current.pop_back();
    }
}

static bool solveProjectCSP(int pIdx,
                            const std::vector<std::vector<GroupCandidate>>& domains,
                            std::vector<int>& chosenDomainIdx,
                            std::vector<bool>& studentAssigned,
                            long long& statesExplored) {
    ++statesExplored;
    if (pIdx == static_cast<int>(domains.size())) return true;

    for (size_t d = 0; d < domains[pIdx].size(); ++d) {
        bool conflict = false;
        for (int sid : domains[pIdx][d].studentIndices) {
            if (studentAssigned[sid]) {
                conflict = true;
                break;
            }
        }
        if (conflict) continue;

        for (int sid : domains[pIdx][d].studentIndices) studentAssigned[sid] = true;
        chosenDomainIdx[pIdx] = static_cast<int>(d);

        if (solveProjectCSP(pIdx + 1, domains, chosenDomainIdx, studentAssigned, statesExplored)) {
            return true;
        }

        chosenDomainIdx[pIdx] = -1;
        for (int sid : domains[pIdx][d].studentIndices) studentAssigned[sid] = false;
    }
    return false;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Student Project Group Allocation (CSP)\n";
    std::cout << "Algorithm     : CSP Backtracking over Skill-Valid Student Groups\n";
    std::cout << "=================================================================\n\n";

    std::vector<Student> students = {
        {"Alice",  {"CPP", "AI"}},
        {"Bob",    {"Web", "DB"}},
        {"Carol",  {"Python", "ML"}},
        {"David",  {"DB", "Cloud"}},
        {"Eve",    {"AI", "ML"}},
        {"Frank",  {"CPP", "Systems"}},
        {"Grace",  {"Web", "UI"}},
        {"Henry",  {"Cloud", "Systems"}}
    };

    std::vector<Project> projects = {
        {"P1_Autonomous_Nav",   {"CPP", "AI"},      2},
        {"P2_Smart_Portal",     {"Web", "DB"},      2},
        {"P3_Medical_Predict",  {"Python", "ML"},   2},
        {"P4_Cloud_Monitor",    {"Cloud", "Systems"}, 2}
    };

    std::cout << "--- Projects (Variables) & Required Skills ---\n";
    std::vector<std::vector<GroupCandidate>> domains(projects.size());
    for (size_t p = 0; p < projects.size(); ++p) {
        std::vector<int> cur;
        generateEligibleGroups(0, projects[p].groupSize, projects[p], students, cur, domains[p]);
        std::cout << "  " << projects[p].title << " (Size " << projects[p].groupSize
                  << ") -> Eligible Groups in Domain: " << domains[p].size() << "\n";
    }

    std::vector<int> chosenDomainIdx(projects.size(), -1);
    std::vector<bool> studentAssigned(students.size(), false);
    long long statesExplored = 0;

    bool solved = solveProjectCSP(0, domains, chosenDomainIdx, studentAssigned, statesExplored);

    std::cout << "\n================ FINAL PROJECT ALLOCATION ================\n";
    if (solved) {
        for (size_t p = 0; p < projects.size(); ++p) {
            const auto& grp = domains[p][chosenDomainIdx[p]];
            std::cout << "  " << projects[p].title << "  -->  {";
            for (size_t i = 0; i < grp.studentIndices.size(); ++i) {
                std::cout << students[grp.studentIndices[i]].name
                          << (i + 1 < grp.studentIndices.size() ? ", " : "");
            }
            std::cout << "}\n";
        }
    } else {
        std::cout << "No disjoint project group allocation satisfies all skill requirements.\n";
    }
    std::cout << "CSP States Explored: " << statesExplored << "\n";
    std::cout << "==========================================================\n";

    return 0;
}
