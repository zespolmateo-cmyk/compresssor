#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr float kRatios[]     = { 1.5f, 2.0f, 3.0f, 4.0f, 10.0f };
    constexpr float kAttackMs[]   = { 0.3f, 1.0f, 3.0f, 10.0f, 20.0f, 30.0f, 50.0f };
    constexpr float kReleaseSec[] = { 0.05f, 0.08f, 0.1f, 0.3f, 0.6f };
    constexpr double kScFreqs[]   = { 60.0, 80.0, 120.0 };

    // Calibration of the analogue model: 0 dBFS = +18 dBu
    constexpr float kDbuAtZeroDbfs = 18.0f;
    // TX Drive reference: the transformer model starts to colour noticeably around 18 dB
    constexpr float kTxDriveRef = 30.0f;

    juce::String dbText (float v, int decimals = 1)
    {
        return (v > 0.0f ? "+" : "") + juce::String (v, decimals) + " dB";
    }
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout MateoCompressorAudioProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto floatParam = [&p] (const char* id, const char* name, NormalisableRange<float> range, float def,
                            std::function<String (float, int)> toText)
    {
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def,
                                                            AudioParameterFloatAttributes().withStringFromValueFunction (std::move (toText))));
    };
    auto boolParam = [&p] (const char* id, const char* name, bool def)
    {
        p.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
    };
    auto choiceParam = [&p] (const char* id, const char* name, StringArray items, int def)
    {
        p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def));
    };

    // ---- upper unit: the compressor
    floatParam (ParamIDs::threshold, "Threshold", { -1.0f, 22.0f, 1.0f }, 10.0f,
                [] (float v, int) { return String (roundToInt (v)) + " dBu"; });
    choiceParam (ParamIDs::ratio, "Ratio", { "1.5:1", "2:1", "3:1", "4:1", "10:1" }, 1);
    choiceParam (ParamIDs::attack, "Attack", { "0.3 ms", "1 ms", "3 ms", "10 ms", "20 ms", "30 ms", "50 ms" }, 3);
    choiceParam (ParamIDs::release, "Release", { "0.05 s", "0.08 s", "0.1 s", "0.3 s", "0.6 s" }, 3);
    floatParam (ParamIDs::makeup, "Make Up", { 0.0f, 6.0f, 0.25f }, 0.0f,
                [] (float v, int) { return dbText (v, 2); });

    NormalisableRange<float> rangeRange (0.0f, 20.0f, 0.1f);
    rangeRange.setSkewForCentre (8.0f);
    floatParam (ParamIDs::range, "Range", rangeRange, 12.0f,
                [] (float v, int) { return String (v, 1) + " (20 dB scale)"; });
    boolParam (ParamIDs::rangeOn, "Range On", true);
    boolParam (ParamIDs::range20, "Range 20 dB", true);

    choiceParam (ParamIDs::scMode, "SC-EQ Mode", { "Off", "HPF", "Mateo" }, 0);
    choiceParam (ParamIDs::scFreq, "SC-EQ Frequency", { "60 Hz", "80 Hz", "120 Hz" }, 1);
    boolParam (ParamIDs::ipTx, "IP-TX", false);
    boolParam (ParamIDs::opTx, "OP-TX", false);
    boolParam (ParamIDs::dualMono, "Dual Mono", false);
    boolParam (ParamIDs::burn, "Burn", false);
    boolParam (ParamIDs::compIn, "In", true);
    boolParam (ParamIDs::power, "Power", true);

    // ---- lower unit: the Mateo module
    floatParam (ParamIDs::inputGain, "Input Gain", { -12.0f, 12.0f, 0.1f }, 0.0f,
                [] (float v, int) { return dbText (v); });
    boolParam (ParamIDs::extKey, "Ext Key In", false);
    boolParam (ParamIDs::ambience, "Ambience", false);
    floatParam (ParamIDs::txDrive, "TX Drive", { 0.0f, 36.0f, 0.1f }, 18.0f,
                [] (float v, int) { return String (v, 1) + " dB"; });

    NormalisableRange<float> monoRange (19.0f, 2000.0f, 1.0f);
    monoRange.setSkewForCentre (200.0f);
    floatParam (ParamIDs::monoMaker, "Mono Maker", monoRange, 19.0f,
                [] (float v, int)
                {
                    if (v < 20.0f) return String ("Off");
                    if (v >= 1000.0f) return String (v / 1000.0f, 2) + " kHz";
                    return String (roundToInt (v)) + " Hz";
                });

    NormalisableRange<float> widthRange (0.0f, 400.0f, 1.0f);
    widthRange.setSkewForCentre (100.0f);
    floatParam (ParamIDs::width, "Stereo Width", widthRange, 100.0f,
                [] (float v, int) { return String (roundToInt (v)) + " %"; });
    floatParam (ParamIDs::headroom, "Headroom", { -12.0f, 12.0f, 0.1f }, 0.0f,
                [] (float v, int) { return dbText (v); });
    floatParam (ParamIDs::mix, "Parallel Mix", { 0.0f, 100.0f, 1.0f }, 100.0f,
                [] (float v, int) { return String (roundToInt (v)) + " %"; });
    boolParam (ParamIDs::autoGain, "Auto", false);
    floatParam (ParamIDs::outputGain, "Output Gain", { -12.0f, 12.0f, 0.1f }, 0.0f,
                [] (float v, int) { return dbText (v); });
    choiceParam (ParamIDs::oversampling, "Oversampling", { "1x", "2x", "4x" }, 1);

    return { p.begin(), p.end() };
}

