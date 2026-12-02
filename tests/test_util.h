#pragma once

#include <iostream>
#include <string>

#include "algo/solution.h"
#include "app/case_io.h"

// a minimal assert runner: no macros, the failure counter is global
inline int& test_failures() {
    static int failures = 0;
    return failures;
}

inline void check(bool condition, const char* what, const char* file, int line) {
    if (!condition) {
        ++test_failures();
        std::cerr << "FAIL " << what << " at " << file << ":" << line << "\n";
    }
}

inline void check_close(double lhs, double rhs, double tolerance, const char* what,
                        const char* file, int line) {
    const double diff = lhs > rhs ? lhs - rhs : rhs - lhs;
    check(diff <= tolerance, what, file, line);
}

// a common minimal case: one surplus station, one deficit station with batteries
inline const std::string& tiny_case_json() {
    static const std::string json = R"({
  "version": 1,
  "id": "tiny",
  "difficulty": "easy",
  "period": "daytime",
  "seed": 42,
  "distance_model": "euclidean_km",
  "speed_kmh": 30,
  "service_minutes_per_scooter": 0.5,
  "weights": {"unmet_target": 100, "uncollected": 50, "distance_km": 1},
  "depot": {"x_km": 5.0, "y_km": 5.0},
  "stations": [
    {"id": "a", "kind": "residential", "x_km": 1.0, "y_km": 5.0, "available": 10,
     "low_battery": 0, "target": 2, "collection_required": 0},
    {"id": "b", "kind": "transit", "x_km": 9.0, "y_km": 5.0, "available": 0,
     "low_battery": 3, "target": 8, "collection_required": 2}
  ],
  "trucks": [
    {"id": "v0", "capacity": 10, "max_distance_km": 100, "shift_minutes": 300}
  ]
})";
    return json;
}

// build of a case slice for optimizers and the evaluator
inline algo::CaseView make_case_view(const app::CaseData& data) {
    algo::CaseView view;
    view.depotXKm = data.depotXKm;
    view.depotYKm = data.depotYKm;
    view.speedKmh = data.speedKmh;
    view.serviceMinutesPerScooter = data.serviceMinutesPerScooter;
    view.weightUnmetTarget = data.weightUnmetTarget;
    view.weightUncollected = data.weightUncollected;
    view.weightDistanceKm = data.weightDistanceKm;
    for (const auto& s : data.stations) {
        view.stations.push_back(
            {s.xKm, s.yKm, s.available, s.lowBattery, s.target, s.collectionRequired});
    }
    for (const auto& t : data.trucks) {
        view.trucks.push_back({t.capacity, t.maxDistanceKm, t.shiftMinutes});
    }
    return view;
}
