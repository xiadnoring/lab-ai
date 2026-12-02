"""Portable scooter rebalancing benchmark; Python standard library only."""

import argparse
import csv
import json
import math
from pathlib import Path
import time

ROOT = Path(__file__).resolve().parent
PERIODS = ("morning", "daytime", "evening", "night")


def integer(value, name, minimum=0):
    if type(value) is not int or value < minimum:
        raise ValueError(f"{name} must be an integer >= {minimum}")


def number(value, name, minimum=0):
    if (type(value) not in (int, float) or not math.isfinite(value)
            or value < minimum):
        raise ValueError(f"{name} must be finite and >= {minimum}")


def validate_case(case):
    if type(case["version"]) is not int or case["version"] != 1:
        raise ValueError("Unsupported case version")
    if case["distance_model"] != "euclidean_km":
        raise ValueError("Unsupported distance model")
    if case["period"] not in PERIODS:
        raise ValueError("Unknown period")
    number(case["speed_kmh"], "speed_kmh", 0.001)
    number(case["service_minutes_per_scooter"], "service time")
    for key in ("unmet_target", "uncollected", "distance_km"):
        number(case["weights"][key], key)
    for point in [case["depot"]] + case["stations"]:
        number(point["x_km"], "x_km")
        number(point["y_km"], "y_km")
    ids = set()
    for station in case["stations"]:
        sid = station["id"]
        if not isinstance(sid, str) or not sid or sid == "depot" or sid in ids:
            raise ValueError("Invalid or duplicate station id")
        ids.add(sid)
        for key in ("available", "low_battery", "target", "collection_required"):
            integer(station[key], key)
        if station["collection_required"] > station["low_battery"]:
            raise ValueError("Collection requirement exceeds low-battery stock")
    ids = set()
    for truck in case["trucks"]:
        tid = truck["id"]
        if not isinstance(tid, str) or not tid or tid in ids:
            raise ValueError("Invalid or duplicate truck id")
        ids.add(tid)
        integer(truck["capacity"], "capacity", 1)
        number(truck["max_distance_km"], "max_distance_km")
        number(truck["shift_minutes"], "shift_minutes")


def distance(a, b):
    return math.hypot(a["x_km"] - b["x_km"], a["y_km"] - b["y_km"])


