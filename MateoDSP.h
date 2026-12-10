#pragma once

// Mateo Stereo Mastering Compressor - DSP building blocks (header only, no JUCE dependency)

#include <algorithm>
#include <cmath>
#include <vector>

namespace mateo
{
constexpr double kPi = 3.14159265358979323846;
constexpr float kDbToNeper = 0.11512925464970229f; // ln(10)/20

inline float dbToGain (float db) noexcept { return std::exp (db * kDbToNeper); }
inline float gainToDb (float g) noexcept { return 20.0f * std::log10 (std::max (g, 1.0e-9f)); }

inline double clampFreq (double fs, double f) noexcept { return std::clamp (f, 5.0, fs * 0.49); }

//==============================================================================
// RBJ biquad, transposed direct form II
struct Biquad
{
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;

    void reset() noexcept { z1 = z2 = 0.0f; }
    void setIdentity() noexcept { b0 = 1.0f; b1 = b2 = a1 = a2 = 0.0f; }

    inline float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void setHighPass (double fs, double f, double q) noexcept
    {
        f = clampFreq (fs, f);
        const double w0 = 2.0 * kPi * f / fs, cw = std::cos (w0), alpha = std::sin (w0) / (2.0 * q);
        const double a0 = 1.0 + alpha;
        set ((1.0 + cw) * 0.5 / a0, -(1.0 + cw) / a0, (1.0 + cw) * 0.5 / a0, -2.0 * cw / a0, (1.0 - alpha) / a0);
    }

    void setLowPass (double fs, double f, double q) noexcept
    {
        f = clampFreq (fs, f);
        const double w0 = 2.0 * kPi * f / fs, cw = std::cos (w0), alpha = std::sin (w0) / (2.0 * q);
        const double a0 = 1.0 + alpha;
        set ((1.0 - cw) * 0.5 / a0, (1.0 - cw) / a0, (1.0 - cw) * 0.5 / a0, -2.0 * cw / a0, (1.0 - alpha) / a0);
    }

    void setLowShelf (double fs, double f, double q, double gainDb) noexcept
    {
        f = clampFreq (fs, f);
        const double A = std::pow (10.0, gainDb / 40.0), w0 = 2.0 * kPi * f / fs;
        const double cw = std::cos (w0), alpha = std::sin (w0) / (2.0 * q), sa = 2.0 * std::sqrt (A) * alpha;
        const double a0 = (A + 1.0) + (A - 1.0) * cw + sa;
        set (A * ((A + 1.0) - (A - 1.0) * cw + sa) / a0,
             2.0 * A * ((A - 1.0) - (A + 1.0) * cw) / a0,
             A * ((A + 1.0) - (A - 1.0) * cw - sa) / a0,
             -2.0 * ((A - 1.0) + (A + 1.0) * cw) / a0,
             ((A + 1.0) + (A - 1.0) * cw - sa) / a0);
    }

    void setPeak (double fs, double f, double q, double gainDb) noexcept
    {
        f = clampFreq (fs, f);
        const double A = std::pow (10.0, gainDb / 40.0), w0 = 2.0 * kPi * f / fs;
        const double cw = std::cos (w0), alpha = std::sin (w0) / (2.0 * q);
        const double a0 = 1.0 + alpha / A;
        set ((1.0 + alpha * A) / a0, -2.0 * cw / a0, (1.0 - alpha * A) / a0, -2.0 * cw / a0, (1.0 - alpha / A) / a0);
    }

private:
    void set (double nb0, double nb1, double nb2, double na1, double na2) noexcept
    {
        b0 = (float) nb0; b1 = (float) nb1; b2 = (float) nb2; a1 = (float) na1; a2 = (float) na2;
    }
};

//==============================================================================
// Topology-preserving one-pole low-pass
struct OnePoleLP
{
    float G = 0.0f, s = 0.0f;

    void set (double fs, double f) noexcept
    {
        const double g = std::tan (kPi * clampFreq (fs, f) / fs);
        G = (float) (g / (1.0 + g));
    }
    void reset() noexcept { s = 0.0f; }

    inline float process (float x) noexcept
    {
        const float v = (x - s) * G;
        const float y = v + s;
        s = y + v;
        return y;
    }
};

//==============================================================================
// DC blocker
struct DCBlocker
{
    float R = 0.9995f, x1 = 0.0f, y1 = 0.0f;

