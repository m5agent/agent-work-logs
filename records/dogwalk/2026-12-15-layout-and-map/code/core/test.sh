#!/bin/bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$1" && pwd)
D="$(xcode-select -p)/Library/Developer"
F="$D/Frameworks"
swift test --package-path "$root/Packages/DogWalkCore" --scratch-path "$here/swift-build" -Xswiftc -F -Xswiftc "$F" -Xlinker -rpath -Xlinker "$F" -Xlinker -F -Xlinker "$F" -Xlinker -rpath -Xlinker "$D/usr/lib"