def evaluate(case, solution):
    """Replay routes in listed order. Raise ValueError for infeasible plans."""
    validate_case(case)
    if not isinstance(solution, dict) or set(solution) != {"routes"}:
        raise ValueError("Solution must contain only routes")
    if not isinstance(solution["routes"], list):
        raise ValueError("routes must be a list")
    stations = {s["id"]: dict(s) for s in case["stations"]}
    trucks = {t["id"]: t for t in case["trucks"]}
    depot = case["depot"]
    depot_ready = depot_low = 0
    collected = {sid: 0 for sid in stations}
    used = set()
    total_distance = total_minutes = 0.0
    route_metrics = []
    for route in solution["routes"]:
        if not isinstance(route, dict) or set(route) != {"truck_id", "stops"}:
            raise ValueError("Route must contain truck_id and stops only")
        tid = route["truck_id"]
        if tid not in trucks or tid in used:
            raise ValueError(f"Unknown or repeated truck: {tid}")
        if not isinstance(route["stops"], list):
            raise ValueError("stops must be a list")
        used.add(tid)
        truck = trucks[tid]
        ready = low = handled = 0
        km = 0.0
        position = depot
        for stop in route["stops"]:
            if not isinstance(stop, dict) or "station_id" not in stop:
                raise ValueError("Stop requires station_id")
            sid = stop["station_id"]
            if sid == "depot":
                if set(stop) != {"station_id"}:
                    raise ValueError("Depot stop has no actions; unload is automatic")
                km += distance(position, depot)
                position = depot
                depot_ready += ready
                depot_low += low
                handled += ready + low
                ready = low = 0
                continue
            if sid not in stations:
                raise ValueError(f"Unknown station: {sid}")
            if set(stop) - {"station_id", "pickup", "drop", "collect"}:
                raise ValueError("Unknown stop field")
            pickup, drop, collect = (stop.get(k, 0) for k in ("pickup", "drop", "collect"))
            for name, value in (("pickup", pickup), ("drop", drop), ("collect", collect)):
                integer(value, name)
            station = stations[sid]
            km += distance(position, station)
            position = station
            # Drop first, then pick up charged scooters, then collect discharged ones.
            if drop > ready:
                raise ValueError(f"{tid}: drop exceeds charged load")
            ready -= drop
            station["available"] += drop
            if pickup > station["available"] or collect > station["low_battery"]:
                raise ValueError(f"{tid}: pickup exceeds stock at {sid}")
            ready += pickup
            low += collect
            station["available"] -= pickup
            station["low_battery"] -= collect
            collected[sid] += collect
            handled += pickup + drop + collect
            if ready + low > truck["capacity"]:
                raise ValueError(f"{tid}: capacity exceeded")
        # Every route includes its return and unloading, even without an explicit stop.
        km += distance(position, depot)
        depot_ready += ready
        depot_low += low
        handled += ready + low
        minutes = km / case["speed_kmh"] * 60 + handled * case["service_minutes_per_scooter"]
        if km > truck["max_distance_km"] + 1e-9:
            raise ValueError(f"{tid}: distance budget exceeded")
        if minutes > truck["shift_minutes"] + 1e-9:
            raise ValueError(f"{tid}: shift exceeded")
        total_distance += km
        total_minutes += minutes
        route_metrics.append({"truck_id": tid, "distance_km": km, "minutes": minutes})
    unmet = sum(max(0, s["target"] - s["available"]) for s in stations.values())
    uncollected = sum(max(0, s["collection_required"] - collected[sid])
                      for sid, s in stations.items())
    target = sum(s["target"] for s in stations.values())
    required = sum(s["collection_required"] for s in stations.values())
    initial_ready = sum(s["available"] for s in case["stations"])
    initial_low = sum(s["low_battery"] for s in case["stations"])
    if sum(s["available"] for s in stations.values()) + depot_ready != initial_ready:
        raise ValueError("Charged scooter conservation failed")
    if sum(s["low_battery"] for s in stations.values()) + depot_low != initial_low:
        raise ValueError("Low-battery scooter conservation failed")
    weights = case["weights"]
    return {
        "unmet_target": unmet, "uncollected": uncollected,
        "target_coverage": 1 - unmet / target if target else 1.0,
        "collection_coverage": 1 - uncollected / required if required else 1.0,
        "distance_km": total_distance, "vehicle_minutes": total_minutes,
        "score": unmet * weights["unmet_target"] + uncollected * weights["uncollected"]
                 + total_distance * weights["distance_km"],
        "routes": route_metrics,
    }


