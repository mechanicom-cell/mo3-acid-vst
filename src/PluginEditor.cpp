#include "PluginEditor.h"

TD3MOAudioProcessorEditor::TD3MOAudioProcessorEditor(TD3MOAudioProcessor& p)
    : AudioProcessorEditor(&p),
      processor(p),
      scope(p.getEngine()),
      manualAccentBtn(p),
      sequencerPanel(p.getSequencer(), p.getAPVTS()),
      miniKeyboard(p)
{
    setLookAndFeel(&lnf);

    auto& apvts = processor.getAPVTS();

    // Header: Factory Presets
    const auto& presets = td3mo::getFactoryPresets();
    for (int i = 0; i < static_cast<int>(presets.size()); ++i)
        presetBox.addItem(presets[static_cast<size_t>(i)].name, i + 1);
    presetBox.setSelectedId(processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
        {
            processor.loadPresetByIndex(idx, true);
            sequencerPanel.repaint();
        }
    };
    addAndMakeVisible(presetBox);

    // Header: Chassis Theme selector (MO-AM Yellow / MO-SR Silver / MO-BK Black)
    themeBox.addItem("MO-AM Yellow", 1);
    themeBox.addItem("MO-SR Silver", 2);
    themeBox.addItem("MO-BK Black",  3);
    const int savedTheme = static_cast<int>(std::lround(
        apvts.getRawParameterValue(td3mo::ParamIDs::theme)->load(std::memory_order_relaxed)));
    themeBox.setSelectedId(std::clamp(savedTheme, 0, 2) + 1, juce::dontSendNotification);
    themeBox.onChange = [this]
    {
        const int idx = std::clamp(themeBox.getSelectedId() - 1, 0, 2);
        if (auto* param = processor.getAPVTS().getParameter(td3mo::ParamIDs::theme))
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(idx)));
        applySelectedTheme(static_cast<td3mo::ui::ChassisTheme>(idx));
    };
    addAndMakeVisible(themeBox);

    addAndMakeVisible(scope);
    addAndMakeVisible(manualAccentBtn);

    // Knobs
    auto makeKnob = [&](const char* title, const char* id, bool large = false)
    {
        auto k = std::make_unique<td3mo::ui::LabeledKnob>(title, apvts, id, large);
        addAndMakeVisible(*k);
        return k;
    };

    knobTune        = makeKnob("TUNE",          td3mo::ParamIDs::tune);
    knobOverdrive   = makeKnob("OVERDRIVE",     td3mo::ParamIDs::overdrive);

    knobCutoff      = makeKnob("CUT OFF",       td3mo::ParamIDs::cutoff, true);
    knobResonance   = makeKnob("RESONANCE",     td3mo::ParamIDs::resonance, true);
    knobEnvMod      = makeKnob("ENV MOD",       td3mo::ParamIDs::envMod, true);
    knobFilterTrack = makeKnob("FILTER TRACK",  td3mo::ParamIDs::filterTrack);
    knobFilterFm    = makeKnob("FILTER FM",     td3mo::ParamIDs::filterFm);

    knobSoftAttack  = makeKnob("SOFT ATTACK",   td3mo::ParamIDs::softAttack);
    knobNormalDecay = makeKnob("NORMAL DECAY",  td3mo::ParamIDs::normalDecay);
    knobAccentDecay = makeKnob("ACCENT DECAY",  td3mo::ParamIDs::accentDecay);
    knobAccent      = makeKnob("ACCENT",        td3mo::ParamIDs::accent);
    knobSlideTime   = makeKnob("SLIDE TIME",    td3mo::ParamIDs::slideTime);

    knobVolume      = makeKnob("VOLUME",        td3mo::ParamIDs::volume, true);

    // Hardware multi-position switches
    auto makeSw = [&](const char* title, juce::StringArray labels, const char* id)
    {
        auto sw = std::make_unique<td3mo::ui::HardwareSwitch>(title, labels, apvts.getParameter(id));
        addAndMakeVisible(*sw);
        return sw;
    };

    swWaveform    = makeSw("WAVE",      { "SAW", "SQR" },           td3mo::ParamIDs::waveform);
    swSubOscOn    = makeSw("SUB OSC",   { "OFF", "ON" },            td3mo::ParamIDs::subOscOn);
    swSubOscLevel = makeSw("SUB LVL",   { "LOW", "MID", "HI" },     td3mo::ParamIDs::subOscLevel);
    swSweepSpeed  = makeSw("SWEEP",     { "SLOW", "NORM", "FAST" }, td3mo::ParamIDs::sweepSpeed);
    swAccentSweep = makeSw("ACC SWP",   { "OFF", "NORM", "HIGH" },  td3mo::ParamIDs::accentSweep);
    swMuffler     = makeSw("MUFFLER",   { "OFF", "1", "2" },        td3mo::ParamIDs::muffler);

    addAndMakeVisible(sequencerPanel);
    addAndMakeVisible(miniKeyboard);

    applySelectedTheme(static_cast<td3mo::ui::ChassisTheme>(std::clamp(savedTheme, 0, 2)));
    scope.refresh();
    sequencerPanel.refreshPlayhead();

    setSize(1080, 668);
    startTimerHz(30);
}

