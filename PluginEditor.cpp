#include "PluginEditor.h"

using namespace mateo::ui;

namespace
{
    float ty (float y) { return (float) PanelContent::frame + y; }    // upper unit, local y -> content y
    float by (float y) { return (float) PanelContent::lowerTop + y; } // lower unit, local y -> content y

    juce::String makeupText (float v)
    {
        return std::abs (v - std::round (v)) < 0.01f ? juce::String ((int) std::round (v)) : juce::String (v, 1);
    }
}

//==============================================================================
PanelContent::PanelContent (MateoCompressorAudioProcessor& p)
    : processor (p), apvts (p.apvts)
{
    setSize (baseWidth, baseHeight);
    using namespace ParamIDs;

    // ------------------------------------------------------------ upper unit: compressor
    std::vector<std::pair<float, juce::String>> thresholdLabels;
    for (int v = -1; v <= 22; ++v)
        thresholdLabels.push_back ({ (float) v, juce::String (v) });

    std::vector<std::pair<float, juce::String>> makeupLabels;
    for (float v = 0.0f; v <= 6.01f; v += 0.5f)
        makeupLabels.push_back ({ v, makeupText (v) });

    addKnob (thresholdKnob, threshold, top (474, 170), 44, -165, 165, thresholdLabels, 24, "Threshold - dBu", ty (252), 15.0f);
    addKnob (ratioKnob, ratio, top (604, 86), 40, -70, 70,
             { { 0.0f, "1.5:1" }, { 1.0f, "2:1" }, { 2.0f, "3:1" }, { 3.0f, "4:1" }, { 4.0f, "10:1" } }, 5, "Ratio", ty (142), 17.0f);
    addKnob (attackKnob, attack, top (733, 170), 40, -90, 90,
             { { 0.0f, ".3" }, { 1.0f, "1" }, { 2.0f, "3" }, { 3.0f, "10" }, { 4.0f, "20" }, { 5.0f, "30" }, { 6.0f, "50" } }, 7,
             "Attack - ms", ty (252), 17.0f);
    addKnob (releaseKnob, release, top (862, 86), 40, -65, 65,
             { { 0.0f, ".05" }, { 1.0f, ".08" }, { 2.0f, ".1" }, { 3.0f, ".3" }, { 4.0f, ".6" } }, 5, "Release - s", ty (142), 17.0f);
    addKnob (makeupKnob, makeup, top (990, 170), 40, -165, 165, makeupLabels, 25, "Make Up - dB", ty (252), 15.0f);
    addKnob (rangeKnob, range, top (358, 60), 24, -135, 135, {}, 11, "dB", ty (100), 13.0f);
    addKnob (scModeKnob, scMode, top (1126, 88), 24, -80, 0,
             { { 0.0f, "Off" }, { 1.0f, "HPF" }, { 2.0f, "Mateo" } }, 3, "SC-EQ Mode", ty (130), 14.0f);
    addKnob (scFreqKnob, scFreq, top (1126, 200), 24, -80, 0,
             { { 0.0f, "60" }, { 1.0f, "80" }, { 2.0f, "120" } }, 3, "Frequency - Hz", ty (242), 14.0f);

    addButton (rangeOnButton, rangeOn, top (476, 60), 25, "Range", ty (100));
    addButton (range20Button, range20, top (358, 132), 12, "20 dB", ty (156));
    addButton (ipTxButton, ipTx, top (177, 210), 25, "IP-TX", ty (250));
    addButton (opTxButton, opTx, top (269, 210), 25, "OP-TX", ty (250));
    addButton (dualMonoButton, dualMono, top (364, 210), 25, "Dual Mono", ty (250));
    addButton (burnButton, burn, top (604, 206), 12, "Burn", ty (230));
    addButton (inButton, compIn, top (1252, 68), 25, "In", ty (108));
    addButton (powerButton, power, top (1252, 182), 25, "Power", ty (222));

    scLed.setBounds (juce::Rectangle<int> (18, 18).withCentre (top (1172, 30).toInt()));
    addAndMakeVisible (scLed);

    grMeterArea = { top (150, 54).x, top (150, 54).y, 150.0f, 22.0f };
    grMeter.setBounds (grMeterArea.toNearestInt());
    addAndMakeVisible (grMeter);

    if (auto* osParam = apvts.getParameter (oversampling))
    {
        osSelector = std::make_unique<OversamplingSelector> (*osParam);
        osSelector->setBounds (juce::Rectangle<int> (84, 32).withCentre (top (1350, 196).toInt()));
        addAndMakeVisible (*osSelector);
    }

    // ------------------------------------------------------------ lower unit: Mateo module
    addKnob (inputKnob, inputGain, bottom (214, 62), 26, -135, 135,
             { { -12.0f, "-12" }, { -6.0f, "-6" }, { 0.0f, "0" }, { 6.0f, "6" }, { 12.0f, "12" } }, 13, "Input Gain - dB", by (120), 13.0f);
    addButton (extKeyButton, extKey, bottom (342, 60), 24, "Ext Key In", by (120));
    addButton (ambienceButton, ambience, bottom (442, 60), 24, "Ambience", by (120));
    addKnob (txDriveKnob, txDrive, bottom (569, 62), 26, -135, 135,
             { { 0.0f, "0" }, { 9.0f, "9" }, { 18.0f, "18" }, { 27.0f, "27" }, { 36.0f, "36" } }, 13, "TX Drive - dB", by (120), 13.0f);
    addKnob (monoKnob, monoMaker, bottom (694, 62), 26, -135, 135,
             { { 19.0f, "Off" }, { 200.0f, "200" }, { 2000.0f, "2k" } }, 13, "Mono Maker - Hz", by (120), 13.0f);
    addKnob (widthKnob, width, bottom (800, 62), 26, -135, 135,
             { { 0.0f, "0" }, { 100.0f, "100" }, { 400.0f, "400" } }, 13, "Stereo Width - %", by (120), 13.0f);
    addKnob (headroomKnob, headroom, bottom (923, 62), 26, -135, 135,
             { { -12.0f, "-12" }, { 0.0f, "0" }, { 12.0f, "12" } }, 13, "Headroom - dB", by (120), 13.0f);
    addKnob (mixKnob, mix, bottom (1025, 62), 26, -135, 135,
             { { 0.0f, "0" }, { 50.0f, "50" }, { 100.0f, "100" } }, 13, "Parallel Mix - %", by (120), 13.0f);
    addButton (autoButton, autoGain, bottom (1134, 64), 12, {}, 0.0f);
    addKnob (outputKnob, outputGain, bottom (1212, 62), 26, -135, 135,
             { { -12.0f, "-12" }, { -6.0f, "-6" }, { 0.0f, "0" }, { 6.0f, "6" }, { 12.0f, "12" } }, 13, {}, 0.0f, 13.0f);

    inMeterArea = { bottom (92, 14).x, bottom (92, 14).y, 36.0f, 94.0f };
    outMeterArea = { bottom (1294, 14).x, bottom (1294, 14).y, 36.0f, 94.0f };
    inMeter.setBounds (inMeterArea.toNearestInt());
    outMeter.setBounds (outMeterArea.toNearestInt());
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);

    range20State = apvts.getRawParameterValue (range20)->load() > 0.5f;
    grMeter.setGrFullScale (range20State ? 20.0f : 4.0f);
}

