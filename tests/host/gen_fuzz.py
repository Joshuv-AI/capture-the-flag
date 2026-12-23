#!/usr/bin/env python3
"""Generate mutated ONVIF-ish documents for the census parser fuzz lane.
Usage: gen_fuzz.py SEED COUNT OUTDIR"""
import random, sys, os

BASE = ("<d:ProbeMatches><d:ProbeMatch>"
        "<wsa:XAddrs>http://192.168.1.64/onvif/device_service</wsa:XAddrs>"
        "<d:Scopes>onvif://www.onvif.org/name/My%20Cam "
        "onvif://www.onvif.org/hardware/IPC-HDW "
        "onvif://www.onvif.org/location/porch</d:Scopes>"
        "</d:ProbeMatch></d:ProbeMatches>")
TOKENS = ["<", ">", "/", ":", '"', "'", "=", "%20", "%", "<d:XAddrs>", "</d:XAddrs>",
          "onvif://www.onvif.org/name/", "\x00", "A" * 500, "http://", " ", "\n",
          "<d:Scopes>", "</d:Scopes>", "]]>", "<?xml", "--", "&#x41;"]

def mutate(rng, s):
    ops = rng.randint(1, 6)
    for _ in range(ops):
        kind = rng.randrange(4)
        if kind == 0 and s:  # delete a span
            a = rng.randrange(len(s)); b = min(len(s), a + rng.randint(1, 60))
            s = s[:a] + s[b:]
        elif kind == 1:  # insert a token
            a = rng.randrange(len(s) + 1)
            s = s[:a] + rng.choice(TOKENS) + s[a:]
        elif kind == 2 and s:  # duplicate a span
            a = rng.randrange(len(s)); b = min(len(s), a + rng.randint(1, 40))
            s = s[:a] + s[a:b] + s[a:]
        elif kind == 3 and s:  # flip bytes
            s = list(s)
            for _ in range(rng.randint(1, 8)):
                s[rng.randrange(len(s))] = chr(rng.randrange(256))
            s = "".join(s)
    return s

def main():
    seed, count, outdir = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
    os.makedirs(outdir, exist_ok=True)
    rng = random.Random(seed)
    for i in range(count):
        doc = mutate(rng, BASE)
        with open(os.path.join(outdir, f"case-{i:04d}.xml"), "wb") as f:
            f.write(doc.encode("utf-8", "surrogateescape"))
    print(f"generated {count} cases seed={seed}")

if __name__ == "__main__":
    main()
