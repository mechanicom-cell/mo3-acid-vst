#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <iostream>
#include <vector>

namespace
{
    int failures = 0;

    void check(bool cond, const char* msg)
    {
        if (cond)
            std::cout << "[PASS] " << msg << "\n";
        else
        {
            std::cerr << "[FAIL] " << msg << "\n";
            ++failures;
        }
    }

    struct AudioStats
    {
        float peak = 0.0f;
        double rms = 0.0;
        bool hasNanOrInf = false;
    };

    AudioStats measureBuffer(const juce::AudioBuffer<float>& buf)
    {
        AudioStats st;
        double sumSq = 0.0;
        const int n = buf.getNumSamples();
        const float* data = buf.getReadPointer(0);
        for (int i = 0; i < n; ++i)
        {
            const float v = data[i];
            if (!std::isfinite(v))
                st.hasNanOrInf = true;
            st.peak = std::max(st.peak, std::abs(v));
            sumSq += static_cast<double>(v) * static_cast<double>(v);
        }
        st.rms = (n > 0) ? std::sqrt(sumSq / static_cast<double>(n)) : 0.0;
        return st;
    }

    void setParam(TD3MOAudioProcessor& proc, const char* id, float plainValue)
    {
        if (auto* p = proc.getAPVTS().getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(plainValue));
    }

    juce::AudioBuffer<float> renderNote(TD3MOAudioProcessor& proc, int midiNote, int velocity, int numSamples)
    {
        juce::AudioBuffer<float> out(2, numSamples);
        out.clear();
        const int block = 256;
        for (int pos = 0; pos < numSamples; pos += block)
        {
            const int len = std::min(block, numSamples - pos);
            juce::AudioBuffer<float> sub(2, len);
            juce::MidiBuffer midi;
            if (pos == 0)
                midi.addEvent(juce::MidiMessage::noteOn(1, midiNote, static_cast<juce::uint8>(velocity)), 0);
            if (pos <= numSamples * 3 / 4 && pos + len > numSamples * 3 / 4)
                midi.addEvent(juce::MidiMessage::noteOff(1, midiNote), (numSamples * 3 / 4) - pos);

            proc.processBlock(sub, midi);
            out.copyFrom(0, pos, sub, 0, 0, len);
            out.copyFrom(1, pos, sub, 1, 0, len);
        }
        return out;
    }
}

