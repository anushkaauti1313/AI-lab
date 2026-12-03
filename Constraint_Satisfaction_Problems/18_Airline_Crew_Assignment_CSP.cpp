/*
 * Problem 18: Airline Crew Assignment System using CSP
 *
 * Problem Statement:
 * An airline needs to assign pilots and cabin crew members to different flights.
 * Each crew member has specific qualifications, availability and duty-hour restrictions.
 * Requirements:
 * - Define flights as variables.
 * - Define eligible crew combinations as domains.
 * - Ensure that crew members are qualified for assigned flights.
 * - Prevent assignment of the same crew member to overlapping flights.
 * - Satisfy crew availability and duty-hour constraints.
 */

#include <iostream>
#include <vector>
#include <string>
#include <set>

struct CrewMember {
    std::string name;
    std::string role; // "Pilot" or "Cabin"
    std::set<std::string> qualifiedAircraft;
    int maxDutyHours;
    int earliestAvail;
    int latestAvail;
};

struct Flight {
    std::string code;
    std::string aircraft;
    int startHour;
    int endHour;
};

struct CrewPair {
    int pilotIdx;
    int cabinIdx;
};

static bool flightsOverlap(const Flight& a, const Flight& b) {
    return !(a.endHour <= b.startHour || b.endHour <= a.startHour);
}

static bool solveCrewCSP(int fIdx,
                         const std::vector<Flight>& flights,
                         const std::vector<CrewMember>& crew,
                         const std::vector<std::vector<CrewPair>>& domains,
                         std::vector<CrewPair>& assignment,
                         std::vector<int>& dutyUsed,
                         long long& nodesVisited) {
    ++nodesVisited;
    if (fIdx == static_cast<int>(flights.size())) {
        return true;
    }

    int duration = flights[fIdx].endHour - flights[fIdx].startHour;
    for (const auto& pair : domains[fIdx]) {
        int p = pair.pilotIdx;
        int c = pair.cabinIdx;

        // Duty hour check
        if (dutyUsed[p] + duration > crew[p].maxDutyHours) continue;
        if (dutyUsed[c] + duration > crew[c].maxDutyHours) continue;

        // Overlap check against already assigned flights
        bool overlap = false;
        for (int prev = 0; prev < fIdx; ++prev) {
            if (flightsOverlap(flights[prev], flights[fIdx])) {
                if (assignment[prev].pilotIdx == p || assignment[prev].cabinIdx == c) {
                    overlap = true;
                    break;
                }
            }
        }
        if (overlap) continue;

        assignment[fIdx] = pair;
        dutyUsed[p] += duration;
        dutyUsed[c] += duration;

        if (solveCrewCSP(fIdx + 1, flights, crew, domains, assignment, dutyUsed, nodesVisited)) {
            return true;
        }

        dutyUsed[p] -= duration;
        dutyUsed[c] -= duration;
        assignment[fIdx] = {-1, -1};
    }
    return false;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Airline Crew Assignment System\n";
    std::cout << "Algorithm     : CSP Backtracking with Domain Filtering\n";
    std::cout << "=================================================================\n\n";

    std::cout << "Select scenario:\n"
              << "  1. Standard 5-Flight Schedule (default)\n"
              << "  2. High-Frequency Schedule (custom duty limit test)\n"
              << "Choice: ";
    int choice = 1;
    if (!(std::cin >> choice)) choice = 1;

    int pilotMaxDuty = (choice == 2) ? 8 : 10;

    std::vector<CrewMember> crew = {
        {"Capt_Arjun",   "Pilot", {"A320", "B737"}, pilotMaxDuty, 6, 20},
        {"Capt_Nisha",   "Pilot", {"A320", "B787"}, pilotMaxDuty, 8, 22},
        {"Capt_Vikram",  "Pilot", {"B737", "B787"}, pilotMaxDuty, 6, 18},
        {"Crew_Priya",   "Cabin", {"A320", "B737", "B787"}, 12, 6, 22},
        {"Crew_Rohan",   "Cabin", {"A320", "B737"},         10, 7, 20},
        {"Crew_Simran",  "Cabin", {"A320", "B787"},         10, 9, 22}
    };

    std::vector<Flight> flights = {
        {"AI-101", "A320",  7, 10},
        {"AI-102", "B737",  8, 12},
        {"AI-103", "B787", 11, 15},
        {"AI-104", "A320", 13, 16},
        {"AI-105", "B737", 16, 19}
    };

    // Build eligible (Pilot, Cabin) domain per flight
    std::vector<std::vector<CrewPair>> domains(flights.size());
    for (size_t f = 0; f < flights.size(); ++f) {
        const auto& fl = flights[f];
        int dur = fl.endHour - fl.startHour;
        for (size_t p = 0; p < crew.size(); ++p) {
            if (crew[p].role != "Pilot") continue;
            if (crew[p].qualifiedAircraft.count(fl.aircraft) == 0) continue;
            if (fl.startHour < crew[p].earliestAvail || fl.endHour > crew[p].latestAvail) continue;
            if (dur > crew[p].maxDutyHours) continue;

            for (size_t c = 0; c < crew.size(); ++c) {
                if (crew[c].role != "Cabin") continue;
                if (crew[c].qualifiedAircraft.count(fl.aircraft) == 0) continue;
                if (fl.startHour < crew[c].earliestAvail || fl.endHour > crew[c].latestAvail) continue;
                if (dur > crew[c].maxDutyHours) continue;

                domains[f].push_back({static_cast<int>(p), static_cast<int>(c)});
            }
        }
    }

    std::cout << "--- Flights & Eligible Crew Domain Sizes ---\n";
    for (size_t f = 0; f < flights.size(); ++f) {
        std::cout << "  " << flights[f].code << " [" << flights[f].aircraft << ", "
                  << flights[f].startHour << ":00-" << flights[f].endHour << ":00] -> "
                  << domains[f].size() << " eligible crew pairs\n";
    }

    std::vector<CrewPair> assignment(flights.size(), {-1, -1});
    std::vector<int> dutyUsed(crew.size(), 0);
    long long nodesVisited = 0;

    bool solved = solveCrewCSP(0, flights, crew, domains, assignment, dutyUsed, nodesVisited);

    std::cout << "\n================ FINAL CREW ASSIGNMENT ================\n";
    if (solved) {
        for (size_t f = 0; f < flights.size(); ++f) {
            std::cout << "  " << flights[f].code << " (" << flights[f].startHour << ":00-"
                      << flights[f].endHour << ":00, " << flights[f].aircraft << ") -> "
                      << crew[assignment[f].pilotIdx].name << " + "
                      << crew[assignment[f].cabinIdx].name << "\n";
        }
        std::cout << "\nDuty Hours Summary:\n";
        for (size_t i = 0; i < crew.size(); ++i) {
            std::cout << "  " << crew[i].name << ": " << dutyUsed[i]
                      << " / " << crew[i].maxDutyHours << " hrs\n";
        }
    } else {
        std::cout << "No valid crew assignment satisfies all duty and overlap constraints.\n";
    }
    std::cout << "CSP States Explored: " << nodesVisited << "\n";
    std::cout << "=======================================================\n";

    return 0;
}