def greedy(case):
    """Choose feasible relocation or collection trips by distance per scooter."""
    validate_case(case)
    stations = {s["id"]: dict(s) for s in case["stations"]}
    depot = case["depot"]
    solution = {"routes": []}
    for truck in case["trucks"]:
        stops = []
        km_used = minutes_used = 0.0
        while True:
            candidates = []
            for source in stations.values():
                surplus = source["available"] - source["target"]
                if surplus > 0:
                    for dest in stations.values():
                        need = dest["target"] - dest["available"]
                        if need <= 0:
                            continue
                        km = distance(depot, source) + distance(source, dest) + distance(dest, depot)
                        room = truck["shift_minutes"] - minutes_used - km / case["speed_kmh"] * 60
                        service = case["service_minutes_per_scooter"]
                        count = min(surplus, need, truck["capacity"])
                        if service:
                            count = min(count, max(0, math.floor((room + 1e-9) / (2 * service))))
                        if count and room >= -1e-9 and km_used + km <= truck["max_distance_km"] + 1e-9:
                            candidates.append((km / count, source["id"], dest["id"], count, km, "move"))
                count = min(source["collection_required"], truck["capacity"])
                km = 2 * distance(depot, source)
                room = truck["shift_minutes"] - minutes_used - km / case["speed_kmh"] * 60
                service = case["service_minutes_per_scooter"]
                if service:
                    count = min(count, max(0, math.floor((room + 1e-9) / (2 * service))))
                if count and room >= -1e-9 and km_used + km <= truck["max_distance_km"] + 1e-9:
                    candidates.append((km / count, source["id"], "", count, km, "collect"))
            if not candidates:
                break
            _, src, dst, count, km, kind = min(candidates)
            if kind == "move":
                stops.extend([{"station_id": src, "pickup": count},
                              {"station_id": dst, "drop": count}])
                stations[src]["available"] -= count
                stations[dst]["available"] += count
            else:
                stops.append({"station_id": src, "collect": count})
                stations[src]["low_battery"] -= count
                stations[src]["collection_required"] -= count
            stops.append({"station_id": "depot"})
            km_used += km
            minutes_used += km / case["speed_kmh"] * 60 + 2 * count * service
        if stops:
            solution["routes"].append({"truck_id": truck["id"], "stops": stops})
    return solution


def read_json(path):
    with Path(path).open(encoding="utf-8-sig") as stream:
        return json.load(stream)


def write_json(path, value):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def run_suite(args):
    paths = sorted(args.cases.glob("*.json"))
    if not paths:
        raise ValueError(f"No case JSON files in {args.cases}")
    rows = []
    failures = 0
    for path in paths:
        case = read_json(path)
        validate_case(case)
        for method in ("no_op", "greedy"):
            row = {"case_id": case["id"], "difficulty": case["difficulty"],
                   "period": case["period"], "method": method}
            started = time.perf_counter()
            try:
                solution = {"routes": []} if method == "no_op" else greedy(case)
                metrics = evaluate(case, solution)
                row.update({k: v for k, v in metrics.items() if k != "routes"})
                row["status"] = "ok"
                if args.solutions:
                    write_json(args.solutions / f"{case['id']}.{method}.json", solution)
            except (ValueError, KeyError, TypeError) as error:
                failures += 1
                row.update(status="error", error=str(error))
            row["runtime_ms"] = (time.perf_counter() - started) * 1000
            rows.append(row)
    fields = ["case_id", "difficulty", "period", "method", "status", "unmet_target",
              "uncollected", "target_coverage", "collection_coverage", "distance_km",
              "vehicle_minutes", "score", "runtime_ms", "error"]
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open("w", encoding="utf-8", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)
    print(f"{len(paths)} cases, {len(rows)} runs, {failures} errors -> {args.output}")
    return int(bool(failures))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    run = commands.add_parser("run", help="Run no-op and greedy baselines")
    run.add_argument("--cases", type=Path, default=ROOT / "cases")
    run.add_argument("--output", type=Path, default=ROOT / "results" / "baseline.csv")
    run.add_argument("--solutions", type=Path)
    solve = commands.add_parser("solve", help="Produce a baseline solution")
    solve.add_argument("case", type=Path)
    solve.add_argument("--output", type=Path, required=True)
    check = commands.add_parser("evaluate", help="Check and score any team's solution")
    check.add_argument("case", type=Path)
    check.add_argument("solution", type=Path)
    check.add_argument("--output", type=Path)
    args = parser.parse_args()
    try:
        if args.command == "run":
            return run_suite(args)
        case = read_json(args.case)
        if args.command == "solve":
            solution = greedy(case)
            evaluate(case, solution)
            write_json(args.output, solution)
        else:
            result = evaluate(case, read_json(args.solution))
            if args.output:
                write_json(args.output, result)
            print(json.dumps(result, indent=2))
        return 0
    except (ValueError, KeyError, TypeError, OSError) as error:
        parser.exit(1, f"Error: {error}\n")


if __name__ == "__main__":
    raise SystemExit(main())