TD3MOAudioProcessorEditor::~TD3MOAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void TD3MOAudioProcessorEditor::applySelectedTheme(td3mo::ui::ChassisTheme theme)
{
    lnf.setTheme(theme);
    currentPalette = lnf.getCurrentPalette();

    scope.setPalette(currentPalette);
    manualAccentBtn.setPalette(currentPalette);
    sequencerPanel.setPalette(currentPalette);
    miniKeyboard.setPalette(currentPalette);

    for (auto* k : { knobTune.get(), knobOverdrive.get(), knobCutoff.get(), knobResonance.get(),
                     knobEnvMod.get(), knobFilterTrack.get(), knobFilterFm.get(), knobSoftAttack.get(),
                     knobNormalDecay.get(), knobAccentDecay.get(), knobAccent.get(), knobSlideTime.get(),
                     knobVolume.get() })
    {
        if (k) k->setPalette(currentPalette);
    }

    for (auto* s : { swWaveform.get(), swSubOscOn.get(), swSubOscLevel.get(),
                     swSweepSpeed.get(), swAccentSweep.get(), swMuffler.get() })
    {
        if (s) s->setPalette(currentPalette);
    }

    sendLookAndFeelChange();
    repaint();
}

void TD3MOAudioProcessorEditor::timerCallback()
{
    scope.refresh();
    const float accGlow = processor.isManualAccentHeld()
        ? 1.0f
        : processor.getEngine().getAccentLed();
    manualAccentBtn.setLedGlow(accGlow);
    if (std::abs(accGlow - liveAccentGlow) > 0.02f)
    {
        liveAccentGlow = accGlow;
        repaint(10, 2, 62, 60);
    }
    sequencerPanel.refreshPlayhead();

    // Keep hardware switches synced with DAW automation / presets
    for (auto* s : { swWaveform.get(), swSubOscOn.get(), swSubOscLevel.get(),
                     swSweepSpeed.get(), swAccentSweep.get(), swMuffler.get() })
    {
        if (s) s->syncFromParam();
    }
}

