#!/usr/bin/env python3
"""Generate the hackathon presentation PDF (TeamName.PDF) with reportlab."""

import os

from reportlab.lib.colors import HexColor
from reportlab.pdfgen import canvas
from reportlab.pdfbase.pdfmetrics import stringWidth

W, H = 960.0, 540.0

NAVY = HexColor("#16233d")
BLUE = HexColor("#2e86de")
LIGHT = HexColor("#eef3fa")
GRAY = HexColor("#5a6676")
DARK = HexColor("#1d2530")
WHITE = HexColor("#ffffff")
GREEN = HexColor("#1e8e5a")
RED = HexColor("#c0392b")
AMBER = HexColor("#b26a00")

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "TeamName.PDF")


def wrap(c, text, font, size, max_w):
    words = text.split()
    lines, cur = [], ""
    for w in words:
        trial = (cur + " " + w).strip()
        if stringWidth(trial, font, size) <= max_w:
            cur = trial
        else:
            if cur:
                lines.append(cur)
            cur = w
    if cur:
        lines.append(cur)
    return lines


def bullets(c, x, y, items, size=15, leading=None, max_w=None, color=DARK):
    leading = leading or size * 1.45
    max_w = max_w or (W - x - 70)
    for it in items:
        level, text = it if isinstance(it, tuple) else (0, it)
        font = "Helvetica-Bold" if level == -1 else "Helvetica"
        prefix = "" if level == -1 else ("  -  " if level == 0 else "      *  ")
        tx = x + (14 if level >= 0 else 0)
        avail = max_w - (14 if level >= 0 else 0)
        lines = wrap(c, text, font, size, avail)
        for i, ln in enumerate(lines):
            c.setFont(font, size)
            c.setFillColor(color)
            c.drawString(tx, y, (prefix + ln) if i == 0 else (" " * len(prefix) + ln))
            y -= leading
        y -= 3
    return y


def header(c, title, subtitle=None):
    c.setFillColor(NAVY)
    c.rect(0, H - 66, W, 66, fill=1, stroke=0)
    c.setFillColor(BLUE)
    c.rect(0, H - 70, W, 4, fill=1, stroke=0)
    c.setFillColor(WHITE)
    c.setFont("Helvetica-Bold", 25)
    c.drawString(46, H - 44, title)
    if subtitle:
        c.setFont("Helvetica", 12)
        c.setFillColor(HexColor("#9fb3d1"))
        c.drawString(46, H - 60, subtitle)


def footer(c, n):
    c.setFont("Helvetica", 9)
    c.setFillColor(GRAY)
    c.drawString(46, 20, "IU Hackathon - Smart Scooter Rebalancing")
    c.drawRightString(W - 46, 20, str(n))


def table(c, x, y_top, col_w, rows, size=12, head_fill=NAVY, row_h=None):
    """Simple grid table. rows[0] is the header. Returns y below the table."""
    pad = 7
    row_h = row_h or size + 2 * pad
    # header
    c.setFillColor(head_fill)
    c.rect(x, y_top - row_h, sum(col_w), row_h, fill=1, stroke=0)
    c.setFillColor(WHITE)
    c.setFont("Helvetica-Bold", size)
    cx = x
    for i, cell in enumerate(rows[0]):
        c.drawString(cx + pad, y_top - row_h + pad + 2, str(cell))
        cx += col_w[i]
    y = y_top - row_h
    for r, row in enumerate(rows[1:]):
        fill = LIGHT if r % 2 == 0 else WHITE
        c.setFillColor(fill)
        c.rect(x, y - row_h, sum(col_w), row_h, fill=1, stroke=0)
        cx = x
        for i, cell in enumerate(row):
            txt = str(cell)
            bold = txt.startswith("**")
            if bold:
                txt = txt[2:]
            c.setFont("Helvetica-Bold" if bold else "Helvetica", size)
            c.setFillColor(DARK)
            c.drawString(cx + pad, y - row_h + pad + 2, txt)
            cx += col_w[i]
        y -= row_h
    c.setStrokeColor(HexColor("#c8d2e0"))
    c.setLineWidth(0.6)
    c.rect(x, y, sum(col_w), y_top - y, fill=0, stroke=1)
    return y - 8


