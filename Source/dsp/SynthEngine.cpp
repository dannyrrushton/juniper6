#include "SynthEngine.h"

using namespace dsp6;

namespace
{
    // Panel-slider -> physical value mappings
    inline double lfoRateHz (float x)      { return 0.3 * std::pow (66.0, (double) x); }   // 0.3 .. 20 Hz
    inline double lfoDelaySec (float x)    { return 3.0 * (double) x * (double) x; }      // 0 .. 3 s
    inline float  attackSec (float x)      { return 0.001f * std::pow (3000.0f, x); }     // 1 ms .. 3 s
    inline float  decaySec (float x)       { return 0.002f * std::pow (6000.0f, x); }     // 2 ms .. 12 s
    inline double hpfHz (float x)          { return 15.0 * std::pow (2.0, (double) x * 6.6); } // 15 Hz .. ~1.5 kHz

    constexpr float kCutoffBaseHz = 15.0f;  // VCF slider 0 -> 15 Hz, 10 -> ~22 kHz
}

void SynthEngine::prepare (double sampleRate, int maxBlockSize)
{
    sr = sampleRate;
    maxBlock = maxBlockSize;
    mono.allocate ((size_t) juce::jmax (1, maxBlockSize), true);

    Rng seeder;
    seeder.seed (0x51A7E5u);
    for (int i = 0; i < kMaxVoices; ++i)
    {
        auto& v = voices[(size_t) i];
        v.env.setSampleRate (sr);
        v.rng.seed (seeder.next());
        v.detuneCents     = seeder.bipolar();         // unit values, scaled by Drift at render time
        v.cutoffOffsetOct = seeder.bipolar();
        v.driftPhase      = seeder.unipolar();
        v.driftRate       = 0.07f + 0.2f * seeder.unipolar();
        v.phase           = seeder.unipolar();        // free-running DCOs: no phase reset on note-on
    }

    for (auto* s : { &sFreq, &sRes, &sEnvAmt, &sVcfLfo, &sDcoLfo, &sPwm, &sSub, &sNoise, &sLevel, &sHpf, &sKybd })
        s->setTime (0.012, sr);
    sMaster.setTime (0.03, sr);
    sBend.setTime (0.004, sr);
    sMod.setTime (0.02, sr);

    chorus.prepare (sr);
    reset();
}

void SynthEngine::reset()
{
    for (auto& v : voices)
    {
        v.note = -1; v.gate = false; v.sustained = false;
        v.env.reset(); v.gateAmp = 0.0f; v.vcf.reset();
    }
    sFreq.reset (params.vcfFreq);  sRes.reset (params.vcfRes);   sEnvAmt.reset (params.vcfEnv);
    sVcfLfo.reset (params.vcfLfo); sDcoLfo.reset (params.dcoLfo); sPwm.reset (params.dcoPwm);
    sSub.reset (params.subLevel);  sNoise.reset (params.noiseLevel); sLevel.reset (params.vcaLevel);
    sHpf.reset (params.hpf);       sKybd.reset (params.vcfKybd);
    sMaster.reset (juce::Decibels::decibelsToGain (params.masterDb));
    sBend.reset (0.0f); sMod.reset (0.0f);
    pitchBend = 0.0f; modWheel = 0.0f; sustainPedal = false;
    hpf.reset(); dcBlock.reset();
    dcBlock.setCutoff (5.0, sr);
    lastHpfCut = -1.0f;
    lfoPhase = 0.0; lfoDelayClock = 10.0;
}

int SynthEngine::getNumActiveVoices() const
{
    int n = 0;
    for (auto& v : voices) if (v.isActive()) ++n;
    return n;
}

void SynthEngine::updateEnvelopeTimes()
{
    const float a = attackSec (params.envA), d = decaySec (params.envD), r = decaySec (params.envR);
    for (auto& v : voices) v.env.setParams (a, d, params.envS, r);
}

