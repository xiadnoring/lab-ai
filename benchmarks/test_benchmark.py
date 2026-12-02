"""Independent checks of scoring, conservation, constraints, and generation."""

import copy
from collections import Counter
import hashlib
import tempfile
import unittest
from pathlib import Path

from benchmark import ROOT, evaluate, greedy, read_json
from generate import edge_cases, generate, make_case


class BenchmarkTests(unittest.TestCase):
    def setUp(self):
        self.case, self.solution, _ = next(
            item for item in edge_cases() if item[0]["id"] == "edge_single_transfer")

    def test_hand_calculated_reference_answers(self):
        for case, solution, expected in edge_cases():
            with self.subTest(case=case["id"]):
                result = evaluate(case, solution)
                for key, value in expected.items():
                    self.assertAlmostEqual(result[key], value)

    def test_time_includes_travel_and_loading(self):
        # 4 km / 30 km/h * 60 + (4 pickups + 4 drops) * 0.5 = 12 minutes.
        self.assertAlmostEqual(evaluate(self.case, self.solution)["vehicle_minutes"], 12)

    def test_no_op_has_known_deficit(self):
        result = evaluate(self.case, {"routes": []})
        self.assertEqual(result["unmet_target"], 4)
        self.assertEqual(result["score"], 400)
        self.assertEqual(result["target_coverage"], 0)

    def test_capacity_is_shared_between_battery_states(self):
        self.case["stations"][0].update(low_battery=1, collection_required=1)
        self.solution["routes"][0]["stops"][0]["collect"] = 1
        with self.assertRaisesRegex(ValueError, "capacity"):
            evaluate(self.case, self.solution)

    def test_reject_invalid_actions(self):
        for value in (-1, 1.5, True, "1"):
            with self.subTest(value=value):
                solution = copy.deepcopy(self.solution)
                solution["routes"][0]["stops"][0]["pickup"] = value
                with self.assertRaises(ValueError):
                    evaluate(self.case, solution)

    def test_cannot_create_or_teleport_scooters(self):
        for stops in ([{"station_id": "a", "pickup": 5}],
                      [{"station_id": "b", "drop": 1}],
                      [{"station_id": "a", "collect": 1}]):
            with self.subTest(stops=stops), self.assertRaises(ValueError):
                evaluate(self.case, {"routes": [{"truck_id": "v0", "stops": stops}]})

    def test_distance_includes_return(self):
        self.case["trucks"][0]["max_distance_km"] = 3
        with self.assertRaisesRegex(ValueError, "distance"):
            evaluate(self.case, self.solution)

    def test_shift_includes_service(self):
        self.case["trucks"][0]["shift_minutes"] = 10
        with self.assertRaisesRegex(ValueError, "shift"):
            evaluate(self.case, self.solution)

    def test_truck_cannot_be_reused_in_separate_routes(self):
        self.solution["routes"] *= 2
        with self.assertRaisesRegex(ValueError, "repeated"):
            evaluate(self.case, self.solution)

    def test_fleet_shares_station_stock(self):
        self.case["trucks"].append(dict(self.case["trucks"][0], id="v1"))
        route = copy.deepcopy(self.solution["routes"][0])
        route["truck_id"] = "v1"
        self.solution["routes"].append(route)
        with self.assertRaisesRegex(ValueError, "stock"):
            evaluate(self.case, self.solution)

    def test_depot_unloads_and_counts_service(self):
        solution = {"routes": [{"truck_id": "v0", "stops": [{"station_id": "a", "pickup": 4}]}]}
        result = evaluate(self.case, solution)
        self.assertEqual(result["unmet_target"], 4)
        self.assertAlmostEqual(result["vehicle_minutes"], 8)

    def test_unknown_station_or_truck_rejected(self):
        for key in ("station", "truck"):
            solution = copy.deepcopy(self.solution)
            if key == "station":
                solution["routes"][0]["stops"][0]["station_id"] = "missing"
            else:
                solution["routes"][0]["truck_id"] = "missing"
            with self.assertRaisesRegex(ValueError, "Unknown"):
                evaluate(self.case, solution)

    def test_nan_in_case_rejected(self):
        self.case["speed_kmh"] = float("nan")
        with self.assertRaises(ValueError):
            evaluate(self.case, self.solution)

    def test_collection_credit_is_local_to_required_station(self):
        self.case["stations"][0].update(low_battery=2, collection_required=2)
        self.case["stations"][1].update(low_battery=2, collection_required=0)
        solution = {"routes": [{"truck_id": "v0", "stops": [
            {"station_id": "b", "collect": 2}]}]}
        result = evaluate(self.case, solution)
        self.assertEqual(result["uncollected"], 2)
        self.assertEqual(result["collection_coverage"], 0)

    def test_invalid_case_settings_rejected(self):
        for field, value in (("distance_model", "road_graph"), ("speed_kmh", 0),
                             ("service_minutes_per_scooter", -1), ("version", True)):
            with self.subTest(field=field):
                case = copy.deepcopy(self.case)
                case[field] = value
                with self.assertRaises(ValueError):
                    evaluate(case, self.solution)

    def test_generation_is_deterministic(self):
        self.assertEqual(make_case("medium", "night", 11), make_case("medium", "night", 11))
        self.assertNotEqual(make_case("medium", "night", 11), make_case("medium", "night", 22))

    def test_default_corpus_and_checksums(self):
        manifest = read_json(ROOT / "manifest.json")
        self.assertEqual(len(manifest["cases"]), 1000)
        self.assertEqual(manifest["total_cases"], 1000)
        self.assertEqual(Counter(entry["difficulty"] for entry in manifest["cases"]),
                         {"easy": 331, "medium": 330, "hard": 330, "edge": 9})
        self.assertEqual({entry["file"] for entry in manifest["cases"]},
                         {f"cases/{path.name}" for path in (ROOT / "cases").glob("*.json")})
        self.assertEqual(len({entry["sha256"] for entry in manifest["cases"]}), 1000)
        for entry in manifest["cases"]:
            with self.subTest(case=entry["id"]):
                path = ROOT / entry["file"]
                self.assertEqual(hashlib.sha256(path.read_bytes()).hexdigest(), entry["sha256"])
                case = read_json(path)
                original = copy.deepcopy(case)
                evaluate(case, greedy(case))
                self.assertEqual(case, original)

    def test_generator_can_write_to_separate_directory(self):
        with tempfile.TemporaryDirectory() as folder:
            output = Path(folder)
            generate(output, [7])
            self.assertEqual(len(list((output / "cases").glob("*.json"))), 21)
            self.assertEqual(len(list((output / "reference").glob("*.json"))), 9)

    def test_exact_count_and_repeatable_generation(self):
        with tempfile.TemporaryDirectory() as folder:
            output = Path(folder)
            generate(output, count=28)
            before = read_json(output / "manifest.json")
            self.assertEqual(len(list((output / "cases").glob("*.json"))), 28)
            self.assertEqual(Counter(entry["difficulty"] for entry in before["cases"]),
                             {"easy": 7, "medium": 6, "hard": 6, "edge": 9})
            generate(output, count=28)
            self.assertEqual(read_json(output / "manifest.json"), before)

    def test_generation_rejects_invalid_count_or_seeds(self):
        with tempfile.TemporaryDirectory() as folder:
            for kwargs in ({"count": 8}, {"count": 10.5}, {"seeds": [1, 1]},
                           {"seeds": []}, {"seeds": [1], "count": 21}):
                with self.subTest(kwargs=kwargs), self.assertRaises(ValueError):
                    generate(Path(folder), **kwargs)

    def test_generator_does_not_mix_corpora(self):
        with tempfile.TemporaryDirectory() as folder:
            output = Path(folder)
            generate(output, count=28)
            with self.assertRaisesRegex(ValueError, "separate --output"):
                generate(output, count=27)
            self.assertEqual(len(list((output / "cases").glob("*.json"))), 28)


if __name__ == "__main__":
    unittest.main()