void PanelContent::addKnob (MetalKnob& k, const juce::String& paramId, juce::Point<float> centre, float radius,
                            float startDeg, float endDeg, std::vector<std::pair<float, juce::String>> labels, int numTicks,
                            const juce::String& name, float nameY, float labelGap)
{
    KnobSpec s;
    s.knob = &k;
    s.paramId = paramId;
    s.centre = centre;
    s.radius = radius;
    s.startDeg = startDeg;
    s.endDeg = endDeg;
    s.labels = std::move (labels);
    s.numTicks = numTicks;
    s.labelRadius = radius + labelGap;
    s.name = name;
    s.nameY = nameY;
    knobSpecs.push_back (std::move (s));

    k.setAngles (startDeg, endDeg);
    k.setCapRadius (radius);
    const int size = 2 * (int) std::ceil (radius * 1.25f);
    k.setBounds (juce::roundToInt (centre.x) - size / 2, juce::roundToInt (centre.y) - size / 2, size, size);
    k.setPopupDisplayEnabled (true, true, this);
    addAndMakeVisible (k);

    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramId, k));
    if (auto* param = apvts.getParameter (paramId))
        k.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

void PanelContent::addButton (LedButton& b, const juce::String& paramId, juce::Point<float> centre, float radius,
                              const juce::String& name, float nameY)
{
    buttonSpecs.push_back ({ &b, paramId, centre, radius, name, nameY });

    b.setCapRadius (radius);
    const int size = 2 * (int) std::ceil (radius * 1.5f);
    b.setBounds (juce::roundToInt (centre.x) - size / 2, juce::roundToInt (centre.y) - size / 2, size, size);
    b.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    addAndMakeVisible (b);
    buttonAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, paramId, b));
}

