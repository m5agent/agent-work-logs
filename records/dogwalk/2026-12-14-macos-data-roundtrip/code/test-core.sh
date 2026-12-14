set -eu
cd "$1/Packages/DogWalkCore"
D="$(xcode-select -p)/Library/Developer"
F="$D/Frameworks"
swift test -Xswiftc -F -Xswiftc "$F" -Xlinker -rpath -Xlinker "$F" -Xlinker -F -Xlinker "$F" -Xlinker -rpath -Xlinker "$D/usr/lib"
