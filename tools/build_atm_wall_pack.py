#!/usr/bin/env python3
"""Build the sample-level ATM Malware Wall data pack from the public wall.

Maintainer-side tool (part of the Definition Updates pipeline). Run it on a
workstation, never on-device:

    python3 tools/build_atm_wall_pack.py [--out data/atm_wall_samples.json]

It fetches the Global ATM Malware Wall (cybercrime-tracker.net), extracts the
sample records it lists (SHA256, family name, first-seen date), and writes a
JSON pack the firmware build can embed or ship to devices as a definition
update. It downloads *indicators only* — hashes and names. It never has and
never will download a malware sample; there is deliberately no code path here
that touches VirusTotal file download or any sample repository.
"""
import argparse
import json
import re
import sys
import urllib.request

WALL_URL = "https://atm.cybercrime-tracker.net/index.php"
# Wall rows render as: <hash link> Family¦ YYYY-MM-DD¦ in the fetched text;
# the raw HTML carries the same fields in table cells. Match conservatively:
# a 64-hex hash, then the nearest family token and ISO date that follow it.
ROW_RE = re.compile(
    r"([a-f0-9]{64}).{0,200}?([A-Za-z][A-Za-z0-9./-]{1,40}?)\s*[¦|]\s*(\d{4}-\d{2}-\d{2})",
    re.S,
)


def parse_wall(html: str):
    records = []
    for sha256, family, date in ROW_RE.findall(html):
        records.append({"sha256": sha256.lower(), "family": family.strip(), "first_seen": date})
    # The wall lists newest first; keep that order, drop exact dupes.
    seen = set()
    out = []
    for r in records:
        if r["sha256"] in seen:
            continue
        seen.add(r["sha256"])
        out.append(r)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="data/atm_wall_samples.json")
    ap.add_argument("--html-file", help="parse a saved copy of the wall instead of fetching")
    args = ap.parse_args()

    if args.html_file:
        html = open(args.html_file, encoding="utf-8", errors="replace").read()
    else:
        req = urllib.request.Request(WALL_URL, headers={"User-Agent": "ctf-defpack-builder"})
        html = urllib.request.urlopen(req, timeout=30).read().decode("utf-8", "replace")

    records = parse_wall(html)
    if not records:
        print("ERROR: no sample records parsed — wall layout may have changed.", file=sys.stderr)
        return 1
    pack = {
        "pack": "atm-malware-wall-samples",
        "version": 1,
        "source": WALL_URL,
        "records": records,
        "count": len(records),
    }
    with open(args.out, "w", encoding="utf-8") as fh:
        json.dump(pack, fh, indent=1)
    print(f"wrote {args.out}: {len(records)} sample indicators")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
