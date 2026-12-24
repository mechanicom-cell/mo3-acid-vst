#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <random>
#include <string>

namespace td3mo::dsp
{
    enum class StepGate : int
    {
        Rest = 0,
        Note = 1,
        Tie  = 2
    };

    struct SeqStep
    {
        int      note   = 0;             // 0..11 (C..B)
        int      octave = 0;             // -1, 0, +1 (base octave = C2 / MIDI 36)
        StepGate gate   = StepGate::Note;
        bool     accent = false;
        bool     slide  = false;

        int toMidiNote(int transpose = 0) const
        {
            return std::clamp(36 + octave * 12 + note + transpose, 12, 108);
        }
    };

    struct FactoryPattern
    {
        const char* name;
        std::array<SeqStep, 16> steps;
    };

    /**
     * Authentic 16-Step TB-303 / TD-3-MO Acid Sequencer.
     * Supports per-step Note, Octave (-1/0/+1), Gate/Rest/Tie, Accent, Slide,
     * Swing, Variable Length (1..16), DAW Host Sync, Internal Clock,
     * 8 built-in classic acid patterns, and musical Acid Pattern randomization.
     */
    class AcidSequencer
    {
    public:
        static constexpr int kNumSteps = 16;
        static constexpr int kNumFactoryPatterns = 8;

        AcidSequencer()
        {
            loadFactoryPattern(0);
        }

        void prepare(double sampleRate)
        {
            fs = std::max(8000.0, sampleRate);
            resetTransport();
        }

        void resetTransport()
        {
            internalPhaseSteps = 0.0;
            lastStepIndex = -1;
            prevStepWasSlide = false;
            prevStepWasActive = false;
            gateOffScheduled = false;
            currentPlayStep.store(-1, std::memory_order_relaxed);
        }

        struct StepEvent
        {
            bool triggerNoteOn  = false;
            bool triggerNoteOff = false;
            int  midiNote       = 36;
            bool accent         = false;
            bool slide          = false;
        };

        /**
         * Advance sequencer by one sample and return any note on/off event.
         */
        StepEvent processSample(bool playEnabled, bool hostSync, bool hostPlaying,
                                double hostBpm, double hostPpq,
                                double internalBpm, double swing,
                                int patternLength, int transpose)
        {
            StepEvent ev;
            const int len = std::clamp(patternLength, 1, kNumSteps);

            const bool running = playEnabled && (!hostSync || hostPlaying);
            if (!running)
            {
                if (prevStepWasActive)
                {
                    ev.triggerNoteOff = true;
                    prevStepWasActive = false;
                    prevStepWasSlide = false;
                    lastStepIndex = -1;
                    currentPlayStep.store(-1, std::memory_order_relaxed);
                }
                return ev;
            }

            const double bpm = std::clamp(hostSync && hostBpm > 10.0 ? hostBpm : internalBpm, 30.0, 300.0);
            const double stepsPerSec = (bpm / 60.0) * 4.0; // 16th notes

            double rawStepPos = 0.0;
            if (hostSync && hostPlaying && hostPpq >= 0.0)
            {
                rawStepPos = hostPpq * 4.0;
                internalPhaseSteps = rawStepPos;
            }
            else
            {
                rawStepPos = internalPhaseSteps;
                internalPhaseSteps += stepsPerSec / fs;
            }

            // Apply 16th-note swing to odd steps
            const double pairIndex = std::floor(rawStepPos * 0.5);
            const double pairFrac  = (rawStepPos * 0.5) - pairIndex; // 0..1 across 2 steps
            const double split     = 0.5 + std::clamp(swing, 0.0, 0.45) * 0.35;

            int stepInPair = 0;
            double fracInStep = 0.0;
            if (pairFrac < split)
            {
                stepInPair = 0;
                fracInStep = pairFrac / split;
            }
            else
            {
                stepInPair = 1;
                fracInStep = (pairFrac - split) / (1.0 - split);
            }

            const int64_t totalStepCount = static_cast<int64_t>(pairIndex) * 2 + stepInPair;
            const int stepIdx = static_cast<int>(((totalStepCount % len) + len) % len);

            if (stepIdx != lastStepIndex)
            {
                lastStepIndex = stepIdx;
                gateOffScheduled = false;
                currentPlayStep.store(stepIdx, std::memory_order_relaxed);

                const SeqStep st = getStep(stepIdx);
                if (st.gate == StepGate::Note)
                {
                    ev.triggerNoteOn = true;
                    ev.midiNote = st.toMidiNote(transpose);
                    ev.accent   = st.accent;
                    ev.slide    = prevStepWasSlide && prevStepWasActive;
                    prevStepWasActive = true;
                    prevStepWasSlide  = st.slide;
                }
                else if (st.gate == StepGate::Tie)
                {
                    // Hold previous note smoothly (slide if slide flag set)
                    if (prevStepWasActive && st.slide)
                    {
                        ev.triggerNoteOn = true;
                        ev.midiNote = st.toMidiNote(transpose);
                        ev.accent   = st.accent;
                        ev.slide    = true;
                    }
                    prevStepWasSlide = st.slide;
                }
                else // Rest
                {
                    if (prevStepWasActive)
                        ev.triggerNoteOff = true;
                    prevStepWasActive = false;
                    prevStepWasSlide  = false;
                }
            }
            else if (prevStepWasActive && !gateOffScheduled)
            {
                // Classic TB-303 gate length is ~55% of a 16th note unless Slide or next step is Tie
                const SeqStep curSt  = getStep(stepIdx);
                const SeqStep nextSt = getStep((stepIdx + 1) % len);
                const bool holdThrough = curSt.slide || (nextSt.gate == StepGate::Tie);
                if (!holdThrough && fracInStep >= 0.56)
                {
                    ev.triggerNoteOff = true;
                    gateOffScheduled = true;
                    prevStepWasActive = false;
                }
            }

            return ev;
        }

