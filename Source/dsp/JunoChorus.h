#pragma once
#include "DspUtils.h"
#include <vector>

namespace dsp6
{
    // Stereo bucket-brigade chorus modelled on the Juno-60's MN3009 circuit.
    // Two modulated delay taps driven by one triangle LFO in anti-phase (L / R),
    // band-limited like a BBD, summed with the dry signal.
    //   Mode I    : 0.513 Hz, 1.66 - 5.35 ms
    //   Mode II   : 0.863 Hz, 1.66 - 5.35 ms
    //   Mode I+II : 9.75 Hz,  3.3 - 3.7 ms (fast, shallow vibrato-chorus)
    class JunoChorus
    {
    public:
        void prepare (double sampleRate)
        {
            fs = sampleRate;
            const int size = (int) std::ceil (0.02 * fs) + 4;
            buffer.assign ((size_t) size, 0.0f);
            writePos = 0;
            for (auto* f : { &lpL1, &lpL2, &lpR1, &lpR2 }) { f->reset(); f->setCutoff (9500.0, fs); }
            preLp.reset(); preLp.setCutoff (12000.0, fs);
            rateS.setTime (0.05, fs); centreS.setTime (0.08, fs); depthS.setTime (0.08, fs); wetS.setTime (0.03, fs);
            rateS.reset (0.513f); centreS.reset (3.5f); depthS.reset (1.85f); wetS.reset (0.0f);
            phase = 0.0;
        }

        void setMode (int m) { mode = m; }

        void process (const float* mono, float* outL, float* outR, int n)
        {
            float targetRate = 0.513f, targetCentre = 3.505f, targetDepth = 1.845f, targetWet = 1.0f;
            switch (mode)
            {
                case 0:  targetWet = 0.0f; break;
                case 1:  break;
                case 2:  targetRate = 0.863f; break;
                case 3:  targetRate = 9.75f; targetCentre = 3.5f; targetDepth = 0.2f; break;
                default: break;
            }

            const int size = (int) buffer.size();
            for (int i = 0; i < n; ++i)
            {
                const float dry = mono[i];
                const float rate = rateS.process (targetRate);
                const float centre = centreS.process (targetCentre);
                const float depth = depthS.process (targetDepth);
                const float wet = wetS.process (targetWet);

                buffer[(size_t) writePos] = preLp.process (dry);

                // Triangle LFO, -1..1
                phase += rate / fs;
                if (phase >= 1.0) phase -= 1.0;
                const float tri = (float) (4.0 * std::fabs (phase - 0.5) - 1.0);

                const float dL = (centre + depth * tri) * 0.001f * (float) fs;
                const float dR = (centre - depth * tri) * 0.001f * (float) fs;

                const float wL = lpL2.process (lpL1.process (read (dL, size)));
                const float wR = lpR2.process (lpR1.process (read (dR, size)));

                // Juno chorus gets a little louder when engaged; keep most of that.
                const float makeup = 1.0f - 0.25f * wet;
                outL[i] = (dry + wet * wL) * makeup;
                outR[i] = (dry + wet * wR) * makeup;

                if (++writePos >= size) writePos = 0;
            }
        }

    private:
        float read (float delaySamples, int size) const
        {
            float rp = (float) writePos - delaySamples;
            while (rp < 0) rp += (float) size;
            const int i1 = (int) rp;
            const float f = rp - (float) i1;
            const int i0 = (i1 - 1 + size) % size, i2 = (i1 + 1) % size, i3 = (i1 + 2) % size;
            const float y0 = buffer[(size_t) i0], y1 = buffer[(size_t) i1], y2 = buffer[(size_t) i2], y3 = buffer[(size_t) i3];
            // 4-point Hermite
            const float c1 = 0.5f * (y2 - y0);
            const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
            const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
            return ((c3 * f + c2) * f + c1) * f + y1;
        }

        double fs = 48000.0, phase = 0.0;
        int mode = 0, writePos = 0;
        std::vector<float> buffer;
        OnePoleLP lpL1, lpL2, lpR1, lpR2, preLp;
        Smoother rateS, centreS, depthS, wetS;
    };
}
