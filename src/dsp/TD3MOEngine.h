#pragma once
#include "DiodeLadderFilter.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>

namespace td3mo::dsp
{
    struct SynthParams
    {
        int   waveform    = 0;     // 0 = SAW, 1 = SQR
        float tune        = 0.0f;  // -12..+12 semitones
        bool  subOscOn    = false;
        int   subOscLevel = 1;     // 0 = LOW, 1 = MID, 2 = HIGH
        float overdrive   = 0.25f; // 0..1

        float cutoff      = 0.35f; // 0..1
        float resonance   = 0.58f; // 0..1
        float envMod      = 0.62f; // 0..1
        float filterTrack = 0.20f; // 0..1
        float filterFm    = 0.0f;  // 0..1

        float softAttack  = 0.0f;  // 0..1
        float normalDecay = 0.38f; // 0..1
        float accentDecay = 0.32f; // 0..1
        float accent      = 0.65f; // 0..1
        float slideTime   = 0.25f; // 0..1

        int   sweepSpeed  = 1;     // 0 = SLOW, 1 = NORM, 2 = FAST
        int   accentSweep = 1;     // 0 = OFF, 1 = NORM, 2 = HIGH RES
        int   muffler     = 0;     // 0 = OFF, 1 = MODE 1, 2 = MODE 2
        float volume      = 0.78f; // 0..1

        bool  manualAccent = false;
        float pitchBend    = 0.0f; // -2..+2 semitones
        float ccCutoffMod  = 0.0f; // -0.5..+0.5 from MIDI CC 74 or Mod Wheel
    };

    /**
     * Full Behringer TD-3-MO ("Modded Out") monophonic analog-modeled bassline
     * voice engine running at 4x internal oversampling.
     */
    class TD3MOEngine
    {
    public:
        static constexpr int kOversample = 4;
        static constexpr int kScopeSize  = 256;

        void prepare(double sampleRate)
        {
            baseFs = std::max(8000.0, sampleRate);
            overFs = baseFs * static_cast<double>(kOversample);

            filter.prepare(overFs);

            // Anti-aliasing 2-pole Butterworth decimation filter at 0.42 * baseFs
            setupDecimator();

            // Pre-filter subtle DC/HP coupling (authentic 303 VCO->VCF coupling cap ~16 Hz)
            vcoHpCoeff = 1.0 - std::exp(-2.0 * pi * 16.0 / overFs);
            // Post-VCA DC blocker (~12 Hz)
            outHpCoeff = 1.0 - std::exp(-2.0 * pi * 12.0 / baseFs);
            // Muffler tone-shaping LP coefficients
            mufflerLp1Coeff = 1.0 - std::exp(-2.0 * pi * 2800.0 / baseFs);
            mufflerLp2Coeff = 1.0 - std::exp(-2.0 * pi * 1450.0 / baseFs);
            mufflerBassCoeff = 1.0 - std::exp(-2.0 * pi * 160.0 / baseFs);

            reset();
        }

        void reset()
        {
            phase = 0.0;
            subPhase = 0.0;
            filter.reset();
            vcoHpState = 0.0;
            outHpX1 = outHpY1 = 0.0;
            mufflerLpState = 0.0;
            mufflerBassState = 0.0;
            decimZ1 = decimZ2 = 0.0;
            lastVcaSample = 0.0;

            gateOpen = false;
            noteIsAccented = false;
            noteIsSliding = false;
            currentPitchNote = 36.0;
            targetPitchNote = 36.0;

            ampEnv = 0.0;
            filterEnv = 0.0;
            filterAttackPhase = 0.0;
            accentSweepCap = 0.0;
            vcaAccentBoost = 0.0;

            smoothCutoff = 0.35;
            smoothRes = 0.58;
            smoothEnvMod = 0.62;
            smoothOverdrive = 0.25;
            smoothFilterFm = 0.0;
            smoothVolume = 0.78;
        }

