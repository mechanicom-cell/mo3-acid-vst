#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

namespace td3mo::ui
{
    enum class ChassisTheme : int
    {
        AcidYellow = 0, // TD-3-MO-AM
        Silver     = 1, // TD-3-MO-SR
        StealthBlk = 2  // TD-3-MO-BK
    };

    struct ThemePalette
    {
        juce::Colour chassisTop;
        juce::Colour chassisBottom;
        juce::Colour panelFill;
        juce::Colour panelBorder;
        juce::Colour headerFill;
        juce::Colour textMain;
        juce::Colour textMuted;
        juce::Colour accentColor;     // Badge / highlight color
        juce::Colour ledOn;
        juce::Colour ledOff;
        juce::Colour knobOuter;
        juce::Colour knobCap;
        juce::Colour knobPointer;
        juce::Colour knobArcTrack;
        juce::Colour knobArcFill;
        juce::Colour scopeBg;
        juce::Colour scopeTrace;
        juce::Colour stepCellBg;
        juce::Colour stepCellActive;
    };

    inline ThemePalette getPalette(ChassisTheme theme)
    {
        switch (theme)
        {
            case ChassisTheme::Silver:
                return {
                    juce::Colour(0xffd2d6dc), // chassisTop (brushed silver)
                    juce::Colour(0xffaeb4bc), // chassisBottom
                    juce::Colour(0xffe1e4e8), // panelFill
                    juce::Colour(0xff525860), // panelBorder
                    juce::Colour(0xff23262b), // headerFill
                    juce::Colour(0xff141619), // textMain
                    juce::Colour(0xff464c54), // textMuted
                    juce::Colour(0xffd9381e), // accentColor (classic 303 red-orange)
                    juce::Colour(0xffff2b1a), // ledOn
                    juce::Colour(0xff4a1916), // ledOff
                    juce::Colour(0xff202328), // knobOuter
                    juce::Colour(0xff343840), // knobCap
                    juce::Colour(0xfff4f6f8), // knobPointer
                    juce::Colour(0xff7d848e), // knobArcTrack
                    juce::Colour(0xffd9381e), // knobArcFill
                    juce::Colour(0xff101418), // scopeBg
                    juce::Colour(0xffff5238), // scopeTrace
                    juce::Colour(0xffcfd4db), // stepCellBg
                    juce::Colour(0xffd9381e)  // stepCellActive
                };

            case ChassisTheme::StealthBlk:
                return {
                    juce::Colour(0xff1f2228), // chassisTop (matte anodized black)
                    juce::Colour(0xff14161a), // chassisBottom
                    juce::Colour(0xff262a31), // panelFill
                    juce::Colour(0xff444a56), // panelBorder
                    juce::Colour(0xff0d0f12), // headerFill
                    juce::Colour(0xffeef1f5), // textMain
                    juce::Colour(0xff9aa3b2), // textMuted
                    juce::Colour(0xffffb800), // accentColor (amber/acid gold)
                    juce::Colour(0xffff3b20), // ledOn
                    juce::Colour(0xff3e1814), // ledOff
                    juce::Colour(0xff111317), // knobOuter
                    juce::Colour(0xff252932), // knobCap
                    juce::Colour(0xffffc82c), // knobPointer
                    juce::Colour(0xff3b414c), // knobArcTrack
                    juce::Colour(0xffffb800), // knobArcFill
                    juce::Colour(0xff0a0d11), // scopeBg
                    juce::Colour(0xffffc424), // scopeTrace
                    juce::Colour(0xff1d2026), // stepCellBg
                    juce::Colour(0xffffb800)  // stepCellActive
                };

            case ChassisTheme::AcidYellow:
            default:
                return {
                    juce::Colour(0xfff4c618), // chassisTop (iconic TD-3-MO-AM Acid Yellow!)
                    juce::Colour(0xffd9a90c), // chassisBottom
                    juce::Colour(0xfffae06b), // panelFill (subtle lighter yellow plate)
                    juce::Colour(0xff24211a), // panelBorder (crisp black silkscreen)
                    juce::Colour(0xff191815), // headerFill
                    juce::Colour(0xff151410), // textMain
                    juce::Colour(0xff3e3928), // textMuted
                    juce::Colour(0xffe03219), // accentColor (acid red)
                    juce::Colour(0xffff2614), // ledOn
                    juce::Colour(0xff521912), // ledOff
                    juce::Colour(0xff171717), // knobOuter
                    juce::Colour(0xff2c2c2c), // knobCap
                    juce::Colour(0xffffd426), // knobPointer
                    juce::Colour(0xff9b7b12), // knobArcTrack
                    juce::Colour(0xff171717), // knobArcFill
                    juce::Colour(0xff111310), // scopeBg
                    juce::Colour(0xffffd426), // scopeTrace
                    juce::Colour(0xffe8bb18), // stepCellBg
                    juce::Colour(0xffe03219)  // stepCellActive
                };
        }
    }

