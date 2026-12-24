#!/usr/bin/env bash
set -euo pipefail

# Double-clickable / terminal macOS installer for Ableton Live (VST3 + AU)
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
VST3_DEST="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DEST="$HOME/Library/Audio/Plug-Ins/Components"

mkdir -p "$VST3_DEST" "$AU_DEST"

if [ -d "$SCRIPT_DIR/TD-3-MO.vst3" ]; then
    echo "Installing TD-3-MO.vst3 -> $VST3_DEST/TD-3-MO.vst3"
    rm -rf "$VST3_DEST/TD-3-MO.vst3"
    cp -R "$SCRIPT_DIR/TD-3-MO.vst3" "$VST3_DEST/"
    xattr -cr "$VST3_DEST/TD-3-MO.vst3" || true
    codesign --force --deep --sign - "$VST3_DEST/TD-3-MO.vst3" || true
fi

if [ -d "$SCRIPT_DIR/TD-3-MO.component" ]; then
    echo "Installing TD-3-MO.component (AU) -> $AU_DEST/TD-3-MO.component"
    rm -rf "$AU_DEST/TD-3-MO.component"
    cp -R "$SCRIPT_DIR/TD-3-MO.component" "$AU_DEST/"
    xattr -cr "$AU_DEST/TD-3-MO.component" || true
    codesign --force --deep --sign - "$AU_DEST/TD-3-MO.component" || true
fi

echo ""
echo "Done! TD-3-MO is installed for Ableton Live:"
echo "  VST3: $VST3_DEST/TD-3-MO.vst3"
echo "  AU:   $AU_DEST/TD-3-MO.component"
echo ""
echo "In Ableton Live: Settings -> Plug-Ins -> enable 'Use VST3 Plug-In System Folders' (or 'Use Audio Units') and click Rescan."
