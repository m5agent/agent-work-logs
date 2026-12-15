#!/bin/bash
set -euo pipefail
repo="$(cd "$1" && pwd)"
here="$(cd "$(dirname "$0")" && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cd "$repo"
for label in before after; do
    python3 - "$tmp" "$here" "$label" <<'PY'
from pathlib import Path
import subprocess,sys
tmp,here,label = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
def source(path):
    return (subprocess.check_output(["git","show","91ca0501f75447b48c494fce29c1370b23c7f452:"+path]).decode()
            if label=="before" else Path(path).read_text())
watch=source("DogWalkWatch/WatchWorkoutManager.swift")
cloud=source("DogWalk/Services/CloudSyncService.swift")
mode=source("Packages/DogWalkCore/Sources/DogWalkCore/Models/ThemeAndLayoutSpec.swift")
mode="enum HealthKitWorkoutWriteMode: String {"+mode.split("public enum HealthKitWorkoutWriteMode: ",1)[1].split("{",1)[1].split("public var id",1)[0]+"}"
method=watch[watch.index("func requestPermissions()"):watch.index("func startWalk()")]
assert "await requestPermissions()" in watch
service=cloud[cloud.index("enum AccountState:"):cloud.index("private var remoteChangeObserver")]
service+=cloud[cloud.index("func refreshAccountStatus()"):cloud.index("var statusSymbol:")]
(tmp/"main.swift").write_text((here/"status.swift").read_text().replace("// WRITE_MODE",mode).replace("// REAL_REQUEST",method).replace("// REAL_CLOUD",service))
PY
    swiftc -parse-as-library "$tmp/main.swift" -o "$tmp/run"
    "$tmp/run" "$label"
done
