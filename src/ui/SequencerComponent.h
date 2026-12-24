#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../Parameters.h"
#include "../dsp/AcidSequencer.h"
#include "TD3MOLookAndFeel.h"

namespace td3mo::ui
{
    /**
     * Interactive 16-Step TB-303 / TD-3-MO Acid Sequencer Panel.
     * Each step column lets you directly edit:
     *  - Note (click/drag vertically through C..B)
     *  - Octave (-1 / 0 / +1)
     *  - Gate (NOTE / TIE / REST)
     *  - Accent (LED toggle)
     *  - Slide (LED toggle)
     */
    class SequencerComponent : public juce::Component
    {
    public:
        SequencerComponent(td3mo::dsp::AcidSequencer& seq,
                           juce::AudioProcessorValueTreeState& state)
            : sequencer(seq), apvts(state)
        {
            // Toolbar buttons
            playBtn.setButtonText("RUN / STOP");
            playBtn.setClickingTogglesState(true);
            addAndMakeVisible(playBtn);
            playAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
                apvts, td3mo::ParamIDs::seqPlay, playBtn);

            syncBtn.setButtonText("DAW SYNC");
            syncBtn.setClickingTogglesState(true);
            addAndMakeVisible(syncBtn);
            syncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
                apvts, td3mo::ParamIDs::seqHostSync, syncBtn);

            // Pattern selector
            const auto& pats = td3mo::dsp::AcidSequencer::getFactoryPatterns();
            for (int i = 0; i < static_cast<int>(pats.size()); ++i)
                patternBox.addItem(pats[static_cast<size_t>(i)].name, i + 1);
            patternBox.setSelectedId(1, juce::dontSendNotification);
            patternBox.onChange = [this]
            {
                const int idx = patternBox.getSelectedId() - 1;
                if (idx >= 0)
                {
                    sequencer.loadFactoryPattern(idx);
                    repaint();
                }
            };
            addAndMakeVisible(patternBox);

            randomBtn.setButtonText("RND ACID");
            randomBtn.onClick = [this]
            {
                sequencer.randomizeAcidPattern();
                repaint();
            };
            addAndMakeVisible(randomBtn);

            clearBtn.setButtonText("CLEAR");
            clearBtn.onClick = [this]
            {
                sequencer.clearPattern();
                repaint();
            };
            addAndMakeVisible(clearBtn);

            // Compact inline Tempo / Swing / Len / Trans sliders
            auto setupMiniSlider = [this](juce::Slider& s, const juce::String& suffix, int boxW, int decimals)
            {
                s.setSliderStyle(juce::Slider::LinearHorizontal);
                s.setTextBoxStyle(juce::Slider::TextBoxRight, false, boxW, 18);
                s.setTextValueSuffix(suffix);
                s.setNumDecimalPlacesToDisplay(decimals);
                addAndMakeVisible(s);
            };
            setupMiniSlider(tempoSlider, " BPM", 56, 0);
            setupMiniSlider(swingSlider, "%",    40, 0);
            setupMiniSlider(lenSlider,   " stp", 44, 0);
            setupMiniSlider(transSlider, " st",  38, 0);

            tempoAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                apvts, td3mo::ParamIDs::seqTempo, tempoSlider);
            swingAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                apvts, td3mo::ParamIDs::seqSwing, swingSlider);
            lenAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                apvts, td3mo::ParamIDs::seqLength, lenSlider);
            transAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                apvts, td3mo::ParamIDs::seqTranspose, transSlider);

            swingSlider.textFromValueFunction = [](double v)
            {
                return juce::String(static_cast<int>(std::lround(v * 100.0))) + "%";
            };
        }

        void setPalette(const ThemePalette& p)
        {
            palette = p;
            playBtn.setColour(juce::TextButton::buttonColourId, palette.headerFill);
            playBtn.setColour(juce::TextButton::buttonOnColourId, palette.accentColor);
            playBtn.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
            playBtn.setColour(juce::TextButton::textColourOnId, juce::Colours::white);

            syncBtn.setColour(juce::TextButton::buttonColourId, palette.headerFill);
            syncBtn.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff1e8e5a));
            syncBtn.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
            syncBtn.setColour(juce::TextButton::textColourOnId, juce::Colours::white);

            randomBtn.setColour(juce::TextButton::buttonColourId, palette.headerFill);
            randomBtn.setColour(juce::TextButton::textColourOffId, palette.knobPointer);
            clearBtn.setColour(juce::TextButton::buttonColourId, palette.headerFill);
            clearBtn.setColour(juce::TextButton::textColourOffId, juce::Colours::white);

            for (auto* s : { &tempoSlider, &swingSlider, &lenSlider, &transSlider })
            {
                s->setColour(juce::Slider::trackColourId, palette.accentColor);
                s->setColour(juce::Slider::thumbColourId, palette.knobPointer);
                s->setColour(juce::Slider::textBoxTextColourId, palette.textMain);
                s->setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            }
            repaint();
        }

        void refreshPlayhead()
        {
            const int cur = sequencer.getCurrentPlayStep();
            if (cur != displayedPlayStep)
            {
                displayedPlayStep = cur;
                repaint();
            }
        }

        void resized() override
        {
            auto top = getLocalBounds().reduced(8, 4).removeFromTop(26);
            playBtn.setBounds(top.removeFromLeft(88));
            top.removeFromLeft(6);
            syncBtn.setBounds(top.removeFromLeft(78));
            top.removeFromLeft(8);
            patternBox.setBounds(top.removeFromLeft(164));
            top.removeFromLeft(6);
            randomBtn.setBounds(top.removeFromLeft(72));
            top.removeFromLeft(4);
            clearBtn.setBounds(top.removeFromLeft(54));
            top.removeFromLeft(10);

            const int remW = top.getWidth();
            const int sW = std::max(70, remW / 4);
            tempoSlider.setBounds(top.removeFromLeft(sW + 24));
            swingSlider.setBounds(top.removeFromLeft(sW - 14));
            lenSlider.setBounds(top.removeFromLeft(sW - 6));
            transSlider.setBounds(top);
        }

        void paint(juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat();
            g.setColour(palette.panelFill);
            g.fillRoundedRectangle(b, 6.0f);
            g.setColour(palette.panelBorder.withAlpha(0.75f));
            g.drawRoundedRectangle(b.reduced(0.5f), 6.0f, 1.2f);

            // Row labels on the left of the 16-step matrix
            const auto grid = getGridBounds();
            const float labelW = 46.0f;
            const auto rowArea = juce::Rectangle<float>(b.getX() + 6.0f, grid.getY(), labelW - 4.0f, grid.getHeight());
            const char* rowNames[6] = { "STEP", "NOTE", "OCT", "GATE", "ACC", "SLD" };
            const float rowHeights[6] = { 16.0f, 26.0f, 20.0f, 22.0f, 20.0f, 20.0f };

            float ry = rowArea.getY();
            g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
            for (int r = 0; r < 6; ++r)
            {
                g.setColour(palette.textMuted);
                g.drawText(rowNames[r], juce::Rectangle<float>(rowArea.getX(), ry, rowArea.getWidth(), rowHeights[r]),
                           juce::Justification::centredRight, false);
                ry += rowHeights[r] + 2.0f;
            }

            // Draw 16 step columns
            static const char* noteNames[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
            const int activeLen = static_cast<int>(std::lround(
                apvts.getRawParameterValue(td3mo::ParamIDs::seqLength)->load(std::memory_order_relaxed)));

            const float colW = grid.getWidth() / 16.0f;
            for (int i = 0; i < 16; ++i)
            {
                const auto st = sequencer.getStep(i);
                const bool isPlaying = (i == displayedPlayStep);
                const bool inLen = (i < activeLen);
                const float cx = grid.getX() + static_cast<float>(i) * colW;
                const float pad = 2.0f;
                const float cellW = colW - pad * 2.0f;

                // Beat grouping background (subtle alternating 4-step tint)
                const bool beatGroup = ((i / 4) % 2) == 1;
                g.setColour(beatGroup ? palette.panelBorder.withAlpha(0.08f) : juce::Colours::transparentBlack);
                g.fillRoundedRectangle(cx + 1.0f, grid.getY(), colW - 2.0f, grid.getHeight(), 3.0f);

                const float alpha = inLen ? 1.0f : 0.36f;
                float cy = grid.getY();

                // Row 0: Step number + Playhead LED
                {
                    const auto r0 = juce::Rectangle<float>(cx + pad, cy, cellW, rowHeights[0]);
                    if (isPlaying)
                    {
                        g.setColour(palette.ledOn);
                        g.fillRoundedRectangle(r0, 3.0f);
                        g.setColour(juce::Colours::white);
                    }
                    else
                    {
                        g.setColour(palette.textMuted.withAlpha(alpha));
                    }
                    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
                    g.drawText(juce::String(i + 1), r0, juce::Justification::centred, false);
                    cy += rowHeights[0] + 2.0f;
                }

                // Row 1: Note cell (click/drag up-down)
                {
                    const auto r1 = juce::Rectangle<float>(cx + pad, cy, cellW, rowHeights[1]);
                    const bool isRest = (st.gate == td3mo::dsp::StepGate::Rest);
                    g.setColour((isRest ? palette.headerFill.withAlpha(0.35f) : palette.headerFill).withAlpha(alpha));
                    g.fillRoundedRectangle(r1, 3.5f);
                    if (isPlaying)
                    {
                        g.setColour(palette.accentColor);
                        g.drawRoundedRectangle(r1, 3.5f, 1.5f);
                    }
                    g.setColour((isRest ? juce::Colours::grey : palette.knobPointer).withAlpha(alpha));
                    g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
                    g.drawText(noteNames[std::clamp(st.note, 0, 11)], r1, juce::Justification::centred, false);
                    cy += rowHeights[1] + 2.0f;
                }

                // Row 2: Octave (-1 / 0 / +1)
                {
                    const auto r2 = juce::Rectangle<float>(cx + pad, cy, cellW, rowHeights[2]);
                    const juce::String octText = (st.octave < 0) ? "DN" : (st.octave > 0 ? "UP" : "--");
                    const auto col = (st.octave != 0) ? palette.headerFill.brighter(0.12f) : palette.stepCellBg;
                    g.setColour(col.withAlpha(alpha));
                    g.fillRoundedRectangle(r2, 3.0f);
                    g.setColour(palette.panelBorder.withAlpha(0.45f * alpha));
                    g.drawRoundedRectangle(r2, 3.0f, 0.8f);
                    g.setColour((st.octave != 0 ? juce::Colours::white : palette.textMain).withAlpha(alpha));
                    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
                    g.drawText(octText, r2, juce::Justification::centred, false);
                    cy += rowHeights[2] + 2.0f;
                }

                // Row 3: Gate (NOTE / TIE / REST)
                {
                    const auto r3 = juce::Rectangle<float>(cx + pad, cy, cellW, rowHeights[3]);
                    juce::Colour bg = palette.stepCellBg;
                    juce::Colour fg = palette.textMain;
                    juce::String lbl = "RST";
                    if (st.gate == td3mo::dsp::StepGate::Note)
                    {
                        bg = palette.headerFill;
                        fg = juce::Colour(0xff52f29b);
                        lbl = "ON";
                    }
                    else if (st.gate == td3mo::dsp::StepGate::Tie)
                    {
                        bg = juce::Colour(0xff2a4858);
                        fg = juce::Colour(0xff7dd8ff);
                        lbl = "TIE";
                    }
                    g.setColour(bg.withAlpha(alpha));
                    g.fillRoundedRectangle(r3, 3.0f);
                    g.setColour(fg.withAlpha(alpha));
                    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
                    g.drawText(lbl, r3, juce::Justification::centred, false);
                    cy += rowHeights[3] + 2.0f;
                }

                // Row 4: Accent toggle LED
                {
                    const auto r4 = juce::Rectangle<float>(cx + pad, cy, cellW, rowHeights[4]);
                    g.setColour((st.accent ? palette.ledOn : palette.headerFill.withAlpha(0.45f)).withAlpha(alpha));
                    g.fillRoundedRectangle(r4, 3.0f);
                    g.setColour((st.accent ? juce::Colours::white : palette.textMuted).withAlpha(alpha));
                    g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
                    g.drawText("A", r4, juce::Justification::centred, false);
                    cy += rowHeights[4] + 2.0f;
                }

                // Row 5: Slide toggle LED
                {
                    const auto r5 = juce::Rectangle<float>(cx + pad, cy, cellW, rowHeights[5]);
                    const juce::Colour sldCol(0xff1fc97b);
                    g.setColour((st.slide ? sldCol : palette.headerFill.withAlpha(0.45f)).withAlpha(alpha));
                    g.fillRoundedRectangle(r5, 3.0f);
                    g.setColour((st.slide ? juce::Colours::black : palette.textMuted).withAlpha(alpha));
                    g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
                    g.drawText("S", r5, juce::Justification::centred, false);
                }
            }
        }

        void mouseDown(const juce::MouseEvent& e) override
        {
            const auto grid = getGridBounds();
            if (!grid.contains(e.position))
                return;

            const int col = std::clamp(static_cast<int>((e.position.x - grid.getX()) / (grid.getWidth() / 16.0f)), 0, 15);
            const float relY = e.position.y - grid.getY();

            // Row vertical ranges match rowHeights + 2px spacing
            int row = -1;
            const float rowHeights[6] = { 16.0f, 26.0f, 20.0f, 22.0f, 20.0f, 20.0f };
            float acc = 0.0f;
            for (int r = 0; r < 6; ++r)
            {
                if (relY >= acc && relY < acc + rowHeights[r] + 2.0f)
                {
                    row = r;
                    break;
                }
                acc += rowHeights[r] + 2.0f;
            }

            auto st = sequencer.getStep(col);
            dragStepCol = -1;

            if (row == 1) // Note: start vertical drag or click-step
            {
                dragStepCol = col;
                dragStartNote = st.note;
                dragStartY = e.position.y;
                if (e.mods.isRightButtonDown())
                {
                    st.note = (st.note + 11) % 12;
                    sequencer.setStep(col, st);
                    repaint();
                }
            }
            else if (row == 2) // Octave cycle: 0 -> +1 -> -1 -> 0
            {
                st.octave = (st.octave == 0) ? 1 : (st.octave == 1 ? -1 : 0);
                sequencer.setStep(col, st);
                repaint();
            }
            else if (row == 3) // Gate cycle: Note -> Rest -> Tie -> Note
            {
                if (st.gate == td3mo::dsp::StepGate::Note) st.gate = td3mo::dsp::StepGate::Rest;
                else if (st.gate == td3mo::dsp::StepGate::Rest) st.gate = td3mo::dsp::StepGate::Tie;
                else st.gate = td3mo::dsp::StepGate::Note;
                sequencer.setStep(col, st);
                repaint();
            }
            else if (row == 4) // Accent toggle
            {
                st.accent = !st.accent;
                sequencer.setStep(col, st);
                repaint();
            }
            else if (row == 5) // Slide toggle
            {
                st.slide = !st.slide;
                sequencer.setStep(col, st);
                repaint();
            }
        }

        void mouseDrag(const juce::MouseEvent& e) override
        {
            if (dragStepCol < 0) return;
            const int deltaSemis = static_cast<int>(std::lround((dragStartY - e.position.y) / 9.0f));
            auto st = sequencer.getStep(dragStepCol);
            const int newNote = ((dragStartNote + deltaSemis) % 12 + 12) % 12;
            if (newNote != st.note)
            {
                st.note = newNote;
                if (st.gate == td3mo::dsp::StepGate::Rest)
                    st.gate = td3mo::dsp::StepGate::Note;
                sequencer.setStep(dragStepCol, st);
                repaint();
            }
        }

        void mouseUp(const juce::MouseEvent& e) override
        {
            if (dragStepCol >= 0 && std::abs(e.position.y - dragStartY) < 4.0f && !e.mods.isRightButtonDown())
            {
                // Single click on Note increments semitone
                auto st = sequencer.getStep(dragStepCol);
                st.note = (st.note + 1) % 12;
                sequencer.setStep(dragStepCol, st);
                repaint();
            }
            dragStepCol = -1;
        }

    private:
        juce::Rectangle<float> getGridBounds() const
        {
            auto b = getLocalBounds().toFloat().reduced(8.0f, 6.0f);
            b.removeFromTop(32.0f);
            b.removeFromLeft(46.0f);
            return b;
        }

        td3mo::dsp::AcidSequencer& sequencer;
        juce::AudioProcessorValueTreeState& apvts;

        juce::TextButton playBtn, syncBtn, randomBtn, clearBtn;
        juce::ComboBox patternBox;
        juce::Slider tempoSlider, swingSlider, lenSlider, transSlider;

        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> playAtt, syncAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tempoAtt, swingAtt, lenAtt, transAtt;

        int displayedPlayStep = -1;
        int dragStepCol = -1;
        int dragStartNote = 0;
        float dragStartY = 0.0f;

        ThemePalette palette = getPalette(ChassisTheme::AcidYellow);
    };
}
