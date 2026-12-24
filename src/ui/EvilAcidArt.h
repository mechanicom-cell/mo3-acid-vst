#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "TD3MOLookAndFeel.h"
#include <cmath>

namespace td3mo::ui
{
    /**
     * 100% original custom vector artwork: "Evil Acid Face" emblem & acid-drip
     * screenprint trim created from scratch for the MO-3 Acid synth faceplate.
     *
     * Features:
     *  - Swept twin devil horns integrated into the acid emblem silhouette
     *  - Heavy V-slashed furrowed brows & narrowed menacing eyes
     *  - Live reactive glowing crimson/amber irises driven by Accent/Resonance
     *  - Wide jagged fanged grin with corner crease spikes
     *  - Asymmetric melting acid drips & screenprint ink splatters
     */
    inline void drawEvilAcidFace(juce::Graphics& g,
                                 juce::Rectangle<float> bounds,
                                 const ThemePalette& palette,
                                 float accentGlow,
                                 bool watermarkMode = false)
    {
        const float size = std::min(bounds.getWidth(), bounds.getHeight());
        if (size < 8.0f) return;

        const auto c = bounds.getCentre();
        const float r = size * 0.36f;

        juce::Graphics::ScopedSaveState ss(g);
        g.addTransform(juce::AffineTransform::translation(c.x, c.y));

        const float alpha = watermarkMode ? 0.13f : 1.0f;
        const juce::Colour inkCol = watermarkMode
            ? palette.textMain.withAlpha(alpha)
            : juce::Colour(0xff100f0d);
        const juce::Colour faceFill = watermarkMode
            ? juce::Colours::transparentBlack
            : ((palette.chassisTop.getBrightness() > 0.45f)
                   ? juce::Colour(0xfff5c914)  // Punchy acid yellow badge on light/yellow/silver
                   : juce::Colour(0xffffbe0b)); // Acid gold badge on Stealth Black
        const float glow = std::clamp(accentGlow, 0.0f, 1.0f);

        // --- 1. Swept Devil Horns rising from upper rim ---
        auto drawHorn = [&](float sign)
        {
            juce::Path horn;
            horn.startNewSubPath(sign * r * 0.42f, -r * 0.84f);
            horn.quadraticTo(sign * r * 0.86f, -r * 1.10f, sign * r * 0.96f, -r * 1.38f);
            horn.quadraticTo(sign * r * 1.12f, -r * 0.94f, sign * r * 0.78f, -r * 0.56f);
            horn.closeSubPath();
            g.setColour(inkCol);
            g.fillPath(horn);
        };
        drawHorn(-1.0f);
        drawHorn(1.0f);

        // --- 2. Melting Acid Drips below lower rim ---
        struct Drip { float x, w, h; };
        const Drip drips[4] = {
            { -r * 0.52f, r * 0.14f, r * 0.38f },
            { -r * 0.16f, r * 0.17f, r * 0.52f },
            {  r * 0.24f, r * 0.15f, r * 0.44f },
            {  r * 0.56f, r * 0.12f, r * 0.30f }
        };
        for (const auto& d : drips)
        {
            const float startY = std::sqrt(std::max(0.0f, r * r - d.x * d.x)) * 0.86f;
            juce::Path p;
            p.startNewSubPath(d.x - d.w * 0.65f, startY);
            p.quadraticTo(d.x - d.w * 0.45f, startY + d.h * 0.65f, d.x - d.w * 0.55f, startY + d.h * 0.82f);
            p.quadraticTo(d.x, startY + d.h * 1.18f, d.x + d.w * 0.55f, startY + d.h * 0.82f);
            p.quadraticTo(d.x + d.w * 0.45f, startY + d.h * 0.65f, d.x + d.w * 0.65f, startY);
            p.closeSubPath();
            g.setColour(inkCol);
            g.fillPath(p);
        }

        // --- 3. Ink Splatter Dots ---
        if (!watermarkMode)
        {
            g.setColour(inkCol.withAlpha(0.85f));
            g.fillEllipse(-r * 1.18f,  r * 0.18f, r * 0.14f, r * 0.14f);
            g.fillEllipse( r * 1.08f, -r * 0.12f, r * 0.12f, r * 0.12f);
            g.fillEllipse( r * 0.96f,  r * 0.68f, r * 0.16f, r * 0.16f);
            g.fillEllipse(-r * 0.92f,  r * 0.88f, r * 0.11f, r * 0.11f);
        }

        // --- 4. Face Disc + Heavy Outer Ring ---
        if (!watermarkMode)
        {
            juce::ColourGradient faceGrad(faceFill.brighter(0.14f), -r * 0.5f, -r * 0.6f,
                                          faceFill.darker(0.16f), r * 0.6f, r * 0.7f, false);
            g.setGradientFill(faceGrad);
            g.fillEllipse(-r, -r, r * 2.0f, r * 2.0f);
        }

        g.setColour(inkCol);
        g.drawEllipse(-r, -r, r * 2.0f, r * 2.0f, std::max(1.8f, r * 0.13f));

        // --- 5. Evil Narrowed Eyes + Reactive Crimson Glow + Furrowed Brows ---
        auto drawEvilEye = [&](float sign)
        {
            // Menacing angular eye socket
            juce::Path eye;
            eye.startNewSubPath(sign * r * 0.13f, -r * 0.10f); // inner lower sharp corner
            eye.lineTo(sign * r * 0.64f, -r * 0.34f);          // outer upper fierce corner
            eye.quadraticTo(sign * r * 0.54f, -r * 0.02f, sign * r * 0.24f, -r * 0.01f);
            eye.closeSubPath();

            g.setColour(inkCol);
            g.fillPath(eye);

            // Glowing crimson iris/slit inside the dark eye socket
            if (!watermarkMode)
            {
                const float eyeCx = sign * r * 0.38f;
                const float eyeCy = -r * 0.14f;
                const juce::Colour eyeCol = juce::Colour(0xffff2614).interpolatedWith(
                    juce::Colour(0xffffd426), glow * 0.45f);

                if (glow > 0.1f)
                {
                    g.setColour(juce::Colour(0xffff2200).withAlpha(0.35f + 0.55f * glow));
                    g.fillEllipse(eyeCx - r * 0.16f, eyeCy - r * 0.11f, r * 0.32f, r * 0.22f);
                }

                g.setColour(eyeCol.withAlpha(0.75f + 0.25f * glow));
                g.fillEllipse(eyeCx - r * 0.09f, eyeCy - r * 0.065f, r * 0.18f, r * 0.13f);

                // Vertical reptile/evil slit pupil
                g.setColour(juce::Colour(0xff100f0d));
                g.fillRoundedRectangle(eyeCx - r * 0.018f, eyeCy - r * 0.06f, r * 0.036f, r * 0.12f, 1.0f);
            }

            // Thick slashed V-brow above eye
            juce::Path brow;
            brow.startNewSubPath(sign * r * 0.06f, -r * 0.19f);
            brow.lineTo(sign * r * 0.72f, -r * 0.56f);
            brow.lineTo(sign * r * 0.66f, -r * 0.39f);
            brow.lineTo(sign * r * 0.09f, -r * 0.10f);
            brow.closeSubPath();
            g.setColour(inkCol);
            g.fillPath(brow);
        };
        drawEvilEye(-1.0f);
        drawEvilEye(1.0f);

        // --- 6. Wide Sinister Fanged Grin ---
        {
            juce::Path mouth;
            // Upper lip curves steeply up into wicked cheek spikes
            mouth.startNewSubPath(-r * 0.76f,  r * 0.02f);
            mouth.quadraticTo( 0.0f,  r * 0.34f,  r * 0.76f,  r * 0.02f);
            // Lower jaw drops deep into a maniacal crescent
            mouth.quadraticTo( 0.0f,  r * 0.88f, -r * 0.76f,  r * 0.02f);
            mouth.closeSubPath();

            g.setColour(inkCol);
            g.fillPath(mouth);

            // Wicked jagged fangs / serrated grin teeth
            if (!watermarkMode)
            {
                const juce::Colour teethCol = faceFill.brighter(0.28f);
                g.setColour(teethCol);

                auto drawFang = [&](float xCenter, float yTop, float halfW, float len)
                {
                    juce::Path f;
                    f.startNewSubPath(xCenter - halfW, yTop);
                    f.lineTo(xCenter + halfW, yTop);
                    f.lineTo(xCenter, yTop + len);
                    f.closeSubPath();
                    g.fillPath(f);
                };

                // Upper menacing fangs (longer canines on sides!)
                drawFang(-r * 0.42f, r * 0.14f, r * 0.075f, r * 0.25f);
                drawFang(-r * 0.16f, r * 0.20f, r * 0.068f, r * 0.17f);
                drawFang( r * 0.16f, r * 0.20f, r * 0.068f, r * 0.17f);
                drawFang( r * 0.42f, r * 0.14f, r * 0.075f, r * 0.25f);

                // Lower sharp teeth pointing upward
                auto drawBottomTooth = [&](float xCenter, float yBot, float halfW, float len)
                {
                    juce::Path f;
                    f.startNewSubPath(xCenter - halfW, yBot);
                    f.lineTo(xCenter + halfW, yBot);
                    f.lineTo(xCenter, yBot - len);
                    f.closeSubPath();
                    g.fillPath(f);
                };
                drawBottomTooth(-r * 0.28f, r * 0.46f, r * 0.060f, r * 0.15f);
                drawBottomTooth( 0.00f,     r * 0.52f, r * 0.065f, r * 0.17f);
                drawBottomTooth( r * 0.28f, r * 0.46f, r * 0.060f, r * 0.15f);
            }

            // Sharp cheek grin crease lines
            g.setColour(inkCol);
            const float strokeW = std::max(1.2f, r * 0.075f);
            g.drawLine(-r * 0.80f, -r * 0.04f, -r * 0.68f,  r * 0.12f, strokeW);
            g.drawLine( r * 0.80f, -r * 0.04f,  r * 0.68f,  r * 0.12f, strokeW);
        }
    }

