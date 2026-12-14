"""Decode the actual C++ IQ words and compare to observed on-air fields."""
import sys
from pathlib import Path
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from decode import decode, discriminator, check2446, HEADERS, SYNC

capture = "--capture" in sys.argv
lead, trail = (197, 27) if capture else (8, 4)
path = "build-host/capture.iq" if capture else "build-host/vectors.iq"
words = np.fromfile(path, dtype="<u4").reshape(18, (lead + 560 + trail) * 40)


def signed(values):
    return ((values.astype(int) + 512) % 1024 - 512).astype(np.float32)


iq = signed(words) + 1j * signed(words >> 10)
assert np.max(np.abs(abs(iq) - 32)) < 1
low = "2FE73DDA1 2EE63CCE3 2DE53FF25 2BE13BCCB 2AE03AD89 29E238C7E 27EF357B1 26EE346F3 25ED37535".split()
for col, channel in enumerate((2446, 2426)):
    f = discriminator(iq[col::2], 40_000_000, (channel + 1) * 1_000_000, channel)
    rows = list(decode(f, channel))
    if capture:
        assert np.max(abs(f[:, 8:4 * (lead - 2)] - .356)) < .025
        assert np.max(abs(f[:, -4 * (trail - 2):-8] - .356)) < .025
    assert len(rows) == 9
    for j, row in enumerate(rows):
        assert row["sync"] == SYNC.hex().upper()
        assert row["header"] == HEADERS[channel].hex().upper()
        assert not row["manchester_errors"]
        assert abs(row["payload_us"] - (lead + 64)) <= .25
        assert abs(row["dev_khz"] - 434) < 15
        if col:
            assert row["tail"] == low[j]
        else:
            assert check2446(row["tail"]) == [0, 1, 2, 4, 5, 6, 8, 9, 10][j]
print("PASS: 18/18 packed IQ -> discriminator -> sync + 124 Manchester bits")
