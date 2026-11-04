"""The Hoenn 20-zone assignments must cover every BPEI ROM map exactly once.

Run: python -m unittest tests.test_fieldwork_zone_partition -v
Uses only standard library and committed metadata; no proprietary ROM required.
"""
import csv
import json
from collections import Counter
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
PARTITION = ROOT / "docs" / "fieldwork-zones" / "manifest.json"
SOURCE = ROOT / "data" / "Classificazione_518_mappe.csv"


class TestFieldworkZonePartition(unittest.TestCase):
    def test_all_maps_assigned_once_and_named_exactly(self):
        with SOURCE.open(encoding="utf-8-sig", newline="") as f:
            expected = {
                f"{row['gruppo']}:{row['mappa']}": (row['nome'], row['tipologia'])
                for row in csv.DictReader(f)
            }
        self.assertEqual(len(expected), 518)
        partition = json.loads(PARTITION.read_text(encoding="utf-8"))
        self.assertEqual(partition["zone_count"], 20)
        self.assertEqual(partition["map_count"], 518)
        zones = partition["zones"]
        self.assertEqual(len(zones), 20)
        self.assertEqual([z["id"] for z in zones], [f"Z{i:02d}" for i in range(1, 21)])
        listed = [m for z in zones for m in z["maps"]]
        counts = Counter(m["id"] for m in listed)
        self.assertEqual(len(listed), 518)
        self.assertTrue(all(n == 1 for n in counts.values()), counts)
        self.assertEqual(set(counts), set(expected))
        for z in zones:
            self.assertEqual(len(z["maps"]), z["map_count"])
            prompt = ROOT / z["agent_prompt"]
            self.assertTrue(prompt.is_file(), str(prompt))
            content = prompt.read_text(encoding="utf-8")
            self.assertIn(f"# {z['id']} —", content)
            for m in z["maps"]:
                self.assertEqual(
                    (m["name"], m["type"]), expected[m["id"]],
                    f"wrong source metadata at {m['id']}",
                )
                self.assertIn(f"| `{m['id']}` | `{m['name']}` |", content)


if __name__ == "__main__":
    unittest.main()
