#include "PluginProcessor.h"
#include "PluginEditor.h"

TD3MOAudioProcessor::TD3MOAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "TD3MO_STATE", td3mo::createParameterLayout())
{
    pWaveform     = apvts.getRawParameterValue(td3mo::ParamIDs::waveform);
    pTune         = apvts.getRawParameterValue(td3mo::ParamIDs::tune);
    pSubOscOn     = apvts.getRawParameterValue(td3mo::ParamIDs::subOscOn);
    pSubOscLevel  = apvts.getRawParameterValue(td3mo::ParamIDs::subOscLevel);
    pOverdrive    = apvts.getRawParameterValue(td3mo::ParamIDs::overdrive);
    pCutoff       = apvts.getRawParameterValue(td3mo::ParamIDs::cutoff);
    pResonance    = apvts.getRawParameterValue(td3mo::ParamIDs::resonance);
    pEnvMod       = apvts.getRawParameterValue(td3mo::ParamIDs::envMod);
    pFilterTrack  = apvts.getRawParameterValue(td3mo::ParamIDs::filterTrack);
    pFilterFm     = apvts.getRawParameterValue(td3mo::ParamIDs::filterFm);
    pSoftAttack   = apvts.getRawParameterValue(td3mo::ParamIDs::softAttack);
    pNormalDecay  = apvts.getRawParameterValue(td3mo::ParamIDs::normalDecay);
    pAccentDecay  = apvts.getRawParameterValue(td3mo::ParamIDs::accentDecay);
    pAccent       = apvts.getRawParameterValue(td3mo::ParamIDs::accent);
    pSlideTime    = apvts.getRawParameterValue(td3mo::ParamIDs::slideTime);
    pSweepSpeed   = apvts.getRawParameterValue(td3mo::ParamIDs::sweepSpeed);
    pAccentSweep  = apvts.getRawParameterValue(td3mo::ParamIDs::accentSweep);
    pMuffler      = apvts.getRawParameterValue(td3mo::ParamIDs::muffler);
    pVolume       = apvts.getRawParameterValue(td3mo::ParamIDs::volume);

    pSeqPlay      = apvts.getRawParameterValue(td3mo::ParamIDs::seqPlay);
    pSeqHostSync  = apvts.getRawParameterValue(td3mo::ParamIDs::seqHostSync);
    pSeqTempo     = apvts.getRawParameterValue(td3mo::ParamIDs::seqTempo);
    pSeqSwing     = apvts.getRawParameterValue(td3mo::ParamIDs::seqSwing);
    pSeqLength    = apvts.getRawParameterValue(td3mo::ParamIDs::seqLength);
    pSeqTranspose = apvts.getRawParameterValue(td3mo::ParamIDs::seqTranspose);

    heldNotes.reserve(16);
}

void TD3MOAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    engine.prepare(sampleRate);
    sequencer.prepare(sampleRate);
    heldNotes.clear();
}

void TD3MOAudioProcessor::releaseResources()
{
    heldNotes.clear();
}

bool TD3MOAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

td3mo::dsp::SynthParams TD3MOAudioProcessor::readCurrentParams() const
{
    td3mo::dsp::SynthParams p;
    p.waveform     = static_cast<int>(std::lround(pWaveform->load(std::memory_order_relaxed)));
    p.tune         = pTune->load(std::memory_order_relaxed);
    p.subOscOn     = pSubOscOn->load(std::memory_order_relaxed) >= 0.5f;
    p.subOscLevel  = static_cast<int>(std::lround(pSubOscLevel->load(std::memory_order_relaxed)));
    p.overdrive    = pOverdrive->load(std::memory_order_relaxed);

    p.cutoff       = pCutoff->load(std::memory_order_relaxed);
    p.resonance    = pResonance->load(std::memory_order_relaxed);
    p.envMod       = pEnvMod->load(std::memory_order_relaxed);
    p.filterTrack  = pFilterTrack->load(std::memory_order_relaxed);
    p.filterFm     = pFilterFm->load(std::memory_order_relaxed);

    p.softAttack   = pSoftAttack->load(std::memory_order_relaxed);
    p.normalDecay  = pNormalDecay->load(std::memory_order_relaxed);
    p.accentDecay  = pAccentDecay->load(std::memory_order_relaxed);
    p.accent       = pAccent->load(std::memory_order_relaxed);
    p.slideTime    = pSlideTime->load(std::memory_order_relaxed);

    p.sweepSpeed   = static_cast<int>(std::lround(pSweepSpeed->load(std::memory_order_relaxed)));
    p.accentSweep  = static_cast<int>(std::lround(pAccentSweep->load(std::memory_order_relaxed)));
    p.muffler      = static_cast<int>(std::lround(pMuffler->load(std::memory_order_relaxed)));
    p.volume       = pVolume->load(std::memory_order_relaxed);

    p.manualAccent = manualAccent.load(std::memory_order_relaxed);
    p.pitchBend    = midiPitchBendSemis;
    p.ccCutoffMod  = midiCcCutoffMod;
    return p;
}