void TD3MOAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();

    // Brushed / anodized chassis background gradient
    juce::ColourGradient chassisGrad(currentPalette.chassisTop, 0.0f, 0.0f,
                                     currentPalette.chassisBottom, 0.0f, b.getHeight(), false);
    g.setGradientFill(chassisGrad);
    g.fillAll();

    // Subtle horizontal brushed-metal texture lines
    g.setColour(juce::Colours::black.withAlpha(0.03f));
    for (int y = 0; y < getHeight(); y += 3)
        g.drawHorizontalLine(y, 0.0f, b.getWidth());

    // Top dark header strip
    const auto headerRect = b.withHeight(62.0f);
    g.setColour(currentPalette.headerFill);
    g.fillRect(headerRect);
    g.setColour(currentPalette.accentColor);
    g.fillRect(0.0f, headerRect.getBottom() - 2.5f, b.getWidth(), 2.5f);

    // Custom Acid-Drip trim hanging beneath the header bar
    td3mo::ui::drawHeaderAcidDrips(g, headerRect.getBottom() - 1.0f, b.getWidth(), currentPalette.accentColor);

    // Original Reactive Evil Acid Face Emblem (eyes glow brighter crimson on Accent!)
    td3mo::ui::drawEvilAcidFace(g, juce::Rectangle<float>(12.0f, 4.0f, 54.0f, 54.0f),
                                currentPalette, liveAccentGlow, false);

    // Original IP-Safe Hardware Branding: MO-3 ACID "MODDED OUT"
    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(22.0f, juce::Font::bold));
    g.drawText("MO-3 ACID", 70, 7, 122, 28, juce::Justification::centredLeft, false);

    // "MODDED OUT" pill badge
    const juce::Rectangle<float> moBadge(192.0f, 12.0f, 78.0f, 18.0f);
    g.setColour(currentPalette.accentColor);
    g.fillRoundedRectangle(moBadge, 3.0f);
    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
    g.drawText("MODDED OUT", moBadge, juce::Justification::centred, false);

    g.setColour(juce::Colours::white.withAlpha(0.65f));
    g.setFont(juce::FontOptions(9.8f, juce::Font::plain));
    g.drawText("DEVIL-MOD ANALOG BASS LINE", 70, 36, 200, 16, juce::Justification::centredLeft, false);

    // Helper to draw silkscreened synth hardware module boxes
    auto drawModule = [&](const juce::Rectangle<float>& r, const char* title, const char* tag)
    {
        g.setColour(currentPalette.panelFill);
        g.fillRoundedRectangle(r, 7.0f);
        g.setColour(currentPalette.panelBorder.withAlpha(0.80f));
        g.drawRoundedRectangle(r.reduced(0.5f), 7.0f, 1.4f);

        // Module header bar
        const auto hdr = r.withHeight(22.0f);
        g.setColour(currentPalette.headerFill);
        g.fillRoundedRectangle(hdr.getX(), hdr.getY(), hdr.getWidth(), hdr.getHeight(), 6.0f);
        g.fillRect(hdr.getX(), hdr.getBottom() - 6.0f, hdr.getWidth(), 6.0f);

        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText(title, hdr.reduced(10.0f, 0.0f), juce::Justification::centredLeft, false);

        if (tag && tag[0] != '\0')
        {
            g.setColour(currentPalette.accentColor);
            g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
            g.drawText(tag, hdr.reduced(10.0f, 0.0f), juce::Justification::centredRight, false);
        }
    };

    drawModule(panelVco,  "VCO & SUB",        "4x OS");
    drawModule(panelVcf,  "VCF DIODE LADDER", "18dB ZDF");
    drawModule(panelEnv,  "ENVELOPE & SLIDE", "DEVIL MODS");
    drawModule(panelMods, "MODS & OUTPUT",    "MUFFLER");

    // Subtle screen-printed Evil Acid Face watermark integrated into the VCF panel
    {
        juce::Graphics::ScopedSaveState clipGuard(g);
        g.reduceClipRegion(panelVcf.reduced(2.0f).withTrimmedTop(22.0f).toNearestInt());
        td3mo::ui::drawEvilAcidFace(g,
                                    panelVcf.withTrimmedTop(30.0f).withSizeKeepingCentre(210.0f, 210.0f),
                                    currentPalette, 0.0f, true);
    }

    // Subtle footer hint
    g.setColour(currentPalette.textMuted);
    g.setFont(juce::FontOptions(9.5f, juce::Font::plain));
    g.drawText("MIDI: Vel>=100 Accent | Legato Slide | CC74 Cutoff | CC71 Res  |  Shift+Click Keys for Accent",
               14, getHeight() - 16, getWidth() - 28, 14, juce::Justification::centred, false);
}

