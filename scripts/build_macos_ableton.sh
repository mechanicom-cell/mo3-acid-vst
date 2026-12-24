#!/usr/bin/env bash
set -euo pipefail

# One-command macOS Universal (Apple Silicon + Intel) VST3 + AU build & install for Ableton Live
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

if ! command -v cmake >/dev/null 2>&1; then
    echo "Error: cmake is required. Install via Homebrew: brew install cmake"
    exit 1
fi

if ! xcode-select -p >/dev/null 2>&1; then
    echo "Error: Xcode Command Line Tools required. Run: xcode-select --install"
    exit 1
fi

if [ ! -f third_party/JUCE/CMakeLists.txt ]; then
    echo "Cloning JUCE 8.0.4..."
    mkdir -p third_party
    git clone --depth 1 --branch 8.0.4 https://github.com/juce-framework/JUCE.git third_party/JUCE
fi

echo "Configuring Universal macOS (arm64 + x86_64) Release build..."
cmake -B build-macos \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="11.0"

echo "Building TD-3-MO VST3, AU, and Standalone..."
cmake --build build-macos --config Release --target TD3MO_VST3 TD3MO_AU TD3MO_Standalone --parallel

VST3_SRC="build-macos/TD3MO_artefacts/Release/VST3/TD-3-MO.vst3"
AU_SRC="build-macos/TD3MO_artefacts/Release/AU/TD-3-MO.component"

VST3_DEST="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DEST="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$VST3_DEST" "$AU_DEST"

rm -rf "$VST3_DEST/TD-3-MO.vst3" "$AU_DEST/TD-3-MO.component"
cp -R "$VST3_SRC" "$VST3_DEST/"
cp -R "$AU_SRC" "$AU_DEST/"

codesign --force --deep --sign - "$VST3_DEST/TD-3-MO.vst3"
codesign --force --deep --sign - "$AU_DEST/TD-3-MO.component"

echo ""
echo "Installed TD-3-MO Universal VST3 & AU for Ableton Live!"
echo "  VST3: $VST3_DEST/TD-3-MO.vst3"
echo "  AU:   $AU_DEST/TD-3-MO.component"
echo "Open Ableton Live -> Plug-Ins -> Rescan -> Antigravity Audio -> TD-3-MO."
