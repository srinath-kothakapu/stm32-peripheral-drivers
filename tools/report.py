"""Writes docs/test-report.md from the results of `make test-host` and `make test-renode`."""
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

root = Path(__file__).resolve().parent.parent
rows = []
for line in (root / "build/host.txt").read_text().splitlines():
    parts = [p.strip() for p in line.split(" | ")]
    if len(parts) == 3:
        rows.append((parts[0], parts[2], "PC", parts[1]))
for test in ET.parse(root / "build/robot_output.xml").iter("test"):
    tid, text = test.get("name").split(" ", 1)
    rows.append((tid, text, "Emulator", test.find("status").get("status")))

passed = sum(r[3] == "PASS" for r in rows)
out = ["# Test report", "", "Made by `make report`, do not edit by hand.", "",
       f"**{passed} of {len(rows)} tests passed.** Not run on a real board yet.", "",
       "| ID | What is tested | Where | Result |", "|---|---|---|---|"]
out += [f"| {a} | {b} | {c} | {d} |" for a, b, c, d in rows]
(root / "docs/test-report.md").write_text("\n".join(out) + "\n")
print(f"{passed} of {len(rows)} passed")
sys.exit(passed != len(rows))
