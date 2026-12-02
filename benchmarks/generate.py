"""Generate deterministic synthetic instances; never downloads real city data."""

import argparse
from collections import Counter
import hashlib
from pathlib import Path
import random

from benchmark import ROOT, PERIODS, validate_case, write_json

LEVELS = {
    "easy": (8, 2, 8, 4, 120, 40),
    "medium": (24, 3, 12, 10, 150, 60),
    "hard": (64, 5, 16, 20, 180, 90),
}
KINDS = ("residential", "transit", "business", "leisure")
DEFAULT_COUNT = 1000
TARGET_WEIGHTS = {
    "morning": (6, 4, 1, 1), "daytime": (1, 2, 6, 5),
    "evening": (2, 6, 4, 6), "night": (6, 1, 1, 1),
}
STOCK_WEIGHTS = {
    "morning": (1, 4, 6, 2), "daytime": (5, 5, 1, 1),
    "evening": (5, 1, 2, 1), "night": (1, 5, 4, 5),
}


def allocate(total, weights, rng):
    counts = [0] * len(weights)
    for index in rng.choices(range(len(weights)), weights=weights, k=total):
        counts[index] += 1
    return counts


def base(case_id, difficulty, period):
    return {
        "version": 1, "id": case_id, "difficulty": difficulty, "period": period,
        "seed": None, "synthetic": True, "distance_model": "euclidean_km",
        "speed_kmh": 30, "service_minutes_per_scooter": 0.5,
        "weights": {"unmet_target": 100, "uncollected": 50, "distance_km": 1},
        "depot": {"x_km": 0, "y_km": 0}, "stations": [], "trucks": [],
    }


def make_case(level, period, seed):
    count, fleet, capacity, side, shift, budget = LEVELS[level]
    # Include level and period so different snapshots are independent instances.
    rng = random.Random(f"scooter-benchmark-v1:{level}:{period}:{seed}")
    case = base(f"{level}_{period}_s{seed}", level, period)
    case["seed"] = seed
    case["day_type"] = "weekend" if seed % 2 else "weekday"
    case["depot"] = {"x_km": side / 2, "y_km": side / 2}
    kinds = [i % len(KINDS) for i in range(count)]
    target_weights = [TARGET_WEIGHTS[period][k] for k in kinds]
    stock_weights = [STOCK_WEIGHTS[period][k] for k in kinds]
    if period == "night" and case["day_type"] == "weekend":
        target_weights = [4 if k == 3 else w for k, w in zip(kinds, target_weights)]
    ready = count * 6
    # Hard daytime intentionally has a global shortage; zero unmet is impossible.
    shortage = count * 2 if level == "hard" and period == "daytime" else 0
    targets = allocate(ready + shortage, target_weights, rng)
    stocks = allocate(ready, stock_weights, rng)
    for i, kind in enumerate(kinds):
        low = rng.randint(2, 7) if period == "night" else rng.randint(0, 3)
        case["stations"].append({
            "id": f"s{i:03d}", "kind": KINDS[kind],
            "x_km": round(rng.uniform(0, side), 3),
            "y_km": round(rng.uniform(0, side), 3),
            "available": stocks[i], "low_battery": low, "target": targets[i],
            "collection_required": low if period == "night" else 0,
        })
    case["trucks"] = [
        {"id": f"v{i}", "capacity": capacity, "shift_minutes": shift,
         "max_distance_km": budget} for i in range(fleet)
    ]
    case["tags"] = ["demand_shift", "capacity", "route_budget"]
    if period == "night":
        case["tags"].append("battery_collection")
    if shortage:
        case["tags"].append("insufficient_global_supply")
    return case


def station(sid, x, available, target, low=0, required=0):
    return {"id": sid, "kind": "residential", "x_km": x, "y_km": 0,
            "available": available, "target": target, "low_battery": low,
            "collection_required": required}


