#!/bin/bash
# Builds an UNSIGNED installer (no Apple Developer ID needed). Bundles are ad-hoc signed so they load on Apple Silicon.
set -euo pipefail
ART=$(find build -type d -name "DualSenseSynth_artefacts" | head -1)
VST3=$(find "$ART" -maxdepth 3 -name "*.vst3" | head -1)
AU=$(find "$ART" -maxdepth 3 -name "*.component" | head -1)
APP=$(find "$ART" -maxdepth 3 -name "*.app" | head -1)
echo "VST3=$VST3"; echo "AU=$AU"; echo "APP=$APP"

ROOT=$(mktemp -d)/root
mkdir -p "$ROOT/Library/Audio/Plug-Ins/VST3" "$ROOT/Library/Audio/Plug-Ins/Components" "$ROOT/Applications"
cp -R "$VST3" "$ROOT/Library/Audio/Plug-Ins/VST3/"
cp -R "$AU"   "$ROOT/Library/Audio/Plug-Ins/Components/"
cp -R "$APP"  "$ROOT/Applications/"
find "$ROOT" \( -name "*.vst3" -o -name "*.component" -o -name "*.app" \) -maxdepth 6 -print0 | while IFS= read -r -d '' b; do
  codesign --force --deep -s - "$b"
done

pkgbuild --root "$ROOT" --identifier com.sh4dxyz.dualsensesynth --version 0.1.0 \
  --install-location / --scripts packaging/macos/scripts DualSenseSynth-macOS.pkg
ls -la DualSenseSynth-macOS.pkg