//==============================================================================
MateoCompressorAudioProcessor::MateoCompressorAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                          .withInput ("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts (*this, nullptr, "MateoStereoMasteringCompressor", createParameterLayout())
{
    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    pThreshold = get (ParamIDs::threshold);  pRatio = get (ParamIDs::ratio);
    pAttack = get (ParamIDs::attack);        pRelease = get (ParamIDs::release);
    pMakeup = get (ParamIDs::makeup);        pRange = get (ParamIDs::range);
    pRangeOn = get (ParamIDs::rangeOn);      pRange20 = get (ParamIDs::range20);
    pScMode = get (ParamIDs::scMode);        pScFreq = get (ParamIDs::scFreq);
    pIpTx = get (ParamIDs::ipTx);            pOpTx = get (ParamIDs::opTx);
    pDualMono = get (ParamIDs::dualMono);    pBurn = get (ParamIDs::burn);
    pCompIn = get (ParamIDs::compIn);        pPower = get (ParamIDs::power);
    pInput = get (ParamIDs::inputGain);      pExtKey = get (ParamIDs::extKey);
    pAmbience = get (ParamIDs::ambience);    pTxDrive = get (ParamIDs::txDrive);
    pMonoMaker = get (ParamIDs::monoMaker);  pWidth = get (ParamIDs::width);
    pHeadroom = get (ParamIDs::headroom);    pMix = get (ParamIDs::mix);
    pAutoGain = get (ParamIDs::autoGain);    pOutput = get (ParamIDs::outputGain);
    pOversampling = get (ParamIDs::oversampling);
}

bool MateoCompressorAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    const auto mainIn = layouts.getMainInputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;
    if (mainIn != mainOut)
        return false;

    if (layouts.inputBuses.size() > 1)
    {
        const auto sc = layouts.getChannelSet (true, 1);
        if (! sc.isDisabled() && sc != juce::AudioChannelSet::mono() && sc != juce::AudioChannelSet::stereo())
            return false;
    }
    return true;
}

