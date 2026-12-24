#pragma once
// FA-1 — KARR verdict DB as a definition pack (brief FA-1, Dec 24 2026).
// pack_type "verdict", pack_id "karr-verdicts", payload karr_verdicts.json
// riding the UNMODIFIED CTFPACK1 container (tools_files.h: magic|name|
// version|bodylen|body|Ed25519 sig). Verification REUSES ctf::pack_verify
// via the same bind-a-verifier seam as sentry_packs: UNBOUND VERIFIER
// LOADS NOTHING. Apply is atomic: the new payload is fully parsed and
// validated into a staging store first; only then does it become current
// and the old current becomes the retained-previous rollback target.
// A failed/rejected apply leaves current untouched (old or new, never mix).
// Intake (named round trip): M93 capture -> Corpus Export -> reviewed
// signed verdict pack -> this apply path -> KARR. This module is the PIPE;
// verdict DATA/coverage remain the KARR research program's.
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
namespace ctf { namespace dash {
constexpr const char *kVerdictPackType = "verdict";
constexpr const char *kVerdictPackId = "karr-verdicts";
constexpr const char *kVerdictPayloadFile = "karr_verdicts.json";
using PackVerifyFn = bool (*)(const uint8_t *pack, std::size_t len, const uint8_t signer_pub[32]);
void verdict_packs_bind_verifier(PackVerifyFn fn, const uint8_t signer_pub[32]);
// Ready adapter over ctf::pack_verify (the M57 verifier itself) — the
// one-line binding device glue uses, same as sentry_packs' adapter.
bool verdict_pack_verify_adapter(const uint8_t *pack, std::size_t len, const uint8_t signer_pub[32]);
struct KarrVerdictRecord {
  std::string fingerprint_id;   // brief: fingerprint_id; data file: "id"
  std::string channel;          // "ble" | "subghz" (data: detection_channel, normalised: ble/subghz kept, others kept verbatim in raw)
  std::string fingerprint_json; // raw JSON object of the fingerprint field
  std::string verdict;          // brief: verdict string; data: verdict.category
  std::string confidence;       // brief: confidence; data: fingerprint.confidence
  bool has_prevalence = false; double prevalence_weight = 0; // data: prevalence_rank
  std::vector<std::string> source_refs; // fingerprint.sources + verdict.sources
  std::string raw_json;         // whole record, verbatim
};
struct KarrVerdictDb {
  uint32_t version = 0; bool loaded = false;
  std::vector<KarrVerdictRecord> records;
  const KarrVerdictRecord *find(const std::string &fingerprint_id) const;
};
// Parse a karr_verdicts.json payload (brief schema OR the research
// program's data-file shape). False = malformed; nothing is applied.
bool karr_verdicts_parse(const std::string &payload, std::vector<KarrVerdictRecord> &out, std::string &why);
// Build a CTFPACK1 verdict pack (host/research tooling + tests): body is
// the payload verbatim; signed with ed25519_sign over everything before sig.
bool verdict_pack_build(const std::string &payload, uint32_t version, const uint8_t seed[32], std::vector<uint8_t> &out);
enum class VerdictApplyResult : uint8_t { kApplied=0, kRejectMalformed, kRejectUnverified, kRejectWrongPack, kRejectBadPayload };
const char *verdict_apply_result_name(VerdictApplyResult r);
class VerdictPackStore {
 public:
  VerdictApplyResult apply(const uint8_t *pack, std::size_t len, std::string &why);
  bool rollback(std::string &why); // restore retained previous; false if none
  const KarrVerdictDb &current() const { return cur_; }
  const KarrVerdictDb &previous() const { return prev_; }
  bool has_previous() const { return prev_.loaded; }
  void clear() { cur_ = KarrVerdictDb{}; prev_ = KarrVerdictDb{}; }
 private:
  KarrVerdictDb cur_, prev_;
};
VerdictPackStore &verdict_pack_store();
}} // namespace ctf::dash
