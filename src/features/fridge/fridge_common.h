#pragma once
#include <cstdint>
#include <functional>
#include <string>
// M676/M678/M679 shared rules (briefs @162d111 / @ac0d360):
//  - setpoint bounds come from the device model/profile, never hard-coded
//    in a builder: a builder with unknown bounds refuses the write.
//  - every write is verified by read-back; failure is reported, not retried silently.
//  - own appliances only: targets come from census / user pairing.
namespace fridge {
struct Bounds { bool known=false; double lo=0, hi=0, step=0; bool contains(double v) const; };
enum class WStatus { kOk, kOutOfBounds, kBoundsUnknown, kAdapterAbsent, kNeedsSetup, kNotClaimed, kReadbackMismatch, kTransportFail, kBadTarget };
const char* wstatus_name(WStatus s);
// Adapter gate (Adapter Detection & Gray-Out Rule): visible always,
// grayed + general-words label when absent.
struct Gate { bool present=false; bool live() const { return present; } const char* label() const; };
struct GeaGate : Gate { const char* label() const { return "needs a wired appliance-bus adapter"; } };
struct Rs485Gate : Gate { const char* label() const { return "needs an RS-485 serial adapter"; } };
// Generic verified write: write_fn performs the write, read_fn returns the
// device's current value; success only when read-back matches within eps.
WStatus verified_write(const std::function<bool()>& write_fn,
                       const std::function<bool(double&)>& read_fn,
                       double want, double eps);
} // namespace fridge