void TD3MOAudioProcessorEditor::resized()
{
    const int W = getWidth();

    // Header row (y = 0..62)
    presetBox.setBounds(282, 16, 170, 28);
    themeBox.setBounds(458, 16, 114, 28);
    scope.setBounds(584, 8, 354, 44);
    manualAccentBtn.setBounds(W - 124, 14, 108, 32);

    // Synth faceplate module panels (y = 74..394, height = 314)
    const int topY = 74;
    const int modH = 314;
    const int gap  = 10;
    const int padX = 14;

    const int vcoW  = 216;
    const int vcfW  = 302;
    const int envW  = 282;
    const int modsW = W - padX * 2 - vcoW - vcfW - envW - gap * 3;

    panelVco  = juce::Rectangle<float>(static_cast<float>(padX), static_cast<float>(topY), static_cast<float>(vcoW), static_cast<float>(modH));
    panelVcf  = juce::Rectangle<float>(panelVco.getRight() + gap, static_cast<float>(topY), static_cast<float>(vcfW), static_cast<float>(modH));
    panelEnv  = juce::Rectangle<float>(panelVcf.getRight() + gap, static_cast<float>(topY), static_cast<float>(envW), static_cast<float>(modH));
    panelMods = juce::Rectangle<float>(panelEnv.getRight() + gap, static_cast<float>(topY), static_cast<float>(modsW), static_cast<float>(modH));

    // --- 1. VCO & SUB layout ---
    {
        auto area = panelVco.toNearestInt().reduced(10, 8);
        area.removeFromTop(24);
        auto topRow = area.removeFromTop(126);
        knobTune->setBounds(topRow.removeFromLeft(topRow.getWidth() / 2).reduced(4));
        knobOverdrive->setBounds(topRow.reduced(4));

        area.removeFromTop(10);
        auto swRow = area.removeFromTop(112);
        const int swW = swRow.getWidth() / 3;
        swWaveform->setBounds(swRow.removeFromLeft(swW).reduced(2));
        swSubOscOn->setBounds(swRow.removeFromLeft(swW).reduced(2));
        swSubOscLevel->setBounds(swRow.reduced(2));
    }

    // --- 2. VCF DIODE LADDER layout ---
    {
        auto area = panelVcf.toNearestInt().reduced(10, 8);
        area.removeFromTop(24);
        // Hero row: Cut Off, Resonance, Env Mod
        auto heroRow = area.removeFromTop(136);
        const int kW = heroRow.getWidth() / 3;
        knobCutoff->setBounds(heroRow.removeFromLeft(kW).reduced(2));
        knobResonance->setBounds(heroRow.removeFromLeft(kW).reduced(2));
        knobEnvMod->setBounds(heroRow.reduced(2));

        area.removeFromTop(10);
        // Bottom Mod row: Filter Track & Filter FM
        auto subRow = area.removeFromTop(114).reduced(34, 0);
        knobFilterTrack->setBounds(subRow.removeFromLeft(subRow.getWidth() / 2).reduced(6));
        knobFilterFm->setBounds(subRow.reduced(6));
    }

    // --- 3. ENVELOPE & SLIDE layout ---
    {
        auto area = panelEnv.toNearestInt().reduced(10, 8);
        area.removeFromTop(24);
        auto row1 = area.removeFromTop(128);
        const int kW = row1.getWidth() / 3;
        knobSoftAttack->setBounds(row1.removeFromLeft(kW).reduced(2));
        knobNormalDecay->setBounds(row1.removeFromLeft(kW).reduced(2));
        knobAccentDecay->setBounds(row1.reduced(2));

        area.removeFromTop(14);
        auto row2 = area.removeFromTop(116).reduced(24, 0);
        knobAccent->setBounds(row2.removeFromLeft(row2.getWidth() / 2).reduced(6));
        knobSlideTime->setBounds(row2.reduced(6));
    }

    // --- 4. MODS & OUTPUT layout ---
    {
        auto area = panelMods.toNearestInt().reduced(10, 8);
        area.removeFromTop(24);
        auto swRow = area.removeFromTop(120);
        const int swW = swRow.getWidth() / 3;
        swSweepSpeed->setBounds(swRow.removeFromLeft(swW).reduced(1));
        swAccentSweep->setBounds(swRow.removeFromLeft(swW).reduced(1));
        swMuffler->setBounds(swRow.reduced(1));

        area.removeFromTop(12);
        auto volRow = area.removeFromTop(124).withSizeKeepingCentre(120, 120);
        knobVolume->setBounds(volRow);
    }

    // --- 5. 16-Step Sequencer Panel (y = 398..582) ---
    sequencerPanel.setBounds(padX, topY + modH + 10, W - padX * 2, 184);

    // --- 6. Mini Audition Keyboard (y = 590..646) ---
    miniKeyboard.setBounds(padX, topY + modH + 10 + 184 + 8, W - padX * 2, 54);
}