def edge_cases():
    definitions = [
        ("balanced", [station("a", 1, 3, 3)], 3, 20, [], 0, 0, 0),
        ("single_transfer", [station("a", 1, 4, 0), station("b", 2, 0, 4)],
         4, 20, [{"station_id": "a", "pickup": 4}, {"station_id": "b", "drop": 4}], 0, 0, 4),
        ("insufficient_supply", [station("a", 1, 2, 0), station("b", 2, 0, 5)],
         3, 20, [{"station_id": "a", "pickup": 2}, {"station_id": "b", "drop": 2}], 3, 0, 4),
        ("capacity_multiple_trips", [station("a", 1, 4, 0), station("b", 2, 0, 4)],
         2, 20, [{"station_id": "a", "pickup": 2}, {"station_id": "b", "drop": 2},
                 {"station_id": "depot"}, {"station_id": "a", "pickup": 2},
                 {"station_id": "b", "drop": 2}], 0, 0, 8),
        ("unreachable_budget", [station("a", 10, 3, 0), station("b", 11, 0, 3)],
         3, 5, [], 3, 0, 0),
        ("battery_collection", [station("a", 1, 0, 0, 4, 4)],
         2, 20, [{"station_id": "a", "collect": 2}, {"station_id": "depot"},
                 {"station_id": "a", "collect": 2}], 0, 0, 4),
        ("zero_demand", [station("a", 1, 3, 0)], 3, 20, [], 0, 0, 0),
        ("no_fleet", [station("a", 1, 2, 0), station("b", 2, 0, 2)],
         0, 20, [], 2, 0, 0),
        ("shift_too_short", [station("a", 1, 2, 0), station("b", 2, 0, 2)],
         2, 20, [], 2, 0, 0),
    ]
    for name, stations, cap, budget, stops, unmet, uncollected, km in definitions:
        case = base(f"edge_{name}", "edge", "night" if name == "battery_collection" else "morning")
        case["stations"] = stations
        if cap:
            case["trucks"] = [{"id": "v0", "capacity": cap, "max_distance_km": budget,
                               "shift_minutes": 1 if name == "shift_too_short" else 120}]
        case["tags"] = [name]
        solution = {"routes": [{"truck_id": "v0", "stops": stops}] if stops else []}
        expected = {"unmet_target": unmet, "uncollected": uncollected, "distance_km": km,
                    "score": 100 * unmet + 50 * uncollected + km}
        yield case, solution, expected


def generate(output, seeds=None, count=None):
    output = Path(output)
    edges = list(edge_cases())
    if seeds is not None:
        if count is not None:
            raise ValueError("Choose either count or explicit seeds")
        if not seeds or any(type(seed) is not int for seed in seeds) or len(set(seeds)) != len(seeds):
            raise ValueError("Seeds must be unique integers and nonempty")
        cases = [make_case(level, period, seed) for level in LEVELS for period in PERIODS for seed in seeds]
    else:
        count = DEFAULT_COUNT if count is None else count
        if type(count) is not int or count < len(edges):
            raise ValueError(f"Count must be an integer >= {len(edges)} (includes edge cases)")
        normal_count = count - len(edges)
        seed_count = (normal_count + len(LEVELS) * len(PERIODS) - 1) // (len(LEVELS) * len(PERIODS))
        # Preserve the original seeds and cases, then add new independent instances.
        seeds = ([11, 22, 33] + list(range(34, 34 + max(0, seed_count - 3))))[:seed_count]
        levels = list(LEVELS)
        cases = [make_case(levels[i % len(levels)], PERIODS[(i // len(levels)) % len(PERIODS)],
                           seeds[i // (len(levels) * len(PERIODS))]) for i in range(normal_count)]
    cases.extend(case for case, _, _ in edges)
    expected_names = {f"{case['id']}.json" for case in cases}
    existing_names = {path.name for path in (output / "cases").glob("*.json")}
    if existing_names - expected_names:
        raise ValueError("Output contains cases outside the requested corpus; choose a separate --output directory")
    entries = []
    for case in cases:
        validate_case(case)
        path = output / "cases" / f"{case['id']}.json"
        write_json(path, case)
        entries.append({"id": case["id"], "file": f"cases/{path.name}",
                        "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
                        "difficulty": case["difficulty"], "period": case["period"],
                        "stations": len(case["stations"]), "trucks": len(case["trucks"]),
                        "minimum_unmet_from_global_supply": max(0, sum(s["target"] - s["available"]
                                                                                 for s in case["stations"]))})
    for case, solution, expected in edges:
        write_json(output / "reference" / f"{case['id']}.json",
                   {"solution": solution, "expected": expected})
    write_json(output / "manifest.json", {"version": 1, "total_cases": len(cases), "seeds": seeds, "cases": entries})
    counts = dict(Counter(case["difficulty"] for case in cases))
    print(f"Generated {len(cases)} cases: {counts} -> {output}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=ROOT)
    selection = parser.add_mutually_exclusive_group()
    selection.add_argument("--count", type=int, help="Total cases including 9 edge cases; default: 1000")
    selection.add_argument("--seeds", type=int, nargs="+", help="Generate all 12 combinations per seed plus 9 edge cases")
    args = parser.parse_args()
    try:
        generate(args.output, args.seeds, args.count)
    except ValueError as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
