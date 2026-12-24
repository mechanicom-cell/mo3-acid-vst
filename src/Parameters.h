#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace td3mo::ParamIDs
{
    // Oscillator & Sub
    inline constexpr const char* waveform      = "waveform";       // 0 = Saw, 1 = Square
    inline constexpr const char* tune          = "tune";           // -12 to +12 semitones
    inline constexpr const char* subOscOn      = "subOscOn";       // bool
    inline constexpr const char* subOscLevel   = "subOscLevel";    // 0 = Low, 1 = Mid, 2 = High
    inline constexpr const char* overdrive     = "overdrive";      // 0..1

    // Filter (VCF)
    inline constexpr const char* cutoff        = "cutoff";         // 0..1 (mapped exponentially 25Hz..18kHz)
    inline constexpr const char* resonance     = "resonance";      // 0..1
    inline constexpr const char* envMod        = "envMod";         // 0..1
    inline constexpr const char* filterTrack   = "filterTrack";    // 0..1
    inline constexpr const char* filterFm      = "filterFm";       // 0..1

    // Envelopes & Slide (Modded Out)
    inline constexpr const char* softAttack    = "softAttack";     // 0..1 (0.3ms..150ms)
    inline constexpr const char* normalDecay   = "normalDecay";    // 0..1 (30ms..3000ms)
    inline constexpr const char* accentDecay   = "accentDecay";    // 0..1 (30ms..2500ms)
    inline constexpr const char* accent        = "accent";         // 0..1
    inline constexpr const char* slideTime     = "slideTime";      // 0..1 (15ms..420ms, up to 6x stock)

    // Modded-Out Switches & Output
    inline constexpr const char* sweepSpeed    = "sweepSpeed";     // 0 = Slow, 1 = Norm, 2 = Fast
    inline constexpr const char* accentSweep   = "accentSweep";    // 0 = Off, 1 = Norm, 2 = High Res
    inline constexpr const char* muffler       = "muffler";        // 0 = Off, 1 = Mode 1, 2 = Mode 2
    inline constexpr const char* volume        = "volume";         // 0..1

    // Sequencer Controls
    inline constexpr const char* seqPlay       = "seqPlay";        // bool
    inline constexpr const char* seqHostSync   = "seqHostSync";    // bool
    inline constexpr const char* seqTempo      = "seqTempo";       // 40..240 BPM
    inline constexpr const char* seqSwing      = "seqSwing";       // 0..0.5
    inline constexpr const char* seqLength     = "seqLength";      // 1..16
    inline constexpr const char* seqTranspose  = "seqTranspose";   // -24..+24 semitones

    // UI Theme (saved in state)
    inline constexpr const char* theme         = "theme";          // 0 = AM Yellow, 1 = SR Silver, 2 = BK Black
}

namespace td3mo
{
    inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

        // VCO & Sub
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ ParamIDs::waveform, 1 }, "Waveform",
            juce::StringArray{ "SAW", "SQR" }, 0));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ParamIDs::tune, 1 }, "Tune",
            juce::NormalisableRange<float>(-12.0f, 12.0f, 0.01f), 0.0f,
            juce::AudioParameterFloatAttributes().withLabel("st")));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ ParamIDs::subOscOn, 1 }, "Sub Osc", false));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ ParamIDs::subOscLevel, 1 }, "Sub Osc Level",
            juce::StringArray{ "LOW", "MID", "HIGH" }, 1));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ParamIDs::overdrive, 1 }, "Overdrive",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.25f));

        // VCF
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ParamIDs::cutoff, 1 }, "Cut Off",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.35f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ParamIDs::resonance, 1 }, "Resonance",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.58f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ParamIDs::envMod, 1 }, "Env Mod",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.62f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ParamIDs::filterTrack, 1 }, "Filter Tracking",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.20f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ParamIDs::filterFm, 1 }, "Filter FM",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.0f));

        // Envelopes & Slide
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ParamIDs::softAttack, 1 }, "Soft Attack",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.0f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ParamIDs::normalDecay, 1 }, "Normal Decay",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.38f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ParamIDs::accentDecay, 1 }, "Accent Decay",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.32f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ParamIDs::accent, 1 }, "Accent",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.65f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ParamIDs::slideTime, 1 }, "Slide Time",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.25f));

        // Modded Out Switches & Master
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ ParamIDs::sweepSpeed, 1 }, "Sweep Speed",
            juce::StringArray{ "SLOW", "NORM", "FAST" }, 1));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ ParamIDs::accentSweep, 1 }, "Accent Sweep",
            juce::StringArray{ "OFF", "NORM", "HIGH" }, 1));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ ParamIDs::muffler, 1 }, "Muffler",
            juce::StringArray{ "OFF", "1", "2" }, 0));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ParamIDs::volume, 1 }, "Volume",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.78f));

        // Sequencer
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ ParamIDs::seqPlay, 1 }, "Seq Play", false));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ ParamIDs::seqHostSync, 1 }, "Host Sync", true));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ParamIDs::seqTempo, 1 }, "Tempo",
            juce::NormalisableRange<float>(40.0f, 240.0f, 0.1f), 132.0f,
            juce::AudioParameterFloatAttributes().withLabel("BPM")));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ParamIDs::seqSwing, 1 }, "Swing",
            juce::NormalisableRange<float>(0.0f, 0.5f, 0.005f), 0.0f));

        params.push_back(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID{ ParamIDs::seqLength, 1 }, "Seq Length", 1, 16, 16));

        params.push_back(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID{ ParamIDs::seqTranspose, 1 }, "Transpose", -24, 24, 0));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ ParamIDs::theme, 1 }, "Theme",
            juce::StringArray{ "MO-AM", "MO-SR", "MO-BK" }, 0));

        return { params.begin(), params.end() };
    }
}
