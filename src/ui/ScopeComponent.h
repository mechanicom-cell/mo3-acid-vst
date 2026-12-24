#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../dsp/TD3MOEngine.h"
#include "TD3MOLookAndFeel.h"
#include <array>

namespace td3mo::ui
{
    /**
     * Compact OLED-style real-time audio oscilloscope and voice telemetry display
     * showing live waveform, filter cutoff Hz, active MIDI note, and Accent/Slide LEDs.
     */
    class ScopeComponent : public juce::Component
    {
    public:
        explicit ScopeComponent(td3mo::dsp::TD3MOEngine& eng) : engine(eng) {}

        void setPalette(const ThemePalette& p)
        {
            palette = p;
            repaint();
        }

        void refresh()
        {
            engine.copyScopeBuffer(samples);
            cutoffHz  = engine.getCutoffHzReadout();
            accentLed = engine.getAccentLed();
            slideLed  = engine.getSlideLed();
            midiNote  = engine.getActiveMidiNote();
            repaint();
        }

        void paint(juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat();

            // OLED bezel
            g.setColour(palette.scopeBg);
            g.fillRoundedRectangle(b, 5.0f);
            g.setColour(juce::Colours::white.withAlpha(0.14f));
            g.drawRoundedRectangle(b.reduced(0.5f), 5.0f, 1.0f);

            // Subtle scope graticule
            g.setColour(juce::Colours::white.withAlpha(0.06f));
            g.drawHorizontalLine(static_cast<int>(b.getCentreY()), b.getX() + 4.0f, b.getRight() - 4.0f);
            for (int i = 1; i < 4; ++i)
            {
                const float gx = b.getX() + b.getWidth() * (static_cast<float>(i) / 4.0f);
                g.drawVerticalLine(static_cast<int>(gx), b.getY() + 4.0f, b.getBottom() - 4.0f);
            }

            // Triggered waveform trace (find rising zero-crossing for stable view)
            int startIdx = 0;
            for (int i = 1; i < td3mo::dsp::TD3MOEngine::kScopeSize / 2; ++i)
            {
                if (samples[static_cast<size_t>(i - 1)] <= 0.0f && samples[static_cast<size_t>(i)] > 0.0f)
                {
                    startIdx = i;
                    break;
                }
            }

            const int drawCount = td3mo::dsp::TD3MOEngine::kScopeSize / 2;
            const auto traceRect = b.reduced(6.0f, 12.0f);
            juce::Path trace;
            for (int i = 0; i < drawCount; ++i)
            {
                const float x = traceRect.getX() + (static_cast<float>(i) / static_cast<float>(drawCount - 1)) * traceRect.getWidth();
                const float s = std::clamp(samples[static_cast<size_t>(startIdx + i)], -1.0f, 1.0f);
                const float y = traceRect.getCentreY() - s * (traceRect.getHeight() * 0.46f);
                if (i == 0) trace.startNewSubPath(x, y);
                else trace.lineTo(x, y);
            }

            // Phosphor glow + bright core
            g.setColour(palette.scopeTrace.withAlpha(0.28f));
            g.strokePath(trace, juce::PathStrokeType(3.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(palette.scopeTrace);
            g.strokePath(trace, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            // Top telemetry bar: Note + Cutoff Hz
            static const char* noteNames[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
            const int noteIdx = ((midiNote % 12) + 12) % 12;
            const int oct = (midiNote / 12) - 1;
            const juce::String noteStr = juce::String(noteNames[noteIdx]) + juce::String(oct);

            juce::String cutStr;
            if (cutoffHz >= 1000.0f)
                cutStr = juce::String(cutoffHz / 1000.0f, 1) + "kHz";
            else
                cutStr = juce::String(static_cast<int>(cutoffHz)) + "Hz";

            g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
            g.setColour(juce::Colours::white.withAlpha(0.75f));
            g.drawText(noteStr + "  VCF " + cutStr,
                       b.reduced(6.0f, 2.0f).withHeight(12.0f), juce::Justification::centredLeft, false);

            // Bottom-right ACC / SLD indicators
            auto drawMiniLed = [&](float rx, const char* lbl, float brightness, juce::Colour col)
            {
                const float ly = b.getBottom() - 10.0f;
                g.setColour(col.withAlpha(0.2f + 0.8f * brightness));
                g.fillEllipse(rx, ly, 6.0f, 6.0f);
                g.setColour(juce::Colours::white.withAlpha(0.45f + 0.50f * brightness));
                g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
                g.drawText(lbl, juce::Rectangle<float>(rx + 8.0f, ly - 2.0f, 24.0f, 10.0f),
                           juce::Justification::centredLeft, false);
            };
            drawMiniLed(b.getRight() - 68.0f, "ACC", accentLed, juce::Colour(0xffff331f));
            drawMiniLed(b.getRight() - 34.0f, "SLD", slideLed ? 1.0f : 0.0f, juce::Colour(0xff22e68a));
        }

    private:
        td3mo::dsp::TD3MOEngine& engine;
        std::array<float, td3mo::dsp::TD3MOEngine::kScopeSize> samples{};
        float cutoffHz  = 450.0f;
        float accentLed = 0.0f;
        bool  slideLed  = false;
        int   midiNote  = 36;
        ThemePalette palette = getPalette(ChassisTheme::AcidYellow);
    };
}
