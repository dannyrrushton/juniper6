#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Parameter IDs. Front-panel sliders run 0..1 internally and display 0..10 like the hardware.
namespace PID
{
    // Arpeggiator
    inline constexpr const char* arpOn       = "arpOn";
    inline constexpr const char* arpMode     = "arpMode";
    inline constexpr const char* arpRange    = "arpRange";
    inline constexpr const char* arpSync     = "arpSync";
    inline constexpr const char* arpDiv      = "arpDiv";
    inline constexpr const char* arpRate     = "arpRate";     // free-running rate, 0..1 slider
    inline constexpr const char* arpGate     = "arpGate";
    inline constexpr const char* arpSwing    = "arpSwing";
    inline constexpr const char* arpLatch    = "arpLatch";
    inline constexpr const char* arpPattern  = "arpPattern";
    inline constexpr const char* arpVel      = "arpVel";      // 0 = as played, else fixed velocity
    inline constexpr const char* arpAccent   = "arpAccent";

    // LFO
    inline constexpr const char* lfoRate     = "lfoRate";
    inline constexpr const char* lfoDelay    = "lfoDelay";

    // DCO
    inline constexpr const char* dcoRange    = "dcoRange";
    inline constexpr const char* dcoLfo      = "dcoLfo";
    inline constexpr const char* dcoPwm      = "dcoPwm";
    inline constexpr const char* dcoPwmMode  = "dcoPwmMode";
    inline constexpr const char* dcoPulse    = "dcoPulse";
    inline constexpr const char* dcoSaw      = "dcoSaw";
    inline constexpr const char* dcoSub      = "dcoSub";
    inline constexpr const char* dcoNoise    = "dcoNoise";

    // HPF / VCF
    inline constexpr const char* hpf         = "hpf";
    inline constexpr const char* vcfFreq     = "vcfFreq";
    inline constexpr const char* vcfRes      = "vcfRes";
    inline constexpr const char* vcfEnvPol   = "vcfEnvPol";
    inline constexpr const char* vcfEnv      = "vcfEnv";
    inline constexpr const char* vcfLfo      = "vcfLfo";
    inline constexpr const char* vcfKybd     = "vcfKybd";

    // VCA / ENV
    inline constexpr const char* vcaMode     = "vcaMode";
    inline constexpr const char* vcaLevel    = "vcaLevel";
    inline constexpr const char* envA        = "envA";
    inline constexpr const char* envD        = "envD";
    inline constexpr const char* envS        = "envS";
    inline constexpr const char* envR        = "envR";

    // Chorus
    inline constexpr const char* chorus      = "chorus";

    // Performance
    inline constexpr const char* bendDco     = "bendDco";
    inline constexpr const char* bendVcf     = "bendVcf";
    inline constexpr const char* modLfo      = "modLfo";
    inline constexpr const char* velSens     = "velSens";
    inline constexpr const char* voices      = "voices";
    inline constexpr const char* tune        = "tune";
    inline constexpr const char* drift       = "drift";
    inline constexpr const char* master      = "master";
}

namespace Choices
{
    const juce::StringArray arpModes  { "Up", "Down", "Up & Down", "Up & Down+", "Random", "As Played",
                                        "Chord", "Converge", "Diverge", "Thumb", "Pinky" };
    const juce::StringArray arpDivs   { "1/1", "1/2", "1/4.", "1/4", "1/4T", "1/8.", "1/8", "1/8T",
                                        "1/16.", "1/16", "1/16T", "1/32" };
    const juce::StringArray dcoRanges { "16'", "8'", "4'" };
    const juce::StringArray pwmModes  { "LFO", "MAN", "ENV" };
    const juce::StringArray envPols   { "+", "-" };
    const juce::StringArray vcaModes  { "ENV", "GATE" };
    const juce::StringArray chorusModes { "OFF", "I", "II", "I+II" };

    // Length of each arp division in quarter-note beats (matches arpDivs order).
    inline double divisionBeats (int index)
    {
        static const double beats[] = { 4.0, 2.0, 1.5, 1.0, 2.0 / 3.0, 0.75, 0.5, 1.0 / 3.0,
                                        0.375, 0.25, 1.0 / 6.0, 0.125 };
        return beats[juce::jlimit (0, 11, index)];
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