void TD3MOAudioProcessor::triggerUiNote(int midiNote, bool isDown, bool accented)
{
    const int packed = (1 << 16)
                     | (isDown ? (1 << 15) : 0)
                     | (accented ? (1 << 14) : 0)
                     | (midiNote & 0x7F);
    uiNoteEvent.store(packed, std::memory_order_release);
}

void TD3MOAudioProcessor::handleMidiMessage(const juce::MidiMessage& msg)
{
    if (msg.isNoteOn())
    {
        const int note = msg.getNoteNumber();
        const bool accented = msg.getVelocity() >= 100;
        const bool legatoSlide = !heldNotes.empty();

        // Remove duplicate if already held
        heldNotes.erase(
            std::remove_if(heldNotes.begin(), heldNotes.end(),
                           [note](const HeldNote& h) { return h.note == note; }),
            heldNotes.end());
        heldNotes.push_back({ note, accented });

        engine.noteOn(note, accented, legatoSlide);
    }
    else if (msg.isNoteOff())
    {
        const int note = msg.getNoteNumber();
        const bool wasTop = (!heldNotes.empty() && heldNotes.back().note == note);

        heldNotes.erase(
            std::remove_if(heldNotes.begin(), heldNotes.end(),
                           [note](const HeldNote& h) { return h.note == note; }),
            heldNotes.end());

        if (heldNotes.empty())
        {
            engine.noteOff();
        }
        else if (wasTop)
        {
            // Slide smoothly back to previously held note
            const auto& prev = heldNotes.back();
            engine.noteOn(prev.note, prev.accent, true);
        }
    }
    else if (msg.isAllNotesOff() || msg.isAllSoundOff())
    {
        heldNotes.clear();
        engine.noteOff();
    }
    else if (msg.isPitchWheel())
    {
        const int pw = msg.getPitchWheelValue(); // 0..16383, center 8192
        midiPitchBendSemis = (static_cast<float>(pw - 8192) / 8192.0f) * 2.0f;
    }
    else if (msg.isController())
    {
        const int cc = msg.getControllerNumber();
        const float norm = static_cast<float>(msg.getControllerValue()) / 127.0f;
        if (cc == 74) // Filter Cutoff MIDI CC (featured on real TD-3-MO!)
        {
            if (auto* param = apvts.getParameter(td3mo::ParamIDs::cutoff))
                param->setValueNotifyingHost(norm);
        }
        else if (cc == 71) // Resonance MIDI CC
        {
            if (auto* param = apvts.getParameter(td3mo::ParamIDs::resonance))
                param->setValueNotifyingHost(norm);
        }
        else if (cc == 1) // Mod wheel -> temporary cutoff offset
        {
            midiCcCutoffMod = norm * 0.45f;
        }
    }
}

void TD3MOAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    buffer.clear();

    // Check any pending UI audition keyboard event
    const int uiEv = uiNoteEvent.exchange(0, std::memory_order_acquire);
    if ((uiEv & (1 << 16)) != 0)
    {
        const bool isDown = (uiEv & (1 << 15)) != 0;
        const bool acc    = (uiEv & (1 << 14)) != 0;
        const int  note   = uiEv & 0x7F;
        if (isDown)
            handleMidiMessage(juce::MidiMessage::noteOn(1, note, static_cast<juce::uint8>(acc ? 120 : 88)));
        else
            handleMidiMessage(juce::MidiMessage::noteOff(1, note));
    }

    // Read DAW PlayHead for host sync
    bool hostPlaying = false;
    double hostBpm = 132.0;
    double hostPpq = -1.0;

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            hostPlaying = pos->getIsPlaying();
            if (auto bpm = pos->getBpm())
                hostBpm = *bpm;
            if (auto ppq = pos->getPpqPosition())
                hostPpq = *ppq;
        }
    }

    const bool seqPlay      = pSeqPlay->load(std::memory_order_relaxed) >= 0.5f;
    const bool seqHostSync  = pSeqHostSync->load(std::memory_order_relaxed) >= 0.5f;
    const double seqTempo   = static_cast<double>(pSeqTempo->load(std::memory_order_relaxed));
    const double seqSwing   = static_cast<double>(pSeqSwing->load(std::memory_order_relaxed));
    const int seqLength     = static_cast<int>(std::lround(pSeqLength->load(std::memory_order_relaxed)));
    const int seqTranspose  = static_cast<int>(std::lround(pSeqTranspose->load(std::memory_order_relaxed)));

    const double sampleRate = std::max(8000.0, getSampleRate());
    const double ppqPerSample = (hostBpm / 60.0) / sampleRate;

    auto midiIt = midiMessages.begin();
    const auto midiEnd = midiMessages.end();

    float* chL = numChannels > 0 ? buffer.getWritePointer(0) : nullptr;
    float* chR = numChannels > 1 ? buffer.getWritePointer(1) : nullptr;

    // Sample-accurate MIDI + Sequencer + DSP loop
    for (int i = 0; i < numSamples; ++i)
    {
        while (midiIt != midiEnd && (*midiIt).samplePosition <= i)
        {
            handleMidiMessage((*midiIt).getMessage());
            ++midiIt;
        }

        // Sequencer only drives voice when no live MIDI note is held
        const double samplePpq = (hostPpq >= 0.0) ? (hostPpq + static_cast<double>(i) * ppqPerSample) : -1.0;
        const auto seqEv = sequencer.processSample(seqPlay, seqHostSync, hostPlaying,
                                                   hostBpm, samplePpq, seqTempo,
                                                   seqSwing, seqLength, seqTranspose);

        if (heldNotes.empty())
        {
            if (seqEv.triggerNoteOn)
                engine.noteOn(seqEv.midiNote, seqEv.accent, seqEv.slide);
            else if (seqEv.triggerNoteOff)
                engine.noteOff();
        }

        const auto params = readCurrentParams();
        const float sample = engine.processSample(params);

        if (chL) chL[i] = sample;
        if (chR) chR[i] = sample;
    }

    // Drain any remaining MIDI messages at end of buffer
    while (midiIt != midiEnd)
    {
        handleMidiMessage((*midiIt).getMessage());
        ++midiIt;
    }
}

