#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace dsp6
{
    constexpr double kPi = 3.14159265358979323846;

    // 2-sample polynomial band-limited step residual.
    inline float polyBlep (double t, double dt)
    {
        if (t < dt)
        {
            t /= dt;
            return (float) (t + t - t * t - 1.0);
        }
        if (t > 1.0 - dt)
        {
            t = (t - 1.0) / dt;
            return (float) (t * t + t + t + 1.0);
        }
        return 0.0f;
    }

    // Small, fast PRNG (xorshift32). Each voice owns one so noise is uncorrelated.
    struct Rng
    {
        uint32_t s = 0x9E3779B9u;
        void seed (uint32_t v) { s = v ? v : 0x9E3779B9u; }
        uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
        float bipolar() { return (float) ((int32_t) next()) * (1.0f / 2147483648.0f); }
        float unipolar() { return (float) (next() >> 8) * (1.0f / 16777216.0f); }
    };

    // One-pole parameter smoother.
    struct Smoother
    {
        float value = 0.0f, coef = 0.0f;
        void setTime (double seconds, double sr) { coef = (float) std::exp (-1.0 / (std::max (1.0e-4, seconds) * sr)); }
        void reset (float v) { value = v; }
        float process (float target) { value = target + coef * (value - target); return value; }
    };

    // Gentle safety clipper: transparent below 0.8, soft knee above.
    inline float softClip (float x)
    {
        const float a = std::fabs (x);
        if (a < 0.8f) return x;
        const float y = 0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f);
        return x < 0 ? -y : y;
    }

    // ------------------------------------------------------------------------
    // ADSR modelled on the Juno's analog envelope: an RC attack charging toward an
    // overshoot target (slightly convex, snappy), exponential decay and release.
    // ------------------------------------------------------------------------
    class Envelope
    {
    public:
        enum Stage { Idle, Attack, Decay, Release };

        void setSampleRate (double sr) { fs = sr; }

        // a/d/r in seconds, s in 0..1
        void setParams (float a, float d, float s, float r)
        {
            sustain = s;
            constexpr double overshoot = 1.3;
            const double attackTau = std::max (0.0005, (double) a) / std::log (overshoot / (overshoot - 1.0));
            attackCoef  = (float) std::exp (-1.0 / (attackTau * fs));
            decayCoef   = (float) std::exp (-1.0 / (std::max (0.001, (double) d) / 4.0 * fs));
            releaseCoef = (float) std::exp (-1.0 / (std::max (0.001, (double) r) / 4.0 * fs));
        }

        void noteOn()  { stage = Attack; }          // legato-safe: continues from current level
        void noteOff() { if (stage != Idle) stage = Release; }
        void reset()   { stage = Idle; value = 0.0f; }
        bool isActive() const { return stage != Idle; }
        Stage getStage() const { return stage; }

        float process()
        {
            switch (stage)
            {
                case Attack:
                    value = 1.3f + attackCoef * (value - 1.3f);
                    if (value >= 1.0f) { value = 1.0f; stage = Decay; }
                    break;
                case Decay:
                    value = sustain + decayCoef * (value - sustain);
                    break;
                case Release:
                    value *= releaseCoef;
                    if (value < 1.0e-5f) { value = 0.0f; stage = Idle; }
                    break;
                case Idle: default: break;
            }
            return value;
        }

        float value = 0.0f;

    private:
        double fs = 48000.0;
        Stage stage = Idle;
        float sustain = 1.0f, attackCoef = 0.0f, decayCoef = 0.0f, releaseCoef = 0.0f;
    };

    // ------------------------------------------------------------------------
    // 4-pole OTA cascade in the spirit of the IR3109 VCF.
    // Zero-delay-feedback (TPT) one-pole stages; the global resonance loop is
    // solved linearly and then saturated, which keeps it stable into
    // self-oscillation and gives the soft, round Juno resonance.
    // ------------------------------------------------------------------------
    class LadderFilter
    {
    public:
        void reset() { s1 = s2 = s3 = s4 = 0.0f; }

        // g = tan(pi*fc/fs), k = resonance 0..~4.2
        inline float process (float x, float g, float k)
        {
            const float G  = g / (1.0f + g);
            const float b  = 1.0f - G;
            const float G2 = G * G, G3 = G2 * G, G4 = G2 * G2;

            const float S = b * (G3 * s1 + G2 * s2 + G * s3 + s4);
            // Partial passband compensation: the real filter thins out with resonance,
            // but not as drastically as an uncompensated ladder.
            const float in = x * (1.0f + 0.3f * k);
            float u = (in - k * S) / (1.0f + k * G4);
            u = std::tanh (u * 0.9f) * (1.0f / 0.9f);

            float v, y1, y2, y3, y4;
            v = (u  - s1) * G; y1 = v + s1; s1 = y1 + v;
            v = (y1 - s2) * G; y2 = v + s2; s2 = y2 + v;
            v = (y2 - s3) * G; y3 = v + s3; s3 = y3 + v;
            v = (y3 - s4) * G; y4 = v + s4; s4 = y4 + v;
            return y4;
        }

    private:
        float s1 = 0, s2 = 0, s3 = 0, s4 = 0;
    };

    // TPT one-pole high-pass.
    class OnePoleHP
    {
    public:
        void reset() { s = 0.0f; }
        void setCutoff (double fc, double fs)
        {
            const double g = std::tan (kPi * std::min (fc, 0.45 * fs) / fs);
            G = (float) (g / (1.0 + g));
        }
        float process (float x)
        {
            const float v = (x - s) * G;
            const float lp = v + s;
            s = lp + v;
            return x - lp;
        }
    private:
        float s = 0.0f, G = 0.0f;
    };

    // TPT one-pole low-pass.
    class OnePoleLP
    {
    public:
        void reset() { s = 0.0f; }
        void setCutoff (double fc, double fs)
        {
            const double g = std::tan (kPi * std::min (fc, 0.45 * fs) / fs);
            G = (float) (g / (1.0 + g));
        }
        float process (float x)
        {
            const float v = (x - s) * G;
            const float lp = v + s;
            s = lp + v;
            return lp;
        }
    private:
        float s = 0.0f, G = 0.0f;
    };
}