        /**
         * Trigger a note (from Sequencer or MIDI).
         * @param midiNote  MIDI note number (e.g. 36 = C2)
         * @param accented  True if step/note is accented
         * @param slideFromPrev True if sliding smoothly from previous note without retriggering envelopes
         */
        void noteOn(int midiNote, bool accented, bool slideFromPrev)
        {
            targetPitchNote = static_cast<double>(midiNote);
            activeMidiNote.store(midiNote, std::memory_order_relaxed);

            if (!slideFromPrev || !gateOpen)
            {
                if (!gateOpen)
                    currentPitchNote = targetPitchNote; // Instant snap when coming from rest

                noteIsSliding = slideFromPrev && gateOpen;
                noteIsAccented = accented;
                gateOpen = true;

                // Trigger envelopes
                filterAttackPhase = 0.0;
                if (accented)
                {
                    // Accented notes always snap immediately (bypass Soft Attack, just like hardware TD-3-MO!)
                    filterEnv = 1.0;
                    ampEnv = std::max(ampEnv, 0.15); // Fast attack handled smoothly in process()
                }
                else
                {
                    // Non-accented note starts from current level or 0 for Soft Attack
                    filterAttackStart = filterEnv * 0.25;
                    filterEnv = filterAttackStart;
                }
            }
            else
            {
                // Legato Slide: glide pitch smoothly, do NOT retrigger envelopes,
                // but update accent state if the target step is accented!
                noteIsSliding = true;
                noteIsAccented = accented;
            }
        }

        void noteOff()
        {
            gateOpen = false;
            noteIsSliding = false;
        }

        void setManualAccent(bool held)
        {
            manualAccentHeld = held;
        }