int TD3MOAudioProcessor::getNumPrograms()
{
    return static_cast<int>(td3mo::getFactoryPresets().size());
}

int TD3MOAudioProcessor::getCurrentProgram()
{
    return currentProgramIndex;
}

void TD3MOAudioProcessor::setCurrentProgram(int index)
{
    loadPresetByIndex(index, false);
}

const juce::String TD3MOAudioProcessor::getProgramName(int index)
{
    const auto& presets = td3mo::getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
        return presets[static_cast<size_t>(index)].name;
    return {};
}

void TD3MOAudioProcessor::loadPresetByIndex(int index, bool alsoLoadPattern)
{
    const auto& presets = td3mo::getFactoryPresets();
    if (index < 0 || index >= static_cast<int>(presets.size()))
        return;

    currentProgramIndex = index;
    td3mo::applyPreset(apvts, index);

    if (alsoLoadPattern && presets[static_cast<size_t>(index)].patternIndex >= 0)
        sequencer.loadFactoryPattern(presets[static_cast<size_t>(index)].patternIndex);
}

void TD3MOAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());

    // Append 16-step sequencer pattern into state XML
    auto* seqXml = xml->createNewChildElement("SEQUENCER_PATTERN");
    for (int i = 0; i < td3mo::dsp::AcidSequencer::kNumSteps; ++i)
    {
        const auto st = sequencer.getStep(i);
        auto* stepEl = seqXml->createNewChildElement("STEP");
        stepEl->setAttribute("index",  i);
        stepEl->setAttribute("note",   st.note);
        stepEl->setAttribute("octave", st.octave);
        stepEl->setAttribute("gate",   static_cast<int>(st.gate));
        stepEl->setAttribute("accent", st.accent ? 1 : 0);
        stepEl->setAttribute("slide",  st.slide ? 1 : 0);
    }

    copyXmlToBinary(*xml, destData);
}

void TD3MOAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    {
        if (auto* seqXml = xmlState->getChildByName("SEQUENCER_PATTERN"))
        {
            for (auto* stepEl : seqXml->getChildIterator())
            {
                if (stepEl->hasTagName("STEP"))
                {
                    const int idx = stepEl->getIntAttribute("index", -1);
                    if (idx >= 0 && idx < td3mo::dsp::AcidSequencer::kNumSteps)
                    {
                        td3mo::dsp::SeqStep st;
                        st.note   = stepEl->getIntAttribute("note", 0);
                        st.octave = stepEl->getIntAttribute("octave", 0);
                        st.gate   = static_cast<td3mo::dsp::StepGate>(stepEl->getIntAttribute("gate", 1));
                        st.accent = stepEl->getIntAttribute("accent", 0) != 0;
                        st.slide  = stepEl->getIntAttribute("slide", 0) != 0;
                        sequencer.setStep(idx, st);
                    }
                }
            }
            xmlState->removeChildElement(seqXml, true);
        }

        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
    }
}

juce::AudioProcessorEditor* TD3MOAudioProcessor::createEditor()
{
    return new TD3MOAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TD3MOAudioProcessor();
}
