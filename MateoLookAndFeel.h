#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"

namespace mateo::ui
{
//==============================================================================
namespace Colours
{
    inline const juce::Colour panelTop     { 0xffa8191c };
    inline const juce::Colour panelBottom  { 0xff780e11 };
    inline const juce::Colour panelDark    { 0xff3e0507 };
    inline const juce::Colour panelLight   { 0xffd0474a };
    inline const juce::Colour labelCream   { 0xfff4e9d6 };
    inline const juce::Colour scaleGreen   { 0xff5dff86 };
    inline const juce::Colour ledGreen     { 0xff35ff6a };
    inline const juce::Colour ledGreenDim  { 0xff173a22 };
    inline const juce::Colour ledOff       { 0xff1d2620 };
    inline const juce::Colour meterBack    { 0xff0a0c0a };
    inline const juce::Colour textShadow   { 0xa0200000 };
}

//==============================================================================
struct Fonts
{
    static juce::Typeface::Ptr labelTypeface()
    {
        static juce::Typeface::Ptr tf = juce::Typeface::createSystemTypefaceFor (BinaryData::MichromaRegular_ttf,
                                                                                 (size_t) BinaryData::MichromaRegular_ttfSize);
        return tf;
    }
    static juce::Typeface::Ptr numberTypeface()
    {
        static juce::Typeface::Ptr tf = juce::Typeface::createSystemTypefaceFor (BinaryData::SairaSemiCondensedSemiBold_ttf,
                                                                                 (size_t) BinaryData::SairaSemiCondensedSemiBold_ttfSize);
        return tf;
    }
    static juce::Font label (float height)   { return juce::Font (juce::FontOptions (labelTypeface()).withHeight (height)); }
    static juce::Font numbers (float height) { return juce::Font (juce::FontOptions (numberTypeface()).withHeight (height)); }
};

//==============================================================================
inline void drawShadowedText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area,
                              juce::Justification just, juce::Colour colour, float shadowOffset = 0.9f)
{
    g.setColour (Colours::textShadow);
    g.drawText (text, area.translated (shadowOffset * 0.6f, shadowOffset), just, false);
    g.setColour (colour);
    g.drawText (text, area, just, false);
}

inline juce::Point<float> polar (juce::Point<float> c, float radius, float angleRad)
{
    return { c.x + radius * std::sin (angleRad), c.y - radius * std::cos (angleRad) };
}

//==============================================================================
// Per-pixel spun aluminium disc (smooth conic highlights + machining rings), rendered at device resolution.
// The returned image is (size x size) pixels with the disc centred; radius is in logical units.
inline juce::Image renderSpunMetalImage (float radius, float scale, float base, float contrast,
                                         float lightAngle = -0.55f)
{
    const int size = (int) std::ceil (radius * 2.0f * scale) + 2;
    juce::Image img (juce::Image::ARGB, size, size, true);
    juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);

    const float c = (float) size * 0.5f;
    const float rp = radius * scale;

    std::vector<float> rings ((size_t) rp + 4);
    juce::Random rnd (4321);
    float prev = 0.0f;
    for (auto& v : rings)
    {
        const float n = (rnd.nextFloat() - 0.5f) * 0.07f;
        v = 0.6f * n + 0.4f * prev;
        prev = n;
    }

    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            const float dx = (float) x + 0.5f - c;
            const float dy = (float) y + 0.5f - c;
            const float d = std::sqrt (dx * dx + dy * dy);
            if (d > rp + 1.0f)
                continue;

            const float alpha = juce::jlimit (0.0f, 1.0f, rp + 0.5f - d);
            const float theta = std::atan2 (dx, -dy);
            float level = base + contrast * std::cos (2.0f * (theta - lightAngle))
                        + 0.3f * contrast * std::cos (4.0f * (theta - lightAngle + 0.4f))
                        + rings[(size_t) d] + 0.10f * (1.0f - d / rp);
            level = juce::jlimit (0.0f, 1.0f, level);
            const auto v = (juce::uint8) juce::roundToInt (level * 255.0f);
            bd.setPixelColour (x, y, juce::Colour (v, v, v).withAlpha (alpha));
        }
    }
    return img;
}

// draws an image produced by renderSpunMetalImage centred on c (inside a Graphics whose user scale is 'scale')
inline void drawSpunMetalImage (juce::Graphics& g, const juce::Image& img, juce::Point<float> c, float scale)
{
    const float half = (float) img.getWidth() * 0.5f / scale;
    g.drawImageTransformed (img, juce::AffineTransform::scale (1.0f / scale).translated (c.x - half, c.y - half));
}

//==============================================================================
class MateoLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MateoLookAndFeel()
    {
        setColour (juce::TooltipWindow::textColourId, Colours::scaleGreen);
        setColour (juce::BubbleComponent::backgroundColourId, juce::Colour (0xf0121212));
        setColour (juce::BubbleComponent::outlineColourId, Colours::scaleGreen.withAlpha (0.7f));
    }

    void drawBubble (juce::Graphics& g, juce::BubbleComponent&, const juce::Point<float>& tip,
                     const juce::Rectangle<float>& body) override
    {
        juce::Path p;
        p.addBubble (body.reduced (0.5f), body.getUnion ({ tip.x, tip.y, 1.0f, 1.0f }), tip, 4.0f,
                     juce::jmin (12.0f, body.getWidth() * 0.2f, body.getHeight() * 0.25f));
        g.setColour (juce::Colour (0xf0121212));
        g.fillPath (p);
        g.setColour (Colours::scaleGreen.withAlpha (0.75f));
        g.strokePath (p, juce::PathStrokeType (1.0f));
    }

    juce::Font getSliderPopupFont (juce::Slider&) override { return Fonts::numbers (16.0f); }
    int getSliderPopupPlacement (juce::Slider&) override { return juce::BubbleComponent::above; }
};

} // namespace mateo::ui