        // Thread-safe step access (packed into atomic uint32 per step!)
        SeqStep getStep(int idx) const
        {
            const uint32_t v = packedSteps[static_cast<size_t>(std::clamp(idx, 0, kNumSteps - 1))]
                                   .load(std::memory_order_relaxed);
            SeqStep s;
            s.note   = static_cast<int>(v & 0x0Fu);
            s.octave = static_cast<int>((v >> 4) & 0x03u) - 1;
            s.gate   = static_cast<StepGate>((v >> 6) & 0x03u);
            s.accent = ((v >> 8) & 0x01u) != 0u;
            s.slide  = ((v >> 9) & 0x01u) != 0u;
            return s;
        }

        void setStep(int idx, const SeqStep& s)
        {
            const uint32_t n   = static_cast<uint32_t>(std::clamp(s.note, 0, 11)) & 0x0Fu;
            const uint32_t oct = static_cast<uint32_t>(std::clamp(s.octave + 1, 0, 2)) & 0x03u;
            const uint32_t g   = static_cast<uint32_t>(static_cast<int>(s.gate)) & 0x03u;
            const uint32_t acc = s.accent ? 1u : 0u;
            const uint32_t sld = s.slide ? 1u : 0u;
            const uint32_t packed = n | (oct << 4) | (g << 6) | (acc << 8) | (sld << 9);
            packedSteps[static_cast<size_t>(std::clamp(idx, 0, kNumSteps - 1))]
                .store(packed, std::memory_order_relaxed);
        }

        int getCurrentPlayStep() const { return currentPlayStep.load(std::memory_order_relaxed); }

