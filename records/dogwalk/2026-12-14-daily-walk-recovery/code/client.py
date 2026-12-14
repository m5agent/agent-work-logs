"""Drive the real local MCP companion over stdio. Input folders are synthetic."""
import json
from pathlib import Path
import subprocess
import sys


def session(folder, calls):
    requests = [
        ("initialize", {"protocolVersion": "2024-11-05", "capabilities": {},
                        "clientInfo": {"name": "checks", "version": "1"}}),
        ("notifications/initialized", {}),
        ("tools/list", {}),
    ]
    requests += [("tools/call", {"name": name, "arguments": args}) for name, args in calls]
    lines = []
    for key, (method, params) in enumerate(requests, 1):
        message = dict(jsonrpc="2.0", method=method, params=params)
        if not method.startswith("notifications/"):
            message["id"] = key
        lines.append(json.dumps(message))
    result = subprocess.run([sys.executable, sys.argv[1], str(folder)],
                            input="\n".join(lines) + "\n", text=True,
                            check=True, capture_output=True, timeout=30)
    replies = {r["id"]: r["result"] for r in map(json.loads, result.stdout.splitlines())}
    tools = {t["name"] for t in replies[3]["tools"]}
    assert all(name in tools for name, _ in calls)
    answers = []
    for key in range(4, 4 + len(calls)):
        assert not replies[key].get("isError")
        answers.append(json.loads(replies[key]["content"][0]["text"]))
    return len(tools), answers


root = Path(sys.argv[2])
walks = [json.loads(p.read_bytes()) for p in (root / "walks").rglob("*.json")]
assert len(walks) == 2
health = next(w for w in walks if w["source"] == "healthkit")
phone = next(w for w in walks if w["source"] == "phone")
for walk in walks:
    assert not walk.get("points")
    assert {"averageHeartRate", "hkWorkoutID", "inlinePhotosBase64", "photoAssetIDs"}.isdisjoint(walk)
print("Local Agent folder: synthetic HealthKit route points=0 heart rate absent, workout ID absent, media absent")

count, (stats, _) = session(root, [
    ("get_stats", {"days": 7}),
    ("propose_ui_layout", {"theme": "oatLatte"}),
])
proposals = [json.loads(p.read_bytes()) for p in (root / "inbox").glob("*.json")]
assert stats["totals"] == dict(walks=2, activeMinutes=20, distanceKm=1, peeCount=0, poopCount=2)
assert len(proposals) == 1 and proposals[0]["uiLayout"]["theme"] == "oatLatte"
print("MCP stdio tools", count, "stats", stats["totals"], "inbox=1 theme=oatLatte")

_, (dogs, index, detail, health_detail) = session(root, [
    ("list_dogs", {}),
    ("list_walks", {}),
    ("get_walk", {"walk_id": phone["id"]}),
    ("get_walk", {"walk_id": health["id"]}),
])
assert sorted(d["name"] for d in dogs) == ["A", "B"]
assert sorted(w["walkID"] for w in index) == sorted(w["id"] for w in walks)
assert detail["id"] == phone["id"] and detail["activeSeconds"] == 600 and detail["events"][0]["type"] == "poop"
assert health_detail["id"] == health["id"] and {"averageHeartRate", "hkWorkoutID"}.isdisjoint(health_detail)
print("MCP restart: dogs=2 walk index entries=2 selected detail=600s, 1 stool event, health fields absent")

_, (progress,) = session(Path(sys.argv[3]), [("get_social_progress", {})])
assert progress["unconfirmedCount"] == 3 and progress["completedCount"] == 0
print("MCP social progress from Watch event data: unconfirmed=3 completed=0")
