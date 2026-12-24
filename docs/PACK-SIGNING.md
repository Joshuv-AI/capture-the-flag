# Pack Signing — Runbook (G2, SPEC-LOCKED DC-2)

This runbook is written from SPEC-LOCKED DC-2 (Decisions Closeout,
Dec 24, 2026) and is verbatim in substance. It governs how definition
packs (M57/M58 — OUI/signature data, KARR verdicts per the G1
one-pipe rule, ATM Malware Wall data, and every other pack that
rides the same pipe) are contributed, reviewed, signed, verified,
and published. There is no second distribution mechanism, no second
signing key, and no second pack format.

## 1. Signing authority — the ONE pack key

- The project maintainers hold the **ONE pack-signing key**: a single
  Ed25519 keypair for definition packs — the same key family and
  verifier the device already trusts for packs (G1's one-pipe rule).
  No second key, no per-pack-type key.
- The **public key is the bound verifier key in firmware**. The
  unbound-verifier rule stands: **unbound = nothing loads** — a
  device (or the host verifier) with no bound maintainer public key
  loads no pack at all.
- The **private key lives offline with the maintainers — never in
  the repo, never on the device, never in CI.** `tools/pack_sign`
  enforces this mechanically: it refuses to run if the private-key
  path resolves inside the repo tree.
- Key material format for the host tools: the private key is the
  32-byte Ed25519 seed, stored offline as 32 raw bytes or 64 hex
  characters in a file outside the repo. The corresponding public
  key is derived from the seed; `pack_sign` prints it (`signer_pub`)
  on every run so a maintainer can confirm the key in use. The
  signer id recorded in pack manifests defaults to the key
  fingerprint — the first 16 hex characters of SHA-256(public key),
  the repo's identity convention.

## 2. Submission path — the only intake

- A community contribution is a **Corpus Export bundle attached to a
  GitHub issue or PR against the project repo**, proposing pack
  lines (pattern/hash, counts, context — the corpus-export contents
  rule already forbids coordinates and personal data).
- **There is no other intake:** no email packs, no device-to-device
  pack transfer, no unsigned side-load.

## 3. Review — the 4 steps, before any signing

A maintainer performs every step, in order, before a submission is
signed. A submission that fails any step is **returned with the
failing step named**; it is **never partially merged silently**.

1. **Schema** — schema/parse validation of every proposed line
   against the pack format.
2. **Provenance** — each line traces to a corpus export or a named
   code-level source. The Confidence Rule applies to pack data
   exactly as to features: **no docs-only signature lines**.
3. **Privacy** — no raw identifiers beyond the fingerprint hashes
   the format already carries, no coordinates.
4. **Dedupe** — dedupe against the current pack.

## 4. Signing and verification — the tools

Device-side code does not change: the device already verifies and
refuses unbound/unverified packs (`ctf::pack_verify` over the
`CTFPACK1` container in `src/features/tools/tools_files.*`). This
adoption builds the host tooling only, reusing the repo's Ed25519
core (`src/features/tools/ctf_crypto.*`) — no new crypto.

### The container (unchanged device format)

```
magic "CTFPACK1" (8) | name (NUL-terminated, <=32) |
version u32 LE | body length u32 LE | body | Ed25519 sig (64)
```

The signature covers everything before it, exactly as the device
checks it. The body emitted by `pack_sign` begins with the pack
manifest — a `CTFMAN1` header inside the signed region carrying the
pack name, the monotonic version, the signer id, the release-notes
line, the payload byte count, and the payload's SHA-256 — followed
by a blank line and the reviewed payload verbatim.

### Sign (maintainer, offline key)

```
tools/pack_sign --payload REVIEWED_PAYLOAD --name PACK_NAME \
    --version N --notes "release-notes line" \
    --key /offline/path/to/pack-seed --out PACK_NAME-vN.ctfpack \
    [--signer ID] [--state STATEFILE]
```

- `--version` is the pack's **monotonic per-pack-name version**:
  it must be higher than every previously published version of that
  pack. With `--state`, the tool refuses a non-monotonic version at
  signing time too.
- `--notes` is a single line (<=512 chars).
- The tool refuses an all-zero key and any key path inside the repo
  tree.

### Verify (host mirror of the device check — must pass before publish)

```
tools/pack_verify --pack PACK_NAME-vN.ctfpack \
    --pubkey-hex MAINTAINER_PUBLIC_KEY_HEX \
    [--state STATEFILE] [--extract-payload OUT]
```

(or `--pubkey FILE` with the public key as 32 raw bytes / 64 hex.)

Checks, in order: a bound, non-zero maintainer public key (unbound
= nothing loads, exit before the pack is even read); the container
parses as `CTFPACK1`; the Ed25519 signature verifies under the
bound key using the device's own `ctf::pack_verify`; any `CTFMAN1`
manifest agrees with the outer header, its payload hash matches,
and a fingerprint-form signer id matches the bound key; and, with
`--state`, **monotonic version enforcement** — a version less than
or equal to the last verified version recorded for that pack name
is rejected. The state file is updated **only** on a successful
verification, and payload extraction happens only after every check
passes.

**A signed pack must pass `pack_verify` before it is published.**

## 5. Versioning and supersession

- Pack versions are **monotonic per pack name**: a device never
  loads a pack whose version is <= the installed one.
- A bad pack is superseded by a **higher-version corrected pack** —
  there is no rollback-to-unsigned state.
- The **last verified pack keeps running** until a newer verified
  pack replaces it (the G1 rule).

## 6. Tests

`tests/host/run_pack_signing_tests.sh` builds both tools from the
repo sources and covers the four DC-2 test additions:

1. sign -> verify round-trip (including byte-identical payload
   extraction);
2. tampered-payload rejection;
3. non-monotonic version rejection (equal and lower versions
   rejected, higher accepted, tracked per pack name);
4. unbound-verifier loads nothing (no key bound, and an all-zero
   key, both reject and extract nothing);

plus wrong-key rejection and the private-key-inside-the-repo
refusal.
