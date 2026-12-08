#!/usr/bin/env python3
"""End-to-end HTTP checks against a running TaskFlow instance."""
import json
import os
import time
import urllib.error
import urllib.request

BASE = os.environ.get("BASE_URL", "http://127.0.0.1:8080")

def call(method, route, payload=None):
    body = None if payload is None else json.dumps(payload).encode()
    req = urllib.request.Request(BASE + route, method=method, data=body,
                                 headers={"Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(req, timeout=5) as response:
            return response.status, json.load(response)
    except urllib.error.HTTPError as error:
        return error.code, json.loads(error.read())

for attempt in range(45):
    try:
        if call("GET", "/health")[0] == 200:
            break
    except (OSError, ValueError):
        time.sleep(1)
else:
    raise SystemExit("TaskFlow did not become ready")

status, result = call("POST", "/tasks", {"title": "CI integration check"})
assert status == 201 and result["done"] is False, (status, result)
id_ = result["id"]
assert call("GET", f"/tasks/{id_}")[1]["title"] == "CI integration check"
assert call("PATCH", f"/tasks/{id_}", {"done": True})[1]["done"] is True
assert call("PATCH", f"/tasks/{id_}", {"title": "Renamed"})[1]["title"] == "Renamed"
assert call("POST", "/tasks", {"title": ""})[0] == 400
assert call("DELETE", f"/tasks/{id_}")[0] == 200
assert call("GET", f"/tasks/{id_}")[0] == 404
print("HTTP + PostgreSQL end-to-end checks passed")
