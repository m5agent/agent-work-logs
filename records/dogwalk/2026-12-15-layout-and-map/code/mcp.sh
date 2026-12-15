set -euo pipefail
root=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
PYTHONDONTWRITEBYTECODE=1 python3 "$here/mcp.py" "$root" "$tmp/entry.json"
cp "$here/VerifyMCP.swift" "$tmp/main.swift"
if [ -n "${DS_BUILD:-}" ]; then
 d="$DS_BUILD"
else
 swift build --package-path "$root/Packages/DogWalkCore" --scratch-path "$tmp/build" >/dev/null
 d="$tmp/build/debug"
fi
swiftc -swift-version 5 -I "$d/Modules" "$d"/DogWalkCore.build/*.swift.o "$root/DogWalk/Views/Walks/HomeNavigation.swift" "$tmp/main.swift" -o "$tmp/check"
"$tmp/check" "$tmp/entry.json"
