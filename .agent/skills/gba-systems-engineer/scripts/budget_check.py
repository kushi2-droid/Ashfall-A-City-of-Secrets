#!/usr/bin/env python3
"""ASHFALL memory budget checker.

Sums the planned allocations per region and compares them with real GBA capacity.
Edit BUDGET below (sizes in KB, OAM in objects) when the plan changes, or pass a JSON file
with the same shape:  budget_check.py my_budget.json

Exit code 1 if any region is over capacity; zero headroom is reported as a warning.
"""
import json
import sys

BUDGET = {
    "IWRAM": {"capacity": 32, "unit": "KB", "items": {
        "fixed-point physics/camera": 8, "IRQ/stack": 4, "shadow OAM": 1,
        "streaming ring state": 3, "headroom": 16}},
    "EWRAM": {"capacity": 256, "unit": "KB", "items": {
        "active district chunk cache": 96, "NPC/traffic entity pools": 32,
        "dialogue/notebook text buffer": 48, "mission/evidence tables": 32,
        "audio mixer buffer": 48}},
    "VRAM": {"capacity": 96, "unit": "KB", "items": {
        "BG charblocks": 48, "BG screenblocks": 16, "OBJ sprite tiles": 32}},
    "OAM": {"capacity": 128, "unit": "objects", "items": {
        "Arjun (max)": 4, "NPCs": 24, "vehicles": 16, "props/clues": 24,
        "UI cursors/icons": 16, "reserve": 44}},
}

def main():
    budget = BUDGET
    if len(sys.argv) > 1:
        with open(sys.argv[1], encoding="utf-8") as f:
            budget = json.load(f)
    failed = False
    for region, spec in budget.items():
        used = sum(spec["items"].values())
        cap = spec["capacity"]
        free = cap - used
        flag = "OK"
        if used > cap:
            flag, failed = "OVER CAPACITY", True
        elif free == 0 and region != "VRAM":
            flag = "WARN: zero headroom"
        elif free == 0:
            flag = "FULL (hard limit, zero overflow allowed)"
        print("%-6s %4d / %-4d %-8s free %+d  %s" % (region, used, cap, spec["unit"], free, flag))
    if budget.get("EWRAM") and sum(budget["EWRAM"]["items"].values()) >= budget["EWRAM"]["capacity"]:
        print("\nEWRAM has no room for stack, heap or library internals. Shrink a pool before adding features.")
    return 1 if failed else 0

if __name__ == "__main__":
    sys.exit(main())