        inline float processSample(const SynthParams& p)
        {
            // Smooth key continuous parameters to eliminate zipper noise
            constexpr double pAlpha = 0.008;
            smoothCutoff    += pAlpha * (std::clamp(static_cast<double>(p.cutoff) + static_cast<double>(p.ccCutoffMod), 0.0, 1.0) - smoothCutoff);
            smoothRes       += pAlpha * (static_cast<double>(p.resonance) - smoothRes);
            smoothEnvMod    += pAlpha * (static_cast<double>(p.envMod) - smoothEnvMod);
            smoothOverdrive += pAlpha * (static_cast<double>(p.overdrive) - smoothOverdrive);
            smoothFilterFm  += pAlpha * (static_cast<double>(p.filterFm) - smoothFilterFm);
            smoothVolume    += pAlpha * (static_cast<double>(p.volume) - smoothVolume);

            const bool accentActive = (noteIsAccented || p.manualAccent || manualAccentHeld);
            const double accentAmt = static_cast<double>(p.accent);

            // --- 1. Analog RC Slide (Portamento) ---
            // Stock TB-303 slide RC tau is ~60ms; TD-3-MO Slide Time spans ~15ms up to ~400ms (6x+)
            const double slideTauSec = 0.015 * std::pow(28.0, static_cast<double>(p.slideTime));
            if (noteIsSliding)
            {
                const double slideCoeff = 1.0 - std::exp(-1.0 / (slideTauSec * baseFs));
                currentPitchNote += slideCoeff * (targetPitchNote - currentPitchNote);
            }
            else
            {
                // Very slight 1ms de-zipper on pitch jump
                const double fastCoeff = 1.0 - std::exp(-1.0 / (0.0008 * baseFs));
                currentPitchNote += fastCoeff * (targetPitchNote - currentPitchNote);
            }

            // --- 2. Envelopes (Soft Attack, Normal Decay, Accent Decay, Gimmick Sweep Cap) ---
            // Soft Attack applies ONLY to non-accented notes on TD-3-MO (0.3ms .. 150ms)
            const double softAtkSec = 0.0003 * std::pow(500.0, static_cast<double>(p.softAttack));
            const double normDecSec = 0.030  * std::pow(100.0, static_cast<double>(p.normalDecay));
            const double accDecSec  = 0.025  * std::pow(100.0, static_cast<double>(p.accentDecay));

            if (gateOpen)
            {
                // VCA envelope: fast attack (~1.5ms) or softened when Soft Attack is up on non-accented notes
                const double vcaAtkSec = accentActive ? 0.0010 : std::max(0.0012, softAtkSec * 0.65);
                const double vcaAtkCoeff = 1.0 - std::exp(-1.0 / (vcaAtkSec * baseFs));
                ampEnv += vcaAtkCoeff * (1.0 - ampEnv);

                // VCF Main Envelope Generator (MEG)
                if (accentActive)
                {
                    // Accented note decays with independent Accent Decay knob
                    const double decCoeff = std::exp(-1.0 / (accDecSec * baseFs));
                    filterEnv *= decCoeff;
                }
                else
                {
                    if (filterAttackPhase < 1.0 && p.softAttack > 0.005f)
                    {
                        const double step = 1.0 / std::max(1.0, softAtkSec * baseFs);
                        filterAttackPhase = std::min(1.0, filterAttackPhase + step);
                        // Smooth exponential-ish rise
                        filterEnv = filterAttackStart + (1.0 - filterAttackStart) * (1.0 - std::pow(1.0 - filterAttackPhase, 2.2));
                    }
                    else
                    {
                        filterAttackPhase = 1.0;
                        const double decCoeff = std::exp(-1.0 / (normDecSec * baseFs));
                        filterEnv *= decCoeff;
                    }
                }
            }
            else
            {
                // Gate closed: crisp analog VCA release (~14ms) and continue VCF decay
                const double relCoeff = std::exp(-1.0 / (0.014 * baseFs));
                ampEnv *= relCoeff;

                const double decSec = accentActive ? accDecSec : normDecSec;
                filterEnv *= std::exp(-1.0 / (decSec * baseFs));
            }

            // TB-303 / TD-3-MO "Gimmick" Accent Sweep Capacitor (C13 RC integrator)
            // Builds up on accented notes and discharges slowly so consecutive accents stack!
            // Sweep Speed: 0 = SLOW, 1 = NORM, 2 = FAST
            double sweepChargeSec = 0.028;
            double sweepDischargeSec = 0.160;
            if (p.sweepSpeed == 0) { sweepChargeSec = 0.075; sweepDischargeSec = 0.340; }
            else if (p.sweepSpeed == 2) { sweepChargeSec = 0.009; sweepDischargeSec = 0.075; }

            const double accentDrive = (gateOpen && accentActive) ? (filterEnv * accentAmt) : 0.0;
            if (accentDrive > accentSweepCap)
            {
                const double c = 1.0 - std::exp(-1.0 / (sweepChargeSec * baseFs));
                accentSweepCap += c * (accentDrive - accentSweepCap);
            }
            else
            {
                const double c = 1.0 - std::exp(-1.0 / (sweepDischargeSec * baseFs));
                accentSweepCap += c * (accentDrive - accentSweepCap);
            }

            // VCA Accent boost (makes accented notes punch louder)
            const double targetVcaAcc = (gateOpen && accentActive) ? accentAmt : 0.0;
            const double vcaAccCoeff = 1.0 - std::exp(-1.0 / (0.004 * baseFs));
            vcaAccentBoost += vcaAccCoeff * (targetVcaAcc - vcaAccentBoost);

            // --- 3. Pitch & Base Filter Cutoff Calculation ---
            const double totalNote = currentPitchNote + static_cast<double>(p.tune) + static_cast<double>(p.pitchBend);
            const double freqHz = 440.0 * std::pow(2.0, (totalNote - 69.0) / 12.0);
            const double phaseInc = freqHz / overFs;
            const double subPhaseInc = (freqHz * 0.5) / overFs;

            // Base cutoff frequency (extended Devil Fish / TD-3-MO range: 22 Hz .. 16000 Hz)
            const double baseCutoffHz = 22.0 * std::pow(720.0, smoothCutoff);

            // Filter Key Tracking (relative to C2 = MIDI 36)
            const double trackOctaves = ((totalNote - 36.0) / 12.0) * static_cast<double>(p.filterTrack);

            // Main Envelope Modulation (up to ~6.5 octaves sweep)
            const double envOctaves = filterEnv * (0.25 + 6.2 * smoothEnvMod);

            // Accent Sweep Modulation (Accent Sweep switch: 0 = OFF, 1 = NORM, 2 = HIGH RES)
            double accentOctaves = 0.0;
            if (p.accentSweep == 1)
                accentOctaves = accentSweepCap * 3.8;
            else if (p.accentSweep == 2)
                accentOctaves = accentSweepCap * 4.6;

            const double preFmCutoffHz = baseCutoffHz * std::pow(2.0, trackOctaves + envOctaves + accentOctaves);

            // Telemetry for UI
            lastCutoffHz.store(static_cast<float>(std::clamp(preFmCutoffHz, 20.0, 20000.0)), std::memory_order_relaxed);
            accentLedLevel.store(static_cast<float>(std::clamp(accentSweepCap * 1.4, 0.0, 1.0)), std::memory_order_relaxed);
            slideLedActive.store(noteIsSliding && gateOpen, std::memory_order_relaxed);

            // High Resonance mode engages when Accent Sweep == 2 (HIGH)
            const bool highResMode = (p.accentSweep == 2);
            // Accents also slightly kick resonance on the 303/TD-3-MO
            const double effRes = std::clamp(smoothRes + (p.accentSweep != 0 ? accentSweepCap * 0.14 : 0.0), 0.0, 1.0);

            // Sub-Oscillator gain levels (LOW / MID / HIGH)
            double subGain = 0.0;
            if (p.subOscOn)
            {
                if (p.subOscLevel == 0) subGain = 0.35;
                else if (p.subOscLevel == 1) subGain = 0.72;
                else subGain = 1.25;
            }

            // Pre-filter VCO Overdrive (1.0x up to 9.0x into asymmetric diode/transistor clipper)
            const double driveGain = 1.0 + 8.5 * smoothOverdrive * smoothOverdrive;
            const double fmDepth = smoothFilterFm * smoothFilterFm * 3.2; // Up to +/- 3.2 octaves audio-rate FM

            // --- 4. 4x Oversampled Audio Core (VCO + Sub + Overdrive + VCF + Filter FM) ---
            double decimated = 0.0;
            for (int os = 0; os < kOversample; ++os)
            {
                // PolyBLEP Ramp/Sawtooth (-1..+1)
                double saw = 2.0 * phase - 1.0 - polyBlep(phase, phaseInc);

                // Authentic TB-303 Transistor-Shaped Square Wave:
                // Derived from sawtooth via soft comparator + subtle pulse asymmetry
                // giving that hollow, woody 303 square timbre rather than sterile digital square
                double vco = saw;
                if (p.waveform == 1)
                {
                    const double sqRaw = std::tanh((saw + 0.12) * 7.5);
                    // Subtle pitch-dependent asymmetry & saw bleed like the real 303 waveshaper
                    vco = sqRaw * 0.90 + saw * 0.10;
                }

                // Sub-Oscillator (-1 octave square divider, slightly rounded analog edge)
                double sub = 0.0;
                if (p.subOscOn)
                {
                    double subSq = (subPhase < 0.5) ? 1.0 : -1.0;
                    subSq += polyBlep(subPhase, subPhaseInc);
                    subSq -= polyBlep(std::fmod(subPhase + 0.5, 1.0), subPhaseInc);
                    sub = subSq * subGain;
                }

                // Advance oscillator phases
                phase += phaseInc;
                if (phase >= 1.0) phase -= 1.0;

                subPhase += subPhaseInc;
                if (subPhase >= 1.0) subPhase -= 1.0;

                // Sum VCO + Sub, remove DC offset via coupling HPF
                double mix = (vco + sub) * 0.65;
                vcoHpState += vcoHpCoeff * (mix - vcoHpState);
                mix -= vcoHpState;

                // Pre-filter Overdrive (asymmetric analog transistor saturation)
                double driven = mix * driveGain;
                if (smoothOverdrive > 0.001)
                {
                    driven = std::tanh(driven + 0.12 * driven * driven * std::min(1.0, smoothOverdrive))
                           / (1.0 + 0.35 * smoothOverdrive);
                }

                // Audio-Rate Filter FM from post-VCA output (TD-3-MO signature mod!)
                double instCutoffHz = preFmCutoffHz;
                if (fmDepth > 0.0005)
                {
                    instCutoffHz *= std::pow(2.0, std::clamp(lastVcaSample * fmDepth, -4.0, 4.0));
                }

                // 4-Pole ZDF Diode Ladder VCF
                const double filtered = filter.process(driven, instCutoffHz, effRes, highResMode);

                // VCA applied at oversampled rate so Filter FM feedback tracks true VCA output
                const double vcaGain = ampEnv * (1.0 + 0.75 * vcaAccentBoost);
                lastVcaSample = filtered * vcaGain;

                // 2-pole Butterworth decimation filter
                decimated = processDecimator(lastVcaSample);
            }

            // --- 5. Post-VCA Muffler Circuit (TD-3-MO signature distortion!) ---
            // Soft diode clipping + gentle HF taming while preserving full bass weight
            double out = decimated;
            if (p.muffler > 0)
            {
                // Split low bass (<160Hz) to keep full chest-thumping low end intact
                mufflerBassState += mufflerBassCoeff * (out - mufflerBassState);
                const double lowEnd = mufflerBassState;
                const double highs = out - lowEnd;

                if (p.muffler == 1)
                {
                    // Mode 1: Warm diode soft-clip + smooth 2.8 kHz taming
                    const double clipped = std::tanh(out * 2.4 + 0.08 * out * out) * 0.78;
                    mufflerLpState += mufflerLp1Coeff * (clipped - mufflerLpState);
                    out = mufflerLpState * 0.85 + lowEnd * 0.30;
                }
                else
                {
                    // Mode 2: Heavy post-VCA saturation + deeper 1.45 kHz muffling with thick sub
                    const double clipped = std::tanh(out * 4.8 + 0.14 * highs * highs) * 0.72;
                    mufflerLpState += mufflerLp2Coeff * (clipped - mufflerLpState);
                    out = mufflerLpState * 0.82 + std::tanh(lowEnd * 1.9) * 0.38;
                }
            }

            // Output DC blocker
            const double dcBlocked = out - outHpX1 + (1.0 - outHpCoeff) * outHpY1;
            outHpX1 = out;
            outHpY1 = dcBlocked;

            // Master Volume + soft safety ceiling
            const float finalSample = static_cast<float>(std::tanh(dcBlocked * smoothVolume * 1.15) * 0.92);

            // Push to lock-free scope buffer for UI oscilloscope
            const int wp = scopeWritePos.load(std::memory_order_relaxed);
            scopeBuffer[static_cast<size_t>(wp)] = finalSample;
            scopeWritePos.store((wp + 1) & (kScopeSize - 1), std::memory_order_release);

            return finalSample;
        }