//==============================================================================
void PanelContent::paint (juce::Graphics& g)
{
    const float scale = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());

    if (backgroundCache.isNull() || std::abs (backgroundScale - scale) > 0.01f)
    {
        backgroundScale = scale;
        backgroundCache = juce::Image (juce::Image::ARGB, juce::roundToInt ((float) baseWidth * scale),
                                       juce::roundToInt ((float) baseHeight * scale), true);
        juce::Graphics bg (backgroundCache);
        bg.addTransform (juce::AffineTransform::scale (scale));
        renderBackground (bg);
    }

    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (backgroundCache, juce::AffineTransform::scale (1.0f / scale));
}

void PanelContent::updateFromProcessor()
{
    auto& m = processor.meters;
    constexpr float decay = 0.88f;

    inL = juce::jmax (m.inL.exchange (0.0f), inL * decay);
    inR = juce::jmax (m.inR.exchange (0.0f), inR * decay);
    outL = juce::jmax (m.outL.exchange (0.0f), outL * decay);
    outR = juce::jmax (m.outR.exchange (0.0f), outR * decay);
    grShown = juce::jmax (m.grDb.exchange (0.0f), grShown * 0.8f);

    inMeter.setValues (inL, inR);
    outMeter.setValues (outL, outR);
    grMeter.setValues (grShown, 0.0f);

    const bool r20 = apvts.getRawParameterValue (ParamIDs::range20)->load() > 0.5f;
    if (r20 != range20State)
    {
        range20State = r20;
        grMeter.setGrFullScale (r20 ? 20.0f : 4.0f);
        backgroundCache = {};
        repaint();
    }

    scLed.setOn (apvts.getRawParameterValue (ParamIDs::scMode)->load() > 0.5f);
}

