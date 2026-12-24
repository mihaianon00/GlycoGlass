# SPDX-License-Identifier: GPL-3.0-only
"""Server Nightscout simulat, numai cu date inventate.
python fake_nightscout.py --port 0 --scenario steady ; scenariul poate fi și prima parte a adresei: http://localhost:PORT/falling"""
import argparse, json, sys, time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse, parse_qs, unquote
NAMES = ["steady", "falling", "very_low", "old", "one_minute", "denied", "wrong_secret_public", "html", "no_extras", "hang", "redirect", "echo", "slow_extras", "clock_ahead", "kept", "half", "messy", "phone", "phone_key", "phone_error", "phone_zero"]
ap = argparse.ArgumentParser(); ap.add_argument("--port", type=int, default=0); ap.add_argument("--scenario", default="steady", choices=NAMES); A = ap.parse_args()
def values(s, now):
    step, n, age = (60, 300, 0) if s == "one_minute" else (300, 288, 5400 if s == "old" else 0)
    f = {"falling": lambda i: 82 + min(i, 12) * 11, "very_low": lambda i: 49 + min(i, 10) * 6}.get(s, lambda i: 118 + (i % 7))
    return [{"date": int((now - age - i * step) * 1000), "sgv": f(i), "direction": "SingleDown" if s in ("falling", "very_low") else "Flat", "type": "sgv"} for i in range(n)]
class H(BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def send(self, code, body, ct="application/json", extra=()):
        b = body.encode(); self.send_response(code); self.send_header("Content-Type", ct); self.send_header("Content-Length", str(len(b)))
        for k, v in extra: self.send_header(k, v)
        self.end_headers(); self.wfile.write(b)
    ahead = 0
    def date_time_string(self, timestamp=None): return super().date_time_string(time.time() + self.ahead if timestamp is None else timestamp)
    LAST = {}
    def do_POST(self):  # mesajele de ajutor din probe: le ținem minte și le arătăm la /ultimul
        n = int(self.headers.get('Content-Length', 0)); b = self.rfile.read(n); type(self).LAST = {'path': self.path, 'body': b.decode('utf-8'), 'auth': self.headers.get('Authorization', '')}
        code = 403 if 'refuza' in self.path or 'refuza' in type(self).LAST['body'] else 200; self.send_response(code); self.send_header('Content-Length', '2'); self.end_headers(); self.wfile.write(b'{}')
    def do_GET(self):
        import json as _j
        if self.path.startswith('/ultimul'): d = _j.dumps(type(self).LAST).encode('utf-8')
        elif 'getUpdates' in self.path: d = _j.dumps({'ok': True, 'result': [{'message': {'chat': {'id': 111}, 'text': 'a'}}, {'message': {'chat': {'id': 987654321, 'first_name': 'Maria', 'last_name': 'P.'}, 'text': 'salut'}}]}).encode('utf-8')
        else: return self.do_GET_ns()
        self.send_response(200); self.send_header('Content-Length', str(len(d))); self.end_headers(); self.wfile.write(d)
    def do_GET_ns(self):
        u = urlparse(self.path); parts = u.path.strip("/").split("/"); s = A.scenario
        if parts and parts[0] in NAMES: s = parts.pop(0)
        path = "/".join(parts); q = parse_qs(u.query); now = time.time(); key = self.headers.get("api-secret") or q.get("token", [None])[0]
        if s.startswith("phone"):   # ca serverul din xDrip+, Glucy și GlucoDataHandler
            if s == "phone_key" and self.headers.get("api-secret") != "682a6ced5216931e964a3f4e602fda7bd9be45db": return self.send(403, "Authentication failed", "text/plain")
            if path == "sgv.json": return self.send(200, "Error" if s == "phone_error" else json.dumps([{"date": int((now - 60 - i * 300) * 1000), "sgv": 131 + i, "delta": -1, "direction": "Flat", "noise": 1, **({"units_hint": "mgdl"} if i == 0 else {})} for i in range(min(int(q.get("count", ["24"])[0]), 1000))]))
            if path == "pebble": return self.send(200, json.dumps({"status": [{"now": int(now * 1000)}], "bgs": [{"sgv": "131", "trend": 4, "direction": "Flat", "datetime": int((now - 60) * 1000), "bgdelta": -1, "iob": 0.0 if s == "phone_zero" else "1,85", "cob": "0.0" if s == "phone_zero" else "22"}], "cals": []}))
            return self.send(404, "Not found", "text/plain")
        if s == "hang": time.sleep(3); return
        if s == "clock_ahead": self.ahead = 3600
        if s == "slow_extras" and "entries" not in path: time.sleep(3)
        if s == "half":   # legătura se rupe la jumătatea răspunsului
            b = json.dumps(values(s, now)).encode(); self.send_response(200); self.send_header("Content-Length", str(len(b))); self.end_headers(); self.wfile.write(b[: len(b) // 2]); self.close_connection = True; return
        if s == "messy" and "entries" in path:   # valori imposibile, dubluri, o dată din viitor
            t = int(now * 1000); return self.send(200, json.dumps([{"date": t, "sgv": 120}, {"date": t, "sgv": 121}, {"date": t - 300000, "sgv": 5000}, {"date": t - 600000, "sgv": -4}, {"date": t - 900000, "sgv": "abc"}, {"date": "ieri", "sgv": 100}, {"sgv": 100}, None, 7, {"date": t - 1200000, "sgv": 118}, {"date": t + 315360000000, "sgv": 100}]))
        if s == "html": return self.send(200, "<html>Eroare</html>", "text/html")
        if s == "redirect": return self.send(302, "", extra=[("Location", "http://localhost:9/furat")])
        if s == "denied" or (s == "wrong_secret_public" and key): return self.send(401, '{"status":401}')
        if s == "echo" and path.startswith("api/v1/entries"):   # 100 = antet corect, 101 = token corect, 102 = fără cheie
            c = 100 if self.headers.get("api-secret") == "682a6ced5216931e964a3f4e602fda7bd9be45db" else 101 if q.get("token") else 103 if self.headers.get("api-secret") else 102
            return self.send(200, json.dumps([{"date": int(now * 1000), "sgv": c}]))
        if path == "api/v1/entries/sgv.json":
            since = int(q.get("find[date][$gte]", ["0"])[0]); return self.send(200, json.dumps([e for e in values(s, now) if e["date"] >= since][: int(q.get("count", ["10"])[0])]), extra=[("Age", "600")] if s == "kept" else ())
        if s == "no_extras": return self.send(404, "{}")
        ms = lambda d: int((now - d * 86400) * 1000)
        if path.startswith("api/v2/properties"):
            return self.send(200, json.dumps({"iob": {"iob": 2.1, "display": "2.10"}, "cob": {"cob": 18}, "basal": {"current": {"totalbasal": 0.85}}, "pump": {"pump": {"reservoir": 86.4}},
                "sage": {"Sensor Start": {"found": True, "treatmentDate": ms(6)}, "Sensor Change": {"found": False}, "min": "Sensor Start"}, "cage": {"found": True, "treatmentDate": ms(1.4)}, "iage": {"found": True, "treatmentDate": ms(3)}}))
        if path == "api/v1/treatments.json": return self.send(200, json.dumps([{"insulin": 4, "created_at": time.strftime("%Y-%m-%dT%H:%M:%S.000Z", time.gmtime(now - 7200))}]))
        self.send(404, "{}")
srv = ThreadingHTTPServer(("127.0.0.1", A.port), H); srv.daemon_threads = True
print(srv.server_address[1], flush=True)
try: srv.serve_forever()
except KeyboardInterrupt: pass