        static const std::array<FactoryPattern, kNumFactoryPatterns>& getFactoryPatterns()
        {
            using G = StepGate;
            static const std::array<FactoryPattern, kNumFactoryPatterns> patterns = {{
                // 0: Classic Acid House 1988 (Phuture / Trax style in A minor / C)
                { "1: Acid Trax 1988", {{
                    { 0, 0, G::Note, true,  false }, { 0, 0, G::Note, false, true  },
                    { 0, 1, G::Note, false, false }, { 3, 0, G::Note, false, false },
                    { 0, 0, G::Rest, false, false }, { 7, 0, G::Note, true,  true  },
                    { 5, 0, G::Note, false, false }, { 3, 0, G::Note, false, false },
                    { 0, 0, G::Note, true,  false }, { 0,-1, G::Note, false, false },
                    { 10,0, G::Note, false, true  }, { 0, 1, G::Note, true,  false },
                    { 7, 0, G::Note, false, false }, { 3, 0, G::Rest, false, false },
                    { 5, 0, G::Note, true,  true  }, { 3, 0, G::Note, false, false }
                }}},
                // 1: Devil Fish Squelch (High-Octave slides & double accents)
                { "2: Devil Fish Squelch", {{
                    { 2, 0, G::Note, true,  true  }, { 2, 1, G::Note, true,  false },
                    { 2, 0, G::Note, false, false }, { 5, 0, G::Note, false, true  },
                    { 9, 0, G::Note, true,  false }, { 2, 0, G::Rest, false, false },
                    { 0, 0, G::Note, false, true  }, { 2, 0, G::Note, true,  false },
                    { 2,-1, G::Note, false, false }, { 2, 0, G::Note, true,  true  },
                    { 7, 0, G::Note, false, false }, { 5, 0, G::Note, true,  true  },
                    { 2, 1, G::Note, false, false }, { 0, 1, G::Note, false, false },
                    { 9, 0, G::Note, true,  false }, { 5, 0, G::Rest, false, false }
                }}},
                // 2: Sub-MO Techno Rumbler (Driving warehouse bassline)
                { "3: Sub-MO Techno", {{
                    { 5,-1, G::Note, true,  false }, { 5,-1, G::Note, false, false },
                    { 5, 0, G::Note, false, true  }, { 8,-1, G::Note, false, false },
                    { 5,-1, G::Note, true,  false }, { 5,-1, G::Rest, false, false },
                    { 3,-1, G::Note, false, true  }, { 5,-1, G::Note, true,  false },
                    { 5,-1, G::Note, false, false }, { 0, 0, G::Note, true,  true  },
                    { 10,-1,G::Note, false, false }, { 5,-1, G::Note, false, false },
                    { 8,-1, G::Note, true,  false }, { 5,-1, G::Tie,  false, false },
                    { 3,-1, G::Note, false, true  }, { 5, 0, G::Note, true,  false }
                }}},
                // 3: Acid Electro Funk
                { "4: Electro Acid Funk", {{
                    { 4, 0, G::Note, true,  false }, { 4, 0, G::Rest, false, false },
                    { 4, 1, G::Note, false, true  }, { 7, 0, G::Note, true,  false },
                    { 4, 0, G::Rest, false, false }, { 2, 0, G::Note, false, false },
                    { 4, 0, G::Note, true,  true  }, { 11,0, G::Note, false, false },
                    { 4, 0, G::Note, false, false }, { 4,-1, G::Note, true,  false },
                    { 7, 0, G::Rest, false, false }, { 9, 0, G::Note, true,  true  },
                    { 7, 0, G::Note, false, false }, { 4, 0, G::Note, false, true  },
                    { 2, 0, G::Note, true,  false }, { 11,-1,G::Note, false, false }
                }}},
                // 4: Hypnotic Berlin 303 (3-against-4 rolling polymeter feel)
                { "5: Hypnotic Berlin", {{
                    { 9, 0, G::Note, true,  false }, { 9, 0, G::Note, false, false },
                    { 0, 1, G::Note, false, true  }, { 9, 0, G::Note, true,  false },
                    { 7, 0, G::Note, false, false }, { 4, 0, G::Note, false, true  },
                    { 9, 0, G::Note, true,  false }, { 9,-1, G::Note, false, false },
                    { 0, 1, G::Note, false, false }, { 9, 0, G::Note, true,  true  },
                    { 11,0, G::Note, false, false }, { 7, 0, G::Note, false, false },
                    { 9, 0, G::Note, true,  false }, { 4, 0, G::Note, false, true  },
                    { 9, 1, G::Note, true,  false }, { 7, 0, G::Note, false, false }
                }}},
                // 5: Filter FM Screamer
                { "6: Filter FM Screamer", {{
                    { 0, 0, G::Note, true,  true  }, { 1, 0, G::Note, true,  true  },
                    { 0, 1, G::Note, true,  false }, { 0, 0, G::Rest, false, false },
                    { 7, 0, G::Note, true,  true  }, { 6, 0, G::Note, false, false },
                    { 0, 0, G::Note, true,  false }, { 0,-1, G::Note, false, true  },
                    { 1, 0, G::Note, true,  false }, { 0, 0, G::Rest, false, false },
                    { 7, 0, G::Note, true,  true  }, { 0, 1, G::Note, true,  true  },
                    { 1, 1, G::Note, false, false }, { 7, 0, G::Note, true,  false },
                    { 6, 0, G::Note, false, true  }, { 0, 0, G::Note, true,  false }
                }}},
                // 6: Psy-Acid Rolling 16ths
                { "7: Rolling Psy-Acid", {{
                    { 7,-1, G::Note, true,  false }, { 7,-1, G::Note, false, false },
                    { 7,-1, G::Note, false, false }, { 7, 0, G::Note, true,  true  },
                    { 8,-1, G::Note, false, false }, { 7,-1, G::Note, false, false },
                    { 10,-1,G::Note, true,  false }, { 7,-1, G::Note, false, false },
                    { 7,-1, G::Note, true,  false }, { 7, 0, G::Note, false, true  },
                    { 10,0, G::Note, true,  false }, { 7,-1, G::Note, false, false },
                    { 8,-1, G::Note, true,  true  }, { 7,-1, G::Note, false, false },
                    { 5,-1, G::Note, false, true  }, { 7,-1, G::Note, true,  false }
                }}},
                // 7: Slow Rubber Slide (Showcases 6x TD-3-MO Slide Time!)
                { "8: Long Rubber Slide", {{
                    { 0,-1, G::Note, true,  true  }, { 0, 1, G::Note, false, true  },
                    { 0, 1, G::Tie,  false, true  }, { 7, 0, G::Note, true,  false },
                    { 3, 0, G::Note, false, true  }, { 10,0, G::Note, true,  true  },
                    { 10,0, G::Tie,  false, false }, { 0, 0, G::Rest, false, false },
                    { 0,-1, G::Note, true,  true  }, { 7, 0, G::Note, false, true  },
                    { 3, 1, G::Note, true,  true  }, { 0, 0, G::Note, false, false },
                    { 10,-1,G::Note, false, true  }, { 0, 0, G::Note, true,  true  },
                    { 5, 0, G::Note, false, false }, { 3, 0, G::Rest, false, false }
                }}}
            }};
            return patterns;
        }