    /**
     * Tactile hardware LookAndFeel for TD-3-MO knobs, combo boxes, and buttons.
     */
    class TD3MOLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        void setTheme(ChassisTheme t)
        {
            theme = t;
            palette = getPalette(t);
            setColour(juce::ComboBox::backgroundColourId, palette.headerFill);
            setColour(juce::ComboBox::textColourId, juce::Colours::white);
            setColour(juce::ComboBox::outlineColourId, palette.panelBorder);
            setColour(juce::ComboBox::arrowColourId, palette.accentColor);
            setColour(juce::PopupMenu::backgroundColourId, palette.headerFill);
            setColour(juce::PopupMenu::textColourId, juce::Colours::white);
            setColour(juce::PopupMenu::highlightedBackgroundColourId, palette.accentColor);
            setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
        }

        const ThemePalette& getCurrentPalette() const { return palette; }
        ChassisTheme getTheme() const { return theme; }

        void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                              float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                              juce::Slider& slider) override
        {
            const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                       static_cast<float>(width), static_cast<float>(height));
            const float diameter = std::min(bounds.getWidth(), bounds.getHeight()) - 6.0f;
            const float radius   = diameter * 0.5f;
            const auto  centre   = bounds.getCentre();
            const float angle    = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

            // Tick marks around outer ring (11 silkscreen ticks like TD-3-MO)
            const float tickOuter = radius + 2.5f;
            const float tickInner = radius - 2.5f;
            g.setColour(palette.textMain.withAlpha(0.70f));
            for (int i = 0; i <= 10; ++i)
            {
                const float frac = static_cast<float>(i) / 10.0f;
                const float a = rotaryStartAngle + frac * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
                const float len = (i == 0 || i == 5 || i == 10) ? 1.5f : 0.0f;
                const float x1 = centre.x + std::cos(a) * (tickInner - len);
                const float y1 = centre.y + std::sin(a) * (tickInner - len);
                const float x2 = centre.x + std::cos(a) * (tickOuter + 0.5f);
                const float y2 = centre.y + std::sin(a) * (tickOuter + 0.5f);
                g.drawLine(x1, y1, x2, y2, (i == 0 || i == 5 || i == 10) ? 1.5f : 1.0f);
            }

            // Active value arc
            const float arcRadius = radius - 1.5f;
            juce::Path bgArc;
            bgArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                                rotaryStartAngle, rotaryEndAngle, true);
            g.setColour(palette.knobArcTrack.withAlpha(0.35f));
            g.strokePath(bgArc, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            juce::Path valArc;
            valArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                                 rotaryStartAngle, angle, true);
            g.setColour(slider.isMouseOverOrDragging() ? palette.accentColor : palette.knobArcFill);
            g.strokePath(valArc, juce::PathStrokeType(2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            // Drop shadow
            const float knobR = radius * 0.78f;
            g.setColour(juce::Colours::black.withAlpha(0.40f));
            g.fillEllipse(centre.x - knobR + 1.5f, centre.y - knobR + 3.0f, knobR * 2.0f, knobR * 2.0f);

            // Outer knurled skirt
            juce::ColourGradient skirtGrad(palette.knobOuter.brighter(0.18f), centre.x - knobR, centre.y - knobR,
                                           palette.knobOuter.darker(0.35f), centre.x + knobR, centre.y + knobR, false);
            g.setGradientFill(skirtGrad);
            g.fillEllipse(centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);

            // Inner metallic/matte cap
            const float capR = knobR * 0.76f;
            juce::ColourGradient capGrad(palette.knobCap.brighter(0.14f), centre.x - capR * 0.6f, centre.y - capR * 0.6f,
                                         palette.knobCap.darker(0.28f), centre.x + capR, centre.y + capR, false);
            g.setGradientFill(capGrad);
            g.fillEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);

            g.setColour(juce::Colours::white.withAlpha(0.12f));
            g.drawEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 1.0f);

            // Pointer indicator stripe
            juce::Path pointer;
            const float pW = 2.6f;
            const float pLen = capR * 0.78f;
            pointer.addRoundedRectangle(-pW * 0.5f, -capR + 2.0f, pW, pLen, 1.2f);
            pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
            g.setColour(palette.knobPointer);
            g.fillPath(pointer);
        }

        void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                  const juce::Colour& backgroundColour,
                                  bool shouldDrawButtonAsHighlighted,
                                  bool shouldDrawButtonAsDown) override
        {
            auto b = button.getLocalBounds().toFloat().reduced(1.0f);
            auto col = backgroundColour;
            if (shouldDrawButtonAsDown) col = col.brighter(0.18f);
            else if (shouldDrawButtonAsHighlighted) col = col.brighter(0.08f);

            g.setColour(col);
            g.fillRoundedRectangle(b, 4.0f);
            g.setColour(palette.panelBorder.withAlpha(0.75f));
            g.drawRoundedRectangle(b, 4.0f, 1.2f);
        }

    private:
        ChassisTheme theme = ChassisTheme::AcidYellow;
        ThemePalette palette = getPalette(ChassisTheme::AcidYellow);
    };

    /**
     * Custom metallic 2-position or 3-position hardware toggle switch
     * (like the TD-3-MO Sub Osc, Sub Level, Sweep Speed, Accent Sweep, and Muffler switches!)
     */
    class HardwareSwitch : public juce::Component
    {
    public:
        HardwareSwitch(const juce::String& titleText,
                       const juce::StringArray& positionLabels,
                       juce::RangedAudioParameter* param)
            : title(titleText), labels(positionLabels), parameter(param)
        {
            setRepaintsOnMouseActivity(true);
            syncFromParam();
        }

        void setPalette(const ThemePalette& p)
        {
            palette = p;
            repaint();
        }

        void syncFromParam()
        {
            if (parameter == nullptr) return;
            const int numPos = std::max(2, labels.size());
            const float norm = parameter->getValue();
            const int idx = std::clamp(static_cast<int>(std::lround(norm * static_cast<float>(numPos - 1))), 0, numPos - 1);
            if (idx != currentIndex)
            {
                currentIndex = idx;
                repaint();
            }
        }

        void paint(juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat();

            // Title at top
            g.setColour(palette.textMain);
            g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
            g.drawText(title, b.withHeight(14.0f), juce::Justification::centred, false);

            const int numPos = std::max(2, labels.size());
            const float bodyY = 17.0f;
            const float bodyH = b.getHeight() - bodyY - 2.0f;
            const float swW = 18.0f;
            const float swX = b.getX() + 2.0f;
            const juce::Rectangle<float> slotRect(swX, bodyY + 2.0f, swW, bodyH - 4.0f);

            // Recessed metallic switch bezel
            g.setColour(juce::Colour(0xff14161a));
            g.fillRoundedRectangle(slotRect, 5.0f);
            g.setColour(palette.panelBorder.withAlpha(0.85f));
            g.drawRoundedRectangle(slotRect, 5.0f, 1.2f);

            // Switch bat/lever position (top = highest index, bottom = index 0, matching hardware!)
            const float frac = (numPos > 1)
                ? (1.0f - static_cast<float>(currentIndex) / static_cast<float>(numPos - 1))
                : 0.5f;
            const float knobH = (slotRect.getHeight() - 6.0f) / static_cast<float>(numPos) + 4.0f;
            const float knobY = slotRect.getY() + 3.0f + frac * (slotRect.getHeight() - 6.0f - knobH);
            const juce::Rectangle<float> batRect(slotRect.getX() + 2.5f, knobY, slotRect.getWidth() - 5.0f, knobH);

            // Chrome/metallic bat handle
            juce::ColourGradient batGrad(juce::Colour(0xffeceff3), batRect.getTopLeft(),
                                         juce::Colour(0xff7d8590), batRect.getBottomRight(), false);
            g.setGradientFill(batGrad);
            g.fillRoundedRectangle(batRect, 3.0f);
            g.setColour(juce::Colours::white.withAlpha(0.65f));
            g.drawLine(batRect.getX() + 2.0f, batRect.getCentreY(), batRect.getRight() - 2.0f, batRect.getCentreY(), 1.2f);

            // Position labels along right side (top = max index, bottom = 0)
            const float labelX = slotRect.getRight() + 4.0f;
            const float labelW = b.getRight() - labelX;
            const float rowH   = slotRect.getHeight() / static_cast<float>(numPos);
            for (int i = 0; i < numPos; ++i)
            {
                const int posIdx = (numPos - 1) - i; // top row = highest index
                const bool active = (posIdx == currentIndex);
                g.setColour(active ? palette.accentColor : palette.textMuted);
                g.setFont(juce::FontOptions(active ? 9.5f : 8.8f, active ? juce::Font::bold : juce::Font::plain));
                g.drawText(labels[posIdx],
                           juce::Rectangle<float>(labelX, slotRect.getY() + static_cast<float>(i) * rowH, labelW, rowH),
                           juce::Justification::centredLeft, false);
            }
        }

        void mouseDown(const juce::MouseEvent& e) override
        {
            if (parameter == nullptr) return;
            const int numPos = std::max(2, labels.size());
            const float bodyY = 19.0f;
            const float bodyH = std::max(10.0f, static_cast<float>(getHeight()) - bodyY - 4.0f);

            int nextIdx = currentIndex;
            if (e.mods.isRightButtonDown())
            {
                nextIdx = (currentIndex + 1) % numPos;
            }
            else
            {
                // Click directly on top/mid/bottom region OR cycle if clicking same spot
                const float relY = std::clamp((static_cast<float>(e.y) - bodyY) / bodyH, 0.0f, 0.999f);
                const int clickedRow = static_cast<int>(relY * static_cast<float>(numPos));
                const int targetIdx = (numPos - 1) - clickedRow;
                nextIdx = (targetIdx == currentIndex) ? ((currentIndex + 1) % numPos) : targetIdx;
            }

            currentIndex = std::clamp(nextIdx, 0, numPos - 1);
            const float norm = (numPos > 1)
                ? static_cast<float>(currentIndex) / static_cast<float>(numPos - 1)
                : 0.0f;
            parameter->beginChangeGesture();
            parameter->setValueNotifyingHost(norm);
            parameter->endChangeGesture();
            repaint();
        }

    private:
        juce::String title;
        juce::StringArray labels;
        juce::RangedAudioParameter* parameter = nullptr;
        int currentIndex = 0;
        ThemePalette palette = getPalette(ChassisTheme::AcidYellow);
    };

    /**
     * Labeled rotary knob wrapper with automatic APVTS attachment and live value tooltip.
     */
    class LabeledKnob : public juce::Component
    {
    public:
        LabeledKnob(const juce::String& labelText,
                    juce::AudioProcessorValueTreeState& apvts,
                    const juce::String& paramID,
                    bool isLarge = false)
            : title(labelText), large(isLarge)
        {
            slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                                       juce::MathConstants<float>::pi * 2.75f, true);
            slider.setPopupDisplayEnabled(true, false, nullptr);
            addAndMakeVisible(slider);

            attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramID, slider);
        }

        void setPalette(const ThemePalette& p)
        {
            palette = p;
            repaint();
        }

        void paint(juce::Graphics& g) override
        {
            const auto b = getLocalBounds();
            g.setColour(palette.textMain);
            g.setFont(juce::FontOptions(large ? 11.2f : 10.2f, juce::Font::bold));
            g.drawText(title, b.withTop(b.getHeight() - 16), juce::Justification::centred, false);
        }

        void resized() override
        {
            auto b = getLocalBounds();
            b.removeFromBottom(15);
            slider.setBounds(b);
        }

        juce::Slider& getSlider() { return slider; }

    private:
        juce::String title;
        bool large = false;
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        ThemePalette palette = getPalette(ChassisTheme::AcidYellow);
    };
}
