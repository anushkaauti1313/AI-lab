/*
 * Problem 42: Solar Panel Tilt Angle Optimization using PSO
 *
 * Problem Statement:
 * A solar power plant wants to maximize electricity generation by selecting
 * suitable tilt angles for its solar panels under specified sunlight conditions.
 *
 * Physical Simulation Model:
 * Estimates daily solar energy generation (kWh/m^2) across daylight hour angles
 * using site latitude, day-of-year solar declination, panel azimuth (south-facing),
 * direct beam incidence cos(theta), and isotropic diffuse sky irradiance.
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include <iomanip>
#include <fstream>

static double deg2rad(double deg) {
    return deg * 3.14159265358979323846 / 180.0;
}

static double clampVal(double v, double lo, double hi) {
    return std::max(lo, std::min(hi, v));
}

static double estimateSolarEnergyKWh(double tiltDeg, double latitudeDeg, int dayOfYear, double panelAreaM2) {
    // Solar declination angle (Cooper's equation)
    double declDeg = 23.45 * std::sin(deg2rad(360.0 * (284 + dayOfYear) / 365.0));
    double phi = deg2rad(latitudeDeg);
    double delta = deg2rad(declDeg);
    double beta = deg2rad(tiltDeg);

    double totalEnergy = 0.0;
    const double efficiency = 0.20; // 20% PV conversion efficiency

    // Integrate hourly from 6:00 to 18:00 solar time (step = 0.25 hr)
    for (double hr = 6.0; hr <= 18.0; hr += 0.25) {
        double omega = deg2rad(15.0 * (hr - 12.0)); // Hour angle
        double sinAlpha = std::sin(phi) * std::sin(delta) + std::cos(phi) * std::cos(delta) * std::cos(omega);
        if (sinAlpha <= 0.0) continue; // Sun below horizon

        // Angle of incidence on south-facing tilted panel (gamma = 0)
        double cosTheta = std::sin(phi - beta) * std::sin(delta)
                          + std::cos(phi - beta) * std::cos(delta) * std::cos(omega);
        cosTheta = std::max(0.0, cosTheta);

        // Clear-sky beam + diffuse sky + ground albedo reflection (kW/m^2)
        double beamIrr = 0.85 * std::pow(sinAlpha, 0.25) * cosTheta;
        double diffIrr = 0.12 * sinAlpha * (1.0 + std::cos(beta)) / 2.0;
        double groundIrr = 0.20 * 0.85 * sinAlpha * (1.0 - std::cos(beta)) / 2.0;

        totalEnergy += (beamIrr + diffIrr + groundIrr) * panelAreaM2 * efficiency * 0.25;
    }
    return totalEnergy;
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "Problem Title : Solar Power Plant Panel Tilt Angle Optimization\n";
    std::cout << "Algorithm     : Particle Swarm Optimization (PSO)\n";
    std::cout << "=================================================================\n\n";

    double latitude = 28.6;
    int dayOfYear = 80; // Spring equinox / March
    double panelArea = 100.0; // m^2 array

    std::cout << "Enter site latitude in degrees (0..65, default 28.6) and day of year (1..365, default 80): ";
    double uLat = 28.6;
    int uDay = 80;
    if (std::cin >> uLat >> uDay && uLat >= 0.0 && uLat <= 65.0 && uDay >= 1 && uDay <= 365) {
        latitude = uLat;
        dayOfYear = uDay;
    }

    const double TILT_MIN = 0.0, TILT_MAX = 85.0;
    double initialTilt = 0.0; // Flat horizontal installation baseline
    double initialEnergy = estimateSolarEnergyKWh(initialTilt, latitude, dayOfYear, panelArea);

    const int swarmSize = 25, maxIter = 50;
    const double w = 0.72, c1 = 1.49, c2 = 1.49;

    std::mt19937 rng(42);
    std::uniform_real_distribution<double> tiltDist(TILT_MIN, TILT_MAX), velDist(-4.0, 4.0), u01(0.0, 1.0);

    std::vector<double> pos(swarmSize), vel(swarmSize), pBest(swarmSize), pBestEnergy(swarmSize);
    double gBest = 0.0, gBestEnergy = -1.0;

    for (int i = 0; i < swarmSize; ++i) {
        pos[i] = tiltDist(rng);
        vel[i] = velDist(rng);
        pBest[i] = pos[i];
        pBestEnergy[i] = estimateSolarEnergyKWh(pos[i], latitude, dayOfYear, panelArea);
        if (pBestEnergy[i] > gBestEnergy) {
            gBestEnergy = pBestEnergy[i];
            gBest = pos[i];
        }
    }

    std::ofstream csv("42_solar_tilt_pso.csv");
    csv << "Iteration,gBestTiltDeg,gBestEnergy_kWh\n";

    std::cout << "\n--- PSO Iterations (Lat=" << latitude << " deg, Day=" << dayOfYear << ") ---\n";
    for (int it = 1; it <= maxIter; ++it) {
        for (int i = 0; i < swarmSize; ++i) {
            double r1 = u01(rng), r2 = u01(rng);
            vel[i] = w * vel[i] + c1 * r1 * (pBest[i] - pos[i]) + c2 * r2 * (gBest - pos[i]);
            vel[i] = clampVal(vel[i], -6.0, 6.0);
            pos[i] = clampVal(pos[i] + vel[i], TILT_MIN, TILT_MAX);

            double e = estimateSolarEnergyKWh(pos[i], latitude, dayOfYear, panelArea);
            if (e > pBestEnergy[i]) {
                pBestEnergy[i] = e;
                pBest[i] = pos[i];
            }
            if (e > gBestEnergy) {
                gBestEnergy = e;
                gBest = pos[i];
            }
        }
        csv << it << "," << std::fixed << std::setprecision(2) << gBest << "," << std::setprecision(3) << gBestEnergy << "\n";
        if (it == 1 || it % 10 == 0 || it == maxIter) {
            std::cout << "  Iter " << std::setw(2) << it
                      << " | gBest Tilt: " << std::fixed << std::setprecision(2) << gBest
                      << " deg | Energy: " << std::setprecision(2) << gBestEnergy
                      << " kWh/day | pBest[0]: " << pBestEnergy[0] << "\n";
        }
    }
    csv.close();

    std::cout << "\n================ SOLAR TILT OPTIMIZATION RESULT ================\n";
    std::cout << "Initial Flat Tilt (0.00 deg)  : " << std::fixed << std::setprecision(2)
              << initialEnergy << " kWh/day\n";
    std::cout << "Optimal Panel Tilt Angle      : " << gBest << " degrees\n";
    std::cout << "Maximum Estimated Generation  : " << gBestEnergy << " kWh/day\n";
    std::cout << "Energy Gain                   : +" << ((gBestEnergy - initialEnergy) / initialEnergy * 100.0) << "%\n";
    std::cout << "Fitness CSV Saved             : 42_solar_tilt_pso.csv\n";
    std::cout << "================================================================\n";

    return 0;
}
