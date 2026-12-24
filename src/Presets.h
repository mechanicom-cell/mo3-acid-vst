#pragma once
#include "Parameters.h"
#include <array>

namespace td3mo
{
    struct SynthPreset
    {
        const char* name;
        int   waveform;
        float tune;
        bool  subOscOn;
        int   subOscLevel;
        float overdrive;
        float cutoff;
        float resonance;
        float envMod;
        float filterTrack;
        float filterFm;
        float softAttack;
        float normalDecay;
        float accentDecay;
        float accent;
        float slideTime;
        int   sweepSpeed;
        int   accentSweep;
        int   muffler;
        float volume;
        int   patternIndex; // -1 = keep current pattern
    };

    inline const std::array<SynthPreset, 8>& getFactoryPresets()
    {
        static const std::array<SynthPreset, 8> presets = {{
            // 0: Classic Acid Squelch
            { "Classic Acid 303",    0, 0.0f, false, 1, 0.25f, 0.34f, 0.68f, 0.68f, 0.20f, 0.00f,
              0.00f, 0.38f, 0.32f, 0.72f, 0.25f, 1, 1, 0, 0.80f, 0 },
            // 1: Devil Fish Screamer (High Res + Fast Sweep + Overdrive)
            { "Devil Fish Screamer", 0, 0.0f, false, 1, 0.58f, 0.28f, 0.86f, 0.82f, 0.35f, 0.14f,
              0.00f, 0.30f, 0.55f, 0.90f, 0.38f, 2, 2, 1, 0.78f, 1 },
            // 2: Sub-MO Warehouse Bass (Sub Osc HIGH + Muffler 1)
            { "Sub-MO Warehouse",    1, 0.0f, true,  2, 0.42f, 0.26f, 0.52f, 0.58f, 0.15f, 0.00f,
              0.05f, 0.45f, 0.36f, 0.75f, 0.22f, 1, 1, 1, 0.80f, 2 },
            // 3: Hollow Square Electro
            { "Hollow SQR Electro",  1, 0.0f, false, 0, 0.18f, 0.42f, 0.62f, 0.54f, 0.40f, 0.00f,
              0.00f, 0.32f, 0.24f, 0.68f, 0.28f, 1, 1, 0, 0.82f, 3 },
            // 4: Filter FM Acid Growl
            { "Filter FM Growl",     0, 0.0f, true,  0, 0.62f, 0.36f, 0.78f, 0.72f, 0.30f, 0.68f,
              0.00f, 0.42f, 0.48f, 0.85f, 0.32f, 2, 2, 2, 0.76f, 5 },
            // 5: Soft Bow Hypnotic (Showcases Soft Attack + Long Decay + Slow Sweep)
            { "Soft Attack Berlin",  0, 0.0f, false, 1, 0.20f, 0.30f, 0.72f, 0.65f, 0.50f, 0.05f,
              0.62f, 0.68f, 0.28f, 0.80f, 0.30f, 0, 1, 0, 0.80f, 4 },
            // 6: Muffler Crunch Distorted (Heavy Mode 2 Muffler + Overdrive)
            { "Muffler Overdrive",   0, 0.0f, true,  1, 0.85f, 0.38f, 0.74f, 0.70f, 0.20f, 0.18f,
              0.00f, 0.36f, 0.44f, 0.88f, 0.20f, 1, 2, 2, 0.75f, 6 },
            // 7: Rubber 6x Slide Lead (Showcases extended Slide Time + High Res)
            { "Rubber 6x Slide",     0, 0.0f, false, 1, 0.35f, 0.40f, 0.82f, 0.75f, 0.65f, 0.08f,
              0.08f, 0.52f, 0.64f, 0.78f, 0.88f, 0, 2, 1, 0.80f, 7 }
        }};
        return presets;
    }

    inline void applyPreset(juce::AudioProcessorValueTreeState& apvts, int presetIdx)
    {
        const auto& presets = getFactoryPresets();
        if (presetIdx < 0 || presetIdx >= static_cast<int>(presets.size()))
            return;

        const auto& pr = presets[static_cast<size_t>(presetIdx)];
        auto setP = [&](const char* id, float val)
        {
            if (auto* p = apvts.getParameter(id))
                p->setValueNotifyingHost(p->convertTo0to1(val));
        };

        setP(ParamIDs::waveform,    static_cast<float>(pr.waveform));
        setP(ParamIDs::tune,        pr.tune);
        setP(ParamIDs::subOscOn,    pr.subOscOn ? 1.0f : 0.0f);
        setP(ParamIDs::subOscLevel, static_cast<float>(pr.subOscLevel));
        setP(ParamIDs::overdrive,   pr.overdrive);
        setP(ParamIDs::cutoff,      pr.cutoff);
        setP(ParamIDs::resonance,   pr.resonance);
        setP(ParamIDs::envMod,      pr.envMod);
        setP(ParamIDs::filterTrack, pr.filterTrack);
        setP(ParamIDs::filterFm,    pr.filterFm);
        setP(ParamIDs::softAttack,  pr.softAttack);
        setP(ParamIDs::normalDecay, pr.normalDecay);
        setP(ParamIDs::accentDecay, pr.accentDecay);
        setP(ParamIDs::accent,      pr.accent);
        setP(ParamIDs::slideTime,   pr.slideTime);
        setP(ParamIDs::sweepSpeed,  static_cast<float>(pr.sweepSpeed));
        setP(ParamIDs::accentSweep, static_cast<float>(pr.accentSweep));
        setP(ParamIDs::muffler,     static_cast<float>(pr.muffler));
        setP(ParamIDs::volume,      pr.volume);
    }
}
