#!/usr/bin/env python3
"""Host tests for M618 bus_automation (python3 tools/test_bus_automation.py)."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bus_automation import BusAutomation, BusError, FakeTransport

fails = 0


def check(cond, what):
    global fails
    print(("ok: " if cond else "FAIL: ") + what)
    if not cond:
        fails += 1


t = FakeTransport(replies=["0x3C 0x50", "OK"])
check(BusAutomation(t).i2c_scan() == [0x3C, 0x50], "i2c_scan parses hex addrs")
check(t.written == ["bus i2c-scan"], "i2c_scan sends the scan line")

t = FakeTransport(replies=["done", "OK"])
bus = BusAutomation(t)
check(bus.run_bus_script("[0x3C 0x00]") == ["done"], "bus script reply collected")
check(t.written[0].startswith("bus "), "bus script sent with bus prefix")

t = FakeTransport(replies=["ERR bad syntax", ])
try:
    BusAutomation(t).command("bus ???")
    check(False, "ERR reply raises BusError")
except BusError:
    check(True, "ERR reply raises BusError")

t = FakeTransport(replies=["aa bb", "OK"])
check(BusAutomation(t).read_bytes(2) == ["aa bb"], "read_bytes passes reply through")
check(t.written == ["bus r:2"], "read_bytes sends r:N")

print("BUS_AUTOMATION: " + ("FAIL (%d)" % fails if fails else "ALL OK"))
sys.exit(1 if fails else 0)
