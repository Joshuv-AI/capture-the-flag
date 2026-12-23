#!/usr/bin/env python3
"""Consistency inventory: every app tile named in ui.cpp should have a
design screen or a feature doc, and every screen file should be a tile
or a documented next-screen. Informational: prints the table and any
tile with NO backing doc/screen. Exit 1 only if a tile lacks both."""
import os, re, sys

ui = open("src/app/ui.cpp").read()
tiles = sorted(set(re.findall(r'make_tile\([^,]+,\s*"([^"]+)"', ui)))
screens = " ".join(os.listdir("docs/screens")) if os.path.isdir("docs/screens") else ""
docs = " ".join(os.listdir("docs")) if os.path.isdir("docs") else ""
contents = ""
if os.path.isdir("docs"):
    for fn in os.listdir("docs"):
        if fn.endswith(".md"):
            contents += open(os.path.join("docs", fn), encoding="utf-8", errors="ignore").read()
hay = (screens + " " + docs + " " + contents).lower().replace("-", " ").replace("_", " ")
missing = []
for t in tiles:
    key = t.lower().replace("-", " ").split("(")[0].strip()
    words = [w for w in key.split() if len(w) > 2]
    if not any(w in hay for w in words):
        missing.append(t)
print("tiles in ui.cpp:", ", ".join(tiles) if tiles else "(none parsed)")
for m in missing:
    print("NO DOC/SCREEN MATCH:", m)
print("ui_inventory:", "OK" if not missing else f"{len(missing)} unmatched")
sys.exit(1 if missing else 0)
