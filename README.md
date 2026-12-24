# TD-3-MO VST3 / AU / Standalone Synthesizer

An authentic, 4x-oversampled C++20 / JUCE analog-modeled emulation of the **Behringer TD-3-MO ("Modded Out")** — the Devil Fish–inspired modded TB-303 acid bassline synthesizer.

## Features

### Analog-Modeled 4x Oversampled DSP Core
- **VCO & Transistor Square Waveshaper**: PolyBLEP anti-aliased sawtooth + authentic TB-303 asymmetric transistor-shaped hollow square wave.
- **Sub-Oscillator (`SUB OSC` + `LOW / MID / HI`)**: Switchable `-1` octave frequency-divider square sub-oscillator feeding pre-filter.
- **Pre-Filter Overdrive (`OVERDRIVE`)**: Asymmetric transistor/diode saturation driving the ladder filter.
- **Zero-Delay Feedback (ZDF) 4-Pole Diode Ladder VCF**: Coupled 4-stage diode ladder with the signature TB-303 asymmetric first pole (~18 dB/oct transition slope), feedback high-pass coupling cap, per-stage diode saturation, and calibrated 1V/oct resonant peak tracking.
- **Filter Tracking (`FILTER TRACK`)**: Keyboard pitch tracking to VCF cutoff.
- **Audio-Rate Filter FM (`FILTER FM`)**: Post-VCA audio signal modulating filter cutoff frequency for screaming metallic and vocal acid textures.
- **Modded-Out Envelopes & Slide**:
  - **Soft Attack**: Variable attack time (`0.3 ms – 150 ms`) for non-accented notes (bypassed on accented notes).
  - **Normal Decay** & **Accent Decay**: Independent extended decay times (`25 ms – 3000 ms`).
  - **Accent "Gimmick" Sweep Circuit**: RC accumulator capacitor with 3-way **Sweep Speed** (`SLOW / NORM / FAST`) and 3-way **Accent Sweep** (`OFF / NORM / HIGH` High-Resonance self-oscillation mode).
  - **Manual Accent Button**: Momentary front-panel push button to fire accent live.
  - **Variable Slide Time**: Authentic RC portamento glide extendable up to 6x stock TB-303 time.
- **Post-VCA Muffler (`OFF / 1 / 2`)**: Bass-preserving soft diode clipping and high-frequency taming.

### Built-in 16-Step Acid Sequencer
- Per-step **Note**, **Octave** (`DN / -- / UP`), **Gate** (`ON / TIE / RST`), **Accent**, and **Slide**.
- **DAW Host Sync** (locks to host BPM & PPQ) or internal free-running clock (`40–240 BPM`), Swing, Variable Length (`1–16`), and Transpose.
- **8 Factory Acid Patterns**, **8 Factory Synth Presets**, and a musical **RND ACID** pattern generator.
- Full DAW state persistence (both APVTS parameters and the 16-step sequence are saved inside your DAW project).

### Hardware-Styled UI
- Switchable between all three iconic TD-3-MO finishes: **MO-AM (Acid Yellow)**, **MO-SR (Silver)**, and **MO-BK (Stealth Black)**.
- Real-time OLED **Oscilloscope** with Cutoff Hz, active Note, Accent, and Slide indicators.
- Clickable mini audition keyboard (`Shift+Click` or `Right-Click` triggers Accented notes).

## MIDI Mapping
- **Notes**: Monophonic last-note priority; overlapping legato notes trigger **Slide**.
- **Velocity ≥ 100**: Triggers **Accent**.
- **Pitch Bend**: ±2 semitones.
- **CC 74**: Filter Cutoff.
- **CC 71**: Filter Resonance.
- **CC 1 (Mod Wheel)**: Temporary Cutoff offset.

## Building from Source (Linux, macOS, Windows)

### Prerequisites
- CMake 3.22+ and a C++20 compiler (GCC/Clang/MSVC/Xcode)
- On Linux: `libasound2-dev libxrandr-dev libxinerama-dev libxcursor-dev libfreetype-dev libcurl4-openssl-dev libgl1-mesa-dev`

### Build Commands
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target TD3MO_VST3 TD3MO_Standalone --parallel
```

On macOS, add `TD3MO_AU` to also compile the Audio Unit (`.component`) bundle:
```bash
cmake --build build --target TD3MO_VST3 TD3MO_AU TD3MO_Standalone --parallel
```

Compiled plugin bundles are written to:
- **VST3**: `build/TD3MO_artefacts/Release/VST3/TD-3-MO.vst3`
- **Standalone**: `build/TD3MO_artefacts/Release/Standalone/TD-3-MO`
- **AU (macOS)**: `build/TD3MO_artefacts/Release/AU/TD-3-MO.component`

### Running Verification Tests
```bash
cmake --build build --target td3mo_verify --parallel
./build/td3mo_verify_artefacts/Release/td3mo_verify ./build
```
