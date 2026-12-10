#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "DSP/MateoDSP.h"

namespace ParamIDs
{
    // compressor (upper unit)
    inline constexpr const char* threshold  = "threshold";
    inline constexpr const char* ratio      = "ratio";
    inline constexpr const char* attack     = "attack";
    inline constexpr const char* release    = "release";
    inline constexpr const char* makeup     = "makeup";
    inline constexpr const char* range      = "range";
    inline constexpr const char* rangeOn    = "rangeOn";
    inline constexpr const char* range20    = "range20";
    inline constexpr const char* scMode     = "scMode";
    inline constexpr const char* scFreq     = "scFreq";
    inline constexpr const char* ipTx       = "ipTx";
    inline constexpr const char* opTx       = "opTx";
    inline constexpr const char* dualMono   = "dualMono";
    inline constexpr const char* burn       = "burn";
    inline constexpr const char* compIn     = "compIn";
    inline constexpr const char* power      = "power";
    // module (lower unit)
    inline constexpr const char* inputGain  = "inputGain";
    inline constexpr const char* extKey     = "extKey";
    inline constexpr const char* ambience   = "ambience";
    inline constexpr const char* txDrive    = "txDrive";
    inline constexpr const char* monoMaker  = "monoMaker";
    inline constexpr const char* width      = "width";
    inline constexpr const char* headroom   = "headroom";
    inline constexpr const char* mix        = "mix";
    inline constexpr const char* autoGain   = "autoGain";
    inline constexpr const char* outputGain = "outputGain";
    inline constexpr const char* oversampling = "oversampling";
}

//==============================================================================
struct MeterData
{
    std::atomic<float> inL { 0.0f }, inR { 0.0f }, outL { 0.0f }, outR { 0.0f }, grDb { 0.0f };

    static void storeMax (std::atomic<float>& a, float v) noexcept
    {
        float cur = a.load (std::memory_order_relaxed);
        while (v > cur && ! a.compare_exchange_weak (cur, v, std::memory_order_relaxed)) {}
    }
};

//==============================================================================
class MateoCompressorAudioProcessor : public juce::AudioProcessor
{
public:
    MateoCompressorAudioProcessor();
    ~MateoCompressorAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Mateo Stereo Mastering Compressor"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState apvts;
    MeterData meters;

    static constexpr int kChunk = 1024;

private:
    void configureOversampling (int index);
    void processChunk (juce::AudioBuffer<float>& io, int numMainChannels, int start, int n);

    // parameter pointers
    std::atomic<float>* pThreshold = nullptr; std::atomic<float>* pRatio = nullptr;
    std::atomic<float>* pAttack = nullptr;    std::atomic<float>* pRelease = nullptr;
    std::atomic<float>* pMakeup = nullptr;    std::atomic<float>* pRange = nullptr;
    std::atomic<float>* pRangeOn = nullptr;   std::atomic<float>* pRange20 = nullptr;
    std::atomic<float>* pScMode = nullptr;    std::atomic<float>* pScFreq = nullptr;
    std::atomic<float>* pIpTx = nullptr;      std::atomic<float>* pOpTx = nullptr;
    std::atomic<float>* pDualMono = nullptr;  std::atomic<float>* pBurn = nullptr;
    std::atomic<float>* pCompIn = nullptr;    std::atomic<float>* pPower = nullptr;
    std::atomic<float>* pInput = nullptr;     std::atomic<float>* pExtKey = nullptr;
    std::atomic<float>* pAmbience = nullptr;  std::atomic<float>* pTxDrive = nullptr;
    std::atomic<float>* pMonoMaker = nullptr; std::atomic<float>* pWidth = nullptr;
    std::atomic<float>* pHeadroom = nullptr;  std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pAutoGain = nullptr;  std::atomic<float>* pOutput = nullptr;
    std::atomic<float>* pOversampling = nullptr;

    double baseRate = 44100.0, osRate = 44100.0;
    int osIndex = -1;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversamplers[2];
    juce::dsp::Oversampling<float>* activeOS = nullptr;

    juce::AudioBuffer<float> work;     // 4 channels: main L/R + key L/R
    juce::AudioBuffer<float> bypassBuf; // 2 channels: time-aligned dry input

    // oversampled-rate DSP
    mateo::TransformerModel txIn, txOut;
    mateo::BurnStage burnStage;
    mateo::SidechainEQ scEq;
    mateo::GainComputer gc;
    mateo::Ballistics ballL, ballR;
    int lastAttack = -1, lastRelease = -1;

    juce::SmoothedValue<float> sHeadroom, sIpAmt, sOpAmt, sBurnAmt, sAmbAmt, sMakeup, sMix;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> sTxK;

    // base-rate DSP
    mateo::SVFHighPass monoHp1, monoHp2;
    juce::SmoothedValue<float> sInput, sWidth, sOutput, sPower, sMonoAmt;
    float monoFreqCurrent = 100.0f;
    mateo::IntegerDelay bypassDelay;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MateoCompressorAudioProcessor)
};
