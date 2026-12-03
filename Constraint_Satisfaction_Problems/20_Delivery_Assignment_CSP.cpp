/*
 * Problem 20: Logistics Delivery Assignment System using CSP
 *
 * Problem Statement:
 * A logistics company has five delivery vehicles and ten delivery locations.
 * Each vehicle has a limited carrying capacity, and certain delivery locations
 * have time restrictions.
 * Requirements:
 * - Define delivery locations as variables.
 * - Define vehicles as domains.
 * - Ensure vehicle capacity constraints are satisfied.
 * - Ensure delivery time restrictions are followed.
 * - Generate a valid vehicle-to-delivery assignment.
 */

#include <iostream>
#include <vector>
#include <string>

struct Vehicle {
    std::string name;
    int maxCapacityKg;
    int availStartHr;
    int availEndHr;
};

struct DeliveryLocation {
    std::string name;
    int packageWeightKg;
    int windowStartHr;
    int windowEndHr;
};

static bool canAssign(int locIdx, int vehIdx,
                      const std::vector<DeliveryLocation>& locs,
                      const std::vector<Vehicle>& vehicles,
                      const std::vector<int>& usedCap,
                      const std::vector<std::vector<int>>& vehAssignedLocs) {
    // Capacity constraint
    if (usedCap[vehIdx] + locs[locIdx].packageWeightKg > vehicles[vehIdx].maxCapacityKg) {
        return false;
    }
    // Vehicle operating hours must intersect delivery window
    int overlapStart = std::max(vehicles[vehIdx].availStartHr, locs[locIdx].windowStartHr);
    int overlapEnd = std::min(vehicles[vehIdx].availEndHr, locs[locIdx].windowEndHr);
    if (overlapStart >= overlapEnd) {
        return false;
    }
    // Restrict each vehicle to at most 1 delivery per exact identical 1-hour tight slot conflict
    // (Assumes each delivery takes 1 hour within its window; check feasible slot count)
    int countInSameTightSlot = 0;
    for (int prevLoc : vehAssignedLocs[vehIdx]) {
        if (locs[prevLoc].windowStartHr == locs[locIdx].windowStartHr &&
            locs[prevLoc].windowEndHr == locs[locIdx].windowEndHr &&
            (locs[locIdx].windowEndHr - locs[locIdx].windowStartHr) <= 1) {
            ++countInSameTightSlot;
        }
    }
    if (countInSameTightSlot >= 1) return false;

    return true;
}

static bool solveDeliveryCSP(int locIdx,
                             const std::vector<DeliveryLocation>& locs,
                             const std::vector<Vehicle>& vehicles,
                             std::vector<int>& assignment,
                             std::vector<int>& usedCap,
                             std::vector<std::vector<int>>& vehAssignedLocs,
                             long long& statesExplored) {
    ++statesExplored;
    if (locIdx == static_cast<int>(locs.size())) return true;

    for (int v = 0; v < static_cast<int>(vehicles.size()); ++v) {
        if (canAssign(locIdx, v, locs, vehicles, usedCap, vehAssignedLocs)) {
            assignment[locIdx] = v;
            usedCap[v] += locs[locIdx].packageWeightKg;
            vehAssignedLocs[v].push_back(locIdx);

            if (solveDeliveryCSP(locIdx + 1, locs, vehicles, assignment, usedCap, vehAssignedLocs, statesExplored)) {
                return true;
            }

            vehAssignedLocs[v].pop_back();
            usedCap[v] -= locs[locIdx].packageWeightKg;
            assignment[locIdx] = -1;
        }
    }
    return false;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Logistics Vehicle-to-Delivery Assignment (CSP)\n";
    std::cout << "Algorithm     : CSP Backtracking with Capacity & Time Windows\n";
    std::cout << "=================================================================\n\n";

    std::cout << "Select scenario:\n"
              << "  1. Standard 5 Vehicles & 10 Locations (default)\n"
              << "  2. Reduced Vehicle Capacity Stress Test\n"
              << "Choice: ";
    int choice = 1;
    if (!(std::cin >> choice)) choice = 1;

    int capScale = (choice == 2) ? 90 : 120;

    std::vector<Vehicle> vehicles = {
        {"Van_1", capScale,      8, 18},
        {"Van_2", capScale + 20, 8, 16},
        {"Van_3", capScale,      9, 19},
        {"Van_4", capScale + 30, 7, 15},
        {"Van_5", capScale + 10, 10, 20}
    };

    std::vector<DeliveryLocation> locs = {
        {"Loc_01_Downtown",   35,  8, 11},
        {"Loc_02_TechHub",    45,  9, 12},
        {"Loc_03_Mall",       50, 10, 14},
        {"Loc_04_Hospital",   30,  8,  9},
        {"Loc_05_Suburb_N",   40, 12, 16},
        {"Loc_06_University", 55,  9, 13},
        {"Loc_07_Industrial", 60, 14, 18},
        {"Loc_08_Harbor",     35,  7, 10},
        {"Loc_09_Airport",    45, 11, 15},
        {"Loc_10_Suburb_S",   40, 15, 19}
    };

    std::cout << "--- Vehicles (Domains) ---\n";
    for (const auto& v : vehicles) {
        std::cout << "  " << v.name << " | MaxCap=" << v.maxCapacityKg
                  << "kg | Hours=" << v.availStartHr << ":00-" << v.availEndHr << ":00\n";
    }
    std::cout << "\n--- Delivery Locations (Variables) ---\n";
    for (const auto& l : locs) {
        std::cout << "  " << l.name << " | Load=" << l.packageWeightKg
                  << "kg | Window=" << l.windowStartHr << ":00-" << l.windowEndHr << ":00\n";
    }

    std::vector<int> assignment(locs.size(), -1);
    std::vector<int> usedCap(vehicles.size(), 0);
    std::vector<std::vector<int>> vehAssignedLocs(vehicles.size());
    long long statesExplored = 0;

    bool solved = solveDeliveryCSP(0, locs, vehicles, assignment, usedCap, vehAssignedLocs, statesExplored);

    std::cout << "\n================ FINAL DELIVERY ASSIGNMENT ================\n";
    if (solved) {
        for (size_t i = 0; i < locs.size(); ++i) {
            std::cout << "  " << locs[i].name << " (" << locs[i].packageWeightKg << "kg, "
                      << locs[i].windowStartHr << ":00-" << locs[i].windowEndHr << ":00)  -->  "
                      << vehicles[assignment[i]].name << "\n";
        }
        std::cout << "\nVehicle Load Summary:\n";
        for (size_t v = 0; v < vehicles.size(); ++v) {
            std::cout << "  " << vehicles[v].name << ": " << usedCap[v] << " / "
                      << vehicles[v].maxCapacityKg << " kg (" << vehAssignedLocs[v].size() << " stops)\n";
        }
    } else {
        std::cout << "No valid delivery assignment satisfies capacity and time constraints.\n";
    }
    std::cout << "CSP States Explored: " << statesExplored << "\n";
    std::cout << "===========================================================\n";

    return 0;
}