void SynthEngine::process (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi)
{
    const int n = buffer.getNumSamples();
    jassert (n <= maxBlock);
    if (n > maxBlock) { mono.allocate ((size_t) n, true); maxBlock = n; }

    updateEnvelopeTimes();
    chorus.setMode (params.chorusMode);

    // If the voice count was lowered, release the voices that are now out of range.
    for (int i = params.numVoices; i < kMaxVoices; ++i)
    {
        auto& v = voices[(size_t) i];
        if (v.gate) { v.gate = false; v.sustained = false; v.env.noteOff(); }
    }

    juce::FloatVectorOperations::clear (mono.get(), n);

    int pos = 0;
    for (const auto meta : midi)
    {
        const int s = juce::jlimit (0, n, meta.samplePosition);
        if (s > pos) { render (pos, s - pos); pos = s; }
        handleMidi (meta.getMessage());
    }
    if (pos < n) render (pos, n - pos);

    // ---- Global HPF -> DC block -> chorus -> master ------------------------
    float* m = mono.get();
    for (int i = 0; i < n; ++i)
    {
        const float h = sHpf.process (params.hpf);
        if (std::fabs (h - lastHpfCut) > 1.0e-4f) { hpf.setCutoff (hpfHz (h), sr); lastHpfCut = h; }
        m[i] = dcBlock.process (hpf.process (m[i]));
    }

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    juce::HeapBlock<float> tmpR;
    float* rOut = R;
    if (rOut == nullptr) { tmpR.allocate ((size_t) n, false); rOut = tmpR.get(); }

    chorus.process (m, L, rOut, n);

    const float masterTarget = juce::Decibels::decibelsToGain (params.masterDb, -36.0f);
    for (int i = 0; i < n; ++i)
    {
        const float g = sMaster.process (masterTarget);
        L[i] = softClip (L[i] * g);
        rOut[i] = softClip (rOut[i] * g);
        if (R == nullptr) L[i] = 0.5f * (L[i] + rOut[i]);
    }
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, n);
}

void SynthEngine::handleMidi (const juce::MidiMessage& msg)
{
    if (msg.isNoteOn())
        noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
    else if (msg.isNoteOff())
        noteOff (msg.getNoteNumber());
    else if (msg.isPitchWheel())
        pitchBend = (float) (msg.getPitchWheelValue() - 8192) / 8192.0f;
    else if (msg.isControllerOfType (1))
        modWheel = (float) msg.getControllerValue() / 127.0f;
    else if (msg.isSustainPedalOn())
        sustainPedal = true;
    else if (msg.isSustainPedalOff())
    {
        sustainPedal = false;
        for (auto& v : voices)
            if (v.sustained) { v.sustained = false; v.gate = false; v.releasedAt = ++noteCounter; v.env.noteOff(); }
    }
    else if (msg.isAllNotesOff())
        allNotesOff (false);
    else if (msg.isAllSoundOff() || msg.isResetAllControllers())
    {
        if (msg.isAllSoundOff()) allNotesOff (true);
        else { pitchBend = 0.0f; modWheel = 0.0f; sustainPedal = false; }
    }
}

void SynthEngine::allNotesOff (bool hard)
{
    sustainPedal = false;
    for (auto& v : voices)
    {
        v.gate = false; v.sustained = false; v.env.noteOff();
        if (hard) { v.env.reset(); v.gateAmp = 0.0f; v.vcf.reset(); }
    }
}