def chip(c, x, y, text, fill, text_color=WHITE, size=12):
    w = stringWidth(text, "Helvetica-Bold", size) + 22
    c.setFillColor(fill)
    c.roundRect(x, y, w, size + 14, 6, fill=1, stroke=0)
    c.setFillColor(text_color)
    c.setFont("Helvetica-Bold", size)
    c.drawString(x + 11, y + 8, text)
    return w


def two_col(c, left_title, right_title, left_items, right_items,
            left_fill=HexColor("#eaf2fd"), right_fill=HexColor("#fdf3e7"),
            y=110, size=13.5):
    top = H - 100
    col_w = (W - 46 * 2 - 24) / 2.0
    col_h = top - y + 26
    c.setFillColor(left_fill)
    c.roundRect(46, y, col_w, col_h, 10, fill=1, stroke=0)
    c.setFillColor(right_fill)
    c.roundRect(46 + col_w + 24, y, col_w, col_h, 10, fill=1, stroke=0)
    c.setFillColor(DARK)
    c.setFont("Helvetica-Bold", 16)
    c.drawString(66, top - 22, left_title)
    c.drawString(66 + col_w + 24, top - 22, right_title)
    bullets(c, 66, top - 46, left_items, size=size, max_w=col_w - 44)
    bullets(c, 66 + col_w + 24, top - 46, right_items, size=size, max_w=col_w - 44)


def new_slide(c, title, subtitle=None, n=None):
    header(c, title, subtitle)
    if n is not None:
        footer(c, n)


SLIDES = []


def slide(fn):
    SLIDES.append(fn)
    return fn


@slide
def s_title(c):
    c.setFillColor(NAVY)
    c.rect(0, 0, W, H, fill=1, stroke=0)
    c.setFillColor(HexColor("#22345c"))
    c.rect(0, H - 150, W, 150, fill=1, stroke=0)
    c.setFillColor(BLUE)
    c.rect(0, H - 154, W, 4, fill=1, stroke=0)
    c.setFillColor(WHITE)
    c.setFont("Helvetica-Bold", 44)
    c.drawString(70, H - 95, "TeamName")
    c.setFont("Helvetica", 13)
    c.setFillColor(HexColor("#9fb3d1"))
    c.drawString(70, H - 120, "[placeholder - final name comes from the team-composition PDF]")
    c.setFillColor(WHITE)
    c.setFont("Helvetica-Bold", 27)
    c.drawString(70, H - 215, "Smart Scooter Rebalancing")
    c.setFont("Helvetica", 17)
    c.setFillColor(HexColor("#c9d8ef"))
    c.drawString(70, H - 245, "EA + PSO optimizer with A* routing and real-time rerouting")
    c.setFont("Helvetica", 14)
    c.setFillColor(HexColor("#9fb3d1"))
    y = H - 300
    for ln in [
        "Innopolis University - IU hackathon defense",
        "Team: Timur, Manapi, Lenar, Dinislam (+1, confirmed in the composition PDF)",
        "December 3, 2026",
    ]:
        c.drawString(70, y, ln)
        y -= 24
    c.setFillColor(BLUE)
    c.rect(70, 92, 220, 2, fill=1, stroke=0)
    c.setFillColor(WHITE)
    c.setFont("Helvetica", 12)
    c.drawString(70, 60, "C++20 - GCC 14.2 - CMake - no third-party graph/GA libraries")


