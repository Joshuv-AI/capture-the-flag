#!/usr/bin/env python3
"""Host test for tools/agent_mcp.py — the MCP wrapper over the
agent-control API contract (locked spec element iii).

Stands up a fake device implementing the /api/agent/* contract
(including plain version-mismatch reporting at pairing), then drives
the wrapper as an MCP stdio subprocess: initialize, tools/list, and
tools/call for pair (good + mismatched contract), capabilities and a
batch with an on-device assertion step. The wrapper must pass the
device's contract through unchanged — same surface, no divergence.
"""
import json
import os
import subprocess
import sys
import threading
from http.server import BaseHTTPRequestHandler, HTTPServer

HERE = os.path.dirname(os.path.abspath(__file__))
FAILS = []


def check(cond, label):
    if cond:
        print(f"  ok: {label}")
    else:
        FAILS.append(label)
        print(f"  FAIL: {label}")


class FakeDevice(BaseHTTPRequestHandler):
    paired = False

    def log_message(self, *a):
        pass

    def _json(self, code, obj):
        body = json.dumps(obj).encode()
        self.send_response(code)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def _body(self):
        n = int(self.headers.get("Content-Length") or 0)
        return json.loads(self.rfile.read(n) or b"{}")

    def do_POST(self):
        if self.path == "/api/agent/pair":
            b = self._body()
            if b.get("contract_major") != 1:
                return self._json(409, {"error":
                    f"Contract version mismatch: client speaks contract "
                    f"{b.get('contract_major')}.0, this device speaks "
                    f"contract 1.0. Pairing refused; no commands were "
                    f"interpreted."})
            if b.get("token") != "bench-123":
                return self._json(403, {"error": "Pairing refused: the token does not match."})
            FakeDevice.paired = True
            return self._json(200, {"ok": True, "contract_version": "1.0",
                                    "negotiated_version": "1.0"})
        if self.path == "/api/agent/batch":
            if not FakeDevice.paired:
                return self._json(403, {"error": "agent control is not paired"})
            b = self._body()
            trace = [{"index": i, "kind": s.get("kind"), "ok": True,
                      "detail": "ok"} for i, s in enumerate(b.get("steps", []))]
            return self._json(200, {"trace": trace,
                                    "completed": len(trace),
                                    "total": len(trace)})
        return self._json(404, {"error": "not found"})

    def do_GET(self):
        if self.path == "/api/agent/capabilities":
            if not FakeDevice.paired:
                return self._json(403, {"error": "agent control is not paired"})
            return self._json(200, {
                "contract_version": "1.0",
                "input": {"semantic": True, "raw_tap": True, "key": True},
                "readback": {"event_stream": True, "ui_state": True,
                             "screenshot_full": True, "screenshot_delta": False},
                "sequences": True, "assertions_on_device": True})
        if self.path == "/api/agent/state":
            return self._json(200, {"paired": FakeDevice.paired,
                                    "active": FakeDevice.paired,
                                    "contract_version": "1.0"})
        return self._json(404, {"error": "not found"})


class McpClient:
    def __init__(self, port):
        env = dict(os.environ, CTF_DASH_URL=f"http://127.0.0.1:{port}")
        self.proc = subprocess.Popen(
            [sys.executable, os.path.join(HERE, "agent_mcp.py")],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
        self.seq = 0

    def call(self, method, params=None):
        self.seq += 1
        self.proc.stdin.write(json.dumps(
            {"jsonrpc": "2.0", "id": self.seq, "method": method,
             "params": params or {}}) + "\n")
        self.proc.stdin.flush()
        return json.loads(self.proc.stdout.readline())

    def tool(self, name, args):
        r = self.call("tools/call", {"name": name, "arguments": args})
        return r["result"]

    def close(self):
        self.proc.terminate()
        self.proc.wait(timeout=5)


def main():
    server = HTTPServer(("127.0.0.1", 0), FakeDevice)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    client = McpClient(server.server_address[1])
    try:
        init = client.call("initialize", {"protocolVersion": "2024-11-05",
                                          "capabilities": {},
                                          "clientInfo": {"name": "test", "version": "0"}})
        check(init["result"]["serverInfo"]["name"] == "ctf-agent-control",
              "initialize answers with the wrapper identity")

        tools = client.call("tools/list")["result"]["tools"]
        names = {t["name"] for t in tools}
        check({"ctf_pair", "ctf_capabilities", "ctf_input", "ctf_ui_state",
               "ctf_screenshot", "ctf_events", "ctf_batch", "ctf_telemetry",
               "ctf_reset", "ctf_state"} <= names,
              "tools/list exposes the full contract surface")

        r = client.tool("ctf_pair", {"token": "bench-123"})
        check(not r["isError"] and "1.0" in r["content"][0]["text"],
              "ctf_pair negotiates contract 1.0 against the device")

        r = client.tool("ctf_capabilities", {})
        caps = json.loads(r["content"][0]["text"])
        check(caps["readback"]["screenshot_full"] is True and
              caps["assertions_on_device"] is True,
              "ctf_capabilities passes the device declaration through unchanged")

        r = client.tool("ctf_batch", {"steps": [
            {"kind": "expect_state", "expect_screen": "home"},
            {"kind": "checkpoint"}]})
        payload = json.loads(r["content"][0]["text"])
        check(not r["isError"] and payload["completed"] == 2,
              "ctf_batch drives the same contract (assertion + checkpoint steps)")

        # Same surface, plain mismatch: pairing with a foreign major is
        # refused with the device's own wording, through the wrapper.
        r = client.tool("ctf_pair", {"token": "bench-123", "contract_major": 99})
        check(r["isError"] and "Contract version mismatch" in r["content"][0]["text"],
              "version mismatch at pairing is reported plainly through the wrapper")
    finally:
        client.close()
        server.shutdown()
    if FAILS:
        print(f"test_agent_mcp: {len(FAILS)} FAILURES")
        return 1
    print("test_agent_mcp: all passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
