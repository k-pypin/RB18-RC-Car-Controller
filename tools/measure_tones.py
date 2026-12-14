"""Measure steady intervals around the 560 us data in ESP-SDR captures."""
import argparse
import json
from pathlib import Path

import numpy as np

from decode import SYNC, decode, discriminator, load


def window(freq, anchors, start, end):
    """Align by preamble, omitting captures truncated within this window."""
    aligned = np.stack([freq[i, k + 4 * start:k + 4 * end] for i, k in anchors
                        if k + 4 * start >= 0 and k + 4 * end <= freq.shape[1]])
    trace = np.median(aligned.reshape(len(aligned), -1, 4), axis=(0, 2))
    return trace, len(aligned)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cross-check", type=Path, help="decode.py JSON for the 40 MS/s archives")
    args = parser.parse_args()
    iq, rate, center = load(Path("forward_16msps.sigmf"))
    freq = discriminator(iq, rate, center, 2446)
    anchors = [(r["index"], round(4 * (r["payload_us"] - 64)))
               for r in decode(freq, 2446) if r.get("sync") == SYNC.hex().upper()]
    before, n = window(freq, anchors, -220, 0)
    after, m = window(freq, anchors, 560, 600)
    # Identify the contiguous plateau nearest the known frame boundary.
    # One microsecond per bin. This is not a measurement of when RF turns off.
    tone = np.median(before[-180:-5])
    lead = np.flatnonzero(abs(before[::-1] - tone) > .100)[0]
    trail = np.flatnonzero(abs(after - tone) > .100)[0]
    print(f"Offset from 2446.1 MHz: {tone * 1000:.1f} kHz")
    print(f"Lead: {lead} us ({n} windows), trail: {trail} us ({m} windows)")
    if args.cross_check:
        records = json.loads(args.cross_check.read_text(encoding="utf-8"))
        for channel in (2446, 2426):
            blocks = []
            for path in sorted(Path(".").glob("*.sigmf")):
                if path.name == "forward_16msps.sigmf":
                    continue
                rows = records.get(f"{path.name}/{channel}", [])
                valid = [(r["index"], round((r["payload_us"] - 64) * 4)) for r in rows
                         if r.get("sync") == SYNC.hex().upper() and r["payload_us"] >= 284]
                if not valid:
                    continue
                raw, rate, center = load(path)
                if rate != 40_000_000:
                    continue
                f = discriminator(raw[[i for i, k in valid]], rate, center, channel)
                blocks.extend(f[j, k-880:k] for j, (_, k) in enumerate(valid))
            if blocks:
                trace = np.median(np.stack(blocks).reshape(len(blocks), -1, 4), axis=(0, 2))
                offset = np.median(trace[-180:-5])
                duration = np.flatnonzero(abs(trace[::-1] - offset) > .100)[0]
                print(f"40 MS/s {channel}.1 MHz: {duration} us, {offset*1000:.1f} kHz "
                      f"({len(blocks)} windows)")


if __name__ == "__main__":
    main()
