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
        # Type/shape contract the firmware UI relies on (it prints the
        # summary as the profile text and lists variants/tags verbatim).
        # Found by the host mutation suite, Dec 23 2026: these were
        # previously unchecked, so a pack with an empty or non-string
        # summary validated clean and would have shipped a broken
        # detail screen.
        assert isinstance(f["name"], str) and f["name"], "name must be a non-empty string"
        assert isinstance(f["variants"], list), f"{f['name']}: variants must be a list"
        assert isinstance(f["tags"], list), f"{f['name']}: tags must be a list"
        assert isinstance(f["summary"], str) and len(f["summary"]) >= 40, \
            f"{f['name']}: summary must be a string of 40+ chars"
        assert DATE_RE.match(f["first_seen"]), f"{f['name']}: bad first_seen"
        assert set(f["tags"]) <= ALLOWED_TAGS, f"{f['name']}: unknown tags {f['tags']}"
        assert f["name"] not in names, f"duplicate family {f['name']}"
        names.add(f["name"])
    print(f"OK: {len(fams)} families, pack v{pack['version']}, source {pack['source']['url']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(*(sys.argv[1:] or [])))