        void loadFactoryPattern(int index)
        {
            const auto& patterns = getFactoryPatterns();
            const int idx = std::clamp(index, 0, kNumFactoryPatterns - 1);
            for (int i = 0; i < kNumSteps; ++i)
                setStep(i, patterns[static_cast<size_t>(idx)].steps[static_cast<size_t>(i)]);
        }

        void randomizeAcidPattern()
        {
            static constexpr int minorScale[7] = { 0, 2, 3, 5, 7, 8, 10 };
            std::random_device rd;
            std::mt19937 rng(rd());
            std::uniform_int_distribution<int> rootDist(0, 11);
            std::uniform_int_distribution<int> scaleDist(0, 6);
            std::uniform_int_distribution<int> pct(0, 99);

            const int root = rootDist(rng);
            for (int i = 0; i < kNumSteps; ++i)
            {
                SeqStep s;
                // Anchor downbeats more strongly on root
                if (i % 4 == 0 && pct(rng) < 70)
                    s.note = root;
                else
                    s.note = (root + minorScale[scaleDist(rng)]) % 12;

                const int octRoll = pct(rng);
                s.octave = (octRoll < 22) ? -1 : (octRoll < 78 ? 0 : 1);

                const int gateRoll = pct(rng);
                if (i == 0)
                    s.gate = StepGate::Note;
                else if (gateRoll < 74)
                    s.gate = StepGate::Note;
                else if (gateRoll < 84)
                    s.gate = StepGate::Tie;
                else
                    s.gate = StepGate::Rest;

                s.accent = (s.gate == StepGate::Note) && (pct(rng) < (i % 4 == 0 ? 55 : 28));
                s.slide  = (s.gate != StepGate::Rest) && (pct(rng) < 26);
                setStep(i, s);
            }
        }

        void clearPattern()
        {
            for (int i = 0; i < kNumSteps; ++i)
            {
                SeqStep s;
                s.note = 0;
                s.octave = 0;
                s.gate = (i % 4 == 0) ? StepGate::Note : StepGate::Rest;
                s.accent = (i == 0);
                s.slide = false;
                setStep(i, s);
            }
        }

    private:
        double fs = 44100.0;
        double internalPhaseSteps = 0.0;
        int    lastStepIndex = -1;
        bool   prevStepWasSlide = false;
        bool   prevStepWasActive = false;
        bool   gateOffScheduled = false;

        std::array<std::atomic<uint32_t>, kNumSteps> packedSteps{};
        std::atomic<int> currentPlayStep{ -1 };
    };
}
