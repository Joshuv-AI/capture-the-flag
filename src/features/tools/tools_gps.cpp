#include "tools_gps.h"

#include <cmath>
#include <cstdlib>

namespace ctf {
namespace {
constexpr double kPi = 3.14159265358979323846;

std::vector<std::string> split(const std::string &s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == sep) { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}

// "ddmm.mmmm" + hemisphere -> decimal degrees.
double nmea_coord(const std::string &v, const std::string &hemi, bool is_lat) {
    if (v.empty()) return 0;
    const double raw = std::strtod(v.c_str(), nullptr);
    const double deg = int(raw / 100);
    const double min = raw - deg * 100;
    double out = deg + min / 60.0;
    if ((!hemi.empty() && (hemi[0] == 'S' || hemi[0] == 'W'))) out = -out;
    (void)is_lat;
    return out;
}
} // namespace

bool nmea_parse(const std::string &sentence, GpsFix &out) {
    if (sentence.size() < 10 || sentence[0] != '$') return false;
    const auto star = sentence.find('*');
    if (star == std::string::npos || star + 3 > sentence.size()) return false;
    uint8_t xorsum = 0;
    for (std::size_t i = 1; i < star; ++i) xorsum ^= uint8_t(sentence[i]);
    unsigned want = 0;
    {
        char buf[3] = {sentence[star + 1], sentence[star + 2], 0};
        char *end = nullptr;
        want = unsigned(std::strtoul(buf, &end, 16));
        if (end != buf + 2) return false;
    }
    if (xorsum != want) return false;
    const auto f = split(sentence.substr(0, star), ',');
    if (f.empty() || f[0].size() != 6) return false;
    const std::string type = f[0].substr(3);
    GpsFix fix;
    if (type == "GGA") {
        // $--GGA,time,lat,N,lon,E,quality,sats,hdop,alt,M,...
        if (f.size() < 10) return false;
        fix.utc_hhmmss = uint32_t(std::strtoul(f[1].c_str(), nullptr, 10));
        fix.lat = nmea_coord(f[2], f[3], true);
        fix.lon = nmea_coord(f[4], f[5], false);
        fix.valid = !f[6].empty() && f[6][0] != '0';
        fix.satellites = int(std::strtol(f[7].c_str(), nullptr, 10));
        fix.alt_m = std::strtod(f[9].c_str(), nullptr);
    } else if (type == "RMC") {
        // $--RMC,time,status,lat,N,lon,E,speed,course,date,...
        if (f.size() < 9) return false;
        fix.utc_hhmmss = uint32_t(std::strtoul(f[1].c_str(), nullptr, 10));
        fix.valid = !f[2].empty() && f[2][0] == 'A';
        fix.lat = nmea_coord(f[3], f[4], true);
        fix.lon = nmea_coord(f[5], f[6], false);
        fix.speed_knots = std::strtod(f[7].c_str(), nullptr);
        fix.course_deg = std::strtod(f[8].c_str(), nullptr);
    } else {
        return false;
    }
    out = fix;
    return true;
}

bool NmeaStream::feed(const std::string &chunk, GpsFix &out) {
    partial += chunk;
    bool got = false;
    std::size_t pos = 0;
    while (true) {
        const auto nl = partial.find('\n', pos);
        if (nl == std::string::npos) break;
        std::string line = partial.substr(pos, nl - pos);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        GpsFix f;
        if (nmea_parse(line, f)) { out = f; got = true; }
        pos = nl + 1;
    }
    partial.erase(0, pos);
    if (partial.size() > 512) partial.clear();  // runaway garbage guard
    return got;
}

double haversine_m(double lat1, double lon1, double lat2, double lon2) {
    const double r = 6371000.0;
    const double dla = (lat2 - lat1) * kPi / 180.0;
    const double dlo = (lon2 - lon1) * kPi / 180.0;
    const double a = std::sin(dla / 2) * std::sin(dla / 2) +
                     std::cos(lat1 * kPi / 180.0) * std::cos(lat2 * kPi / 180.0) *
                         std::sin(dlo / 2) * std::sin(dlo / 2);
    return 2 * r * std::asin(std::sqrt(a));
}

int poi_nearest(const std::vector<Poi> &pois, double lat, double lon,
                double *dist_m_out) {
    int best = -1;
    double best_d = 0;
    for (std::size_t i = 0; i < pois.size(); ++i) {
        const double d = haversine_m(lat, lon, pois[i].lat, pois[i].lon);
        if (best < 0 || d < best_d) { best = int(i); best_d = d; }
    }
    if (dist_m_out) *dist_m_out = best_d;
    return best;
}

bool geofence_inside(const Geofence &g, double lat, double lon) {
    return haversine_m(g.lat, g.lon, lat, lon) <= g.radius_m;
}

std::string GeofenceTracker::update(double lat, double lon) {
    const bool inside = geofence_inside(fence, lat, lon);
    if (!primed) { primed = true; was_inside = inside; return ""; }
    if (inside == was_inside) return "";
    was_inside = inside;
    return (inside ? "enter:" : "exit:") + fence.name;
}

MapTile map_tile_for(double lat, double lon, uint8_t zoom) {
    MapTile t;
    t.zoom = zoom;
    const double n = std::pow(2.0, zoom);
    double clat = std::max(-85.0511, std::min(85.0511, lat));
    t.x = uint32_t((lon + 180.0) / 360.0 * n);
    const double lat_rad = clat * kPi / 180.0;
    t.y = uint32_t((1.0 - std::asinh(std::tan(lat_rad)) / kPi) / 2.0 * n);
    if (t.x >= uint32_t(n)) t.x = uint32_t(n) - 1;
    if (t.y >= uint32_t(n)) t.y = uint32_t(n) - 1;
    return t;
}

} // namespace ctf
