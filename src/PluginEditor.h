#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "ui/TD3MOLookAndFeel.h"
#include "ui/EvilAcidArt.h"
#include "ui/ScopeComponent.h"
#include "ui/SequencerComponent.h"
#include <array>
#include <memory>

class TD3MOAudioProcessorEditor : public juce::AudioProcessorEditor,
                                  private juce::Timer
{
public:
    explicit TD3MOAudioProcessorEditor(TD3MOAudioProcessor& processor);
    ~TD3MOAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void applySelectedTheme(td3mo::ui::ChassisTheme theme);

    /**
     * Momentary push-button for TD-3-MO Manual Accent trigger.
     */
    class ManualAccentButton : public juce::Component
    {
    public:
        explicit ManualAccentButton(TD3MOAudioProcessor& p) : proc(p) {}
        void setPalette(const td3mo::ui::ThemePalette& pal) { palette = pal; repaint(); }
        void setLedGlow(float glow) { ledGlow = glow; repaint(); }

        void paint(juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat().reduced(1.0f);
            const bool active = isHeld || ledGlow > 0.25f;

            g.setColour(isHeld ? palette.ledOn : palette.headerFill);
            g.fillRoundedRectangle(b, 5.0f);
            g.setColour(active ? palette.ledOn : palette.panelBorder);
            g.drawRoundedRectangle(b, 5.0f, 1.5f);

            // Red LED dot on left
            const float ledD = 9.0f;
            const float ledX = b.getX() + 10.0f;
            const float ledY = b.getCentreY() - ledD * 0.5f;
            if (active)
            {
                g.setColour(palette.ledOn.withAlpha(0.40f));
                g.fillEllipse(ledX - 3.0f, ledY - 3.0f, ledD + 6.0f, ledD + 6.0f);
            }
            g.setColour(active ? palette.ledOn : palette.ledOff);
            g.fillEllipse(ledX, ledY, ledD, ledD);

            g.setColour(juce::Colours::white);
            g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
            g.drawText("ACCENT", b.withLeft(ledX + ledD + 4.0f), juce::Justification::centred, false);
        }

        void mouseDown(const juce::MouseEvent&) override
        {
            isHeld = true;
            proc.setManualAccent(true);
            repaint();
        }
        void mouseUp(const juce::MouseEvent&) override
        {
            isHeld = false;
            proc.setManualAccent(false);
            repaint();
        }

    private:
        TD3MOAudioProcessor& proc;
        bool isHeld = false;
        float ledGlow = 0.0f;
        td3mo::ui::ThemePalette palette = td3mo::ui::getPalette(td3mo::ui::ChassisTheme::AcidYellow);
    };

    /**
     * Compact 13-key TB-303/TD-3-MO style audition keyboard (C2..C3).
     * Left-click plays note, Shift-click or Right-click triggers accented note.
     */
    class MiniKeyboardStrip : public juce::Component
    {
    public:
        explicit MiniKeyboardStrip(TD3MOAudioProcessor& p) : proc(p) {}
        void setPalette(const td3mo::ui::ThemePalette& pal) { palette = pal; repaint(); }

        void paint(juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat();
            g.setColour(palette.headerFill);
            g.fillRoundedRectangle(b, 5.0f);

            const auto keysArea = b.reduced(6.0f, 5.0f);
            static const int whiteNotes[8] = { 0, 2, 4, 5, 7, 9, 11, 12 };
            static const char* whiteLabels[8] = { "C2","D","E","F","G","A","B","C3" };
            const float wW = keysArea.getWidth() / 8.0f;

            // Draw white keys
            for (int i = 0; i < 8; ++i)
            {
                const int midi = 36 + whiteNotes[i];
                const bool down = (midi == heldMidiNote);
                const auto kr = juce::Rectangle<float>(keysArea.getX() + static_cast<float>(i) * wW + 1.5f,
                                                       keysArea.getY(), wW - 3.0f, keysArea.getHeight());
                g.setColour(down ? palette.accentColor : juce::Colour(0xffe9ecf0));
                g.fillRoundedRectangle(kr, 3.0f);
                g.setColour(down ? juce::Colours::white : juce::Colour(0xff2a2d33));
                g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
                g.drawText(whiteLabels[i], kr.withTop(kr.getBottom() - 15.0f), juce::Justification::centred, false);
            }

            // Draw black keys (C#, D#, F#, G#, A#)
            static const int blackPos[5]   = { 0, 1, 3, 4, 5 };
            static const int blackNotes[5] = { 1, 3, 6, 8, 10 };
            const float bW = wW * 0.56f;
            const float bH = keysArea.getHeight() * 0.58f;
            for (int i = 0; i < 5; ++i)
            {
                const int midi = 36 + blackNotes[i];
                const bool down = (midi == heldMidiNote);
                const float bx = keysArea.getX() + (static_cast<float>(blackPos[i]) + 1.0f) * wW - bW * 0.5f;
                const auto kr = juce::Rectangle<float>(bx, keysArea.getY(), bW, bH);
                g.setColour(down ? palette.accentColor.brighter(0.15f) : juce::Colour(0xff181a1f));
                g.fillRoundedRectangle(kr, 3.0f);
                g.setColour(juce::Colours::white.withAlpha(0.15f));
                g.drawRoundedRectangle(kr, 3.0f, 0.8f);
            }
        }

        void mouseDown(const juce::MouseEvent& e) override
        {
            const int note = hitTestNote(e.position);
            if (note >= 0)
            {
                heldMidiNote = note;
                const bool acc = e.mods.isRightButtonDown() || e.mods.isShiftDown();
                proc.triggerUiNote(note, true, acc);
                repaint();
            }
        }

        void mouseUp(const juce::MouseEvent&) override
        {
            if (heldMidiNote >= 0)
            {
                proc.triggerUiNote(heldMidiNote, false, false);
                heldMidiNote = -1;
                repaint();
            }
        }

    private:
        int hitTestNote(juce::Point<float> pt) const
        {
            const auto keysArea = getLocalBounds().toFloat().reduced(6.0f, 5.0f);
            if (!keysArea.contains(pt)) return -1;
            const float wW = keysArea.getWidth() / 8.0f;

            // Check black keys first
            static const int blackPos[5]   = { 0, 1, 3, 4, 5 };
            static const int blackNotes[5] = { 1, 3, 6, 8, 10 };
            const float bW = wW * 0.56f;
            const float bH = keysArea.getHeight() * 0.58f;
            for (int i = 0; i < 5; ++i)
            {
                const float bx = keysArea.getX() + (static_cast<float>(blackPos[i]) + 1.0f) * wW - bW * 0.5f;
                if (juce::Rectangle<float>(bx, keysArea.getY(), bW, bH).contains(pt))
                    return 36 + blackNotes[i];
            }

            static const int whiteNotes[8] = { 0, 2, 4, 5, 7, 9, 11, 12 };
            const int wi = std::clamp(static_cast<int>((pt.x - keysArea.getX()) / wW), 0, 7);
            return 36 + whiteNotes[wi];
        }

        TD3MOAudioProcessor& proc;
        int heldMidiNote = -1;
        td3mo::ui::ThemePalette palette = td3mo::ui::getPalette(td3mo::ui::ChassisTheme::AcidYellow);
    };

    TD3MOAudioProcessor& processor;
    td3mo::ui::TD3MOLookAndFeel lnf;
    td3mo::ui::ThemePalette currentPalette;

    // Header controls
    juce::ComboBox presetBox;
    juce::ComboBox themeBox;
    td3mo::ui::ScopeComponent scope;
    ManualAccentButton manualAccentBtn;

    // Rotary Knobs
    std::unique_ptr<td3mo::ui::LabeledKnob> knobTune, knobOverdrive;
    std::unique_ptr<td3mo::ui::LabeledKnob> knobCutoff, knobResonance, knobEnvMod, knobFilterTrack, knobFilterFm;
    std::unique_ptr<td3mo::ui::LabeledKnob> knobSoftAttack, knobNormalDecay, knobAccentDecay, knobAccent, knobSlideTime;
    std::unique_ptr<td3mo::ui::LabeledKnob> knobVolume;

    // Hardware Multi-Position Switches
    std::unique_ptr<td3mo::ui::HardwareSwitch> swWaveform, swSubOscOn, swSubOscLevel;
    std::unique_ptr<td3mo::ui::HardwareSwitch> swSweepSpeed, swAccentSweep, swMuffler;

    // Sequencer & Mini Keyboard
    td3mo::ui::SequencerComponent sequencerPanel;
    MiniKeyboardStrip miniKeyboard;

    // Cached panel rectangles for silkscreen borders
    juce::Rectangle<float> panelVco, panelVcf, panelEnv, panelMods;
    float liveAccentGlow = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TD3MOAudioProcessorEditor)
};
