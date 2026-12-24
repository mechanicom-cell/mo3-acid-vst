#!/usr/bin/env bash
set -euo pipefail

# Double-clickable macOS installer for Ableton Live (Universal VST3 + AU)
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
VST3_DEST="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DEST="$HOME/Library/Audio/Plug-Ins/Components"

mkdir -p "$VST3_DEST" "$AU_DEST"

if [ -d "$SCRIPT_DIR/MO-3 ACID.vst3" ]; then
    echo "Installing MO-3 ACID.vst3 -> $VST3_DEST/MO-3 ACID.vst3"
    rm -rf "$VST3_DEST/MO-3 ACID.vst3"
    cp -R "$SCRIPT_DIR/MO-3 ACID.vst3" "$VST3_DEST/"
    xattr -cr "$VST3_DEST/MO-3 ACID.vst3" || true
    codesign --force --deep --sign - "$VST3_DEST/MO-3 ACID.vst3" || true
fi

if [ -d "$SCRIPT_DIR/MO-3 ACID.component" ]; then
    echo "Installing MO-3 ACID.component (AU) -> $AU_DEST/MO-3 ACID.component"
    rm -rf "$AU_DEST/MO-3 ACID.component"
    cp -R "$SCRIPT_DIR/MO-3 ACID.component" "$AU_DEST/"
    xattr -cr "$AU_DEST/MO-3 ACID.component" || true
    codesign --force --deep --sign - "$AU_DEST/MO-3 ACID.component" || true
fi

killall -9 AudioComponentRegistrar 2>/dev/null || true

echo ""
echo "Done! MO-3 ACID is installed for Ableton Live:"
echo "  VST3: $VST3_DEST/MO-3 ACID.vst3"
echo "  AU:   $AU_DEST/MO-3 ACID.component"
echo ""
echo "In Ableton Live:"
echo "  Settings -> Plug-Ins -> enable 'Use VST3 Plug-In System Folders' (and/or 'Use Audio Units') -> click Rescan."
echo "  Then look under Plug-Ins -> VST3 / Audio Units -> Antigravity Audio -> MO-3 ACID."
