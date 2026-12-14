"""Regression for the original eleven archives. Run decode.py --json first."""
import json
from pathlib import Path
import sys
from collections import Counter

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from decode import SYNC, HEADERS, check2446

data = json.loads(Path(sys.argv[1]).read_text(encoding="utf-8"))
expected = {"forward": 1, "backward": 2, "left": 4, "right": 8, "forward_left_2": 5,
            "forward_right": 9, "backward_left": 6, "backward_right": 10,
            "forward_16msps": 1}
lower = {"forward": "2EE63CCE3", "backward": "2DE53FF25", "left": "2BE13BCCB",
         "right": "27EF357B1", "forward_left_2": "2AE03AD89", "forward_left": "2AE03AD89",
         "forward_right": "26EE346F3", "backward_left": "29E238C7E", "backward_right": "25ED37535"}


def good(name, channel):
    return [r for r in data[f"{name}.sigmf/{channel}"] if
            r["header_errors"] <= 1 and len(r["manchester_errors"]) <= 2]


def common(name, channel):
    return Counter(r["tail"] for r in good(name, channel) if "tail" in r).most_common(1)[0][0]


for name, mask in expected.items():
    assert check2446(common(name, 2446)) == mask, name
for name, tail in lower.items():
    assert common(name, 2426) == tail, name
for channel in HEADERS:
    assert not good("idle", channel)
exact = [r["index"] for r in good("forward_16msps", 2446)
         if not r["manchester_errors"] and r.get("sync") == SYNC.hex().upper()
         and r.get("header") == HEADERS[2446].hex().upper() and r.get("tail") == "0EE217D95"]
assert exact
print("Complete forward snapshots, zero Manchester errors:", exact)
all_masks = Counter(check2446(r["tail"]) for key, rows in data.items() if key.endswith("/2446")
                    for r in rows if "tail" in r and r["header_errors"] <= 1
                    and len(r["manchester_errors"]) <= 2)
assert set(all_masks) - {None} == {0, 1, 2, 4, 5, 6, 8, 9, 10}
print("PASS: 11 archives, both channels. 2446 MHz masks (None = rejected):", all_masks)
