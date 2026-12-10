#pragma once

#include "PluginProcessor.h"
#include "GUI/Widgets.h"

//==============================================================================
// The whole faceplate, laid out at a fixed base size and scaled by the editor.
class PanelContent : public juce::Component
{
public:
    // geometry: wooden frame around two red rack units (upper 262 px, lower 136 px, 6 px gap)
    static constexpr int frame = 26;
    static constexpr int panelWidth = 1424;
    static constexpr int upperHeight = 262;
    static constexpr int unitGap = 6;
    static constexpr int lowerHeight = 136;
    static constexpr int lowerTop = frame + upperHeight + unitGap;
    static constexpr int baseWidth = panelWidth + 2 * frame;
    static constexpr int baseHeight = upperHeight + unitGap + lowerHeight + 2 * frame;

    explicit PanelContent (MateoCompressorAudioProcessor&);
    ~PanelContent() override = default;

    void paint (juce::Graphics&) override;
    void updateFromProcessor(); // called by the editor's timer

private:
    struct KnobSpec
    {
        mateo::ui::MetalKnob* knob = nullptr;
        juce::String paramId;
        juce::Point<float> centre;
        float radius = 20.0f;
        float startDeg = -135.0f, endDeg = 135.0f;
        std::vector<std::pair<float, juce::String>> labels; // parameter value -> text
        int numTicks = 0;
        float labelRadius = 0.0f;
        juce::String name;
        float nameY = 0.0f;
    };

    struct ButtonSpec
    {
        mateo::ui::LedButton* button = nullptr;
        juce::String paramId;
        juce::Point<float> centre;
        float radius = 20.0f;
        juce::String name;
        float nameY = 0.0f;
    };

    void addKnob (mateo::ui::MetalKnob&, const juce::String& paramId, juce::Point<float> centre, float radius,
                  float startDeg, float endDeg, std::vector<std::pair<float, juce::String>> labels, int numTicks,
                  const juce::String& name, float nameY, float labelGap = 17.0f);
    void addButton (mateo::ui::LedButton&, const juce::String& paramId, juce::Point<float> centre, float radius,
                    const juce::String& name, float nameY);

    void renderBackground (juce::Graphics&);
    void drawWoodFrame (juce::Graphics&);
    void drawPanel (juce::Graphics&, juce::Rectangle<float> area, int seed);
    void drawScrew (juce::Graphics&, juce::Point<float> c, float r, float angle);
    void drawSeparator (juce::Graphics&, float x, float y0, float y1);
    void drawKnobScale (juce::Graphics&, const KnobSpec&);
    void drawLevelScale (juce::Graphics&, juce::Rectangle<float> meter, bool labelsOnLeft);
    void drawGrScale (juce::Graphics&, juce::Rectangle<float> meter);
    void drawBadge (juce::Graphics&, juce::Point<float> c, float r);

    static juce::Point<float> top (float x, float y) { return { (float) frame + x, (float) frame + y }; }
    static juce::Point<float> bottom (float x, float y) { return { (float) frame + x, (float) lowerTop + y }; }

    MateoCompressorAudioProcessor& processor;
    juce::AudioProcessorValueTreeState& apvts;

    // upper unit
    mateo::ui::MetalKnob thresholdKnob, ratioKnob, attackKnob, releaseKnob, makeupKnob, rangeKnob, scModeKnob, scFreqKnob;
    mateo::ui::LedButton rangeOnButton, range20Button, ipTxButton, opTxButton, dualMonoButton, burnButton, inButton;
    mateo::ui::LedButton powerButton { mateo::ui::LedButton::Icon::power };
    mateo::ui::StatusLed scLed;
    mateo::ui::SegmentMeter grMeter { mateo::ui::SegmentMeter::Kind::gainReduction };
    std::unique_ptr<mateo::ui::OversamplingSelector> osSelector;

    // lower unit
    mateo::ui::MetalKnob inputKnob, txDriveKnob, monoKnob, widthKnob, headroomKnob, mixKnob, outputKnob;
    mateo::ui::LedButton extKeyButton, ambienceButton, autoButton;
    mateo::ui::SegmentMeter inMeter { mateo::ui::SegmentMeter::Kind::stereoLevel };
    mateo::ui::SegmentMeter outMeter { mateo::ui::SegmentMeter::Kind::stereoLevel };

    std::vector<KnobSpec> knobSpecs;
    std::vector<ButtonSpec> buttonSpecs;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;

    juce::Rectangle<float> grMeterArea, inMeterArea, outMeterArea;

    juce::Image backgroundCache;
    float backgroundScale = 0.0f;
    bool range20State = true;

    float inL = 0.0f, inR = 0.0f, outL = 0.0f, outR = 0.0f, grShown = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanelContent)
};

//==============================================================================
class MateoCompressorAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MateoCompressorAudioProcessorEditor (MateoCompressorAudioProcessor&);
    ~MateoCompressorAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    MateoCompressorAudioProcessor& processorRef;
    mateo::ui::MateoLookAndFeel lookAndFeel;
    PanelContent content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MateoCompressorAudioProcessorEditor)
};
