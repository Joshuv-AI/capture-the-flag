// Lane 6 -> Lane 1B bridge host sim-exercise. Build (needs Lane 1B's
// observation_record + Lane 1's log_store overlaid under src/features/
// platform/ until those branches merge — see BUILD-LOG Lane 6R entry):
//   g++ -std=gnu++17 -I src -I <overlay> tests/host/obs_adapter_tests.cpp
//     src/features/upgrades/upgrades.cpp src/features/upgrades/obs_adapter.cpp
//     <overlay>/features/platform/observation_record.cpp
//     <overlay>/features/platform/log_store.cpp
//     src/features/tools/tools_storage.cpp src/features/tools/tools_gps.cpp
//     src/features/tools/ctf_crypto.cpp -o /tmp/obs_adapter_tests
#include "features/upgrades/obs_adapter.h"
#include "features/tools/tools_storage.h"
#include <cstdio>
#include <cstring>
using namespace upgrades;
static int fails = 0, checks = 0;
#define CK(x) do { checks++; if (!(x)) { fails++; std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x); } } while (0)

int main() {
  // (1) M93 unknown fingerprint -> kKarrUnknown, unknown KEPT, never classified
  { KarrUnknown u{}; std::strcpy(u.channel, "subghz"); std::strcpy(u.peer_id, "rke:9f3");
    u.ts_s = 5000;
    auto r = obs_from_karr_unknown(u);
    CK(r.corpus == ctf::ObsCorpus::kKarrUnknown);
    CK(r.source_feature == "M93");
    CK(r.is_unknown() && r.unknown_class == "subghz");
    CK(r.peer_id == "rke:9f3" && r.ts == 5000); }

  // (2) M17 series point -> kM17Series with typed RSSI; retention caps agree
  { IdentitySeries s{}; std::strcpy(s.peer_id, "peer-A");
    Sighting p{7000, -61};
    auto r = obs_from_series_point(s, p);
    CK(r.corpus == ctf::ObsCorpus::kM17Series && r.has_rssi && r.rssi_dbm == -61);
    CK(kSeriesRetentionS == ctf::retention_policy_for(ctf::ObsCorpus::kM17Series).max_age_sec); }

  // (2b) Inferred linkage crosses as inference WITH confidence, never a fact
  { IdentitySeries a{}; std::strcpy(a.peer_id, "peer-A");
    IdentitySeries b{}; std::strcpy(b.peer_id, "peer-B");
    InferredLink l = series_infer_link(a, b);
    CK(l.is_inference);
    ctf::ObservationLink out;
    CK(obs_link_from_inferred(l, 42, "m17:peer-A", out));
    CK(out.inferred() && out.confidence_milli <= 999);
    InferredLink not_inf = l; not_inf.is_inference = false;
    ctf::ObservationLink out2;
    CK(!obs_link_from_inferred(not_inf, 42, "m17:peer-A", out2)); }

  // (4) M442 tower point -> kCellularTower, peer = cell_id, channel = PCI
  { TowerSeries t{}; t.cell_id = 123456; t.pci = 321;
    Sighting p{9000, -88};
    auto r = obs_from_tower_point(t, p);
    CK(r.corpus == ctf::ObsCorpus::kCellularTower && r.source_feature == "M442");
    CK(r.peer_id == "123456" && r.has_channel && r.channel == 321);
    CK(r.has_rssi && r.rssi_dbm == -88); }

  // (5) M44 C/N0 -> score carries mean, collapse flagged in classification
  { Cn0History h{}; cn0_add(h, 7, 40, 100); cn0_add(h, 7, 42, 200);
    auto ok = obs_from_cn0(h, 7, 300);
    CK(ok.source_feature == "M44" && ok.has_score && ok.score_milli == 410);
    CK(ok.classification == "cn0_sample");
    cn0_add(h, 7, 20, 400);  // >=10 dB-Hz below mean
    auto drop = obs_from_cn0(h, 7, 500);
    CK(drop.classification == "cn0_collapse"); }

  // (3) M107: only the CONFIRMED state is an outcome; single hit unlabelled
  { auto conf = obs_from_blindspot(BlindSpot::PoliceDetected, -70, 1000);
    CK(conf.corpus == ctf::ObsCorpus::kFlockTrend && conf.outcome == ctf::ObsOutcome::kConfirmed);
    auto clear = obs_from_blindspot(BlindSpot::AllClear, -999, 1000);
    CK(clear.outcome == ctf::ObsOutcome::kUnlabelled && !clear.has_rssi); }

  // End-to-end through Lane 1B's store: SD present records full; cardless
  // is honestly NOT logging the full tier (summary only + honesty note).
  { ctf::Storage& mem = ctf::tools_storage();
    KarrUnknown u{}; std::strcpy(u.channel, "ble"); std::strcpy(u.peer_id, "ble:zz");
    u.ts_s = 6000;
    auto rec = obs_from_karr_unknown(u);
    ctf::storage_memory_set_present(true);
    ctf::ObservationStore store(mem);
    auto w = store.append(rec);
    CK(w.recorded && store.records().size() == 1 && store.records()[0].is_unknown());
    ctf::storage_memory_set_present(false);
    ctf::ObservationStore cardless(mem);
    auto w2 = cardless.append(rec);
    CK(!w2.recorded && w2.summary_recorded && !w2.honesty_note.empty()); }

  std::printf("obs_adapter_tests: %d checks, %d failures\n", checks, fails);
  return fails ? 1 : 0;
}
