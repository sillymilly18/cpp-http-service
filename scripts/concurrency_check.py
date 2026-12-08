#!/usr/bin/env python3
"""Concurrent HTTP read/write consistency smoke test against a running server."""
import concurrent.futures
import json
import os
import time
import urllib.error
import urllib.request
import uuid

BASE = os.getenv("BASE_URL", "http://127.0.0.1:8080")

def request(method, path, body=None):
    data = None if body is None else json.dumps(body).encode("utf-8")
    req = urllib.request.Request(BASE + path, data=data, method=method,
                                 headers={"Content-Type": "application/json"})
    with urllib.request.urlopen(req, timeout=15) as result:
        return result.status, json.loads(result.read())

for attempt in range(45):
    try:
        if request("GET", "/health")[0] == 200:
            break
    except (OSError, ValueError):
        time.sleep(1)
else:
    raise SystemExit("API not ready")

with concurrent.futures.ThreadPoolExecutor(max_workers=10) as pool:
    codes = list(pool.map(lambda _: request("GET", "/health")[0], range(50)))
assert codes == [200] * 50, f"Unexpected GET statuses: {codes}"

prefix = "ci-concurrent-" + uuid.uuid4().hex[:12]
def create(i):
    code, obj = request("POST", "/tasks", {"title": f"{prefix}-{i}"})
    assert code == 201 and obj["title"] == f"{prefix}-{i}" and isinstance(obj["id"], int)
    return obj["id"]
with concurrent.futures.ThreadPoolExecutor(max_workers=10) as pool:
    ids = list(pool.map(create, range(50)))
assert len(set(ids)) == 50, "Duplicate task IDs"
code, tasks = request("GET", "/tasks")
assert code == 200
assert {item["id"] for item in tasks}.issuperset(ids), "Some saved records missing"
print("Concurrent HTTP check: 50/50 GET 200, 50/50 POST 201, all new records visible")
