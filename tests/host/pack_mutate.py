#!/usr/bin/env python3
"""Mutation suite for the ATM Wall pack validator: every corrupted pack
must be REJECTED (nonzero exit), never crash the validator, never pass.
Usage: pack_mutate.py SEED [TRIALS]  (run from repo root; default 60 trials)"""
import copy, json, random, subprocess, sys, tempfile, os

SRC = "data/atm_malware_wall.json"
VAL = ["python3", "tools/validate_atm_wall_pack.py"]

def run_validator(path):
    r = subprocess.run(VAL + [path], capture_output=True, text=True, timeout=30)
    return r.returncode

def main():
    rng = random.Random(int(sys.argv[1]))
    pack = json.load(open(SRC))
    assert run_validator(SRC) == 0, "baseline pack must validate"
    rejected = crashed = accepted = 0
    trials = int(sys.argv[2]) if len(sys.argv) > 2 else 60
    for i in range(trials):
        m = copy.deepcopy(pack)
        kind = rng.randrange(6)
        fam = rng.choice(m["families"]) if m.get("families") else None
        if kind == 0 and fam is not None:
            fam.pop(rng.choice(list(fam.keys())), None)
        elif kind == 1 and fam is not None:
            fam["first_seen"] = rng.choice(["20xx", "", "abcd", "19999", None, 42])
        elif kind == 2:
            m["families"] = rng.choice([[], {}, "nope", None])
        elif kind == 3 and fam is not None:
            fam["summary"] = rng.choice(["", "x", None, 7])
        elif kind == 4:
            # Only contract keys: popping unvalidated metadata (e.g.
            # "generated") is not a corruption and may pass legitimately.
            m.pop(rng.choice(["pack", "version", "source", "posture", "families"]), None)
        elif kind == 5 and fam is not None:
            fam["tags"] = rng.choice(["notalist", 5, None])
        with tempfile.NamedTemporaryFile("w", suffix=".json", delete=False) as f:
            json.dump(m, f); path = f.name
        try:
            rc = run_validator(path)
            if rc == 0: accepted += 1; print(f"trial {i} kind {kind}: ACCEPTED (bad)")
            elif rc in (1, 2): rejected += 1
            else: crashed += 1; print(f"trial {i} kind {kind}: rc={rc} (crash?)")
        except subprocess.TimeoutExpired:
            crashed += 1; print(f"trial {i} kind {kind}: TIMEOUT")
        finally:
            os.unlink(path)
    print(f"pack_mutate: {rejected} rejected, {accepted} wrongly accepted, {crashed} crashed/timeout of {trials}")
    return 0 if (accepted == 0 and crashed == 0) else 1

if __name__ == "__main__":
    sys.exit(main())