//==============================================================================
void MateoCompressorAudioProcessor::prepareToPlay (double sampleRate, int)
{
    baseRate = sampleRate;

    work.setSize (4, kChunk, false, true, true);
    bypassBuf.setSize (2, kChunk, false, true, true);

    for (int i = 0; i < 2; ++i)
    {
        oversamplers[i] = std::make_unique<juce::dsp::Oversampling<float>> (
            4, (size_t) (i + 1), juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
        oversamplers[i]->initProcessing ((size_t) kChunk);
    }

    bypassDelay.prepare (2048);

    const float inDb = pInput->load();
    sInput.reset (baseRate, 0.03);
    sInput.setCurrentAndTargetValue (mateo::dbToGain (inDb));
    sWidth.reset (baseRate, 0.03);
    sWidth.setCurrentAndTargetValue (pWidth->load() * 0.01f);
    sOutput.reset (baseRate, 0.03);
    sOutput.setCurrentAndTargetValue (mateo::dbToGain (pOutput->load() + (pAutoGain->load() > 0.5f ? -inDb : 0.0f)));
    sPower.reset (baseRate, 0.03);
    sPower.setCurrentAndTargetValue (pPower->load() > 0.5f ? 1.0f : 0.0f);
    sMonoAmt.reset (baseRate, 0.03);
    sMonoAmt.setCurrentAndTargetValue (pMonoMaker->load() >= 20.0f ? 1.0f : 0.0f);

    monoFreqCurrent = juce::jmax (20.0f, pMonoMaker->load());
    monoHp1.set (baseRate, monoFreqCurrent, 0.70710678);
    monoHp2.set (baseRate, monoFreqCurrent, 0.70710678);
    monoHp1.reset();
    monoHp2.reset();

    meters.inL = meters.inR = meters.outL = meters.outR = meters.grDb = 0.0f;

    osIndex = -1;
    configureOversampling (juce::jlimit (0, 2, (int) pOversampling->load()));
}

void MateoCompressorAudioProcessor::configureOversampling (int index)
{
    osIndex = index;
    activeOS = index > 0 ? oversamplers[index - 1].get() : nullptr;
    if (activeOS != nullptr)
        activeOS->reset();

    osRate = baseRate * (double) (1 << index);

    const int latency = activeOS != nullptr ? (int) std::lround (activeOS->getLatencyInSamples()) : 0;
    setLatencySamples (latency);
    bypassDelay.setDelay (latency);
    bypassDelay.reset();

    txIn.prepare (osRate, mateo::TransformerModel::Type::input);
    txOut.prepare (osRate, mateo::TransformerModel::Type::output);
    burnStage.prepare (osRate);
    scEq.prepare (osRate);
    scEq.reset();

    lastAttack = lastRelease = -1;
    ballL.reset();
    ballR.reset();

    auto initSmoother = [this] (juce::SmoothedValue<float>& s, float value)
    {
        s.reset (osRate, 0.03);
        s.setCurrentAndTargetValue (value);
    };
    initSmoother (sHeadroom, mateo::dbToGain (-pHeadroom->load()));
    initSmoother (sIpAmt, pIpTx->load() > 0.5f ? 1.0f : 0.0f);
    initSmoother (sOpAmt, pOpTx->load() > 0.5f ? 1.0f : 0.0f);
    initSmoother (sBurnAmt, pBurn->load() > 0.5f ? 1.0f : 0.0f);
    initSmoother (sAmbAmt, pAmbience->load() > 0.5f ? 1.0f : 0.0f);
    initSmoother (sMakeup, pCompIn->load() > 0.5f ? mateo::dbToGain (pMakeup->load()) : 1.0f);
    initSmoother (sMix, pMix->load() * 0.01f);
    sTxK.reset (osRate, 0.03);
    sTxK.setCurrentAndTargetValue (mateo::dbToGain (pTxDrive->load() - kTxDriveRef));
}

//==============================================================================
void MateoCompressorAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numMain = juce::jmin (2, getMainBusNumOutputChannels());
    if (numMain <= 0 || numSamples <= 0)
        return;

    const int wantedOS = juce::jlimit (0, 2, (int) pOversampling->load());
    if (wantedOS != osIndex)
        configureOversampling (wantedOS);

    for (int start = 0; start < numSamples; start += kChunk)
        processChunk (buffer, numMain, start, juce::jmin (kChunk, numSamples - start));
}