        // UI telemetry accessors (thread-safe)
        float getCutoffHzReadout() const { return lastCutoffHz.load(std::memory_order_relaxed); }
        float getAccentLed() const       { return accentLedLevel.load(std::memory_order_relaxed); }
        bool  getSlideLed() const        { return slideLedActive.load(std::memory_order_relaxed); }
        int   getActiveMidiNote() const  { return activeMidiNote.load(std::memory_order_relaxed); }

        void copyScopeBuffer(std::array<float, kScopeSize>& dest) const
        {
            const int wp = scopeWritePos.load(std::memory_order_acquire);
            for (int i = 0; i < kScopeSize; ++i)
                dest[static_cast<size_t>(i)] = scopeBuffer[static_cast<size_t>((wp + i) & (kScopeSize - 1))];
        }

    private:
        static constexpr double pi = 3.14159265358979323846;

        static inline double polyBlep(double t, double dt)
        {
            if (dt <= 0.0) return 0.0;
            if (t < dt)
            {
                t /= dt;
                return t + t - t * t - 1.0;
            }
            if (t > 1.0 - dt)
            {
                t = (t - 1.0) / dt;
                return t * t + t + t + 1.0;
            }
            return 0.0;
        }

        void setupDecimator()
        {
            // 2nd-order Butterworth LPF at 0.42 * baseFs (normalized to overFs = 4 * baseFs)
            const double fc = 0.42 * baseFs;
            const double K = std::tan(pi * fc / overFs);
            const double norm = 1.0 / (1.0 + std::sqrt(2.0) * K + K * K);
            decB0 = K * K * norm;
            decB1 = 2.0 * decB0;
            decB2 = decB0;
            decA1 = 2.0 * (K * K - 1.0) * norm;
            decA2 = (1.0 - std::sqrt(2.0) * K + K * K) * norm;
        }