    void set (double fs, double fc) noexcept { R = (float) std::exp (-2.0 * kPi * fc / fs); }
    void reset() noexcept { x1 = y1 = 0.0f; }

    inline float process (float x) noexcept
    {
        const float y = x - x1 + R * y1;
        x1 = x;
        y1 = y;
        return y;
    }
};

//==============================================================================
// Cytomic-style state variable filter, high-pass output only (used for the Mono Maker)
struct SVFHighPass
{
    float k = 1.41421356f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
    float ic1 = 0.0f, ic2 = 0.0f;

    void set (double fs, double f, double q) noexcept
    {
        const double g = std::tan (kPi * clampFreq (fs, f) / fs);
        k = (float) (1.0 / q);
        const double na1 = 1.0 / (1.0 + g * (g + k));
        a1 = (float) na1;
        a2 = (float) (g * na1);
        a3 = (float) (g * g * na1);
    }
    void reset() noexcept { ic1 = ic2 = 0.0f; }

    inline float process (float v0) noexcept
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        return v0 - k * v1 - v2;
    }
};

//==============================================================================
// Asymmetric soft saturation with unity small-signal gain (produces even harmonics).
inline float asymSat (float x, float drive, float bias) noexcept
{
    const float tb = std::tanh (bias);
    const float norm = drive * (1.0f - tb * tb);
    return (std::tanh (drive * x + bias) - tb) / norm;
}

//==============================================================================
// Transformer + 2520-style op-amp stage model.
// The core saturates mostly at low frequencies, the op-amp adds a gentle full-band
// soft limit. TX Drive pushes the signal into the model; the level is compensated
// afterwards so that only the colour changes, not the loudness.
class TransformerModel
{
public:
    enum class Type { input, output };

    void prepare (double fs, Type t) noexcept
    {
        type = t;
        for (int ch = 0; ch < 2; ++ch)
        {
            lfSplit[ch].set (fs, type == Type::input ? 180.0 : 140.0);
            dc[ch].set (fs, 6.0);

            const double hfCut = type == Type::input ? 38000.0 : 26000.0;
            if (hfCut < fs * 0.42)
                hfRoll[ch].setLowPass (fs, hfCut, 0.6);
            else
                hfRoll[ch].setIdentity();

            // output transformer: a touch of low-end weight ("warmer, richer")
            if (type == Type::output)
                lfColour[ch].setPeak (fs, 48.0, 0.8, 0.7);
            else
                lfColour[ch].setPeak (fs, 30.0, 0.9, 0.3);
        }
        reset();
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            lfSplit[ch].reset(); dc[ch].reset(); hfRoll[ch].reset(); lfColour[ch].reset();
        }
    }

    // k = linear drive into the model, invK = 1/k
    inline float process (int ch, float x, float k, float invK) noexcept
    {
        const float u = x * k;
        const float low = lfSplit[ch].process (u);
        const float high = u - low;

        const float lowSat = type == Type::input ? std::tanh (low)
                                                 : asymSat (low, 1.0f, 0.25f);
        float y = high + lowSat;

        // 2520-style op-amp: clean until it gets close to the rails
        y = 2.5f * std::tanh (y * 0.4f);

        y = lfColour[ch].process (y);
        y = hfRoll[ch].process (y);
        y = dc[ch].process (y);
        return y * invK;
    }

private:
    Type type = Type::input;
    OnePoleLP lfSplit[2];
    DCBlocker dc[2];
    Biquad hfRoll[2], lfColour[2];
};

//==============================================================================
// "Burn": drives the VCA / output amplifier into asymmetric saturation.
class BurnStage
{
public:
    void prepare (double fs) noexcept
    {
        for (auto& d : dc)
            d.set (fs, 5.0);
        reset();
    }
    void reset() noexcept
    {
        for (auto& d : dc)
            d.reset();
    }
    inline float process (int ch, float x) noexcept
    {
        return dc[ch].process (asymSat (x, 1.2f, 0.15f));
    }

private:
    DCBlocker dc[2];
};

