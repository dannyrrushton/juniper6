#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include "DspUtils.h"
#include "JunoChorus.h"

// Snapshot of the panel, refreshed once per block by the processor.
struct SynthParams
{
    float lfoRate = 0.45f, lfoDelay = 0.0f;
    int   dcoRange = 1;           // 0=16', 1=8', 2=4'
    float dcoLfo = 0.0f, dcoPwm = 0.0f;
    int   pwmMode = 0;            // 0=LFO 1=MAN 2=ENV
    bool  pulseOn = false, sawOn = true;
    float subLevel = 0.0f, noiseLevel = 0.0f;
    float hpf = 0.0f;
    float vcfFreq = 0.75f, vcfRes = 0.0f;
    bool  envInvert = false;
    float vcfEnv = 0.2f, vcfLfo = 0.0f, vcfKybd = 0.4f;
    int   vcaMode = 0;            // 0=ENV 1=GATE
    float vcaLevel = 0.5f;
    float envA = 0.0f, envD = 0.4f, envS = 0.8f, envR = 0.4f;
    int   chorusMode = 0;
    int   bendDcoSemis = 2;
    float bendVcf = 0.0f, modLfo = 0.25f, velSens = 0.3f;
    int   numVoices = 6;
    float tuneCents = 0.0f, drift = 0.3f, masterDb = -6.0f;
};

class SynthEngine
{
public:
    static constexpr int kMaxVoices = 12;

    void prepare (double sampleRate, int maxBlockSize);
    void reset();
    void setParams (const SynthParams& p) { params = p; }

    // Renders the block, handling the MIDI sample-accurately.
    void process (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi);

    int getNumActiveVoices() const;

private:
    struct Voice
    {
        int note = -1;
        float velocity = 1.0f;
        bool gate = false;          // key currently down (or held by sustain)
        bool sustained = false;     // released while sustain pedal down
        uint64_t startedAt = 0, releasedAt = 0;

        double phase = 0.0;
        bool subFlip = false;
        dsp6::Envelope env;
        float gateAmp = 0.0f;       // VCA in GATE mode
        dsp6::LadderFilter vcf;
        dsp6::Rng rng;

        // per-voice analog variance
        float detuneCents = 0.0f, cutoffOffsetOct = 0.0f, driftPhase = 0.0f, driftRate = 0.2f;

        bool isActive() const { return env.isActive() || gate || gateAmp > 1.0e-5f; }
    };

    void handleMidi (const juce::MidiMessage& m);
    void noteOn (int note, float velocity);
    void noteOff (int note);
    void allNotesOff (bool hard);
    void render (int start, int num);
    void updateEnvelopeTimes();

    double sr = 48000.0;
    SynthParams params;
    std::array<Voice, kMaxVoices> voices;
    int rrIndex = 0;
    uint64_t noteCounter = 0;

    // global modulation
    double lfoPhase = 0.0;
    double lfoDelayClock = 0.0;     // seconds since LFO delay retrigger
    float pitchBend = 0.0f, modWheel = 0.0f;
    bool sustainPedal = false;

    dsp6::Smoother sFreq, sRes, sEnvAmt, sVcfLfo, sDcoLfo, sPwm, sSub, sNoise, sLevel, sMaster, sBend, sMod, sHpf, sKybd;
    dsp6::OnePoleHP hpf, dcBlock;
    dsp6::JunoChorus chorus;

    juce::HeapBlock<float> mono;
    int maxBlock = 0;
    float lastHpfCut = -1.0f;
};