        inline double processDecimator(double x)
        {
            const double y = decB0 * x + decimZ1;
            decimZ1 = decB1 * x - decA1 * y + decimZ2;
            decimZ2 = decB2 * x - decA2 * y;
            return y;
        }

        double baseFs = 44100.0;
        double overFs = 176400.0;

        DiodeLadderFilter filter;

        double phase = 0.0;
        double subPhase = 0.0;
        double vcoHpCoeff = 0.001, vcoHpState = 0.0;
        double outHpCoeff = 0.002, outHpX1 = 0.0, outHpY1 = 0.0;
        double mufflerLp1Coeff = 0.2, mufflerLp2Coeff = 0.1, mufflerBassCoeff = 0.02;
        double mufflerLpState = 0.0, mufflerBassState = 0.0;

        // Decimator biquad
        double decB0 = 1.0, decB1 = 0.0, decB2 = 0.0, decA1 = 0.0, decA2 = 0.0;
        double decimZ1 = 0.0, decimZ2 = 0.0;

        double lastVcaSample = 0.0;

        // Voice state
        bool   gateOpen = false;
        bool   noteIsAccented = false;
        bool   noteIsSliding = false;
        bool   manualAccentHeld = false;
        double currentPitchNote = 36.0;
        double targetPitchNote = 36.0;

        // Envelopes
        double ampEnv = 0.0;
        double filterEnv = 0.0;
        double filterAttackPhase = 0.0;
        double filterAttackStart = 0.0;
        double accentSweepCap = 0.0;
        double vcaAccentBoost = 0.0;

        // Smoothed params
        double smoothCutoff = 0.35;
        double smoothRes = 0.58;
        double smoothEnvMod = 0.62;
        double smoothOverdrive = 0.25;
        double smoothFilterFm = 0.0;
        double smoothVolume = 0.78;

        // Lock-free telemetry & scope
        std::atomic<float> lastCutoffHz{ 450.0f };
        std::atomic<float> accentLedLevel{ 0.0f };
        std::atomic<bool>  slideLedActive{ false };
        std::atomic<int>   activeMidiNote{ 36 };
        std::array<float, kScopeSize> scopeBuffer{};
        std::atomic<int> scopeWritePos{ 0 };
    };
}