    /**
     * Draws a stylized custom acid-drip trim along the bottom of the top header bar.
     */
    inline void drawHeaderAcidDrips(juce::Graphics& g, float yLine, float width, juce::Colour col)
    {
        g.setColour(col);
        const float xs[7] = { 0.04f, 0.11f, 0.23f, 0.51f, 0.74f, 0.86f, 0.95f };
        const float hs[7] = { 7.0f,  11.0f, 6.0f,  9.0f,  12.0f, 7.0f,  10.0f };
        const float ws[7] = { 5.0f,  6.5f,  4.5f,  5.5f,  6.5f,  5.0f,  5.5f };

        for (int i = 0; i < 7; ++i)
        {
            const float x = width * xs[i];
            const float h = hs[i];
            const float w = ws[i];
            juce::Path drip;
            drip.startNewSubPath(x - w, yLine);
            drip.quadraticTo(x - w * 0.45f, yLine + h * 0.7f, x - w * 0.5f, yLine + h * 0.85f);
            drip.quadraticTo(x, yLine + h * 1.15f, x + w * 0.5f, yLine + h * 0.85f);
            drip.quadraticTo(x + w * 0.45f, yLine + h * 0.7f, x + w, yLine);
            drip.closeSubPath();
            g.fillPath(drip);
        }
    }
}