void MateoCompressorAudioProcessor::processChunk (juce::AudioBuffer<float>& io, int numMain, int start, int n)
{
    // ---------------------------------------------------------------- parameters
    gc.thresholdDb = pThreshold->load() - kDbuAtZeroDbfs;
    gc.slope = 1.0f - 1.0f / kRatios[juce::jlimit (0, 4, (int) pRatio->load())];
    gc.rangeEnabled = pRangeOn->load() > 0.5f;
    gc.rangeDb = pRange->load() * (pRange20->load() > 0.5f ? 1.0f : 0.2f);

    const int atk = juce::jlimit (0, 6, (int) pAttack->load());
    const int rel = juce::jlimit (0, 4, (int) pRelease->load());
    if (atk != lastAttack || rel != lastRelease)
    {
        lastAttack = atk;
        lastRelease = rel;
        ballL.set (osRate, kAttackMs[atk] * 0.001, kReleaseSec[rel]);
        ballR.set (osRate, kAttackMs[atk] * 0.001, kReleaseSec[rel]);
    }

    const int scm = juce::jlimit (0, 2, (int) pScMode->load());
    const double scf = kScFreqs[juce::jlimit (0, 2, (int) pScFreq->load())];
    if (scm != scEq.getMode() || scf != scEq.getFreq())
        scEq.configure (scm, scf);

    const bool dualMono = pDualMono->load() > 0.5f;
    const bool compOn = pCompIn->load() > 0.5f;

    // external key
    const float* keyL = nullptr;
    const float* keyR = nullptr;
    if (pExtKey->load() > 0.5f && getBusCount (true) > 1)
    {
        if (auto* scBus = getBus (true, 1); scBus != nullptr && scBus->isEnabled())
        {
            const int numKey = scBus->getNumberOfChannels();
            const int first = scBus->getChannelIndexInProcessBlockBuffer (0);
            if (numKey > 0 && first + numKey <= io.getNumChannels())
            {
                keyL = io.getReadPointer (first, start);
                keyR = io.getReadPointer (first + (numKey > 1 ? 1 : 0), start);
            }
        }
    }
    const bool useKey = keyL != nullptr;

    const float inDb = pInput->load();
    sInput.setTargetValue (mateo::dbToGain (inDb));
    sOutput.setTargetValue (mateo::dbToGain (pOutput->load() + (pAutoGain->load() > 0.5f ? -inDb : 0.0f)));
    sWidth.setTargetValue (pWidth->load() * 0.01f);
    sPower.setTargetValue (pPower->load() > 0.5f ? 1.0f : 0.0f);

    const float mm = pMonoMaker->load();
    sMonoAmt.setTargetValue (mm >= 20.0f ? 1.0f : 0.0f);
    if (mm >= 20.0f && std::abs (mm - monoFreqCurrent) > 0.5f)
    {
        monoFreqCurrent = mm;
        monoHp1.set (baseRate, mm, 0.70710678);
        monoHp2.set (baseRate, mm, 0.70710678);
    }

    sHeadroom.setTargetValue (mateo::dbToGain (-pHeadroom->load()));
    sIpAmt.setTargetValue (pIpTx->load() > 0.5f ? 1.0f : 0.0f);
    sOpAmt.setTargetValue (pOpTx->load() > 0.5f ? 1.0f : 0.0f);
    sBurnAmt.setTargetValue (pBurn->load() > 0.5f ? 1.0f : 0.0f);
    sAmbAmt.setTargetValue (pAmbience->load() > 0.5f ? 1.0f : 0.0f);
    sMakeup.setTargetValue (compOn ? mateo::dbToGain (pMakeup->load()) : 1.0f);
    sMix.setTargetValue (pMix->load() * 0.01f);
    sTxK.setTargetValue (mateo::dbToGain (pTxDrive->load() - kTxDriveRef));

    // ---------------------------------------------------------------- input stage (base rate)
    float* wl = work.getWritePointer (0);
    float* wr = work.getWritePointer (1);
    float* kl = work.getWritePointer (2);
    float* kr = work.getWritePointer (3);
    float* bl = bypassBuf.getWritePointer (0);
    float* br = bypassBuf.getWritePointer (1);

    const float* inL = io.getReadPointer (0, start);
    const float* inR = numMain > 1 ? io.getReadPointer (1, start) : inL;

    float inPkL = 0.0f, inPkR = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        float l = inL[i], r = inR[i];

        float dl = l, dr = r;
        bypassDelay.process (dl, dr);
        bl[i] = dl;
        br[i] = dr;

        const float g = sInput.getNextValue();
        l *= g;
        r *= g;
        wl[i] = l;
        wr[i] = r;
        inPkL = juce::jmax (inPkL, std::abs (l));
        inPkR = juce::jmax (inPkR, std::abs (r));
    }
    MeterData::storeMax (meters.inL, inPkL);
    MeterData::storeMax (meters.inR, inPkR);

    if (useKey)
    {
        juce::FloatVectorOperations::copy (kl, keyL, n);
        juce::FloatVectorOperations::copy (kr, keyR, n);
    }
    else
    {
        juce::FloatVectorOperations::clear (kl, n);
        juce::FloatVectorOperations::clear (kr, n);
    }

    // ---------------------------------------------------------------- analogue model (oversampled)
    juce::dsp::AudioBlock<float> wBlock (work);
    auto sub = wBlock.getSubBlock (0, (size_t) n);
    juce::dsp::AudioBlock<float> osBlock = activeOS != nullptr ? activeOS->processSamplesUp (sub) : sub;

    const int len = (int) osBlock.getNumSamples();
    float* L = osBlock.getChannelPointer (0);
    float* R = osBlock.getChannelPointer (1);
    const float* KL = osBlock.getChannelPointer (2);
    const float* KR = osBlock.getChannelPointer (3);

    float grMax = 0.0f;

    for (int i = 0; i < len; ++i)
    {
        const float dryL = L[i], dryR = R[i];

        const float hrIn = sHeadroom.getNextValue();
        const float hrOut = 1.0f / hrIn;
        float ml = dryL * hrIn, mr = dryR * hrIn;

        const float k = sTxK.getNextValue();
        const float invK = 1.0f / k;

        // input transformer
        const float ipA = sIpAmt.getNextValue();
        if (ipA > 1.0e-4f)
        {
            ml += ipA * (txIn.process (0, ml, k, invK) - ml);
            mr += ipA * (txIn.process (1, mr, k, invK) - mr);
        }

        // detector
        float sl = useKey ? KL[i] * hrIn : ml;
        float sr = useKey ? KR[i] * hrIn : mr;
        sl = scEq.process (0, sl);
        sr = scEq.process (1, sr);

        const float lvlL = mateo::gainToDb (std::abs (sl));
        const float lvlR = mateo::gainToDb (std::abs (sr));

        float tgtL, tgtR;
        if (dualMono)
        {
            tgtL = gc.compute (lvlL);
            tgtR = gc.compute (lvlR);
        }
        else
        {
            tgtL = tgtR = gc.compute (juce::jmax (lvlL, lvlR));
        }
        if (! compOn)
            tgtL = tgtR = 0.0f;

        const float grL = ballL.process (tgtL);
        const float grR = ballR.process (tgtR);
        grMax = juce::jmax (grMax, juce::jmax (grL, grR));

        // VCA + make up
        const float mk = sMakeup.getNextValue();
        float yl = ml * mateo::dbToGain (-grL) * mk;
        float yr = mr * mateo::dbToGain (-grR) * mk;

        // Ambience: the side signal (room, reverb tails) gets only half of the gain reduction
        const float amb = sAmbAmt.getNextValue();
        if (amb > 1.0e-4f)
        {
            const float mid = 0.5f * (yl + yr);
            const float sideC = 0.5f * (yl - yr);
            const float sideA = 0.5f * (ml - mr) * mateo::dbToGain (-0.25f * (grL + grR)) * mk;
            const float side = sideC + amb * (sideA - sideC);
            yl = mid + side;
            yr = mid - side;
        }

        // Burn
        const float bA = sBurnAmt.getNextValue();
        if (bA > 1.0e-4f)
        {
            yl += bA * (burnStage.process (0, yl) - yl);
            yr += bA * (burnStage.process (1, yr) - yr);
        }

        // output transformer
        const float opA = sOpAmt.getNextValue();
        if (opA > 1.0e-4f)
        {
            yl += opA * (txOut.process (0, yl, k, invK) - yl);
            yr += opA * (txOut.process (1, yr, k, invK) - yr);
        }

        yl *= hrOut;
        yr *= hrOut;

        // parallel mix
        const float mx = sMix.getNextValue();
        L[i] = dryL + mx * (yl - dryL);
        R[i] = dryR + mx * (yr - dryR);
    }

    MeterData::storeMax (meters.grDb, grMax);

    if (activeOS != nullptr)
    {
        auto outBlock = wBlock.getSubsetChannelBlock (0, 2).getSubBlock (0, (size_t) n);
        activeOS->processSamplesDown (outBlock);
    }

    // ---------------------------------------------------------------- output stage (base rate)
    float* oL = io.getWritePointer (0, start);
    float* oR = numMain > 1 ? io.getWritePointer (1, start) : nullptr;

    float outPkL = 0.0f, outPkR = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float mid = 0.5f * (wl[i] + wr[i]);
        float side = 0.5f * (wl[i] - wr[i]);

        // Mono Maker (24 dB/oct high-pass on the side signal)
        const float hp = monoHp2.process (monoHp1.process (side));
        side += sMonoAmt.getNextValue() * (hp - side);

        side *= sWidth.getNextValue();

        const float og = sOutput.getNextValue();
        float l = (mid + side) * og;
        float r = (mid - side) * og;

        const float pw = sPower.getNextValue();
        l = bl[i] + pw * (l - bl[i]);
        r = br[i] + pw * (r - br[i]);

        if (oR != nullptr)
        {
            oL[i] = l;
            oR[i] = r;
        }
        else
        {
            oL[i] = 0.5f * (l + r);
        }
        outPkL = juce::jmax (outPkL, std::abs (l));
        outPkR = juce::jmax (outPkR, std::abs (r));
    }
    MeterData::storeMax (meters.outL, outPkL);
    MeterData::storeMax (meters.outR, outPkR);
}

//==============================================================================
void MateoCompressorAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void MateoCompressorAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* MateoCompressorAudioProcessor::createEditor()
{
    return new MateoCompressorAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MateoCompressorAudioProcessor();
}
