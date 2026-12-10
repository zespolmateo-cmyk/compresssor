#pragma once

#include "MateoLookAndFeel.h"

namespace mateo::ui
{
//==============================================================================
// Silver knob with a black pointer line. The cap is rendered once per size/scale and cached.
class MetalKnob : public juce::Slider
{
public:
    MetalKnob() : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox)
    {
        setMouseDragSensitivity (220);
        setScrollWheelEnabled (true);
        setVelocityBasedMode (false);
    }

    void setAngles (float startDeg, float endDeg)
    {
        setRotaryParameters (juce::degreesToRadians (startDeg), juce::degreesToRadians (endDeg), true);
    }

    // radius of the visible cap, the component may be larger (room for the shadow)
    void setCapRadius (float r) { capRadius = r; cache = {}; repaint(); }
    float getCapRadius() const noexcept { return capRadius; }

    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        const float scale = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());

        if (cache.isNull() || std::abs (cacheScale - scale) > 0.01f || cacheSize != b.getWidth())
            renderCap (b.getWidth(), b.getHeight(), scale);

        g.drawImageTransformed (cache, juce::AffineTransform::scale (1.0f / scale));

        // pointer
        const auto rp = getRotaryParameters();
        const float prop = (float) valueToProportionOfLength (getValue());
        const float angle = rp.startAngleRadians + prop * (rp.endAngleRadians - rp.startAngleRadians);
        const auto c = b.getCentre();
        const float r = capRadius;

        const auto p0 = polar (c, r * 0.04f, angle);
        const auto p1 = polar (c, r * 0.80f, angle);
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.drawLine ({ p0.translated (0.6f, 0.8f), p1.translated (0.6f, 0.8f) }, juce::jmax (1.0f, r * 0.07f));
        g.setColour (juce::Colour (0xff0d0d0d));
        g.drawLine ({ p0, p1 }, juce::jmax (1.6f, r * 0.075f));
    }

private:
    void renderCap (float w, float h, float scale)
    {
        cacheScale = scale;
        cacheSize = w;
        cache = juce::Image (juce::Image::ARGB, juce::jmax (1, juce::roundToInt (w * scale)),
                             juce::jmax (1, juce::roundToInt (h * scale)), true);
        juce::Graphics g (cache);
        g.addTransform (juce::AffineTransform::scale (scale));

        const juce::Point<float> c (w * 0.5f, h * 0.5f);
        const float r = capRadius;

        // shadow on the panel
        for (int i = 6; i >= 1; --i)
        {
            const float rr = r + (float) i * r * 0.035f;
            g.setColour (juce::Colours::black.withAlpha (0.07f));
            g.fillEllipse (c.x - rr + r * 0.03f, c.y - rr + r * 0.10f, 2.0f * rr, 2.0f * rr);
        }

        // outer skirt
        {
            juce::ColourGradient skirt (juce::Colour (0xfff2f2f2), c.x, c.y - r,
                                        juce::Colour (0xff5c5c5c), c.x, c.y + r, false);
            skirt.addColour (0.45, juce::Colour (0xffc4c4c4));
            g.setGradientFill (skirt);
            g.fillEllipse (c.x - r, c.y - r, 2.0f * r, 2.0f * r);
            g.setColour (juce::Colour (0xff2a2a2a));
            g.drawEllipse (c.x - r, c.y - r, 2.0f * r, 2.0f * r, juce::jmax (0.8f, r * 0.025f));
        }

        // spun aluminium face
        const float fr = r * 0.86f;
        {
            // dark groove between skirt and face
            g.setColour (juce::Colour (0xff3a3a3a));
            g.fillEllipse (c.x - fr - 1.0f, c.y - fr - 1.0f, 2.0f * fr + 2.0f, 2.0f * fr + 2.0f);
            drawSpunMetalImage (g, renderSpunMetalImage (fr, scale, 0.72f, 0.17f), c, scale);

            juce::ColourGradient rim (juce::Colours::white.withAlpha (0.8f), c.x, c.y - fr,
                                      juce::Colours::black.withAlpha (0.5f), c.x, c.y + fr, false);
            g.setGradientFill (rim);
            g.drawEllipse (c.x - fr, c.y - fr, 2.0f * fr, 2.0f * fr, juce::jmax (0.8f, r * 0.03f));
        }
    }

    float capRadius = 20.0f;
    juce::Image cache;
    float cacheScale = 0.0f, cacheSize = 0.0f;
};