//==============================================================================
void PanelContent::renderBackground (juce::Graphics& g)
{
    drawWoodFrame (g);

    const float f = (float) frame;
    const juce::Rectangle<float> upper (f, f, (float) panelWidth, (float) upperHeight);
    const juce::Rectangle<float> lower (f, (float) lowerTop, (float) panelWidth, (float) lowerHeight);

    // gap between the two units
    g.setColour (juce::Colour (0xff140404));
    g.fillRect (juce::Rectangle<float> (f, upper.getBottom(), (float) panelWidth, (float) unitGap));
    drawPanel (g, upper, 11);
    drawPanel (g, lower, 29);

    // screws
    drawScrew (g, top (14, 14), 7.0f, 0.4f);
    drawScrew (g, top (1410, 14), 7.0f, 1.1f);
    drawScrew (g, top (14, 248), 7.0f, 0.9f);
    drawScrew (g, top (1410, 248), 7.0f, 0.2f);
    drawScrew (g, bottom (14, 16), 7.0f, 0.7f);
    drawScrew (g, bottom (1410, 16), 7.0f, 1.3f);
    drawScrew (g, bottom (14, 120), 7.0f, 0.1f);
    drawScrew (g, bottom (1410, 120), 7.0f, 0.5f);

    // section separators
    drawSeparator (g, top (1070, 0).x, ty (12), ty (250));
    drawSeparator (g, top (1192, 0).x, ty (12), ty (250));
    for (float x : { 150.0f, 279.0f, 505.0f, 632.0f, 862.0f, 1090.0f })
        drawSeparator (g, bottom (x, 0).x, by (10), by (126));

    // badge + name
    drawBadge (g, top (82, 132), 44.0f);

    {
        const float cx = top (225, 0).x;
        g.setFont (Fonts::label (25.0f).withExtraKerningFactor (0.06f));
        drawShadowedText (g, "MATEO", { cx - 110.0f, ty (106), 220.0f, 32.0f }, juce::Justification::centred,
                          Colours::labelCream, 1.2f);
        g.setFont (Fonts::label (9.5f).withExtraKerningFactor (0.08f));
        drawShadowedText (g, "STEREO MASTERING", { cx - 110.0f, ty (140), 220.0f, 14.0f }, juce::Justification::centred,
                          Colours::labelCream);
        drawShadowedText (g, "COMPRESSOR", { cx - 110.0f, ty (155), 220.0f, 14.0f }, juce::Justification::centred,
                          Colours::labelCream);
        g.setColour (Colours::scaleGreen.withAlpha (0.8f));
        g.fillRect (juce::Rectangle<float> (cx - 60.0f, ty (137), 120.0f, 1.0f));
    }

    // right-hand wordmark
    {
        const float cx = top (1350, 0).x;
        g.setFont (Fonts::label (15.0f).withExtraKerningFactor (0.06f));
        drawShadowedText (g, "MATEO", { cx - 60.0f, ty (106), 120.0f, 22.0f }, juce::Justification::centred,
                          Colours::labelCream, 1.0f);
        g.setFont (Fonts::label (7.5f));
        drawShadowedText (g, "OVERSAMPLING", { cx - 60.0f, ty (164), 120.0f, 12.0f }, juce::Justification::centred,
                          Colours::labelCream);
    }

    // connecting lines around the Range control (as on the hardware)
    g.setColour (Colours::labelCream.withAlpha (0.85f));
    g.fillRect (juce::Rectangle<float> (top (392, 0).x, ty (59.5f), 46.0f, 1.4f));
    g.fillRect (juce::Rectangle<float> (top (357.3f, 0).x, ty (108), 1.4f, 9.0f));

    // knob scales + names
    for (auto& s : knobSpecs)
        drawKnobScale (g, s);

    // button names
    g.setFont (Fonts::label (9.5f));
    for (auto& b : buttonSpecs)
        if (b.name.isNotEmpty())
            drawShadowedText (g, b.name, { b.centre.x - 70.0f, b.nameY - 7.0f, 140.0f, 14.0f },
                              juce::Justification::centred, Colours::labelCream);

    drawShadowedText (g, "Auto  -  Output Gain - dB", { bottom (1173, 0).x - 110.0f, by (120) - 7.0f, 220.0f, 14.0f },
                      juce::Justification::centred, Colours::labelCream);

    // meter scales
    drawGrScale (g, grMeterArea);
    drawLevelScale (g, inMeterArea, true);
    drawLevelScale (g, outMeterArea, false);
}

