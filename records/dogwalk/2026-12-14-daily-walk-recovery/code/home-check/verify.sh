#!/bin/bash
# macOS 26 with Command Line Tools. Usage: bash verify.sh path/to/dogwalk [output-directory]
set -euo pipefail
repo="$(cd "$1" && pwd)"
here="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "${2:-.}"
output="$(cd "${2:-.}" && pwd)"
tmp="$(mktemp -d "$output/working.XXXXXXXX")"
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
app="$repo/DogWalk"
pkg="$repo/Packages/DogWalkCore"
build="${HOME_CHECK_SCRATCH:-$tmp/build}"
swift build --package-path "$pkg" --scratch-path "$build" > build.log 2>&1 || { cat build.log; exit 1; }
bin="$(swift build --package-path "$pkg" --scratch-path "$build" --show-bin-path)"
sed '/^import UIKit$/d; /^import SwiftData$/d; /^@Model$/d; s/@Attribute(.externalStorage) //g; /^enum ImageDownsampler/,$d' \
    "$app/Models/SwiftDataModels.swift" > Models.swift
home="$app/Views/Walks/WalksHomeView.swift"
session="$app/Services/WalkSessionManager.swift"
# Copy the real views, dispatch methods and session logic into the macOS wrapper.
{
    cat "$here/Fixture.swift"
    echo 'extension Home {'
    sed -n '/^    private var firstDogOnboardingCard:/,/^    }$/p' "$home"
    echo '    @ViewBuilder'
    sed -n '/^    private func primaryActionSection(/,/^    }$/p' "$home"
    sed -n '/^    private func dynamicTitle(/,/^    }$/p; /^    private func defaultTint(/,/^    }$/p; /^    private func performAgentAction(/,/^    }$/p' "$home"
    echo '}'
    echo 'extension Session {'
    sed -n '/^    .*func firstDog(/,/^    }$/p; /^    func startPhoneWalk(/,/^    }$/p' "$session"
    echo '    @discardableResult'
    sed -n '/^    func logQuickEvent(/,/^    }$/p' "$session"
    echo '}'
} > Home.swift
swiftc -parse-as-library -swift-version 5 -I "$bin/Modules" "$bin"/DogWalkCore.build/*.swift.o \
    Models.swift Home.swift "$here/Render.swift" "$app/Theme/DogWalkTheme.swift" -o Render
./Render "$output"
