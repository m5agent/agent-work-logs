set -euo pipefail
repo=$(cd "$1" && pwd)
mkdir -p "$2"
out=$(cd "$2" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
if [ -n "${DS_BUILD:-}" ]; then
 d="$DS_BUILD"
else
 swift build --package-path "$repo/Packages/DogWalkCore" --scratch-path "$tmp/build" >/dev/null
 d="$tmp/build/debug"
fi
app="$repo/DogWalk"
swiftc -swift-version 5 -parse-as-library -I "$d/Modules" "$d"/DogWalkCore.build/*.swift.o "$app/Services/AppSettingsStore.swift" "$app/Theme/DogWalkTheme.swift" "$app/Views/Walks/HomeNavigation.swift" "$app/Views/Walks/HomeActions.swift" "$here/Dashboard.swift" -o "$tmp/test"
"$tmp/test" "$out"
