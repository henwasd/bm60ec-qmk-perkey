#!/usr/bin/env python3
"""Patch upstream QMK kprepublic/bm60hsrgb_ec/rev1/keyboard.json for VIA + per-key RGB."""
import json
import re
import sys
from pathlib import Path


def main() -> int:
    if len(sys.argv) != 2:
        print(f"Usage: {sys.argv[0]} <path/to/rev1/keyboard.json>", file=sys.stderr)
        return 2

    path = Path(sys.argv[1])
    raw = path.read_text(encoding="utf-8")

    # Upstream bug: missing comma between rgb_matrix.layout array and "max_brightness".
    fixed = re.sub(r"(\])\s*(\"max_brightness\")", r"\1,\n        \2", raw)

    data = json.loads(fixed)
    data.setdefault("rgb_matrix", {})["animations"] = {}
    data.setdefault("features", {})["mousekey"] = False

    # Validate expected hardware layout.
    led_count = len(data["rgb_matrix"]["layout"])
    if led_count != 69:
        print(f"Expected 69 LEDs in rev1/keyboard.json, found {led_count}", file=sys.stderr)
        return 1

    path.write_text(json.dumps(data, indent=4) + "\n", encoding="utf-8")
    print(f"Patched {path}: fixed JSON syntax, cleared animations (Solid Color only), disabled mousekey, {led_count} LEDs verified.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