//==============================================================================
void PanelContent::drawWoodFrame (juce::Graphics& g)
{
    const juce::Rectangle<float> outer (0.0f, 0.0f, (float) baseWidth, (float) baseHeight);
    const juce::Rectangle<float> inner = outer.reduced ((float) frame);

    juce::Path frameClip;
    frameClip.addRoundedRectangle (outer, 12.0f);

    g.saveState();
    g.reduceClipRegion (frameClip);

    auto drawPiece = [&g] (const juce::Path& piece, bool horizontal, int seed)
    {
        g.saveState();
        g.reduceClipRegion (piece);
        const auto pb = piece.getBounds();

        const juce::Colour edge (0xff5c2f13), mid (0xffb5743f), warm (0xff9a5b2f);
        juce::ColourGradient base = horizontal
            ? juce::ColourGradient (edge, 0.0f, pb.getY(), edge, 0.0f, pb.getBottom(), false)
            : juce::ColourGradient (edge, pb.getX(), 0.0f, edge, pb.getRight(), 0.0f, false);
        base.addColour (0.35, warm);
        base.addColour (0.5, mid);
        base.addColour (0.7, warm);
        g.setGradientFill (base);
        g.fillRect (pb);

        juce::Random rnd (seed);
        const float len = horizontal ? pb.getWidth() : pb.getHeight();
        const float thick = horizontal ? pb.getHeight() : pb.getWidth();

        for (int i = 0; i < 120; ++i)
        {
            const float off = rnd.nextFloat() * thick;
            const float a1 = 0.3f + rnd.nextFloat() * 1.8f, f1 = 0.003f + rnd.nextFloat() * 0.008f;
            const float ph1 = rnd.nextFloat() * 6.28f;
            const float a2 = rnd.nextFloat() * 0.5f, f2 = 0.02f + rnd.nextFloat() * 0.05f;
            const float ph2 = rnd.nextFloat() * 6.28f;

            juce::Path line;
            bool first = true;
            for (float t = -10.0f; t <= len + 10.0f; t += 5.0f)
            {
                const float d = off + a1 * std::sin (t * f1 + ph1) + a2 * std::sin (t * f2 + ph2);
                const juce::Point<float> pt = horizontal ? juce::Point<float> (pb.getX() + t, pb.getY() + d)
                                                         : juce::Point<float> (pb.getX() + d, pb.getY() + t);
                if (first) { line.startNewSubPath (pt); first = false; }
                else       line.lineTo (pt);
            }

            const bool dark = rnd.nextFloat() < 0.72f;
            g.setColour (dark ? juce::Colour (0xff3a1805).withAlpha (0.10f + rnd.nextFloat() * 0.38f)
                              : juce::Colour (0xffe0a46c).withAlpha (0.06f + rnd.nextFloat() * 0.14f));
            g.strokePath (line, juce::PathStrokeType (0.4f + rnd.nextFloat() * 1.3f));
        }

        // lacquer sheen
        juce::ColourGradient sheen = horizontal
            ? juce::ColourGradient (juce::Colours::white.withAlpha (0.10f), 0.0f, pb.getY(),
                                    juce::Colours::white.withAlpha (0.0f), 0.0f, pb.getCentreY(), false)
            : juce::ColourGradient (juce::Colours::white.withAlpha (0.08f), pb.getX(), 0.0f,
                                    juce::Colours::white.withAlpha (0.0f), pb.getCentreX(), 0.0f, false);
        g.setGradientFill (sheen);
        g.fillRect (pb);
        g.restoreState();
    };

    juce::Path topP, bottomP, leftP, rightP;
    topP.addQuadrilateral (outer.getX(), outer.getY(), outer.getRight(), outer.getY(),
                           inner.getRight(), inner.getY(), inner.getX(), inner.getY());
    bottomP.addQuadrilateral (outer.getX(), outer.getBottom(), inner.getX(), inner.getBottom(),
                              inner.getRight(), inner.getBottom(), outer.getRight(), outer.getBottom());
    leftP.addQuadrilateral (outer.getX(), outer.getY(), inner.getX(), inner.getY(),
                            inner.getX(), inner.getBottom(), outer.getX(), outer.getBottom());
    rightP.addQuadrilateral (outer.getRight(), outer.getY(), outer.getRight(), outer.getBottom(),
                             inner.getRight(), inner.getBottom(), inner.getRight(), inner.getY());

    drawPiece (topP, true, 3);
    drawPiece (bottomP, true, 5);
    drawPiece (leftP, false, 7);
    drawPiece (rightP, false, 9);

    // mitre joints
    g.setColour (juce::Colour (0x70200c02));
    g.drawLine (outer.getX(), outer.getY(), inner.getX(), inner.getY(), 1.0f);
    g.drawLine (outer.getRight(), outer.getY(), inner.getRight(), inner.getY(), 1.0f);
    g.drawLine (outer.getX(), outer.getBottom(), inner.getX(), inner.getBottom(), 1.0f);
    g.drawLine (outer.getRight(), outer.getBottom(), inner.getRight(), inner.getBottom(), 1.0f);

    g.restoreState();

    // edges
    g.setColour (juce::Colour (0x50ffd9ab));
    g.drawRoundedRectangle (outer.reduced (1.5f), 11.0f, 1.2f);
    g.setColour (juce::Colour (0xb0000000));
    g.drawRoundedRectangle (outer.reduced (0.5f), 12.0f, 1.0f);

    // recess shadow where the panels sit in the frame
    for (int i = 0; i < 4; ++i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.22f - 0.05f * (float) i));
        g.drawRect (inner.expanded ((float) i + 0.5f), 1.0f);
    }
}

