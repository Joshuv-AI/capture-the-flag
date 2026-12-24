#!/usr/bin/env python3
"""MCP wrapper over the Capture The Flag agent-control API contract.

Locked spec (SPEC-LOCKED, "Agent control / bench automation",
element iii): the versioned /api/agent/* API is ALSO exposed through
an MCP (Model Context Protocol) wrapper, so MCP-speaking agents drive
the SAME contract. This wrapper adds no second, divergent control
surface: every tool is a thin call onto the device's HTTP contract,
and it inherits the pairing token, the contract-version negotiation
and the capability declaration from that contract — a version
mismatch or an unsupported operation comes back from the device and
is reported plainly, exactly as the device stated it.

Host-side tool (runs on the bench computer, not on the device).
Transport to the device: the dashboard base URL in $CTF_DASH_URL
(default http://127.0.0.1:8080 — set it to however the dashboard is
reachable for the board in use). MCP transport: newline-delimited
JSON-RPC over stdio, the standard MCP stdio framing.

Tools: ctf_pair, ctf_state, ctf_capabilities, ctf_input, ctf_ui_state,
ctf_screenshot (full frame; delta=true for the delta stream),
ctf_events, ctf_batch, ctf_telemetry, ctf_reset.
"""
import base64
import json
import os
import sys
import urllib.error
import urllib.request

# The contract version THIS wrapper speaks. Sent at pairing; the
# device negotiates and reports a major mismatch plainly.
CONTRACT_MAJOR = 1
CONTRACT_MINOR = 0

BASE_URL = os.environ.get("CTF_DASH_URL", "http://127.0.0.1:8080").rstrip("/")


def http(method, path, body=None):
    """One call onto the device contract. Returns (status, parsed)."""
    data = None
    headers = {}
    if body is not None:
        data = json.dumps(body).encode()
        headers["Content-Type"] = "application/json"
    req = urllib.request.Request(BASE_URL + path, data=data, headers=headers,
                                 method=method)
    try:
        with urllib.request.urlopen(req, timeout=30) as resp:
            raw = resp.read()
            ctype = resp.headers.get_content_type()
            if ctype == "application/json":
                return resp.status, json.loads(raw.decode())
            return resp.status, raw
    except urllib.error.HTTPError as e:
        raw = e.read()
        try:
            return e.code, json.loads(raw.decode())
        except Exception:
            return e.code, {"error": raw.decode(errors="replace")}


def tool_result(payload, is_error=False):
    text = payload if isinstance(payload, str) else json.dumps(payload)
    return {"content": [{"type": "text", "text": text}], "isError": is_error}


def device_error(status, payload):
    """Surface the device's own plain-language refusal, unedited."""
    msg = payload.get("error") if isinstance(payload, dict) else str(payload)
    return tool_result(f"device refused (HTTP {status}): {msg}", is_error=True)


TOOLS = [
    {"name": "ctf_pair",
     "description": "Pair with the device: presents the pairing token and "
                    "negotiates the API contract version. A version "
                    "mismatch is reported plainly by the device.",
     "inputSchema": {"type": "object", "properties": {
         "token": {"type": "string"},
         "contract_major": {"type": "integer"},
         "contract_minor": {"type": "integer"}},
         "required": ["token"]}},
    {"name": "ctf_state",
     "description": "Pairing/active state and the device contract version.",
     "inputSchema": {"type": "object", "properties": {}}},
    {"name": "ctf_capabilities",
     "description": "The device's machine-readable capability declaration: "
                    "input levels, readback senses, sequences/assertions, "
                    "telemetry/reset, hardware limits.",
     "inputSchema": {"type": "object", "properties": {}}},
    {"name": "ctf_input",
     "description": "Inject one input through the physical UI path: "
                    "kind=semantic (action+target), tap_xy (x+y), or key.",
     "inputSchema": {"type": "object", "properties": {
         "kind": {"type": "string"}, "action": {"type": "string"},
         "target": {"type": "string"}, "x": {"type": "integer"},
         "y": {"type": "integer"}, "key": {"type": "string"}},
         "required": ["kind"]}},
    {"name": "ctf_ui_state",
     "description": "Structured UI state readback (screen, elements, values).",
     "inputSchema": {"type": "object", "properties": {}}},
    {"name": "ctf_screenshot",
     "description": "Screenshot readback — a co-equal sense with streamed "
                    "state. Full frame by default; delta=true returns the "
                    "delta-encoded frame (fails against the capability "
                    "declaration when the device does not support it).",
     "inputSchema": {"type": "object", "properties": {
         "delta": {"type": "boolean"}}}},
    {"name": "ctf_events",
     "description": "The pushed event stream: structured state changes the "
                    "device streamed as they happened (after = last seq seen).",
     "inputSchema": {"type": "object", "properties": {
         "after": {"type": "integer"}}}},
    {"name": "ctf_batch",
     "description": "Run a scripted sequence on-device at full speed: steps "
                    "may embed expect_state on-device assertions and "
                    "checkpoint markers; returns the trace (failures and "
                    "checkpoints reported with their evidence). "
                    "on_failure is the header policy: stop or continue.",
     "inputSchema": {"type": "object", "properties": {
         "steps": {"type": "array", "items": {"type": "object"}},
         "on_failure": {"type": "string"}},
         "required": ["steps"]}},
    {"name": "ctf_telemetry",
     "description": "Streamed events + console lines + crash/reset record.",
     "inputSchema": {"type": "object", "properties": {
         "after": {"type": "integer"}}}},
    {"name": "ctf_reset",
     "description": "Issue a software reset on the device.",
     "inputSchema": {"type": "object", "properties": {}}},
]