//==============================================================================
// Side-chain EQ: Off / HPF (60, 80, 120 Hz) / Mateo mode (40 Hz HPF + gentle negative shelf)
class SidechainEQ
{
public:
    enum Mode { off = 0, hpf = 1, mateo = 2 };

    void prepare (double fs) noexcept
    {
        sampleRate = fs;
        configure (mode, freq);
    }

    void configure (int newMode, double newFreq) noexcept
    {
        mode = newMode;
        freq = newFreq;
        for (int ch = 0; ch < 2; ++ch)
        {
            if (mode == hpf)
            {
                hp[ch].setHighPass (sampleRate, freq, 0.7071);
                shelf[ch].setIdentity();
            }
            else if (mode == mateo)
            {
                hp[ch].setHighPass (sampleRate, 40.0, 0.7071);
                shelf[ch].setLowShelf (sampleRate, 1200.0, 0.45, -4.0);
            }
            else
            {
                hp[ch].setIdentity();
                shelf[ch].setIdentity();
            }
        }
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch) { hp[ch].reset(); shelf[ch].reset(); }
    }

    inline float process (int ch, float x) noexcept
    {
        if (mode == off)
            return x;
        return shelf[ch].process (hp[ch].process (x));
    }

    int getMode() const noexcept { return mode; }
    double getFreq() const noexcept { return freq; }

private:
    double sampleRate = 44100.0, freq = 80.0;
    int mode = off;
    Biquad hp[2], shelf[2];
};

//==============================================================================
// VCA-style gain computer with soft knee and a Range ceiling.
struct GainComputer
{
    float thresholdDb = -8.0f;
    float slope = 0.5f;       // 1 - 1/ratio
    float kneeDb = 6.0f;
    bool rangeEnabled = true;
    float rangeDb = 12.0f;

    // returns positive gain reduction in dB
    inline float compute (float levelDb) const noexcept
    {
        const float over = levelDb - thresholdDb;
        float gr;
        if (2.0f * over < -kneeDb)
            gr = 0.0f;
        else if (2.0f * over > kneeDb)
            gr = slope * over;
        else
        {
            const float t = over + 0.5f * kneeDb;
            gr = slope * t * t / (2.0f * kneeDb);
        }

        if (rangeEnabled)
        {
            if (rangeDb < 0.01f)
                return 0.0f;
            // smooth minimum (gr, range): follows gr below the ceiling, flattens at the ceiling
            const float r = gr / rangeDb;
            const float r2 = r * r;
            gr = gr / std::sqrt (std::sqrt (1.0f + r2 * r2));
        }
        return gr;
    }
};

//==============================================================================
// Attack / release ballistics in the dB domain
struct Ballistics
{
    float attackCoeff = 0.0f, releaseCoeff = 0.0f, state = 0.0f;

    void set (double fs, double attackSec, double releaseSec) noexcept
    {
        attackCoeff = (float) std::exp (-1.0 / (attackSec * fs));
        releaseCoeff = (float) std::exp (-1.0 / (releaseSec * fs));
    }
    void reset() noexcept { state = 0.0f; }

    inline float process (float target) noexcept
    {
        const float c = target > state ? attackCoeff : releaseCoeff;
        state = target + c * (state - target);
        return state;
    }
};

//==============================================================================
// Simple integer delay (used to keep the bypass path time-aligned with the oversampled path)
class IntegerDelay
{
public:
    void prepare (int maxDelay)
    {
        size = 1;
        while (size < maxDelay + 2)
            size <<= 1;
        for (auto& b : buf)
        {
            b.assign ((size_t) size, 0.0f);
        }
        mask = size - 1;
        pos = 0;
    }
    void setDelay (int d) noexcept { delay = std::clamp (d, 0, size - 2); }
    void reset() noexcept
    {
        for (auto& b : buf)
            std::fill (b.begin(), b.end(), 0.0f);
    }

    // processes one stereo frame
    inline void process (float& l, float& r) noexcept
    {
        buf[0][(size_t) pos] = l;
        buf[1][(size_t) pos] = r;
        const int rd = (pos - delay) & mask;
        l = buf[0][(size_t) rd];
        r = buf[1][(size_t) rd];
        pos = (pos + 1) & mask;
    }

private:
    std::vector<float> buf[2];
    int size = 0, mask = 0, pos = 0, delay = 0;
};

} // namespace mateo