void PanelContent::drawPanel (juce::Graphics& g, juce::Rectangle<float> area, int seed)
{
    juce::ColourGradient grad (Colours::panelTop, 0.0f, area.getY(), Colours::panelBottom, 0.0f, area.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRect (area);

    // brushed finish
    juce::Random rnd (seed);
    for (float y = area.getY(); y < area.getBottom(); y += 1.0f)
    {
        const bool light = rnd.nextBool();
        g.setColour ((light ? juce::Colours::white : juce::Colours::black).withAlpha (rnd.nextFloat() * (light ? 0.035f : 0.05f)));
        const float x0 = area.getX() + rnd.nextFloat() * 60.0f;
        const float x1 = area.getRight() - rnd.nextFloat() * 60.0f;
        g.fillRect (juce::Rectangle<float> (x0, y, x1 - x0, 0.7f));
    }

    // soft sheen
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.10f), 0.0f, area.getY(),
                                juce::Colours::white.withAlpha (0.0f), 0.0f, area.getY() + area.getHeight() * 0.45f, false);
    g.setGradientFill (sheen);
    g.fillRect (area);

    // bevel
    g.setColour (juce::Colour (0xffe36a6d).withAlpha (0.55f));
    g.fillRect (juce::Rectangle<float> (area.getX(), area.getY(), area.getWidth(), 1.0f));
    g.fillRect (juce::Rectangle<float> (area.getX(), area.getY(), 1.0f, area.getHeight()));
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRect (juce::Rectangle<float> (area.getX(), area.getBottom() - 1.0f, area.getWidth(), 1.0f));
    g.fillRect (juce::Rectangle<float> (area.getRight() - 1.0f, area.getY(), 1.0f, area.getHeight()));
}

void PanelContent::drawScrew (juce::Graphics& g, juce::Point<float> c, float r, float angle)
{
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (c.x - r - 1.2f, c.y - r - 0.6f, 2.0f * r + 2.4f, 2.0f * r + 3.0f);

    juce::ColourGradient dome (juce::Colour (0xfff6f6f6), c.x - r * 0.4f, c.y - r * 0.5f,
                               juce::Colour (0xff666666), c.x + r, c.y + r, true);
    g.setGradientFill (dome);
    g.fillEllipse (c.x - r, c.y - r, 2.0f * r, 2.0f * r);
    g.setColour (juce::Colour (0xff2a2a2a));
    g.drawEllipse (c.x - r, c.y - r, 2.0f * r, 2.0f * r, 0.8f);

    for (float a : { angle, angle + juce::MathConstants<float>::halfPi })
    {
        const auto p0 = polar (c, r * 0.62f, a);
        const auto p1 = polar (c, r * 0.62f, a + juce::MathConstants<float>::pi);
        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.drawLine ({ p0.translated (0.5f, 0.7f), p1.translated (0.5f, 0.7f) }, r * 0.2f);
        g.setColour (juce::Colour (0xff1e1e1e));
        g.drawLine ({ p0, p1 }, r * 0.22f);
    }
}

void PanelContent::drawSeparator (juce::Graphics& g, float x, float y0, float y1)
{
    g.setColour (Colours::panelDark.withAlpha (0.9f));
    g.fillRect (juce::Rectangle<float> (x - 1.0f, y0, 1.5f, y1 - y0));
    g.setColour (Colours::panelLight.withAlpha (0.45f));
    g.fillRect (juce::Rectangle<float> (x + 0.5f, y0, 1.0f, y1 - y0));
}

void PanelContent::drawBadge (juce::Graphics& g, juce::Point<float> c, float r)
{
    for (int i = 5; i >= 1; --i)
    {
        const float rr = r + (float) i * 1.2f;
        g.setColour (juce::Colours::black.withAlpha (0.08f));
        g.fillEllipse (c.x - rr, c.y - rr + 2.0f, 2.0f * rr, 2.0f * rr);
    }

    juce::ColourGradient ring (juce::Colour (0xfff0f0f0), c.x, c.y - r, juce::Colour (0xff555555), c.x, c.y + r, false);
    ring.addColour (0.5, juce::Colour (0xffbdbdbd));
    g.setGradientFill (ring);
    g.fillEllipse (c.x - r, c.y - r, 2.0f * r, 2.0f * r);

    const float ir = r * 0.84f;
    juce::ColourGradient disc (juce::Colour (0xff9a1316), c.x - ir * 0.3f, c.y - ir * 0.4f,
                               juce::Colour (0xff4a0507), c.x + ir, c.y + ir, true);
    g.setGradientFill (disc);
    g.fillEllipse (c.x - ir, c.y - ir, 2.0f * ir, 2.0f * ir);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (c.x - ir, c.y - ir, 2.0f * ir, 2.0f * ir, 1.0f);

    const float gr = r * 0.74f;
    g.setColour (Colours::scaleGreen.withAlpha (0.85f));
    g.drawEllipse (c.x - gr, c.y - gr, 2.0f * gr, 2.0f * gr, 1.2f);

    g.setFont (Fonts::label (r * 0.95f));
    drawShadowedText (g, "M", { c.x - r, c.y - r * 0.62f, 2.0f * r, r * 1.2f }, juce::Justification::centred,
                      Colours::labelCream, 1.4f);
}