def call_tool(name, args):
    if name == "ctf_pair":
        body = {"token": args.get("token", ""),
                "contract_major": args.get("contract_major", CONTRACT_MAJOR),
                "contract_minor": args.get("contract_minor", CONTRACT_MINOR)}
        status, payload = http("POST", "/api/agent/pair", body)
        return tool_result(payload) if status == 200 else device_error(status, payload)
    if name == "ctf_state":
        status, payload = http("GET", "/api/agent/state")
        return tool_result(payload) if status == 200 else device_error(status, payload)
    if name == "ctf_capabilities":
        status, payload = http("GET", "/api/agent/capabilities")
        return tool_result(payload) if status == 200 else device_error(status, payload)
    if name == "ctf_input":
        status, payload = http("POST", "/api/agent/input", args)
        return tool_result(payload) if status == 200 else device_error(status, payload)
    if name == "ctf_ui_state":
        status, payload = http("GET", "/api/agent/ui")
        return tool_result(payload) if status == 200 else device_error(status, payload)
    if name == "ctf_screenshot":
        if args.get("delta"):
            status, payload = http("GET", "/api/agent/screenshot/delta")
            return tool_result(payload) if status == 200 else device_error(status, payload)
        status, payload = http("GET", "/api/agent/screenshot")
        if status != 200:
            return device_error(status, payload)
        return tool_result({"png_base64": base64.b64encode(payload).decode(),
                            "bytes": len(payload)})
    if name == "ctf_events":
        status, payload = http("GET", f"/api/agent/events?after={args.get('after', 0)}")
        return tool_result(payload) if status == 200 else device_error(status, payload)
    if name == "ctf_batch":
        body = {"steps": args.get("steps", [])}
        if args.get("on_failure"):
            body["on_failure"] = args["on_failure"]
        status, payload = http("POST", "/api/agent/batch", body)
        return tool_result(payload) if status == 200 else device_error(status, payload)
    if name == "ctf_telemetry":
        status, payload = http("GET", f"/api/agent/telemetry?after={args.get('after', 0)}")
        return tool_result(payload) if status == 200 else device_error(status, payload)
    if name == "ctf_reset":
        status, payload = http("POST", "/api/agent/reset", {})
        return tool_result(payload) if status == 200 else device_error(status, payload)
    return tool_result(f"unknown tool: {name}", is_error=True)


def handle(msg):
    method = msg.get("method", "")
    mid = msg.get("id")
    if method == "initialize":
        return {"jsonrpc": "2.0", "id": mid, "result": {
            "protocolVersion": "2024-11-05",
            "capabilities": {"tools": {}},
            "serverInfo": {"name": "ctf-agent-control", "version": "1.0.0"}}}
    if method == "ping":
        return {"jsonrpc": "2.0", "id": mid, "result": {}}
    if method == "tools/list":
        return {"jsonrpc": "2.0", "id": mid, "result": {"tools": TOOLS}}
    if method == "tools/call":
        params = msg.get("params", {})
        result = call_tool(params.get("name", ""), params.get("arguments", {}))
        return {"jsonrpc": "2.0", "id": mid, "result": result}
    if mid is None:
        return None  # notification — nothing to answer
    return {"jsonrpc": "2.0", "id": mid,
            "error": {"code": -32601, "message": f"method not found: {method}"}}


def main():
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        try:
            msg = json.loads(line)
        except json.JSONDecodeError:
            continue
        resp = handle(msg)
        if resp is not None:
            sys.stdout.write(json.dumps(resp) + "\n")
            sys.stdout.flush()


if __name__ == "__main__":
    main()
