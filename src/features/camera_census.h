#pragma once

#include <string>

// Camera Census — ONVIF discovery core (Red Team camera lane).
// Builds WS-Discovery Probe messages and parses ProbeMatches responses.
// The probe is the same multicast every ONVIF client (including the camera
// vendors' own apps) sends: devices answer with their service address and
// self-described scopes (name / hardware / location). Parsing is pure and
// host-testable; the network runner lives with the scan core.
struct OnvifDevice {
    std::string xaddr;     // device service URL from XAddrs
    std::string name;      // scope onvif://www.onvif.org/name/
    std::string hardware;  // scope onvif://www.onvif.org/hardware/
    std::string location;  // scope onvif://www.onvif.org/location/
};

// Build a WS-Discovery Probe for ONVIF NetworkVideoTransmitter devices.
// message_id must be a urn:uuid string; the caller supplies entropy.
std::string build_onvif_probe(const std::string &message_id);

// Parse one ProbeMatches (or Hello) message. Returns false when the XML
// carries no XAddrs (i.e. it is not a device announcement we can use).
bool parse_onvif_response(const std::string &xml, OnvifDevice &out);