@slide
def s_problem(c):
    new_slide(c, "Problem & Scoring", "what the benchmark asks for", n=2)
    bullets(c, 60, H - 110, [
        (-1, "Fleet rebalancing: move e-scooters between stations"),
        (1, "stations have deficit / surplus / collection-required scooters"),
        (1, "trucks: capacity, shift_minutes, max_distance_km limits"),
        (1, "routes follow a road graph; some roads are blocked by events"),
        (-1, "Metrics (both required by the brief)"),
        (1, "makespan - finish time of the last truck"),
        (1, "total distance_km driven by the fleet"),
    ], size=14.5)
    y = table(c, 60, 262, [300, 240, 260], [
        ["Case format", "Graph", "Extra constraints"],
        ["v1 (24-case batch)", "full Euclidean graph", "batteries, shifts, per-period traffic"],
        ["v2 (27-case batch)", "weighted directed road graph", "travel_minutes[period], events, edge_ids"],
    ], size=11.5)
    c.setFillColor(NAVY)
    c.roundRect(60, 66, W - 120, 84, 8, fill=1, stroke=0)
    c.setFillColor(WHITE)
    c.setFont("Helvetica-Bold", 14)
    c.drawString(80, 128, "Official score")
    c.setFont("Courier", 14)
    c.drawString(80, 104, "v1: unmet*100 + uncollected*50 + distance_km")
    c.drawString(80, 82, "v2: unmet*100 + distance_km + 0.05*makespan")


@slide
def s_architecture(c):
    new_slide(c, "Architecture", "SOLID interfaces, no third-party graph / GA libraries", n=3)
    mods = [
        ("src/core", "types; Graph: nodes, directed edges, blocking, distanceKm"),
        ("src/algo", "A* + heuristics, Dijkstra, RoadRouter (v2), V2Context path cache, greedy planner, evaluators v1/v2, EA + operators, PSO"),
        ("src/sim", "traffic periods, blockage events, Rerouter, tick-based SimulationLoop"),
        ("src/app", "own JSON parser, case_io v1+v2 (auto-detect), graph builders, solution writers with edge_ids, CLI"),
        ("tests", "5 suites: astar, case, evolution, reroute/simulation, v2"),
    ]
    y = H - 118
    for name, desc in mods:
        c.setFillColor(LIGHT)
        c.roundRect(60, y - 46, W - 120, 52, 8, fill=1, stroke=0)
        c.setFillColor(BLUE)
        c.roundRect(60, y - 46, 130, 52, 8, fill=1, stroke=0)
        c.setFillColor(WHITE)
        c.setFont("Helvetica-Bold", 13)
        c.drawString(72, y - 24, name)
        c.setFillColor(DARK)
        c.setFont("Helvetica", 11.5)
        ty = y - 20
        for ln in wrap(c, desc, "Helvetica", 11.5, W - 120 - 170)[:2]:
            c.drawString(205, ty, ln)
            ty -= 14
        y -= 60
    c.setFillColor(GRAY)
    c.setFont("Helvetica-Oblique", 11.5)
    c.drawString(60, y + 8, "Key interface: IRouteOptimizer::optimize(const Solution&) - EA and PSO are interchangeable behind it.")


@slide
def s_routing(c):
    new_slide(c, "Algorithms: Routing", "why A* and how roads are represented", n=4)
    bullets(c, 60, H - 112, [
        (-1, "A* path finder on the city graph"),
        (1, "pluggable heuristic: ZeroHeuristic (default, admissible) or Euclidean"),
        (1, "returns no path on unreachable target - rerouter relies on this"),
        (-1, "Why A* over plain Dijkstra"),
        (1, "same optimal cost (unit-tested), fewer expanded nodes"),
        (1, "Dijkstra kept as the reference finder and inside v2 routing"),
        (-1, "v2 road graph"),
        (1, "directed edges with travel_minutes per period + distance_km"),
        (1, "RoadRouter: lexicographic Dijkstra (minutes first, then km) - official router semantics"),
        (1, "V2Context caches all station/truck paths once per case (~0.1 s on hard)"),
    ], size=13.5)


@slide
def s_optimization(c):
    new_slide(c, "Algorithms: Optimization", "EA is the main optimizer, PSO the fallback", n=5)
    two_col(c, "Evolutionary algorithm (main)", "Particle swarm (fallback)", [
        (0, "population of truck-to-station assignments"),
        (0, "tournament selection, one-point crossover, simple mutation"),
        (0, "fitness = official score + soft penalties for violations"),
        (0, "hard limits honored via penalties - plans are never rejected"),
        (0, "converges well below the 3 s budget on hard cases"),
    ], [
        (0, "same encoding, same fitness function"),
        (0, "particles move through assignment space with inertia"),
        (0, "wins some hard v1 cases; kept behind IRouteOptimizer"),
        (0, "CLI switch --optimizer ea|pso"),
        (0, "greedy InitialPlanner is the shared baseline / warm start"),
    ], y=96)


