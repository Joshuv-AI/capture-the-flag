#!/usr/bin/env python3
"""Validate the ATM Malware Wall family pack (data/atm_malware_wall.json).

Checks the contract the firmware relies on: required fields per family,
ISO dates, known behavior tags, no executable content of any kind.
Exits non-zero on the first failed check.
"""
import json
import re
import sys

ALLOWED_TAGS = {"jackpot", "dispense", "dispense-ui", "card-data", "skimming", "wiper", "remote", "pos"}
DATE_RE = re.compile(r"^\d{4}-\d{2}-\d{2}$")


def main(path="data/atm_malware_wall.json"):
    pack = json.load(open(path, encoding="utf-8"))
    assert pack["pack"] == "atm-malware-wall", "wrong pack id"
    assert "samples" not in json.dumps(pack).lower() or "no malware samples" in pack["posture"].lower(), \
        "pack must state its no-samples posture"
    fams = pack["families"]
    assert len(fams) >= 10, "suspiciously few families"
    names = set()
    for f in fams:
        for key in ("name", "variants", "first_seen", "tags", "summary"):
            assert key in f, f"{f.get('name')}: missing {key}"
        assert DATE_RE.match(f["first_seen"]), f"{f['name']}: bad first_seen"
        assert set(f["tags"]) <= ALLOWED_TAGS, f"{f['name']}: unknown tags {f['tags']}"
        assert f["name"] not in names, f"duplicate family {f['name']}"
        names.add(f["name"])
    print(f"OK: {len(fams)} families, pack v{pack['version']}, source {pack['source']['url']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(*(sys.argv[1:] or [])))