void SynthEngine::noteOn (int note, float velocity)
{
    if (velocity <= 0.0f) { noteOff (note); return; }

    const int nv = juce::jlimit (1, kMaxVoices, params.numVoices);

    bool anyHeld = false;
    for (int i = 0; i < nv; ++i) anyHeld |= voices[(size_t) i].gate;
    if (! anyHeld) lfoDelayClock = 0.0;   // LFO delay restarts on a fresh phrase, like the hardware

    int chosen = -1;

    // 1) Re-striking a note that is still sounding reuses its voice.
    for (int i = 0; i < nv && chosen < 0; ++i)
        if (voices[(size_t) i].note == note && voices[(size_t) i].isActive()) chosen = i;

    // 2) Cyclic assignment to the next completely silent voice (Juno-style rotation).
    for (int k = 0; k < nv && chosen < 0; ++k)
    {
        const int i = (rrIndex + k) % nv;
        if (! voices[(size_t) i].isActive()) chosen = i;
    }

    // 3) Oldest released voice.
    if (chosen < 0)
    {
        uint64_t oldest = UINT64_MAX;
        for (int i = 0; i < nv; ++i)
            if (! voices[(size_t) i].gate && voices[(size_t) i].releasedAt < oldest) { oldest = voices[(size_t) i].releasedAt; chosen = i; }
    }

    // 4) Steal the oldest held voice.
    if (chosen < 0)
    {
        uint64_t oldest = UINT64_MAX;
        for (int i = 0; i < nv; ++i)
            if (voices[(size_t) i].startedAt < oldest) { oldest = voices[(size_t) i].startedAt; chosen = i; }
    }

    auto& v = voices[(size_t) chosen];
    if (! v.isActive()) v.vcf.reset();
    v.note = note;
    v.velocity = velocity;
    v.gate = true;
    v.sustained = false;
    v.startedAt = ++noteCounter;
    v.env.noteOn();      // retrigger from the current level - no clicks on steals
    rrIndex = (chosen + 1) % nv;
}

void SynthEngine::noteOff (int note)
{
    for (auto& v : voices)
    {
        if (v.note == note && v.gate && ! v.sustained)
        {
            if (sustainPedal) { v.sustained = true; continue; }
            v.gate = false;
            v.releasedAt = ++noteCounter;
            v.env.noteOff();
        }
    }
}

