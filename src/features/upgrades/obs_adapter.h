// Lane 6 -> Lane 1B bridge: fold-in producers onto the REAL structured
// observation record (src/features/platform/observation_record.h, Lane 1B,
// built off lane/platform-logging). The local ObsRecord stub in upgrades.h
// stays for the on-device ring summaries; everything destined for the
// SD-tier learning corpora goes through here so it lands in Lane 1B's
// typed shape: typed RSSI/channel/peer/score, unknowns kept verbatim,
// inferred linkages carried as inferences WITH confidence (never facts),
// per-corpus retention caps enforced by Lane 1B's ObservationStore.
// Cardless = not-logging for the full tier — ObservationStore reports
// that honestly; this adapter adds no path around it.
#pragma once
#include "features/platform/observation_record.h"
#include "features/upgrades/upgrades.h"

namespace upgrades {

// (1) M93 unknown fingerprint (BLE or sub-GHz) -> kKarrUnknown corpus.
// classification stays EMPTY (unknown sighting), unknown_class carries
// the channel verbatim; the capture is kept, never dropped.
ctf::ObservationRecord obs_from_karr_unknown(const KarrUnknown& u);

// (2) M17 one sighting of an identity series -> kM17Series corpus.
ctf::ObservationRecord obs_from_series_point(const IdentitySeries& s,
                                               const Sighting& p);
// Lane 6 InferredLink -> Lane 1B ObservationLink via make_inferred_link:
// confidence is milli-scaled and MUST stay < 1000 (an inference can
// never be represented as a fact link). Returns false when the Lane 6
// link is not flagged as an inference or confidence is out of range.
bool obs_link_from_inferred(const InferredLink& l, uint64_t other_seq,
                            const char* series_id, ctf::ObservationLink& out);

// (4) M442 one sighting of a tower series -> kCellularTower corpus
// (scanner side; Lane 4's M625 detection side consumes the same series).
ctf::ObservationRecord obs_from_tower_point(const TowerSeries& t,
                                            const Sighting& p);

// (5) M44 GPS C/N0 per-satellite history summary -> kGeneric corpus.
// score_milli carries mean C/N0 scaled x10 (dB-Hz, clamped to 1000);
// classification flags a collapse event when the drop indicator fires.
ctf::ObservationRecord obs_from_cn0(const Cn0History& h, uint8_t sv,
                                    uint32_t ts_s);

// (3) M107 Blind Spot outcome -> kFlockTrend corpus. Only a CONFIRMED
// state (>=2 hits in window, see blindspot_update) is written with
// outcome kConfirmed; a single hit stays kUnlabelled.
ctf::ObservationRecord obs_from_blindspot(BlindSpot state, int32_t rssi,
                                          uint32_t ts_s);

}  // namespace upgrades