//==============================================================================
void PanelContent::drawKnobScale (juce::Graphics& g, const KnobSpec& s)
{
    auto* param = apvts.getParameter (s.paramId);
    if (param == nullptr)
        return;

    const float a0 = juce::degreesToRadians (s.startDeg);
    const float a1 = juce::degreesToRadians (s.endDeg);
    const bool big = s.radius >= 35.0f;

    // ticks
    g.setColour (Colours::textShadow);
    for (int pass = 0; pass < 2; ++pass)
    {
        g.setColour (pass == 0 ? Colours::textShadow : Colours::scaleGreen);
        const float off = pass == 0 ? 0.8f : 0.0f;
        for (int i = 0; i < s.numTicks; ++i)
        {
            const float prop = s.numTicks > 1 ? (float) i / (float) (s.numTicks - 1) : 0.0f;
            const float a = a0 + prop * (a1 - a0);
            const auto p0 = polar (s.centre, s.radius + 3.0f, a).translated (off * 0.6f, off);
            const auto p1 = polar (s.centre, s.radius + (big ? 8.5f : 6.5f), a).translated (off * 0.6f, off);
            g.drawLine ({ p0, p1 }, 1.1f);
        }
    }

    // labels
    std::vector<std::pair<float, juce::String>> labels = s.labels;
    if (s.paramId == ParamIDs::range)
    {
        labels.clear();
        const float factor = range20State ? 1.0f : 0.2f;
        for (float v : { 0.0f, 4.0f, 8.0f, 12.0f, 20.0f })
        {
            const float shown = v * factor;
            labels.push_back ({ v, range20State ? juce::String ((int) v)
                                                : (shown == 0.0f ? juce::String ("0") : juce::String (shown, 1)) });
        }
    }

    const auto font = Fonts::numbers (big ? 12.5f : 11.5f);
    g.setFont (font);
    for (auto& [value, text] : labels)
    {
        const float prop = param->convertTo0to1 (value);
        const float a = a0 + prop * (a1 - a0);
        const float w = juce::GlyphArrangement::getStringWidth (font, text) + 2.0f;
        const float h = font.getHeight();
        const auto p = polar (s.centre, s.labelRadius + 0.42f * std::abs (std::sin (a)) * w, a);
        drawShadowedText (g, text, { p.x - w * 0.5f - 2.0f, p.y - h * 0.5f, w + 4.0f, h }, juce::Justification::centred,
                          Colours::scaleGreen);
    }

    if (s.name.isNotEmpty())
    {
        g.setFont (Fonts::label (9.5f));
        drawShadowedText (g, s.name, { s.centre.x - 90.0f, s.nameY - 7.0f, 180.0f, 14.0f }, juce::Justification::centred,
                          Colours::labelCream);
    }
}

