#!/usr/bin/env python3
"""Runs the rebalancer over a case list and compares official metrics with greedy."""
import csv
import json
import subprocess
import sys
import time

BIN = "/home/timur/projects/ai_hack/build/gcc14/rebalancer"
BENCH = "/home/timur/projects/ai_hack/benchmarks_v2"


def greedy_lookup():
    rows = list(csv.DictReader(open(f"{BENCH}/results/baseline.csv")))
    return {r["case_id"]: r for r in rows if r["method"] == "greedy"}


def main():
    case_ids = sys.argv[1:]
    greedy = greedy_lookup()
    out = csv.writer(open("/tmp/v2_batch_results.csv", "w", newline=""))
    out.writerow(["case_id", "difficulty", "period", "greedy_km", "ours_km", "greedy_min",
                  "ours_min", "complete", "unmet", "runtime_s", "error"])
    wins = losses = ties = errors = 0
    sum_greedy = sum_ours = 0.0
    for case_id in case_ids:
        case_path = f"{BENCH}/cases/{case_id}.json"
        solution_path = f"/tmp/v2sol_{case_id}.json"
        started = time.perf_counter()
        run = subprocess.run([BIN, "--case", case_path, "--time-limit-ms", "3000",
                              "--out", solution_path], capture_output=True, text=True)
        runtime = time.perf_counter() - started
        base = greedy.get(case_id, {})
        if run.returncode != 0:
            out.writerow([case_id, base.get("difficulty", ""), base.get("period", ""),
                          "", "", "", "", "", "", f"{runtime:.2f}",
                          run.stderr.strip()[:80]])
            errors += 1
            continue
        check = subprocess.run(["python3", f"{BENCH}/benchmark.py", "evaluate",
                                case_path, solution_path],
                               capture_output=True, text=True, cwd=BENCH)
        try:
            metrics = json.loads(check.stdout)
        except Exception:
            out.writerow([case_id, base.get("difficulty", ""), base.get("period", ""),
                          "", "", "", "", "", "", f"{runtime:.2f}",
                          check.stdout.strip()[:80] or check.stderr.strip()[:80]])
            errors += 1
            continue
        g_km = float(base["distance_km"])
        g_min = float(base["makespan_minutes"])
        o_km = metrics["distance_km"]
        o_min = metrics["makespan_minutes"]
        out.writerow([case_id, base.get("difficulty", ""), base.get("period", ""),
                      f"{g_km:.2f}", f"{o_km:.2f}", f"{g_min:.2f}", f"{o_min:.2f}",
                      metrics["complete"], metrics["unmet_target"], f"{runtime:.2f}", ""])
        if not metrics["complete"]:
            errors += 1
            continue
        sum_greedy += g_km
        sum_ours += o_km
        if o_km < g_km - 1e-9:
            wins += 1
        elif o_km > g_km + 1e-9:
            losses += 1
        else:
            ties += 1
    print(f"cases={len(case_ids)} complete_fail_or_errors={errors}")
    print(f"km: wins={wins} ties={ties} losses={losses}")
    print(f"avg km: greedy={sum_greedy / max(1, len(case_ids)):.2f} "
          f"ours={sum_ours / max(1, len(case_ids)):.2f}")


if __name__ == "__main__":
    main()
