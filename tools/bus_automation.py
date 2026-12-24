#!/usr/bin/env python3
"""M618 host-Python automation for the CTF wired bus tools (M102/M617).

The on-device side parses Bus Pirate-style scripts into an op list
(src/features/tools/tools_mesh_bus.cpp, bus_parse_script). This is the
host half the parity row names: a small Python client that sends bus
scripts / serial-CLI lines to a connected device over a serial
transport and returns the device's reply lines, so bench work can be
scripted instead of tapped through the UI.

Transport is pluggable: SerialTransport wraps pyserial when it is
installed; FakeTransport (in-memory) exists for tests and dry runs.
No device is required to import or test this module.

Protocol (matches tools_residual.cpp serial_cli_execute's line shape):
one command per line, device replies with one or more lines ending in
a line that is exactly "OK" or starts with "ERR".
"""

from __future__ import annotations

import time


class BusError(Exception):
    pass


class FakeTransport:
    """In-memory transport: records writes, replays scripted replies."""

    def __init__(self, replies=None):
        self.written = []
        self._replies = list(replies or [])

    def write_line(self, line: str) -> None:
        self.written.append(line)

    def read_line(self, timeout_s: float = 1.0) -> str:
        if self._replies:
            return self._replies.pop(0)
        return "OK"


class SerialTransport:
    """pyserial-backed transport (pyserial imported lazily)."""

    def __init__(self, port: str, baud: int = 115200):
        import serial  # noqa: F401  (ImportError surfaces to the caller)

        self._ser = serial.Serial(port, baud, timeout=1.0)

    def write_line(self, line: str) -> None:
        self._ser.write((line + "\n").encode())

    def read_line(self, timeout_s: float = 1.0) -> str:
        self._ser.timeout = timeout_s
        return self._ser.readline().decode(errors="replace").rstrip("\r\n")


class BusAutomation:
    def __init__(self, transport):
        self.transport = transport

    def command(self, line: str, timeout_s: float = 2.0) -> list[str]:
        """Send one line; collect reply lines until OK/ERR terminator."""
        self.transport.write_line(line)
        out: list[str] = []
        deadline = time.monotonic() + timeout_s
        while time.monotonic() < deadline:
            reply = self.transport.read_line(timeout_s)
            if reply == "OK":
                return out
            if reply.startswith("ERR"):
                raise BusError(reply)
            if reply:
                out.append(reply)
        raise BusError("timeout waiting for device reply")

    def run_bus_script(self, script: str) -> list[str]:
        """Send a Bus Pirate-style script (M617 dialect) as one line."""
        return self.command("bus " + script)

    def i2c_scan(self) -> list[int]:
        """Run the I2C scan flow-step; parse '0x3C 0x50 ...' replies."""
        addrs: list[int] = []
        for line in self.command("bus i2c-scan"):
            for tok in line.split():
                if tok.startswith("0x"):
                    try:
                        addrs.append(int(tok, 16))
                    except ValueError:
                        pass
        return addrs

    def read_bytes(self, count: int) -> list[str]:
        return self.command(f"bus r:{count}")


if __name__ == "__main__":  # pragma: no cover - manual smoke entry
    fake = FakeTransport(replies=["0x3C 0x50", "OK"])
    print(BusAutomation(fake).i2c_scan())