void SynthEngine::render (int start, int num)
{
    const auto& p = params;
    const int nv = juce::jlimit (1, kMaxVoices, p.numVoices);
    const double invSr = 1.0 / sr;
    const double lfoInc = lfoRateHz (p.lfoRate) * invSr;
    const double delayT = lfoDelaySec (p.lfoDelay);
    const float rangeSemis = (float) ((p.dcoRange - 1) * 12);
    const float gateAtk = 1.0f - std::exp (-1.0f / (0.0015f * (float) sr));
    const float gateRel = 1.0f - std::exp (-1.0f / (0.004f * (float) sr));
    const float driftAmt = p.drift;
    const float envSign = p.envInvert ? -1.0f : 1.0f;
    const float nyquistLimit = 0.45f * (float) sr;

    float* out = mono.get() + start;

    for (int i = 0; i < num; ++i)
    {
        // ---- global modulation ----
        lfoPhase += lfoInc;
        if (lfoPhase >= 1.0) lfoPhase -= 1.0;
        const float lfo = (float) (4.0 * std::fabs (lfoPhase - 0.5) - 1.0);   // triangle -1..1

        float lfoFade = 1.0f;
        if (delayT > 0.0)
        {
            const double t = lfoDelayClock - 0.5 * delayT;
            lfoFade = (float) juce::jlimit (0.0, 1.0, t / (0.5 * delayT));
        }
        lfoDelayClock += invSr;

        const float freq   = sFreq.process (p.vcfFreq);
        const float res    = sRes.process (p.vcfRes);
        const float envAmt = sEnvAmt.process (p.vcfEnv);
        const float vcfLfo = sVcfLfo.process (p.vcfLfo);
        const float kybd   = sKybd.process (p.vcfKybd);
        const float dcoLfo = sDcoLfo.process (p.dcoLfo);
        const float pwmAmt = sPwm.process (p.dcoPwm);
        const float sub    = sSub.process (p.subLevel);
        const float noise  = sNoise.process (p.noiseLevel);
        const float level  = sLevel.process (p.vcaLevel);
        const float bend   = sBend.process (pitchBend);
        const float mod    = sMod.process (modWheel);

        const float lfoSemis = lfo * lfoFade * (dcoLfo * dcoLfo * 6.0f) + lfo * mod * p.modLfo * 1.5f;
        const float bendSemis = bend * (float) p.bendDcoSemis;
        const float baseSemis = rangeSemis + p.tuneCents * 0.01f + lfoSemis + bendSemis;
        const float k = res * 4.1f;
        const float baseOct = freq * 10.5f + vcfLfo * lfo * lfoFade * 3.5f + bend * p.bendVcf * 2.0f;

        float sum = 0.0f;

        for (int vi = 0; vi < nv; ++vi)
        {
            auto& v = voices[(size_t) vi];
            const bool alive = p.vcaMode == 0 ? (v.env.isActive() || v.gate) : (v.gate || v.gateAmp > 1.0e-5f);
            if (! alive) { if (p.vcaMode == 1 && v.env.isActive()) v.env.process(); continue; }

            const float env = v.env.process();
            v.gateAmp += ((v.gate ? 1.0f : 0.0f) - v.gateAmp) * (v.gate ? gateAtk : gateRel);

            // analog drift: static offset plus a slow wander
            v.driftPhase += v.driftRate * (float) invSr;
            if (v.driftPhase >= 1.0f) v.driftPhase -= 1.0f;
            const float wander = 4.0f * std::fabs (v.driftPhase - 0.5f) - 1.0f;
            const float driftCents = driftAmt * (v.detuneCents * 3.0f + wander * 1.2f);

            // ---- DCO ----
            const float semis = (float) v.note + baseSemis + driftCents * 0.01f;
            const double hz = 440.0 * std::exp2 ((semis - 69.0f) / 12.0f);
            const double dt = juce::jmin (0.45, hz * invSr);

            v.phase += dt;
            if (v.phase >= 1.0) { v.phase -= 1.0; v.subFlip = ! v.subFlip; }
            const double ph = v.phase;

            float x = 0.0f;
            if (p.sawOn)
                x += 0.5f * ((float) (2.0 * ph - 1.0) - polyBlep (ph, dt));

            if (p.pulseOn)
            {
                float mod01 = 1.0f;
                if (p.pwmMode == 0)      mod01 = 0.5f + 0.5f * lfo;
                else if (p.pwmMode == 2) mod01 = env;
                const double pw = juce::jlimit (0.04, 0.96, 0.5 - 0.46 * (double) (pwmAmt * mod01));
                float pulse = ph < pw ? 1.0f : -1.0f;
                pulse += polyBlep (ph, dt);
                pulse -= polyBlep (std::fmod (ph + 1.0 - pw, 1.0), dt);
                x += 0.5f * pulse;
            }

            if (sub > 0.0005f)
            {
                const double sp = (v.subFlip ? 0.5 : 0.0) + 0.5 * ph;
                const double sdt = 0.5 * dt;
                float sq = sp < 0.5 ? 1.0f : -1.0f;
                sq += polyBlep (sp, sdt);
                sq -= polyBlep (std::fmod (sp + 0.5, 1.0), sdt);
                x += 0.5f * sub * sq;
            }

            // Noise slider, plus a whisper of circuit noise so a self-oscillating VCF always starts.
            x += (0.6f * noise + 2.0e-4f) * v.rng.bipolar();

            // ---- VCF ----
            float oct = baseOct
                      + envSign * envAmt * env * 8.5f
                      + kybd * ((float) v.note - 60.0f) / 12.0f
                      + p.velSens * 2.0f * (v.velocity - 0.7f)
                      + driftAmt * v.cutoffOffsetOct * 0.15f;
            oct = juce::jlimit (-1.0f, 11.0f, oct);
            const float fc = juce::jmin (kCutoffBaseHz * std::exp2 (oct), nyquistLimit);
            const float g = std::tan ((float) kPi * fc * (float) invSr);
            const float y = v.vcf.process (x, g, k);

            // ---- VCA ----
            const float amp = p.vcaMode == 0 ? env : v.gateAmp;
            const float velGain = 1.0f - p.velSens * (1.0f - v.velocity);
            sum += y * amp * velGain;
        }

        out[i] += sum * (4.0f * level * level);   // audio-taper VCA level: 5 on the slider = unity
    }
}
