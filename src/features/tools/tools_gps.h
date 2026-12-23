#pragma once

// GPS & Maps basics (Tools T6) — Lane 4.
// Winner: ESP32Marauder GPS Data (M173, MIT), whose flow-steps are
// the NMEA stream (M174), GPS POIs (M175), and wardrive geofences
// (M176). This is the data layer: a checksum-validating NMEA parser
// (GGA/RMC), POI storage with haversine distances, and circular
// geofences with enter/exit edge detection. Offline map cache
// (M570) tile math lives here too (slippy-map tile indices); tile
// storage/rendering is a screen concern and is not built yet.
// Original implementation of the documented behavior (upstream
// sources are not vendored in this repo — see PROVENANCE).

#include <cstdint>
#include <string>
#include <vector>

namespace ctf {

struct GpsFix {
    bool valid = false;
    double lat = 0, lon = 0;
    double alt_m = 0;
    double speed_knots = 0;
    double course_deg = 0;
    int satellites = 0;
    uint32_t utc_hhmmss = 0;  // raw HHMMSS from the sentence
};

// Parse one NMEA sentence ($--GGA / $--RMC, any talker). The XOR
// checksum is verified; a bad checksum is a hard reject.
bool nmea_parse(const std::string &sentence, GpsFix &out);

// Stateful stream parser: feed bytes, get completed fixes.
struct NmeaStream {
    std::string partial;
    // Returns true when a complete valid fix was parsed into out.
    bool feed(const std::string &chunk, GpsFix &out);
};

// ---- POIs (M175) ----
struct Poi {
    std::string name;
    double lat = 0, lon = 0;
};
double haversine_m(double lat1, double lon1, double lat2, double lon2);
// Index of the nearest POI, or -1 when the list is empty.
int poi_nearest(const std::vector<Poi> &pois, double lat, double lon,
                double *dist_m_out = nullptr);

// ---- Geofences (M176) ----
struct Geofence {
    std::string name;
    double lat = 0, lon = 0;
    double radius_m = 0;
};
bool geofence_inside(const Geofence &g, double lat, double lon);
// Edge detector: feed positions, get "enter:<name>"/"exit:<name>"
// events (empty string = no event). One fence per tracker.
struct GeofenceTracker {
    Geofence fence;
    bool was_inside = false;
    bool primed = false;
    std::string update(double lat, double lon);
};

// ---- Offline map cache (M570) tile math ----
struct MapTile { uint32_t x = 0, y = 0; uint8_t zoom = 0; };
MapTile map_tile_for(double lat, double lon, uint8_t zoom);

} // namespace ctf
