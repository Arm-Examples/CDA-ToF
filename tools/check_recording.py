"""Validate a hardware SDS capture; no third-party Python dependencies."""
import argparse
import collections
import json
import struct
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument("capture", type=Path)
args = parser.parse_args()
data = args.capture.read_bytes()
ticks, distances, statuses = [], [], collections.Counter()
offset = 0
while offset < len(data):
    assert offset + 8 <= len(data), "Truncated SDS header"
    tick, size = struct.unpack_from("<II", data, offset)
    offset += 8
    assert size == 192, f"Unexpected payload length {size}"
    assert offset + size <= len(data), "Truncated SDS payload"
    d = struct.unpack_from("<64h", data, offset)
    s = struct.unpack_from("<64B", data, offset + 128)
    ticks.append(tick)
    distances.extend(d)
    statuses.update(s)
    offset += size
assert len(ticks) >= 2, "Need at least two frames"
deltas = [((b-a) & 0xffffffff) for a, b in zip(ticks, ticks[1:])]
assert all(0 < d < 0x80000000 for d in deltas), "Nonmonotonic frame times"
duration = sum(deltas) / 1000
print(json.dumps({
    "file": str(args.capture), "records": len(ticks), "payload_bytes": 192,
    "distance_shape": [8, 8], "status_shape": [8, 8],
    "duration_seconds": duration, "mean_fps": (len(ticks)-1)/duration,
    "interval_ms_min": min(deltas), "interval_ms_max": max(deltas),
    "distance_mm_min": min(distances), "distance_mm_max": max(distances),
    "status_counts": dict(statuses), "first_frame_distances_mm": list(struct.unpack_from("<64h", data, 8)),
    "validation": "passed"
}, indent=2))