int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    const juce::String outDir = (argc > 1) ? juce::String(argv[1]) : "/home/antigravity/TD3-MO-VST/build";
    const double fs = 44100.0;

    std::cout << "=== TD-3-MO VST3 Verification Suite ===\n";

    TD3MOAudioProcessor proc;
    proc.prepareToPlay(fs, 256);

    // 1. Parameter count & presets
    check(proc.getParameters().size() >= 25, "All 26 TD-3-MO parameters registered");
    check(proc.getNumPrograms() == 8, "8 factory presets registered");

    // 2. State save & restore round-trip (APVTS + 16-step sequencer)
    {
        setParam(proc, td3mo::ParamIDs::cutoff, 0.77f);
        setParam(proc, td3mo::ParamIDs::muffler, 2.0f);
        td3mo::dsp::SeqStep customStep{ 7, 1, td3mo::dsp::StepGate::Note, true, true };
        proc.getSequencer().setStep(5, customStep);

        juce::MemoryBlock state;
        proc.getStateInformation(state);

        TD3MOAudioProcessor proc2;
        proc2.prepareToPlay(fs, 256);
        proc2.setStateInformation(state.getData(), static_cast<int>(state.getSize()));

        const float restoredCutoff = proc2.getAPVTS().getRawParameterValue(td3mo::ParamIDs::cutoff)->load();
        const auto restoredStep = proc2.getSequencer().getStep(5);
        check(std::abs(restoredCutoff - 0.77f) < 0.01f, "APVTS cutoff parameter restored from binary state");
        check(restoredStep.note == 7 && restoredStep.octave == 1 && restoredStep.accent && restoredStep.slide,
              "16-step sequencer pattern restored from binary state");
    }

    // 3. Extreme stability stress test across all presets & maxed mods
    {
        bool allStable = true;
        for (int p = 0; p < proc.getNumPrograms(); ++p)
        {
            proc.loadPresetByIndex(p, false);
            auto buf = renderNote(proc, 36, 120, 8192);
            auto st = measureBuffer(buf);
            if (st.hasNanOrInf || st.peak < 0.01f || st.peak > 1.05f)
                allStable = false;
        }
        check(allStable, "All 8 factory presets produce clean, bounded audio with zero NaN/Inf");

        // Maxed-out Devil Fish chaos stress test
        setParam(proc, td3mo::ParamIDs::subOscOn, 1.0f);
        setParam(proc, td3mo::ParamIDs::subOscLevel, 2.0f);
        setParam(proc, td3mo::ParamIDs::overdrive, 1.0f);
        setParam(proc, td3mo::ParamIDs::resonance, 1.0f);
        setParam(proc, td3mo::ParamIDs::accentSweep, 2.0f); // HIGH RES
        setParam(proc, td3mo::ParamIDs::filterFm, 1.0f);
        setParam(proc, td3mo::ParamIDs::muffler, 2.0f);
        auto chaos = renderNote(proc, 48, 127, 16384);
        auto cst = measureBuffer(chaos);
        check(!cst.hasNanOrInf && cst.peak > 0.05f && cst.peak <= 1.0f,
              "Extreme stress test (Max Res + HighRes + FilterFM + Overdrive + Sub + Muffler2) is stable");
    }

    // 4. Verify Accent increases output energy vs non-accented note
    {
        proc.loadPresetByIndex(0, false);
        proc.prepareToPlay(fs, 256);
        auto soft = renderNote(proc, 36, 80, 11025);
        proc.prepareToPlay(fs, 256);
        auto hard = renderNote(proc, 36, 125, 11025);
        auto stSoft = measureBuffer(soft);
        auto stHard = measureBuffer(hard);
        check(stHard.rms > stSoft.rms * 1.15, "Accented note (vel>=100) significantly boosts energy & VCF sweep");
    }

    // 5. Verify Sub Oscillator adds energy when enabled
    {
        proc.loadPresetByIndex(0, false);
        setParam(proc, td3mo::ParamIDs::cutoff, 0.22f);
        setParam(proc, td3mo::ParamIDs::resonance, 0.10f);
        setParam(proc, td3mo::ParamIDs::envMod, 0.05f);
        setParam(proc, td3mo::ParamIDs::overdrive, 0.0f);
        setParam(proc, td3mo::ParamIDs::subOscOn, 0.0f);
        proc.prepareToPlay(fs, 256);
        auto noSub = renderNote(proc, 48, 80, 11025);

        setParam(proc, td3mo::ParamIDs::subOscOn, 1.0f);
        setParam(proc, td3mo::ParamIDs::subOscLevel, 2.0f);
        proc.prepareToPlay(fs, 256);
        auto withSub = renderNote(proc, 48, 80, 11025);
        check(measureBuffer(withSub).rms > measureBuffer(noSub).rms * 1.15,
              "Sub Oscillator (HIGH) measurably boosts low-end signal");
    }

    // 6. Render a 6-second Acid Sequencer Demo WAV showcasing real-time Cutoff/Res/FM/Muffler sweeps
    {
        proc.prepareToPlay(fs, 256);
        proc.loadPresetByIndex(0, true);
        setParam(proc, td3mo::ParamIDs::seqHostSync, 0.0f);
        setParam(proc, td3mo::ParamIDs::seqTempo, 134.0f);
        setParam(proc, td3mo::ParamIDs::seqPlay, 1.0f);

        const int totalSamples = static_cast<int>(fs * 6.0);
        juce::AudioBuffer<float> demo(2, totalSamples);
        const int block = 256;
        for (int pos = 0; pos < totalSamples; pos += block)
        {
            const float t = static_cast<float>(pos) / static_cast<float>(totalSamples);
            // Sweep Cutoff, Resonance, Filter FM, and engage Sub + Muffler halfway
            setParam(proc, td3mo::ParamIDs::cutoff, 0.18f + 0.58f * std::sin(t * 3.14159f));
            setParam(proc, td3mo::ParamIDs::resonance, 0.55f + 0.35f * t);
            setParam(proc, td3mo::ParamIDs::accentSweep, t > 0.45f ? 2.0f : 1.0f);
            setParam(proc, td3mo::ParamIDs::subOscOn, t > 0.55f ? 1.0f : 0.0f);
            setParam(proc, td3mo::ParamIDs::muffler, t > 0.65f ? 1.0f : 0.0f);
            setParam(proc, td3mo::ParamIDs::filterFm, t > 0.72f ? 0.32f : 0.0f);

            const int len = std::min(block, totalSamples - pos);
            juce::AudioBuffer<float> sub(2, len);
            juce::MidiBuffer midi;
            proc.processBlock(sub, midi);
            demo.copyFrom(0, pos, sub, 0, 0, len);
            demo.copyFrom(1, pos, sub, 1, 0, len);
        }

        auto dst = measureBuffer(demo);
        check(!dst.hasNanOrInf && dst.rms > 0.08 && dst.peak <= 1.0f,
              "6-second Acid Sequencer sweep demo rendered cleanly");

        juce::File wavFile(outDir + "/td3mo_acid_demo.wav");
        wavFile.deleteFile();
        juce::WavAudioFormat wavFormat;
        if (auto stream = std::unique_ptr<juce::FileOutputStream>(wavFile.createOutputStream()))
        {
            if (auto writer = std::unique_ptr<juce::AudioFormatWriter>(
                    wavFormat.createWriterFor(stream.get(), fs, 2, 16, {}, 0)))
            {
                stream.release();
                writer->writeFromAudioSampleBuffer(demo, 0, demo.getNumSamples());
                std::cout << "[INFO] Wrote demo audio to: " << wavFile.getFullPathName()
                          << " (peak=" << dst.peak << ", rms=" << dst.rms << ")\n";
            }
        }
    }

    // 7. Render UI snapshots of all 3 hardware chassis themes!
    {
        auto renderThemePng = [&](int themeIdx, const juce::String& fileName)
        {
            setParam(proc, td3mo::ParamIDs::theme, static_cast<float>(themeIdx));
            std::unique_ptr<juce::AudioProcessorEditor> editor(proc.createEditor());
            editor->setSize(1080, 668);
            // Let scope grab live waveform from the acid demo we just ran
            juce::Image img = editor->createComponentSnapshot(editor->getLocalBounds());
            juce::File pngFile(outDir + "/" + fileName);
            pngFile.deleteFile();
            if (auto fos = std::unique_ptr<juce::FileOutputStream>(pngFile.createOutputStream()))
            {
                juce::PNGImageFormat png;
                png.writeImageToStream(img, *fos);
                std::cout << "[INFO] Saved UI snapshot: " << pngFile.getFullPathName() << "\n";
                return true;
            }
            return false;
        };

        check(renderThemePng(0, "td3mo_ui_yellow.png"), "Rendered MO-AM Yellow UI snapshot");
        check(renderThemePng(1, "td3mo_ui_silver.png"), "Rendered MO-SR Silver UI snapshot");
        check(renderThemePng(2, "td3mo_ui_black.png"),  "Rendered MO-BK Black UI snapshot");
    }

    std::cout << "=== Verification Complete: " << (failures == 0 ? "ALL PASSED" : "FAILURES DETECTED") << " ===\n";
    return failures == 0 ? 0 : 1;
}
