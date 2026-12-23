#pragma once

// Host shim for <Arduino.h> — ONLY on the include path of the host
// simulation build (tests/host/sim). The device build uses the real
// Arduino core. ui.cpp / scan_core.h / fpv_watch.h include <Arduino.h>
// but use nothing from it beyond the C/C++ standard headers it drags in,
// so the shim is exactly those headers.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