//==============================================================================
// Round metal push button with an LED ring (green when on)
class LedButton : public juce::ToggleButton
{
public:
    enum class Icon { none, power };

    explicit LedButton (Icon i = Icon::none) : icon (i) {}

    void setCapRadius (float r) { capRadius = r; repaint(); }

    void paintButton (juce::Graphics& g, bool isOver, bool isDown) override
    {
        const auto b = getLocalBounds().toFloat();
        const auto c = b.getCentre();
        const float r = capRadius;
        const bool on = getToggleState();

        // glow
        if (on)
        {
            juce::ColourGradient glow (Colours::ledGreen.withAlpha (0.55f), c.x, c.y,
                                       Colours::ledGreen.withAlpha (0.0f), c.x + r * 1.45f, c.y, true);
            glow.addColour (0.62, Colours::ledGreen.withAlpha (0.35f));
            g.setGradientFill (glow);
            g.fillEllipse (c.x - r * 1.45f, c.y - r * 1.45f, r * 2.9f, r * 2.9f);
        }
        else
        {
            for (int i = 4; i >= 1; --i)
            {
                const float rr = r + (float) i * r * 0.04f;
                g.setColour (juce::Colours::black.withAlpha (0.08f));
                g.fillEllipse (c.x - rr, c.y - rr + r * 0.08f, 2.0f * rr, 2.0f * rr);
            }
        }

        // chrome bezel
        juce::ColourGradient bezel (juce::Colour (0xffeeeeee), c.x, c.y - r,
                                    juce::Colour (0xff4a4a4a), c.x, c.y + r, false);
        g.setGradientFill (bezel);
        g.fillEllipse (c.x - r, c.y - r, 2.0f * r, 2.0f * r);

        // LED ring
        const float lr = r * 0.84f;
        if (on)
        {
            juce::ColourGradient ring (juce::Colour (0xffb6ffc8), c.x, c.y - lr,
                                       juce::Colour (0xff12c94a), c.x, c.y + lr, false);
            ring.addColour (0.5, Colours::ledGreen);
            g.setGradientFill (ring);
        }
        else
        {
            g.setColour (Colours::ledOff);
        }
        g.fillEllipse (c.x - lr, c.y - lr, 2.0f * lr, 2.0f * lr);

        // cap
        const float cr = r * 0.64f;
        g.setColour (juce::Colour (0xff1a1a1a).withAlpha (0.8f));
        g.fillEllipse (c.x - cr - 1.0f, c.y - cr - 0.5f, 2.0f * cr + 2.0f, 2.0f * cr + 2.0f);
        {
            const float scale = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
            if (std::abs (capCacheScale - scale) > 0.01f || capCacheRadius != cr)
            {
                for (auto& img : capCache)
                    img = {};
                capCacheScale = scale;
                capCacheRadius = cr;
            }
            const int idx = isDown ? 2 : (isOver ? 1 : 0);
            if (capCache[idx].isNull())
                capCache[idx] = renderSpunMetalImage (cr, scale, idx == 2 ? 0.60f : (idx == 1 ? 0.77f : 0.71f), 0.16f);
            drawSpunMetalImage (g, capCache[idx], c, scale);
        }
        juce::ColourGradient rim (juce::Colours::white.withAlpha (0.7f), c.x, c.y - cr,
                                  juce::Colours::black.withAlpha (0.45f), c.x, c.y + cr, false);
        g.setGradientFill (rim);
        g.drawEllipse (c.x - cr, c.y - cr, 2.0f * cr, 2.0f * cr, 0.9f);

        if (icon == Icon::power)
        {
            const float ir = cr * 0.45f;
            const auto col = on ? Colours::ledGreen : juce::Colour (0xff3a3a3a);
            juce::Path arc;
            arc.addCentredArc (c.x, c.y, ir, ir, 0.0f, juce::degreesToRadians (35.0f),
                               juce::degreesToRadians (325.0f), true);
            g.setColour (col);
            g.strokePath (arc, juce::PathStrokeType (juce::jmax (1.5f, cr * 0.12f), juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
            g.drawLine (c.x, c.y - ir * 1.25f, c.x, c.y - ir * 0.15f, juce::jmax (1.5f, cr * 0.12f));
        }
    }

private:
    Icon icon;
    float capRadius = 20.0f;
    juce::Image capCache[3];
    float capCacheScale = 0.0f, capCacheRadius = 0.0f;
};

//==============================================================================
// Small indicator LED
class StatusLed : public juce::Component
{
public:
    void setOn (bool shouldBeOn)
    {
        if (on != shouldBeOn)
        {
            on = shouldBeOn;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        const auto c = b.getCentre();
        const float r = b.getWidth() * 0.25f;
        if (on)
        {
            juce::ColourGradient glow (Colours::ledGreen.withAlpha (0.6f), c.x, c.y,
                                       Colours::ledGreen.withAlpha (0.0f), c.x + r * 2.0f, c.y, true);
            g.setGradientFill (glow);
            g.fillEllipse (b);
        }
        g.setColour (juce::Colour (0xff2a2a2a));
        g.fillEllipse (c.x - r - 1.5f, c.y - r - 1.5f, 2.0f * r + 3.0f, 2.0f * r + 3.0f);
        juce::ColourGradient led (on ? juce::Colour (0xffd8ffe2) : juce::Colour (0xff3b4a40), c.x - r * 0.3f, c.y - r * 0.4f,
                                  on ? Colours::ledGreen : Colours::ledOff, c.x + r, c.y + r, true);
        g.setGradientFill (led);
        g.fillEllipse (c.x - r, c.y - r, 2.0f * r, 2.0f * r);
    }

private:
    bool on = false;
};

//==============================================================================
// Segment meter, green LEDs. Vertical stereo (L/R columns) or horizontal gain reduction.
class SegmentMeter : public juce::Component
{
public:
    enum class Kind { stereoLevel, gainReduction };

    explicit SegmentMeter (Kind k) : kind (k) { setOpaque (true); }

    // level meter: linear peak values; GR meter: dB of gain reduction in 'left'
    void setValues (float left, float right)
    {
        if (left != valueL || right != valueR)
        {
            valueL = left;
            valueR = right;
            repaint();
        }
    }
    void setGrFullScale (float db)
    {
        if (grFullScale != db) { grFullScale = db; repaint(); }
    }

    // position (0 = bottom, 1 = top) of a dB value on the level scale
    static float levelPosition (float db)
    {
        static const float marks[] = { -48.0f, -36.0f, -24.0f, -16.0f, -8.0f, -4.0f, 0.0f };
        if (db <= marks[0]) return 0.0f;
        if (db >= 0.0f) return 1.0f;
        for (int i = 0; i < 6; ++i)
            if (db <= marks[i + 1])
                return ((float) i + (db - marks[i]) / (marks[i + 1] - marks[i])) / 6.0f;
        return 1.0f;
    }

    static constexpr int numLevelSegments = 18;
    static constexpr int numGrSegments = 20;

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.fillAll (juce::Colour (0xff1a0303));
        g.setColour (Colours::meterBack);
        g.fillRoundedRectangle (b, 2.0f);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (b.reduced (0.5f), 2.0f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.drawLine (b.getX() + 2.0f, b.getBottom() - 0.5f, b.getRight() - 2.0f, b.getBottom() - 0.5f, 1.0f);

        if (kind == Kind::stereoLevel)
        {
            auto inner = b.reduced (3.0f);
            const float colW = (inner.getWidth() - 3.0f) * 0.5f;
            const float segH = inner.getHeight() / (float) numLevelSegments;
            const float levels[2] = { juce::Decibels::gainToDecibels (valueL, -100.0f),
                                      juce::Decibels::gainToDecibels (valueR, -100.0f) };
            for (int ch = 0; ch < 2; ++ch)
            {
                const float x = inner.getX() + (float) ch * (colW + 3.0f);
                const float pos = levelPosition (levels[ch]);
                for (int s = 0; s < numLevelSegments; ++s)
                {
                    const float segTop = (float) (s + 1) / (float) numLevelSegments;
                    const bool lit = pos >= segTop - 0.5f / (float) numLevelSegments && levels[ch] > -60.0f;
                    const float y = inner.getBottom() - (float) (s + 1) * segH;
                    drawSegment (g, { x, y + 1.0f, colW, segH - 2.0f }, lit);
                }
            }
        }
        else
        {
            auto inner = b.reduced (3.0f);
            const float segW = inner.getWidth() / (float) numGrSegments;
            const float step = grFullScale / (float) numGrSegments;
            for (int s = 0; s < numGrSegments; ++s)
            {
                // segment 0 is on the right (smallest reduction), grows to the left
                const bool lit = valueL >= ((float) s + 0.5f) * step;
                const float x = inner.getRight() - (float) (s + 1) * segW;
                drawSegment (g, { x + 1.0f, inner.getY(), segW - 2.0f, inner.getHeight() }, lit);
            }
        }
    }

private:
    static void drawSegment (juce::Graphics& g, juce::Rectangle<float> r, bool lit)
    {
        if (lit)
        {
            juce::ColourGradient grad (juce::Colour (0xffc8ffd6), r.getCentreX(), r.getY(),
                                       juce::Colour (0xff18d453), r.getCentreX(), r.getBottom(), false);
            grad.addColour (0.35, Colours::ledGreen);
            g.setGradientFill (grad);
            g.fillRect (r);
            g.setColour (Colours::ledGreen.withAlpha (0.25f));
            g.drawRect (r.expanded (1.0f), 1.0f);
        }
        else
        {
            g.setColour (Colours::ledGreenDim);
            g.fillRect (r);
        }
    }

    Kind kind;
    float valueL = 0.0f, valueR = 0.0f;
    float grFullScale = 20.0f;
};

//==============================================================================
// Three small LED buttons: 1x / 2x / 4x oversampling
class OversamplingSelector : public juce::Component
{
public:
    explicit OversamplingSelector (juce::RangedAudioParameter& p)
        : param (p),
          attachment (p, [this] (float v) { index = juce::roundToInt (v); repaint(); }, nullptr)
    {
        attachment.sendInitialUpdate();
    }

    void paint (juce::Graphics& g) override
    {
        static const char* names[] = { "1x", "2x", "4x" };
        const auto b = getLocalBounds().toFloat();
        const float w = b.getWidth() / 3.0f;
        for (int i = 0; i < 3; ++i)
        {
            auto cell = juce::Rectangle<float> (b.getX() + (float) i * w, b.getY(), w, b.getHeight());
            const auto c = juce::Point<float> (cell.getCentreX(), cell.getY() + 7.0f);
            const bool on = i == index;
            if (on)
            {
                juce::ColourGradient glow (Colours::ledGreen.withAlpha (0.6f), c.x, c.y,
                                           Colours::ledGreen.withAlpha (0.0f), c.x + 9.0f, c.y, true);
                g.setGradientFill (glow);
                g.fillEllipse (c.x - 9.0f, c.y - 9.0f, 18.0f, 18.0f);
            }
            g.setColour (juce::Colour (0xff2a2a2a));
            g.fillEllipse (c.x - 5.0f, c.y - 5.0f, 10.0f, 10.0f);
            g.setColour (on ? Colours::ledGreen : Colours::ledOff);
            g.fillEllipse (c.x - 3.6f, c.y - 3.6f, 7.2f, 7.2f);

            g.setFont (Fonts::numbers (12.0f));
            drawShadowedText (g, names[i], cell.withTrimmedTop (14.0f), juce::Justification::centredTop,
                              Colours::scaleGreen);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const int i = juce::jlimit (0, 2, (int) (e.position.x / ((float) getWidth() / 3.0f)));
        attachment.setValueAsCompleteGesture ((float) i);
    }

private:
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment attachment;
    int index = 1;
};

} // namespace mateo::ui
