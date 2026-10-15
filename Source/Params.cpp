#include "Params.h"
#include "arp/ArpPatterns.h"

using namespace juce;

namespace
{
    ParameterID pid (const char* id) { return ParameterID { id, 1 }; }

    // A 0..1 panel slider shown as 0.0 .. 10.0 like the hardware.
    std::unique_ptr<AudioParameterFloat> panel (const char* id, const String& name, float def)
    {
        return std::make_unique<AudioParameterFloat> (
            pid (id), name, NormalisableRange<float> (0.0f, 1.0f), def,
            AudioParameterFloatAttributes()
                .withStringFromValueFunction ([] (float v, int) { return String (v * 10.0f, 1); })
                .withValueFromStringFunction ([] (const String& s) { return jlimit (0.0f, 1.0f, s.getFloatValue() / 10.0f); }));
    }

    std::unique_ptr<AudioParameterChoice> choice (const char* id, const String& name, const StringArray& c, int def)
    {
        return std::make_unique<AudioParameterChoice> (pid (id), name, c, def);
    }

    std::unique_ptr<AudioParameterBool> toggle (const char* id, const String& name, bool def)
    {
        return std::make_unique<AudioParameterBool> (pid (id), name, def);
    }
}

AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;

    // ---- Arpeggiator ------------------------------------------------------
    {
        auto g = std::make_unique<AudioProcessorParameterGroup> ("arp", "Arpeggiator", "|");
        g->addChild (toggle (PID::arpOn, "Arp On", false));
        g->addChild (choice (PID::arpMode, "Arp Mode", Choices::arpModes, 0));
        g->addChild (std::make_unique<AudioParameterInt> (pid (PID::arpRange), "Arp Range", 1, 4, 1,
                         AudioParameterIntAttributes().withLabel ("oct")));
        g->addChild (toggle (PID::arpSync, "Arp Sync", true));
        g->addChild (choice (PID::arpDiv, "Arp Division", Choices::arpDivs, 9));
        g->addChild (std::make_unique<AudioParameterFloat> (pid (PID::arpRate), "Arp Free Rate",
                         NormalisableRange<float> (0.0f, 1.0f), 0.5f,
                         AudioParameterFloatAttributes()
                             .withStringFromValueFunction ([] (float v, int) {
                                 return String (0.5 * std::pow (60.0, (double) v), 2) + " Hz"; })));
        g->addChild (std::make_unique<AudioParameterFloat> (pid (PID::arpGate), "Arp Gate",
                         NormalisableRange<float> (0.05f, 1.0f), 0.5f,
                         AudioParameterFloatAttributes()
                             .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100)) + "%"; })));
        g->addChild (std::make_unique<AudioParameterFloat> (pid (PID::arpSwing), "Arp Swing",
                         NormalisableRange<float> (0.0f, 1.0f), 0.0f,
                         AudioParameterFloatAttributes()
                             .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (50 + v * 25)) + "%"; })));
        g->addChild (toggle (PID::arpLatch, "Arp Latch", false));
        g->addChild (choice (PID::arpPattern, "Arp Pattern", ArpPatterns::names(), 0));
        g->addChild (std::make_unique<AudioParameterInt> (pid (PID::arpVel), "Arp Velocity", 0, 127, 0,
                         AudioParameterIntAttributes()
                             .withStringFromValueFunction ([] (int v, int) { return v == 0 ? String ("As Played") : String (v); })));
        g->addChild (panel (PID::arpAccent, "Arp Accent", 0.5f));
        layout.add (std::move (g));
    }

    // ---- LFO --------------------------------------------------------------
    {
        auto g = std::make_unique<AudioProcessorParameterGroup> ("lfo", "LFO", "|");
        g->addChild (panel (PID::lfoRate, "LFO Rate", 0.45f));
        g->addChild (panel (PID::lfoDelay, "LFO Delay", 0.0f));
        layout.add (std::move (g));
    }

    // ---- DCO --------------------------------------------------------------
    {
        auto g = std::make_unique<AudioProcessorParameterGroup> ("dco", "DCO", "|");
        g->addChild (choice (PID::dcoRange, "DCO Range", Choices::dcoRanges, 1));
        g->addChild (panel (PID::dcoLfo, "DCO LFO", 0.0f));
        g->addChild (panel (PID::dcoPwm, "DCO PWM", 0.0f));
        g->addChild (choice (PID::dcoPwmMode, "PWM Mode", Choices::pwmModes, 0));
        g->addChild (toggle (PID::dcoPulse, "Pulse", false));
        g->addChild (toggle (PID::dcoSaw, "Saw", true));
        g->addChild (panel (PID::dcoSub, "Sub Osc", 0.0f));
        g->addChild (panel (PID::dcoNoise, "Noise", 0.0f));
        layout.add (std::move (g));
    }

    // ---- HPF / VCF --------------------------------------------------------
    {
        auto g = std::make_unique<AudioProcessorParameterGroup> ("vcf", "Filters", "|");
        g->addChild (panel (PID::hpf, "HPF Freq", 0.0f));
        g->addChild (panel (PID::vcfFreq, "VCF Freq", 0.75f));
        g->addChild (panel (PID::vcfRes, "VCF Res", 0.0f));
        g->addChild (choice (PID::vcfEnvPol, "VCF Env Polarity", Choices::envPols, 0));
        g->addChild (panel (PID::vcfEnv, "VCF Env", 0.2f));
        g->addChild (panel (PID::vcfLfo, "VCF LFO", 0.0f));
        g->addChild (panel (PID::vcfKybd, "VCF Kybd", 0.4f));
        layout.add (std::move (g));
    }

    // ---- VCA / ENV --------------------------------------------------------
    {
        auto g = std::make_unique<AudioProcessorParameterGroup> ("env", "VCA & Envelope", "|");
        g->addChild (choice (PID::vcaMode, "VCA Mode", Choices::vcaModes, 0));
        g->addChild (panel (PID::vcaLevel, "VCA Level", 0.5f));
        g->addChild (panel (PID::envA, "Attack", 0.0f));
        g->addChild (panel (PID::envD, "Decay", 0.4f));
        g->addChild (panel (PID::envS, "Sustain", 0.8f));
        g->addChild (panel (PID::envR, "Release", 0.4f));
        layout.add (std::move (g));
    }

    layout.add (choice (PID::chorus, "Chorus", Choices::chorusModes, 0));

    // ---- Performance ------------------------------------------------------
    {
        auto g = std::make_unique<AudioProcessorParameterGroup> ("perf", "Performance", "|");
        g->addChild (std::make_unique<AudioParameterInt> (pid (PID::bendDco), "Bend DCO", 0, 12, 2,
                         AudioParameterIntAttributes().withLabel ("st")
                             .withStringFromValueFunction ([] (int v, int) { return String (v) + " st"; })));
        g->addChild (panel (PID::bendVcf, "Bend VCF", 0.0f));
        g->addChild (panel (PID::modLfo, "Mod Wheel LFO", 0.25f));
        g->addChild (panel (PID::velSens, "Velocity Sens", 0.3f));
        g->addChild (std::make_unique<AudioParameterInt> (pid (PID::voices), "Voices", 1, 12, 6));
        g->addChild (std::make_unique<AudioParameterFloat> (pid (PID::tune), "Tune",
                         NormalisableRange<float> (-100.0f, 100.0f), 0.0f,
                         AudioParameterFloatAttributes().withLabel ("ct")
                             .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " ct"; })));
        g->addChild (panel (PID::drift, "Analog Drift", 0.3f));
        g->addChild (std::make_unique<AudioParameterFloat> (pid (PID::master), "Master",
                         NormalisableRange<float> (-36.0f, 6.0f), -6.0f,
                         AudioParameterFloatAttributes().withLabel ("dB")
                             .withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; })));
        layout.add (std::move (g));
    }

    return layout;
}
