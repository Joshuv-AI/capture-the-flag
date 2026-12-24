// Lane 6 -> Lane 1B observation-record bridge. See obs_adapter.h.
#include "features/upgrades/obs_adapter.h"

#include <cstdio>

namespace upgrades {

ctf::ObservationRecord obs_from_karr_unknown(const KarrUnknown& u) {
  ctf::ObservationRecord r;
  r.ts = u.ts_s;
  r.corpus = ctf::ObsCorpus::kKarrUnknown;
  r.source_feature = "M93";
  r.peer_id = u.peer_id;
  r.unknown_class = u.channel;  // "ble" | "subghz", verbatim; classification stays empty
  r.outcome = ctf::ObsOutcome::kUnlabelled;
  return r;
}

ctf::ObservationRecord obs_from_series_point(const IdentitySeries& s,
                                             const Sighting& p) {
  ctf::ObservationRecord r;
  r.ts = p.ts_s;
  r.corpus = ctf::ObsCorpus::kM17Series;
  r.source_feature = "M17";
  r.peer_id = s.peer_id;
  r.has_rssi = true;
  r.rssi_dbm = static_cast<int16_t>(p.rssi);
  return r;
}

bool obs_link_from_inferred(const InferredLink& l, uint64_t other_seq,
                            const char* series_id, ctf::ObservationLink& out) {
  if (!l.is_inference) return false;  // only inferences cross this bridge
  long milli = static_cast<long>(l.confidence * 1000.0f + 0.5f);
  if (milli < 0) milli = 0;
  if (milli > 999) milli = 999;  // an inference NEVER reaches fact confidence
  return ctf::make_inferred_link(other_seq, series_id ? series_id : "",
                                 static_cast<uint16_t>(milli),
                                 "lane6 series co-occurrence inference", out);
}

ctf::ObservationRecord obs_from_tower_point(const TowerSeries& t,
                                            const Sighting& p) {
  ctf::ObservationRecord r;
  r.ts = p.ts_s;
  r.corpus = ctf::ObsCorpus::kCellularTower;
  r.source_feature = "M442";
  char id[24];
  std::snprintf(id, sizeof(id), "%ld", t.cell_id);
  r.peer_id = id;
  r.has_rssi = true;
  r.rssi_dbm = static_cast<int16_t>(p.rssi);
  if (t.pci >= 0 && t.pci <= 65535) {
    r.has_channel = true;
    r.channel = static_cast<uint16_t>(t.pci);
  }
  return r;
}

ctf::ObservationRecord obs_from_cn0(const Cn0History& h, uint8_t sv,
                                    uint32_t ts_s) {
  ctf::ObservationRecord r;
  r.ts = ts_s;
  r.corpus = ctf::ObsCorpus::kGeneric;
  r.source_feature = "M44";
  char id[16];
  std::snprintf(id, sizeof(id), "sv:%u", static_cast<unsigned>(sv));
  r.peer_id = id;
  int mean = cn0_mean(h, sv);
  if (mean >= 0) {
    r.has_score = true;
    long m = static_cast<long>(mean) * 10;
    r.score_milli = static_cast<uint16_t>(m > 1000 ? 1000 : m);
  }
  r.classification = cn0_collapse(h, sv) ? "cn0_collapse" : "cn0_sample";
  return r;
}

ctf::ObservationRecord obs_from_blindspot(BlindSpot state, int32_t rssi,
                                          uint32_t ts_s) {
  ctf::ObservationRecord r;
  r.ts = ts_s;
  r.corpus = ctf::ObsCorpus::kFlockTrend;
  r.source_feature = "M107";
  bool confirmed = state == BlindSpot::PoliceDetected;
  r.label = confirmed ? "POLICE DETECTED" : "ALL CLEAR";
  r.outcome = confirmed ? ctf::ObsOutcome::kConfirmed
                        : ctf::ObsOutcome::kUnlabelled;
  if (rssi != -999) {
    r.has_rssi = true;
    r.rssi_dbm = static_cast<int16_t>(rssi);
  }
  return r;
}

}  // namespace upgrades
