#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <vector>
#include "ArpPatterns.h"

struct ArpSettings
{
    bool  on = false;
    int   mode = 0;          // index into Choices::arpModes
    int   octaves = 1;       // 1..4
    bool  sync = true;
    int   division = 9;      // index into Choices::arpDivs (1/16)
    float freeRate = 0.5f;   // 0..1 slider, used when sync is off
    float gate = 0.5f;       // 0.05..1
    float swing = 0.0f;      // 0..1  (50% .. 75%)
    bool  latch = false;
    int   pattern = 0;
    int   fixedVelocity = 0; // 0 = as played
    float accent = 0.5f;     // 0..1
};

struct ArpClock
{
    bool   hostPlaying = false;
    double ppqAtBlockStart = 0.0;
    double bpm = 120.0;
};

// MIDI-in -> MIDI-out arpeggiator. When enabled it consumes incoming notes and emits
// the arpeggiated stream, sample-accurately and locked to the host grid when Logic is playing.
class Arpeggiator
{
public:
    enum Mode { Up, Down, UpDown, UpDownIncl, Random, AsPlayed, ChordMode, Converge, Diverge, Thumb, Pinky };

    Arpeggiator();
    void prepare (double sampleRate);
    void reset();

    void process (const juce::MidiBuffer& in, juce::MidiBuffer& out, int numSamples,
                  const ArpSettings& settings, const ArpClock& clock);

    // For the UI step display (-1 when idle).
    int getDisplayStep() const   { return displayStep.load (std::memory_order_relaxed); }
    int getPatternLength() const { return patternLength.load (std::memory_order_relaxed); }

private:
    static constexpr int kMaxHeld = 32;
    static constexpr int kMaxSteps = 64;

    struct Held   { int note; int vel; };
    struct Chord  { int count = 0; std::array<int, kMaxHeld> note {}; std::array<int, kMaxHeld> vel {}; };
    struct Sound  { int note; int64_t offAt; };

    void loadPattern (int index);
    void rebuildSequence (const ArpSettings& s);
    Chord nextChord (const ArpSettings& s);
    void fireStep (int64_t k, int sample, juce::MidiBuffer& out, const ArpSettings& s, double stepsPerSample);
    void flushSounding (juce::MidiBuffer& out, int sample);
    double stepTime (int64_t k) const { return (double) k + ((k & 1) ? swingOffset : 0.0); }
    int stepIndex (int64_t k) const { const int64_t m = k % numSteps; return (int) (m < 0 ? m + numSteps : m); }

    static void addHeld (std::vector<Held>& v, int note, int vel);
    static void removeHeld (std::vector<Held>& v, int note);

    double sr = 48000.0;
    std::vector<Held> physical, arpNotes;    // keys down / notes the arp is cycling through
    std::vector<Chord> seq, scratch;
    std::vector<Sound> sounding;
    Chord lastChord;
    int seqIndex = 0, lastRandom = -1;

    std::array<ArpPatterns::StepInfo, kMaxSteps> steps {};
    int numSteps = 1, loadedPattern = -1;
    bool patternHasAccents = false;

    int64_t sampleClock = 0, nextK = 0, lastFiredK = INT64_MIN;
    double internalPos = 0.0, swingOffset = 0.0;
    bool wasOn = false, wasHost = false, wasLatch = false, phraseStart = false, seqDirty = true;
    int lastMode = -1, lastOctaves = -1;

    juce::Random random;
    std::atomic<int> displayStep { -1 }, patternLength { 1 };
};
