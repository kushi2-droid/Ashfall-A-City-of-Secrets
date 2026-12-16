#!/usr/bin/env python3
"""Estimate the ROM cost of the ASHFALL cue sheet.

PCM cues cost seconds x rate bytes (8-bit mono). Tracker cues are estimated at a flat
sample+pattern allowance because they depend on the instruments you choose.
Usage: audio_budget.py [rate=13379] [tracker_kb_each=40]
Exit code 1 if the PCM total plus tracker allowance exceeds the 1.5 MB soundtrack budget.
"""
import json
import os
import sys

BUDGET = int(1.5 * 1024 * 1024)

def main():
    rate = int(sys.argv[1]) if len(sys.argv) > 1 else 13379
    trk_kb = int(sys.argv[2]) if len(sys.argv) > 2 else 40
    here = os.path.dirname(os.path.abspath(__file__))
    with open(os.path.join(here, "cues.json"), encoding="utf-8") as f:
        cues = json.load(f)["cues"]
    pcm = trk = 0
    print("%-26s %-8s %5s %10s" % ("cue", "format", "sec", "bytes"))
    for c in cues:
        if c["rom_format"] == "pcm":
            b = c["rom_seconds"] * rate
            pcm += b
        elif c["rom_seconds"] > 0:
            b = trk_kb * 1024
            trk += b
        else:
            b = 0
        print("%-26s %-8s %5d %10d" % (c["id"], c["rom_format"], c["rom_seconds"], b))
    total = pcm + trk
    print("\nPCM %d + tracker %d = %d bytes (%.2f MB) of %d (%.2f MB), rate %d Hz" %
          (pcm, trk, total, total / 1048576.0, BUDGET, BUDGET / 1048576.0, rate))
    allpcm = sum(c["rom_seconds"] * rate for c in cues if c["rom_seconds"] > 0)
    print("If every cue were PCM it would be %.2f MB; that is why only the 4 core stems ship as PCM." % (allpcm / 1048576.0))
    ok = total <= BUDGET
    print("RESULT:", "within budget" if ok else "OVER BUDGET")
    return 0 if ok else 1

if __name__ == "__main__":
    sys.exit(main())