@slide
def s_realtime(c):
    new_slide(c, "Real-Time Simulation & Rerouting", "--simulate: blocking in real time", n=6)
    bullets(c, 60, H - 112, [
        (-1, "SimulationLoop (tick = 0.5 min)"),
        (1, "TrafficSimulator reweights edges per period (morning / daytime / evening / night)"),
        (1, "BlockageSimulator blocks edges during the run"),
        (1, "trucks advance along routes; blocked edge -> Rerouter replans via A* immediately"),
        (-1, "v2 events"),
        (1, "event closures are pre-blocked, so the static plan never enters a closed road"),
        (1, "validated by official control cases (edge_closure_detour: 4.9 km / 8 min, exact match)"),
        (-1, "Demo command"),
        (1, "./rebalancer --case benchmarks_v2/cases/easy_daytime_s100.json --simulate --out sol.json"),
    ], size=13.5)


@slide
def s_quality(c):
    new_slide(c, "Correctness & Engineering Quality", "how we keep the numbers honest", n=7)
    bullets(c, 60, H - 112, [
        (-1, "Bit-for-bit parity with the official evaluator"),
        (1, "ReplayEvaluator / V2ReplayEvaluator reproduce benchmark.py semantics: drop-before-pickup, capacity, deadlines, scooter conservation"),
        (1, "reference hard case: our score 4798.23 - exact match"),
        (-1, "Unit tests (all green)"),
        (1, "astar: shortest path, unreachable case, A* == Dijkstra with zero heuristic"),
        (1, "evolution: deterministic with fixed seed, beats random start"),
        (1, "reroute: valid plan after blocking within the 5 s limit"),
        (1, "case / v2: parsing, plan validation, edge_ids round-trip"),
        (-1, "Build hygiene"),
        (1, "GCC 14.2, -Wall -Wextra -Wpedantic: 0 warnings; CMake preset gcc14"),
    ], size=13)


@slide
def s_results_v1(c):
    new_slide(c, "Benchmark Results: v1", "24 cases - easy/medium/hard x 4 periods x seeds, 3 s budget", n=8)
    y = table(c, 60, H - 112, [170, 165, 165, 150, 190], [
        ["Difficulty", "EA avg score", "PSO avg score", "EA wins", "Verdict"],
        ["easy (8)", "25.1", "26.1", "6 / 8", "EA"],
        ["medium (8)", "1406.7", "1449.3", "6 / 8", "EA"],
        ["hard (8)", "11988.2", "12108.2", "4 / 8", "4 : 4 split"],
        ["overall (24)", "4473.33", "4527.88", "16 / 24", "EA 16 : 8 PSO"],
    ], size=12)
    bullets(c, 60, y - 16, [
        (0, "every solution validated by the official benchmark.py - all valid"),
        (0, "both optimizers beat the greedy baseline on every case class"),
        (0, "full hard case with --simulate: 0.26 s vs the 5 s limit (~20x headroom)"),
        (0, "artifacts: results/batch2_results.csv + scripts in results/"),
    ], size=13.5, color=DARK)


@slide
def s_results_v2(c):
    new_slide(c, "Benchmark Results: v2", "weighted road graph, events, edge_ids - EA vs official greedy", n=9)
    y = table(c, 60, H - 112, [190, 170, 170, 140, 150], [
        ["Difficulty", "greedy avg km", "ours avg km", "wins", "Runtime"],
        ["easy (8)", "17.1", "12.9", "7 + 1 tie", "0.06-0.2 s"],
        ["medium (8)", "71.3", "47.4", "8 / 8", "< 1.0 s"],
        ["hard (8)", "208.1", "162.4", "8 / 8", "< 2.1 s"],
        ["overall (27)", "88.1", "66.3", "23 / 27", "max 2.04 s"],
    ], size=12)
    bullets(c, 60, y - 16, [
        (0, "23 wins, 4 ties, 0 losses vs greedy - average km down 25% (66.3 vs 88.1)"),
        (0, "all solutions complete=True, unmet=0; solution JSON carries explicit edge_ids"),
        (0, "all 9 official edge_* control cases reproduce the reference exactly"),
        (0, "makespan is lower too; artifacts: results/v2_batch_results.csv, results/v2/"),
    ], size=13.5, color=DARK)


