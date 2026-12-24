#include "fridge_common.h"
#include <cmath>
namespace fridge {
bool Bounds::contains(double v) const { return known && v>=lo && v<=hi; }
const char* wstatus_name(WStatus s){ switch(s){
 case WStatus::kOk: return "ok"; case WStatus::kOutOfBounds: return "out of bounds";
 case WStatus::kBoundsUnknown: return "bounds unknown - not written";
 case WStatus::kAdapterAbsent: return "adapter absent - grayed";
 case WStatus::kNeedsSetup: return "setup needed"; case WStatus::kNotClaimed: return "not claimed";
 case WStatus::kReadbackMismatch: return "read-back mismatch"; case WStatus::kTransportFail: return "transport failed";
 case WStatus::kBadTarget: return "bad target"; } return "?"; }
const char* Gate::label() const { return "needs an adapter"; }
WStatus verified_write(const std::function<bool()>& wf, const std::function<bool(double&)>& rf, double want, double eps){
 if(!wf) return WStatus::kTransportFail; if(!wf()) return WStatus::kTransportFail;
 double got=0; if(!rf || !rf(got)) return WStatus::kTransportFail;
 return std::fabs(got-want)<=eps ? WStatus::kOk : WStatus::kReadbackMismatch; }
} // namespace fridge
