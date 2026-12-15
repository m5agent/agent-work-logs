#!/bin/bash
set -euo pipefail
repo="$(cd "$1" && pwd)"
here="$(cd "$(dirname "$0")" && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
mkdir -p temp
export TMPDIR="$tmp/temp/"
app="$repo/DogWalk"
pkg="$repo/Packages/DogWalkCore"
swift build --package-path "$pkg" --scratch-path "$tmp/swift" > "$tmp/build.log" || { tail -30 "$tmp/build.log"; exit 1; }
sed '/^import UIKit$/d; /^import SwiftData$/d; /^@Model$/d; s/@Attribute(.externalStorage) //g; /^enum ImageDownsampler/,$d'     "$app/Models/SwiftDataModels.swift" > Models.swift
sed 's/static let shared = AppSettingsStore()/static let shared = AppSettingsStore(defaults: UserDefaults(suiteName: UUID().uuidString)!)/'     "$app/Services/AppSettingsStore.swift" > Settings.swift
grep -qF 'static let shared = AppSettingsStore(defaults: UserDefaults(suiteName: UUID().uuidString)!)' Settings.swift
sed '/^import SwiftData$/d' "$app/Services/TransferImportExportService.swift" > TransferImportExportService.swift
git -C "$repo" show 91ca0501f75447b48c494fce29c1370b23c7f452:DogWalk/Services/TransferImportExportService.swift | sed '/^import SwiftData$/d' > Baseline.swift
echo Before
swiftc -parse-as-library -swift-version 5 -I "$tmp/swift/debug/Modules" "$tmp/swift/debug/DogWalkCore.build/"*.swift.o Models.swift Settings.swift Baseline.swift "$here/memory.swift" "$here/transfer.swift" -o run
./run
echo After
swiftc -parse-as-library -D CURRENT -swift-version 5 -I "$tmp/swift/debug/Modules" "$tmp/swift/debug/DogWalkCore.build/"*.swift.o Models.swift Settings.swift TransferImportExportService.swift "$here/memory.swift" "$here/transfer.swift" -o run
./run
python3 - "$here" "$app/Views/Settings/ImportReviewSheet.swift" <<'PY'
from pathlib import Path
import sys
here,src=Path(sys.argv[1]),Path(sys.argv[2]).read_text()
form=(here/'consent.swift').read_text()
form=form.replace('// FORM_STATE',src[src.index('@State private var selectedDogIDs'):src.index('var body:')])
form=form.replace('// REAL_SELECTION',src[src.index('if !preview.recoverableHealthLinkIDs.isEmpty'):src.index('if preview.isFullBackup && preview.envelope.settings')])
form=form.replace('// REAL_CONFIRMATION',src[src.index('Button(preview.isFullBackup'):].split('\n                }',1)[0])
form=form.replace('// REAL_SUBMIT',src[src.index('private func startAsyncImport'):src.rindex('}')])
Path('Consent.swift').write_text(form)
PY
swiftc -parse-as-library -swift-version 5 -I "$tmp/swift/debug/Modules" "$tmp/swift/debug/DogWalkCore.build/"*.swift.o Models.swift Settings.swift TransferImportExportService.swift "$here/memory.swift" Consent.swift -o consent
./consent