@slide
def s_pros_cons(c):
    new_slide(c, "Pros & Cons", "honest assessment", n=10)
    two_col(c, "Pros", "Cons", [
        (0, "validated against the official benchmark.py, bit-for-bit parity"),
        (0, "EA beats greedy on 23/27 v2 cases (25% less km), never loses"),
        (0, "fast: max 2.04 s per case vs the 5 s limit"),
        (0, "clean build: GCC 14.2, -Wall -Wextra -Wpedantic, 0 warnings"),
        (0, "SOLID interfaces: EA / PSO / planners / finders are swappable"),
        (0, "both benchmark formats supported with auto-detection"),
    ], [
        (0, "simple mutation / crossover - no domain-aware operators yet"),
        (0, "v1 graph is synthesized Euclidean, not a real road map"),
        (0, "--simulate exists for v1 only; v2 reroute demo is static"),
        (0, "random edge blocking rarely hits an active route in live demo"),
        (0, "PSO is kept but clearly secondary to EA"),
        (0, "full 1000-case sweep not run (batch samples only)"),
    ], left_fill=HexColor("#e8f6ee"), right_fill=HexColor("#fdecea"), y=96)


@slide
def s_future(c):
    new_slide(c, "Future Work", "", n=11)
    bullets(c, 60, H - 112, [
        (-1, "Before the defense (03/12)"),
        (1, "targeted edge blocking on an active truck route - live reroute demo"),
        (1, "push the repo to GitHub/GitLab and put the link on the title slide"),
        (-1, "Next iterations"),
        (1, "--simulate for v2: dynamic replanning on events (blocking in real time per brief)"),
        (1, "EA/PSO hybrid: run both and keep the best (time budget allows it)"),
        (1, "smarter mutations: route-level operators instead of pointwise swaps"),
        (1, "Euclidean heuristic in production routing (already implemented)"),
        (1, "full 1000-case benchmark sweep + learning-based warm starts"),
    ], size=13.5)


@slide
def s_team(c):
    new_slide(c, "Team & Responsibilities", "final names / e-mails come from the team-composition PDF", n=12)
    y = table(c, 60, H - 112, [170, 370, 300], [
        ["Member", "Responsibility in this project", "Deliverable"],
        ["Timur", "tech lead: solver core, EA/PSO, routing, v2 migration", "code, report, tests"],
        ["Manapi", "repo owner: GitHub/GitLab push, review, integration", "repo + link"],
        ["Lenar", "presentation assembly, Moodle submission", "this PDF"],
        ["Dinislam", "team registration: composition PDF", "composition PDF"],
        ["Member 5", "to be confirmed in the composition PDF", "-"],
    ], size=11.5)
    c.setFillColor(NAVY)
    c.roundRect(60, 66, W - 120, 92, 8, fill=1, stroke=0)
    c.setFillColor(WHITE)
    c.setFont("Helvetica-Bold", 13)
    c.drawString(80, 128, "Repository & attribution")
    c.setFont("Helvetica", 12.5)
    c.drawString(80, 106, "Git link: [placeholder - inserted right after the repo push]")
    c.drawString(80, 86, "Functionality of other teams: none used - everything is our own code (per brief disclosure).")


def main():
    c = canvas.Canvas(OUT, pagesize=(W, H))
    c.setTitle("TeamName - Smart Scooter Rebalancing")
    c.setAuthor("TeamName")
    for fn in SLIDES:
        fn(c)
        c.showPage()
    c.save()
    print("written:", OUT, "slides:", len(SLIDES))


if __name__ == "__main__":
    main()
