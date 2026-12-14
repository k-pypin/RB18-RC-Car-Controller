"""Offline ESP-SDR ci8 SigMF decoder. Never join disjoint captures."""
import argparse
from collections import Counter
import json
from pathlib import Path
import tarfile

import numpy as np
from scipy.signal import fftconvolve, resample_poly

SYNC = bytes.fromhex("AA AA AA AA 75 B5 47 21")
HEADERS = {2446: bytes.fromhex("A1 DE 10 10 1E CB 94 05 D9 34 F7"),
           2426: bytes.fromhex("A1 DE 90 10 1E CB 94 05 DE 81 E2")}


def bits(data):
    return np.unpackbits(np.frombuffer(data, np.uint8))


def packed(data):
    return np.packbits(data).tobytes().hex().upper()


def load(path):
    with tarfile.open(path) as archive:
        def member(suffix):
            item, = [i for i in archive if i.isfile() and i.name.endswith(suffix)]
            return archive.extractfile(item).read()
        meta = json.loads(member(".sigmf-meta"))
        if meta["global"]["core:datatype"] != "ci8":
            raise ValueError("expected signed interleaved ci8")
        raw = np.frombuffer(member(".sigmf-data"), np.int8)
    starts = [c["core:sample_start"] for c in meta["captures"]]
    sizes = np.diff(starts + [raw.size // 2])
    if starts[0] or min(sizes) <= 0 or min(sizes) != max(sizes):
        raise ValueError("expected equal ESP-SDR snapshots")
    centers = {c["core:frequency"] for c in meta["captures"]}
    center, = centers
    return (raw.astype(np.float32).view(np.complex64).reshape(len(starts), -1),
            meta["global"]["core:sample_rate"], center)


def discriminator(iq, rate, center, channel):
    if rate % 4_000_000:
        raise ValueError("rate must be a multiple of 4 MS/s")
    shift = (channel * 1e6 + 100000 - center) / rate
    mix = np.exp(-2j * np.pi * shift * np.arange(iq.shape[1])).astype(np.complex64)
    z = resample_poly(iq * mix, 1, rate // 4_000_000, axis=1)
    # Phase over 0.5 us, in MHz, centered between the two samples.
    freq = np.angle(z[:, 2:] * z[:, :-2].conj()) / np.pi
    return np.pad(freq, ((0, 0), (1, 1)), mode="edge")


def locate(freq, pattern, missing=0):
    n = len(pattern)
    corr = fftconvolve(freq.clip(-.32, .32), pattern[None, ::-1], axes=1)
    scores = corr[:, n - 1 - missing:freq.shape[1]]
    scores /= n + np.minimum(0, np.arange(scores.shape[1]) - missing)
    return scores.argmax(1) - missing, scores.max(1)


def decode(freq, channel):
    pre = np.repeat(2 * bits(SYNC).astype("f") - 1, 4)
    header = bits(HEADERS[channel])
    # Only the first 8 bytes are used for aligning partial frames.
    seed = np.repeat(2 * header[:64].astype("f") - 1, 16)
    seed.reshape(-1, 16)[:, 8:] *= -1
    sync_at, strength = locate(freq, pre)
    partial, score = locate(freq, seed, 44 * 16)
    for i, row in enumerate(freq):
        sync = int(sync_at[i])
        anchored = strength[i] >= .19
        if not anchored and score[i] < .21:
            continue
        start = sync + 256 if anchored else int(partial[i])
        skip = max(0, (-start + 15) // 16)
        end = min(124, (len(row) - start) // 16)
        if end < skip + 8:
            continue
        pairs = row[start + skip * 16:start + end * 16].reshape(-1, 2, 8)
        chips = pairs.mean(axis=2)
        data = (chips[:, 0] > chips[:, 1]).astype(np.uint8)
        bad = np.flatnonzero(chips.prod(axis=1) >= 0) + skip
        observed = np.r_[np.zeros(skip, np.uint8), data]
        errors = int(np.count_nonzero(observed[skip:88] != header[skip:end]))
        record = dict(index=i, payload_us=start / 4, first_bit=skip, end_bit=end,
                      header_errors=errors, manchester_errors=bad.tolist(),
                      bits="".join(map(str, data)))
        if anchored:
            recovered = row[sync:sync + 256].reshape(64, 4).mean(1) > 0
            record["sync"] = packed(recovered)
        if len(data) >= 24:
            mids = np.median(pairs[:, :, 2:6], axis=2)
            hi, lo = np.median(mids.max(1)), np.median(mids.min(1))
            record["center_khz"] = round(channel * 1000 + 100 + float(hi + lo) * 500, 1)
            record["dev_khz"] = round(float(hi - lo) * 500, 1)
        if end == 124:
            record["tail"] = packed(observed[88:])[:9]
            if not skip:
                record["header"] = packed(observed[:88])
        yield record


def check2446(tail):
    mask = int(tail[:2], 16) ^ 15
    checksum = 0xCD7
    for i in range(4):
        if mask & (1 << i):
            checksum ^= 0x142 << i
    if mask in (0, 1, 2, 4, 5, 6, 8, 9, 10) and (
            tail[2:] == f"{0xe3 ^ mask:02X}{0x16 ^ mask:02X}{checksum:03X}"):
        return mask
    return None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", nargs="*", type=Path)
    parser.add_argument("--json", type=Path)
    args = parser.parse_args()
    results = {}
    for path in args.files or sorted(Path(".").glob("*.sigmf")):
        iq, rate, center = load(path)
        for channel in HEADERS:
            if abs(channel * 1e6 + 100000 - center) + 1.5e6 > rate / 2:
                continue
            rows = list(decode(discriminator(iq, rate, center, channel), channel))
            good = [r for r in rows if r["header_errors"] <= 1 and
                    len(r["manchester_errors"]) <= 2]
            counts = Counter(r["tail"] for r in good if "tail" in r)
            if channel == 2446:
                for row in rows:
                    if "tail" in row:
                        row["mask"] = check2446(row["tail"])
            exact = sum(r.get("sync") == SYNC.hex().upper() for r in rows)
            full = sum("sync" in r and "tail" in r for r in good)
            stats = [r for r in good if "dev_khz" in r]
            rf = " ".join(f"{k}={np.median([r[k] for r in stats]):.1f}"
                          for k in ("center_khz", "dev_khz")) if stats else ""
            print(f"{path.stem:19} {channel} sync64={exact:2} full={full:2} "
                  f"tails={dict(counts.most_common())} {rf}")
            results[f"{path.name}/{channel}"] = rows
    if args.json:
        args.json.write_text(json.dumps(results, indent=2), encoding="utf-8")


if __name__ == "__main__":
    main()
