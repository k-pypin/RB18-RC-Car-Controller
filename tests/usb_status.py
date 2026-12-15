"""Read only. Confirm the page and SAFE on the dedicated RB18 USB subnet."""
import http.client
import json
import sys
from pathlib import Path
from websockets.sync.client import connect

host = "192.168.18.1"
local = (sys.argv[1], 0) if len(sys.argv) == 2 else None
conn = http.client.HTTPConnection(host, timeout=4, source_address=local)
conn.request("GET", "/")
resp = conn.getresponse()
body = resp.read()
conn.close()
print("HTTP", resp.status, len(body), "bytes")
assert resp.status == 200 and body == (Path(__file__).resolve().parents[1] / "phone/main/index.html").read_bytes()
with connect(f"ws://{host}/control", origin=f"http://{host}", proxy=None,
             source_address=local, open_timeout=4, close_timeout=1) as ws:
    ws.send("STATUS")
    status = ws.recv(timeout=2)
    print("USB WebSocket", status)
    assert status == "SAFE"

conn = http.client.HTTPConnection(host, timeout=4, source_address=local)
conn.request("GET", "/stats")
resp = conn.getresponse()
counts = json.loads(resp.read())
conn.close()
print("Radio counters", counts)
assert resp.status == 200 and set(counts) == {"high", "low", "errors"}
assert all(isinstance(n, int) and n >= 0 for n in counts.values())