void PanelContent::drawGrScale (juce::Graphics& g, juce::Rectangle<float> meter)
{
    const float fullScale = range20State ? 20.0f : 4.0f;
    const auto inner = meter.reduced (3.0f);
    const float segW = inner.getWidth() / (float) SegmentMeter::numGrSegments;
    const float step = fullScale / (float) SegmentMeter::numGrSegments;

    // well around the meter
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (meter.expanded (2.0f), 3.0f);

    const auto font = Fonts::numbers (10.0f);
    g.setFont (font);
    for (int j = 1; j <= 10; ++j)
    {
        const float v = fullScale * (float) j / 10.0f;
        const int seg = juce::roundToInt (v / step) - 1;
        const float x = inner.getRight() - ((float) seg + 0.5f) * segW;

        g.setColour (Colours::scaleGreen);
        g.fillRect (juce::Rectangle<float> (x - 0.5f, meter.getY() - 7.0f, 1.0f, 4.0f));

        const juce::String text = (range20State ? juce::String ((int) v) + ".0" : juce::String (v, 1)) + "dB";
        const float yBase = meter.getY() - 9.0f;
        g.saveState();
        g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, x, yBase));
        drawShadowedText (g, text, { x, yBase - 6.0f, 40.0f, 12.0f }, juce::Justification::centredLeft, Colours::scaleGreen);
        g.restoreState();
    }

    g.setFont (Fonts::label (9.5f));
    drawShadowedText (g, "Gain Reduction", { meter.getCentreX() - 90.0f, meter.getBottom() + 6.0f, 180.0f, 14.0f },
                      juce::Justification::centred, Colours::labelCream);
}

void PanelContent::drawLevelScale (juce::Graphics& g, juce::Rectangle<float> meter, bool labelsOnLeft)
{
    const auto inner = meter.reduced (3.0f);

    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (meter.expanded (2.0f), 3.0f);

    g.setFont (Fonts::numbers (10.5f));
    for (float m : { 0.0f, -4.0f, -8.0f, -16.0f, -24.0f, -36.0f, -48.0f })
    {
        const float y = inner.getBottom() - SegmentMeter::levelPosition (m) * inner.getHeight();
        const juce::String text = (m == 0.0f ? juce::String ("0") : juce::String ((int) m)) + "dB";

        g.setColour (Colours::scaleGreen);
        if (labelsOnLeft)
        {
            g.fillRect (juce::Rectangle<float> (meter.getX() - 7.0f, y - 0.5f, 4.0f, 1.0f));
            drawShadowedText (g, text, { meter.getX() - 50.0f, y - 6.0f, 41.0f, 12.0f }, juce::Justification::centredRight,
                              Colours::scaleGreen);
        }
        else
        {
            g.fillRect (juce::Rectangle<float> (meter.getRight() + 3.0f, y - 0.5f, 4.0f, 1.0f));
            drawShadowedText (g, text, { meter.getRight() + 9.0f, y - 6.0f, 41.0f, 12.0f }, juce::Justification::centredLeft,
                              Colours::scaleGreen);
        }
    }

    g.setFont (Fonts::label (8.0f));
    drawShadowedText (g, labelsOnLeft ? "L-In-R" : "L-Out-R",
                      { meter.getCentreX() - 40.0f, meter.getBottom() + 5.0f, 80.0f, 12.0f },
                      juce::Justification::centred, Colours::labelCream);
    const float dbX = labelsOnLeft ? meter.getX() - 30.0f : meter.getRight() + 28.0f;
    drawShadowedText (g, "dB", { dbX - 15.0f, meter.getBottom() + 5.0f, 30.0f, 12.0f },
                      juce::Justification::centred, Colours::labelCream);
}

//==============================================================================
MateoCompressorAudioProcessorEditor::MateoCompressorAudioProcessorEditor (MateoCompressorAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p), content (p)
{
    setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (content);

    const double ratio = (double) PanelContent::baseWidth / (double) PanelContent::baseHeight;
    setResizable (true, true);
    setResizeLimits (876, juce::roundToInt (876.0 / ratio), 2336, juce::roundToInt (2336.0 / ratio));
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio (ratio);

    const int w = juce::jlimit (876, 2336, (int) p.apvts.state.getProperty ("uiWidth", 1168));
    setSize (w, juce::roundToInt ((double) w / ratio));

    startTimerHz (30);
}

MateoCompressorAudioProcessorEditor::~MateoCompressorAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MateoCompressorAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
}

void MateoCompressorAudioProcessorEditor::resized()
{
    const float s = (float) getWidth() / (float) PanelContent::baseWidth;
    content.setTransform (juce::AffineTransform::scale (s));
    content.setBounds (0, 0, PanelContent::baseWidth, PanelContent::baseHeight);
    processorRef.apvts.state.setProperty ("uiWidth", getWidth(), nullptr);
}

void MateoCompressorAudioProcessorEditor::timerCallback()
{
    content.updateFromProcessor();
}
