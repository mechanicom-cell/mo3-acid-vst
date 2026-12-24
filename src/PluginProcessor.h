#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "Presets.h"
#include "dsp/TD3MOEngine.h"
#include "dsp/AcidSequencer.h"
#include <atomic>
#include <vector>

class TD3MOAudioProcessor : public juce::AudioProcessor
{
public:
    TD3MOAudioProcessor();
    ~TD3MOAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "MO-3 ACID"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // UI helpers
    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
    td3mo::dsp::TD3MOEngine& getEngine()           { return engine; }
    td3mo::dsp::AcidSequencer& getSequencer()      { return sequencer; }

    void setManualAccent(bool held) { manualAccent.store(held, std::memory_order_relaxed); }
    bool isManualAccentHeld() const { return manualAccent.load(std::memory_order_relaxed); }

    // Audition keyboard note from UI (lock-free atomic queue)
    void triggerUiNote(int midiNote, bool isDown, bool accented = false);

    void loadPresetByIndex(int index, bool alsoLoadPattern = false);

private:
    void handleMidiMessage(const juce::MidiMessage& msg);
    td3mo::dsp::SynthParams readCurrentParams() const;

    juce::AudioProcessorValueTreeState apvts;
    td3mo::dsp::TD3MOEngine engine;
    td3mo::dsp::AcidSequencer sequencer;

    // Cached raw atomic parameter pointers (zero-allocation audio thread reads)
    std::atomic<float>* pWaveform    = nullptr;
    std::atomic<float>* pTune        = nullptr;
    std::atomic<float>* pSubOscOn    = nullptr;
    std::atomic<float>* pSubOscLevel = nullptr;
    std::atomic<float>* pOverdrive   = nullptr;
    std::atomic<float>* pCutoff      = nullptr;
    std::atomic<float>* pResonance   = nullptr;
    std::atomic<float>* pEnvMod      = nullptr;
    std::atomic<float>* pFilterTrack = nullptr;
    std::atomic<float>* pFilterFm    = nullptr;
    std::atomic<float>* pSoftAttack  = nullptr;
    std::atomic<float>* pNormalDecay = nullptr;
    std::atomic<float>* pAccentDecay = nullptr;
    std::atomic<float>* pAccent      = nullptr;
    std::atomic<float>* pSlideTime   = nullptr;
    std::atomic<float>* pSweepSpeed  = nullptr;
    std::atomic<float>* pAccentSweep = nullptr;
    std::atomic<float>* pMuffler     = nullptr;
    std::atomic<float>* pVolume      = nullptr;

    std::atomic<float>* pSeqPlay      = nullptr;
    std::atomic<float>* pSeqHostSync  = nullptr;
    std::atomic<float>* pSeqTempo     = nullptr;
    std::atomic<float>* pSeqSwing     = nullptr;
    std::atomic<float>* pSeqLength    = nullptr;
    std::atomic<float>* pSeqTranspose = nullptr;

    std::atomic<bool> manualAccent{ false };
    int currentProgramIndex = 0;

    // Monophonic MIDI note stack (last-note priority, legato triggers slide)
    struct HeldNote { int note; bool accent; };
    std::vector<HeldNote> heldNotes;
    float midiPitchBendSemis = 0.0f;
    float midiCcCutoffMod    = 0.0f;

    // Lock-free UI audition note slot
    std::atomic<int> uiNoteEvent{ 0 }; // packed: bit 16 = valid, bit 15 = noteOn, bit 14 = accent, bits 0..7 = note

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TD3MOAudioProcessor)
};
