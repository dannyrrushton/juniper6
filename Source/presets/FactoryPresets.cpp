#include "FactoryPresets.h"
#include "../Params.h"
#include "../arp/ArpPatterns.h"
#include "PresetLevels.h"

namespace FactoryPresets
{
namespace
{
    using V = std::vector<std::pair<juce::String, float>>;

    V operator+ (V a, const V& b) { a.insert (a.end(), b.begin(), b.end()); return a; }

    float pat (const char* name)
    {
        const auto& all = ArpPatterns::all();
        for (size_t i = 0; i < all.size(); ++i)
            if (juce::String (all[i].name) == name) return (float) i;
        jassertfalse;   // unknown pattern name
        return 0.0f;
    }

    // Choice indices
    enum { UP, DOWN, UPDN, UPDN_I, RND, PLAYED, CHORD, CONV, DIVG, THUMB, PINKY };
    enum { D1, D2, D4D, D4, D4T, D8D, D8, D8T, D16D, D16, D16T, D32 };
    enum { R16, R8, R4 };
    enum { PWM_LFO, PWM_MAN, PWM_ENV };
    enum { CH_OFF, CH_I, CH_II, CH_I_II };

    // Synced arpeggio settings
    V A (int mode, int octaves, int div, float gate, const char* pattern, float swing = 0.0f)
    {
        return { { PID::arpOn, 1 }, { PID::arpMode, (float) mode }, { PID::arpRange, (float) octaves },
                 { PID::arpSync, 1 }, { PID::arpDiv, (float) div }, { PID::arpGate, gate },
                 { PID::arpPattern, pat (pattern) }, { PID::arpSwing, swing } };
    }

    // Free-running (unsynced) arpeggio, like the hardware's RATE slider
    V AFree (int mode, int octaves, float rate, float gate)
    {
        return { { PID::arpOn, 1 }, { PID::arpMode, (float) mode }, { PID::arpRange, (float) octaves },
                 { PID::arpSync, 0 }, { PID::arpRate, rate }, { PID::arpGate, gate },
                 { PID::arpPattern, pat ("Straight") } };
    }

    // ---- Reusable sound recipes ------------------------------------------
    const V sPluck {
        { PID::dcoSaw, 1 }, { PID::vcfFreq, 0.33f }, { PID::vcfRes, 0.35f }, { PID::vcfEnv, 0.55f },
        { PID::vcfKybd, 0.5f }, { PID::envA, 0 }, { PID::envD, 0.45f }, { PID::envS, 0 }, { PID::envR, 0.45f },
        { PID::chorus, CH_II } };

    const V sPluckPwm {
        { PID::dcoSaw, 1 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.5f }, { PID::dcoPwmMode, PWM_LFO },
        { PID::lfoRate, 0.35f }, { PID::vcfFreq, 0.38f }, { PID::vcfRes, 0.25f }, { PID::vcfEnv, 0.5f },
        { PID::vcfKybd, 0.5f }, { PID::envD, 0.5f }, { PID::envS, 0.1f }, { PID::envR, 0.5f }, { PID::chorus, CH_I } };

    const V sSquareBlip {
        { PID::dcoSaw, 0 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.3f }, { PID::dcoPwmMode, PWM_MAN },
        { PID::vcfFreq, 0.42f }, { PID::vcfRes, 0.2f }, { PID::vcfEnv, 0.45f }, { PID::vcfKybd, 0.6f },
        { PID::envD, 0.4f }, { PID::envS, 0 }, { PID::envR, 0.38f }, { PID::chorus, CH_I } };

    const V sSubBass {
        { PID::dcoRange, R16 }, { PID::dcoSaw, 0 }, { PID::dcoPulse, 1 }, { PID::dcoSub, 0.9f },
        { PID::vcfFreq, 0.28f }, { PID::vcfRes, 0.2f }, { PID::vcfEnv, 0.45f }, { PID::vcfKybd, 0.4f },
        { PID::envD, 0.45f }, { PID::envS, 0.15f }, { PID::envR, 0.3f }, { PID::chorus, CH_OFF }, { PID::vcaLevel, 0.55f } };

    const V sGlass {
        { PID::dcoRange, R4 }, { PID::dcoSaw, 1 }, { PID::vcfFreq, 0.55f }, { PID::vcfRes, 0.55f },
        { PID::vcfEnv, 0.3f }, { PID::vcfKybd, 0.8f }, { PID::envD, 0.5f }, { PID::envS, 0.2f }, { PID::envR, 0.6f },
        { PID::chorus, CH_II }, { PID::vcaLevel, 0.45f } };

    const V sResoPing {
        { PID::dcoSaw, 1 }, { PID::vcfFreq, 0.45f }, { PID::vcfRes, 0.9f }, { PID::vcfEnv, 0.4f },
        { PID::vcfKybd, 1.0f }, { PID::envD, 0.42f }, { PID::envS, 0 }, { PID::envR, 0.5f },
        { PID::chorus, CH_II }, { PID::vcaLevel, 0.42f } };

    const V sHollow {
        { PID::dcoSaw, 0 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.6f }, { PID::dcoPwmMode, PWM_MAN },
        { PID::hpf, 0.4f }, { PID::vcfFreq, 0.5f }, { PID::vcfRes, 0.1f }, { PID::vcfEnv, 0.22f }, { PID::vcfKybd, 0.6f },
        { PID::envD, 0.55f }, { PID::envS, 0.3f }, { PID::envR, 0.55f }, { PID::chorus, CH_II } };

    const V sBrassyArp {
        { PID::dcoSaw, 1 }, { PID::vcfFreq, 0.3f }, { PID::vcfRes, 0.15f }, { PID::vcfEnv, 0.6f }, { PID::vcfKybd, 0.5f },
        { PID::envA, 0.2f }, { PID::envD, 0.5f }, { PID::envS, 0.4f }, { PID::envR, 0.4f }, { PID::chorus, CH_I } };

    const V sRave {
        { PID::dcoSaw, 1 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.8f }, { PID::dcoPwmMode, PWM_LFO },
        { PID::lfoRate, 0.55f }, { PID::vcfFreq, 0.6f }, { PID::vcfRes, 0.2f }, { PID::vcfEnv, 0.3f }, { PID::vcfKybd, 0.4f },
        { PID::envD, 0.5f }, { PID::envS, 0.6f }, { PID::envR, 0.4f }, { PID::chorus, CH_I_II }, { PID::vcaLevel, 0.45f } };

    const V sDreamBell {
        { PID::dcoRange, R4 }, { PID::dcoSaw, 1 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.4f }, { PID::dcoPwmMode, PWM_LFO },
        { PID::lfoRate, 0.4f }, { PID::lfoDelay, 0.4f }, { PID::dcoLfo, 0.1f },
        { PID::vcfFreq, 0.52f }, { PID::vcfRes, 0.3f }, { PID::vcfEnv, 0.35f }, { PID::vcfKybd, 0.7f },
        { PID::envD, 0.6f }, { PID::envS, 0.15f }, { PID::envR, 0.7f }, { PID::chorus, CH_II }, { PID::vcaLevel, 0.42f } };

    const V sNoisePerc {
        { PID::dcoSaw, 1 }, { PID::dcoNoise, 0.5f }, { PID::vcfFreq, 0.45f }, { PID::vcfRes, 0.4f }, { PID::vcfEnv, 0.5f },
        { PID::vcfKybd, 0.6f }, { PID::envD, 0.36f }, { PID::envS, 0 }, { PID::envR, 0.35f }, { PID::chorus, CH_I } };

    const V sWarmKeys {
        { PID::dcoSaw, 1 }, { PID::dcoSub, 0.4f }, { PID::vcfFreq, 0.4f }, { PID::vcfEnv, 0.4f }, { PID::vcfKybd, 0.5f },
        { PID::envD, 0.55f }, { PID::envS, 0.35f }, { PID::envR, 0.5f }, { PID::chorus, CH_I } };

    const V sAcidish {
        { PID::dcoRange, R16 }, { PID::dcoSaw, 1 }, { PID::vcfFreq, 0.25f }, { PID::vcfRes, 0.72f }, { PID::vcfEnv, 0.65f },
        { PID::vcfKybd, 0.3f }, { PID::envD, 0.42f }, { PID::envS, 0 }, { PID::envR, 0.3f }, { PID::chorus, CH_OFF },
        { PID::velSens, 0.6f }, { PID::arpAccent, 0.8f } };

    const V sOrganArp {
        { PID::vcaMode, 1 }, { PID::dcoSaw, 0 }, { PID::dcoPulse, 1 }, { PID::dcoSub, 0.6f }, { PID::vcfFreq, 0.6f },
        { PID::vcfEnv, 0 }, { PID::vcfKybd, 0.6f }, { PID::envR, 0.2f }, { PID::chorus, CH_II }, { PID::vcaLevel, 0.4f } };

    const V sStabArp {
        { PID::dcoSaw, 1 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.3f }, { PID::dcoPwmMode, PWM_MAN }, { PID::hpf, 0.3f },
        { PID::vcfFreq, 0.45f }, { PID::vcfRes, 0.25f }, { PID::vcfEnv, 0.45f }, { PID::vcfKybd, 0.5f },
        { PID::envD, 0.4f }, { PID::envS, 0.2f }, { PID::envR, 0.4f }, { PID::chorus, CH_I }, { PID::vcaLevel, 0.45f } };

    const V sGatePad {
        { PID::dcoSaw, 1 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.6f }, { PID::dcoPwmMode, PWM_LFO }, { PID::lfoRate, 0.3f },
        { PID::vcfFreq, 0.6f }, { PID::vcfRes, 0.15f }, { PID::vcfEnv, 0.1f }, { PID::vcfKybd, 0.4f },
        { PID::envA, 0.05f }, { PID::envD, 0.5f }, { PID::envS, 0.9f }, { PID::envR, 0.35f }, { PID::chorus, CH_II },
        { PID::vcaLevel, 0.4f } };

    std::vector<Preset> build()
    {
        std::vector<Preset> p;
        auto add = [&p] (const char* name, const char* cat, const V& v) { p.push_back ({ name, cat, v }); };

        add ("INIT Patch", "Init", {});

        // =====================================================================
        //  ARPEGGIOS
        // =====================================================================
        add ("ARP Classic Sixteenths", "Arp", sPluck + A (UP, 2, D16, 0.5f, "Straight"));
        add ("ARP Up & Down Glow",     "Arp", sPluckPwm + A (UPDN, 2, D16, 0.6f, "Straight"));
        add ("ARP Staircase",          "Arp", sSquareBlip + A (UPDN_I, 3, D16, 0.45f, "Straight"));
        add ("ARP Down Rain",          "Arp", sGlass + A (DOWN, 3, D16T, 0.4f, "Straight"));
        add ("ARP Random Drops",       "Arp", sGlass + V { { PID::envR, 0.7f } } + A (RND, 2, D16, 0.3f, "Straight"));
        add ("ARP Played Order",       "Arp", sPluck + V { { PID::vcfFreq, 0.4f }, { PID::envS, 0.2f } } + A (PLAYED, 1, D8, 0.7f, "Straight", 0.3f));
        add ("ARP Chord Stabs",        "Arp", sStabArp + A (CHORD, 1, D8, 0.35f, "Synco Push"));
        add ("ARP Chord Pump",         "Arp", sWarmKeys + A (CHORD, 1, D16, 0.4f, "Pump"));
        add ("ARP Gallop Bass",        "Arp", sSubBass + A (UP, 1, D16, 0.55f, "Gallop"));
        add ("ARP Octave Disco Bass",  "Arp", sSubBass + V { { PID::vcfFreq, 0.32f }, { PID::vcfEnv, 0.5f }, { PID::dcoRange, R8 } } + A (UP, 1, D16, 0.4f, "Disco Octaves"));
        add ("ARP Tresillo Pluck",     "Arp", sPluck + A (UPDN, 2, D16, 0.5f, "Tresillo 3-3-2"));
        add ("ARP Clave Bells",        "Arp", sDreamBell + A (CONV, 2, D16, 0.4f, "Son Clave"));
        add ("ARP Rumba Glass",        "Arp", sGlass + A (DIVG, 2, D16, 0.45f, "Rumba Clave"));
        add ("ARP Bossa Keys",         "Arp", sWarmKeys + A (PLAYED, 1, D16, 0.6f, "Bossa", 0.25f));
        add ("ARP Euclid Five",        "Arp", sSquareBlip + A (UP, 2, D16, 0.5f, "Euclid 5/8"));
        add ("ARP Euclid Seven",       "Arp", sHollow + A (UPDN, 3, D16, 0.5f, "Euclid 7/16"));
        add ("ARP Euclid Nine",        "Arp", sResoPing + A (RND, 2, D16, 0.4f, "Euclid 9/16"));
        add ("ARP Euclid Eleven",      "Arp", sPluckPwm + A (UPDN_I, 2, D16, 0.45f, "Euclid 11/16"));
        add ("ARP Funk Machine",       "Arp", sStabArp + A (THUMB, 1, D16, 0.4f, "Funk 16ths", 0.35f));
        add ("ARP Breakbeat Pluck",    "Arp", sPluck + A (UP, 2, D16, 0.5f, "Breakbeat", 0.2f));
        add ("ARP Trance Gate Pad",    "Arp", sGatePad + A (CHORD, 1, D16, 0.6f, "Trance Gate"));
        add ("ARP Trance Gate II",     "Arp", sGatePad + V { { PID::dcoPulse, 0 }, { PID::vcfFreq, 0.55f }, { PID::vcfRes, 0.3f }, { PID::chorus, CH_I_II } } + A (CHORD, 1, D16, 0.55f, "Trance Gate 2"));
        add ("ARP Ratchet Run",        "Arp", sSquareBlip + A (UP, 3, D16, 0.5f, "Ratchet End"));
        add ("ARP Ratchet Glass",      "Arp", sGlass + A (DOWN, 2, D16, 0.45f, "Ratchet Mid"));
        add ("ARP Stutter Step",       "Arp", sNoisePerc + A (UPDN, 2, D16, 0.45f, "Stutter"));
        add ("ARP Build-Up",           "Arp", sRave + A (UP, 2, D16, 0.5f, "Stutter Build"));
        add ("ARP Octave Jumper",      "Arp", sPluckPwm + A (UP, 1, D16, 0.45f, "Octave Jump"));
        add ("ARP Octave Bounce",      "Arp", sSquareBlip + A (UPDN, 1, D16, 0.5f, "Octave Bounce"));
        add ("ARP Octave Accent",      "Arp", sAcidish + A (UP, 1, D16, 0.5f, "Octave Accent"));
        add ("ARP Echo Steps",         "Arp", sDreamBell + A (UP, 2, D16, 0.3f, "Up-Octave Echo"));
        add ("ARP Tied Lines",         "Arp", sBrassyArp + A (UP, 2, D16, 0.8f, "Long Ties"));
        add ("ARP Legato Pairs",       "Arp", sHollow + A (UPDN, 2, D16, 0.9f, "Legato Pairs"));
        add ("ARP Swell Steps",        "Arp", sBrassyArp + V { { PID::envA, 0.35f } } + A (UP, 2, D16, 0.7f, "Swell"));
        add ("ARP Accent Walker",      "Arp", sAcidish + A (UP, 2, D16, 0.5f, "Accent Walk"));
        add ("ARP Waltz Box",          "Arp", sDreamBell + A (UPDN, 2, D8, 0.5f, "Waltz"));
        add ("ARP Five Four",          "Arp", sPluck + A (UP, 2, D16, 0.5f, "Five Feel"));
        add ("ARP Seven Eight",        "Arp", sSquareBlip + A (UPDN, 2, D16, 0.5f, "Seven Feel"));
        add ("ARP Morse Code",         "Arp", sResoPing + A (RND, 3, D16, 0.25f, "Morse"));
        add ("ARP Sparse Ping",        "Arp", sGlass + V { { PID::envR, 0.78f } } + A (RND, 3, D16, 0.2f, "Ping"));
        add ("ARP Heartbeat Bass",     "Arp", sSubBass + A (UP, 1, D16, 0.5f, "Heartbeat"));
        add ("ARP Cascade",            "Arp", sPluckPwm + A (DOWN, 3, D16, 0.45f, "Cascade"));
        add ("ARP Pinky Pedal",        "Arp", sWarmKeys + A (PINKY, 1, D16, 0.5f, "Straight"));
        add ("ARP Thumb Pedal",        "Arp", sPluck + A (THUMB, 2, D16, 0.5f, "Straight"));
        add ("ARP Converge",           "Arp", sHollow + A (CONV, 2, D16, 0.5f, "Accent 1 of 4"));
        add ("ARP Diverge",            "Arp", sDreamBell + A (DIVG, 3, D16T, 0.45f, "Straight"));
        add ("ARP Triplet Flow",       "Arp", sPluckPwm + A (UPDN, 2, D8T, 0.55f, "Straight"));
        add ("ARP Dotted Delay",       "Arp", sGlass + A (UP, 2, D16, 0.45f, "Dotted 8ths"));
        add ("ARP Shuffle Sixteenths", "Arp", sStabArp + A (UP, 2, D16, 0.45f, "Straight", 0.55f));
        add ("ARP Swing Eighths",      "Arp", sWarmKeys + A (UPDN, 1, D8, 0.55f, "Straight", 0.6f));
        add ("ARP Slow Quarter Choir", "Arp", sGatePad + V { { PID::envA, 0.45f }, { PID::envR, 0.65f }, { PID::vcfFreq, 0.5f } } + A (PLAYED, 2, D4, 1.0f, "Straight"));
        add ("ARP Thirty-Seconds",     "Arp", sSquareBlip + V { { PID::envD, 0.3f } } + A (UPDN, 3, D32, 0.4f, "Straight"));
        add ("ARP Dembow Stabs",       "Arp", sStabArp + A (UP, 1, D16, 0.45f, "Dembow"));
        add ("ARP Organ Ripple",       "Arp", sOrganArp + A (UPDN_I, 2, D16, 0.5f, "Straight"));
        add ("ARP Free Run Classic",   "Arp", sPluckPwm + AFree (UPDN_I, 2, 0.55f, 0.5f));
        add ("ARP Free Run Fast",      "Arp", sSquareBlip + AFree (UP, 3, 0.8f, 0.45f));
        add ("ARP Latch Sequence",     "Arp", sDreamBell + A (UP, 2, D16, 0.45f, "Accent 1 of 3") + V { { PID::arpLatch, 1 } });
        add ("ARP Rave Doubles",       "Arp", sRave + V { { PID::bendDco, 12 } } + A (PLAYED, 1, D16, 0.5f, "Doubles"));
        add ("ARP Noise Hats",         "Arp", V { { PID::dcoSaw, 0 }, { PID::dcoNoise, 1.0f }, { PID::hpf, 0.6f }, { PID::vcfFreq, 0.65f },
                                                  { PID::vcfRes, 0.5f }, { PID::vcfEnv, 0.3f }, { PID::envD, 0.3f }, { PID::envS, 0 },
                                                  { PID::envR, 0.3f }, { PID::chorus, CH_I } } + A (RND, 1, D16, 0.3f, "Funk 16ths", 0.3f));
        add ("ARP Accent Triples",     "Arp", sAcidish + A (UP, 2, D16, 0.5f, "Triples"));
        add ("ARP Offbeat Bass",       "Arp", sSubBass + A (UP, 1, D8, 0.4f, "Offbeat Accent"));
        add ("ARP Reverse Gallop",     "Arp", sPluck + A (DOWN, 2, D16, 0.5f, "Reverse Gallop"));
        add ("ARP Skip Step",          "Arp", sGlass + A (UPDN, 2, D16, 0.45f, "Skip Step"));
        add ("ARP Synco Lift",         "Arp", sHollow + A (UP, 2, D16, 0.5f, "Synco Lift"));
        add ("ARP Euclid Sparse",      "Arp", sResoPing + V { { PID::envR, 0.65f } } + A (UPDN, 3, D16, 0.35f, "Euclid 5/16"));
        add ("ARP Trance Pluck",       "Arp", sPluckPwm + V { { PID::vcfRes, 0.4f }, { PID::chorus, CH_I_II } } + A (UP, 2, D16, 0.4f, "Trance Gate"));
        add ("ARP Tresillo Fill Bass", "Arp", sSubBass + A (UP, 2, D16, 0.5f, "Tresillo Fill"));
        add ("ARP Dreamy Eighths",     "Arp", sDreamBell + A (UPDN, 2, D8, 0.6f, "Straight"));
        add ("ARP Half-Time Glide",    "Arp", sGatePad + V { { PID::vcfFreq, 0.48f }, { PID::vcfEnv, 0.3f } } + A (UPDN, 2, D8D, 1.0f, "Straight"));

        // =====================================================================
        //  BASS
        // =====================================================================
        add ("BASS Sub Pulse",   "Bass", sSubBass);
        add ("BASS Saw Punch",   "Bass", V { { PID::dcoRange, R16 }, { PID::dcoSaw, 1 }, { PID::dcoSub, 0.5f }, { PID::vcfFreq, 0.3f },
                                             { PID::vcfRes, 0.2f }, { PID::vcfEnv, 0.55f }, { PID::vcfKybd, 0.4f }, { PID::envD, 0.42f },
                                             { PID::envS, 0.25f }, { PID::envR, 0.3f }, { PID::vcaLevel, 0.55f } });
        add ("BASS Rubber",      "Bass", V { { PID::dcoRange, R16 }, { PID::dcoSaw, 0 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.55f },
                                             { PID::dcoPwmMode, PWM_ENV }, { PID::dcoSub, 0.6f }, { PID::vcfFreq, 0.27f }, { PID::vcfRes, 0.45f },
                                             { PID::vcfEnv, 0.42f }, { PID::envD, 0.5f }, { PID::envS, 0.1f }, { PID::envR, 0.3f },
                                             { PID::vcaLevel, 0.55f } });
        add ("BASS Reso Thump",  "Bass", sAcidish + V { { PID::vcfRes, 0.6f }, { PID::dcoSub, 0.5f } });
        add ("BASS Hollow PWM",  "Bass", V { { PID::dcoRange, R16 }, { PID::dcoSaw, 0 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.45f },
                                             { PID::dcoPwmMode, PWM_LFO }, { PID::lfoRate, 0.3f }, { PID::dcoSub, 0.4f }, { PID::vcfFreq, 0.36f },
                                             { PID::vcfEnv, 0.35f }, { PID::envD, 0.5f }, { PID::envS, 0.4f }, { PID::envR, 0.35f }, { PID::chorus, CH_I } });
        add ("BASS Deep Round",  "Bass", V { { PID::dcoRange, R16 }, { PID::dcoSaw, 0 }, { PID::dcoSub, 1.0f }, { PID::vcfFreq, 0.24f },
                                             { PID::vcfEnv, 0.2f }, { PID::vcfKybd, 0.6f }, { PID::envD, 0.6f }, { PID::envS, 0.7f },
                                             { PID::envR, 0.3f }, { PID::vcaLevel, 0.6f } });
        add ("BASS Chorus Funk", "Bass", V { { PID::dcoRange, R16 }, { PID::dcoSaw, 1 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.2f }, { PID::dcoPwmMode, PWM_MAN },
                                             { PID::vcfFreq, 0.32f }, { PID::vcfRes, 0.35f }, { PID::vcfEnv, 0.5f }, { PID::envD, 0.38f },
                                             { PID::envS, 0.15f }, { PID::envR, 0.28f }, { PID::chorus, CH_I }, { PID::vcaLevel, 0.5f } });
        add ("BASS Gate Organ",  "Bass", V { { PID::vcaMode, 1 }, { PID::dcoRange, R16 }, { PID::dcoSaw, 0 }, { PID::dcoPulse, 1 },
                                             { PID::dcoSub, 0.8f }, { PID::vcfFreq, 0.4f }, { PID::vcfEnv, 0 }, { PID::chorus, CH_OFF },
                                             { PID::vcaLevel, 0.5f } });

        // =====================================================================
        //  PADS
        // =====================================================================
        add ("PAD Warm Strings",    "Pad", V { { PID::dcoSaw, 1 }, { PID::vcfFreq, 0.55f }, { PID::vcfRes, 0.05f }, { PID::vcfEnv, 0.1f },
                                               { PID::vcfKybd, 0.4f }, { PID::hpf, 0.3f }, { PID::lfoRate, 0.4f }, { PID::lfoDelay, 0.5f },
                                               { PID::dcoLfo, 0.12f }, { PID::envA, 0.6f }, { PID::envD, 0.7f }, { PID::envS, 0.85f },
                                               { PID::envR, 0.68f }, { PID::chorus, CH_II }, { PID::vcaLevel, 0.42f } });
        add ("PAD PWM Ensemble",    "Pad", V { { PID::dcoSaw, 0 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.7f }, { PID::dcoPwmMode, PWM_LFO },
                                               { PID::lfoRate, 0.35f }, { PID::vcfFreq, 0.58f }, { PID::vcfEnv, 0.1f }, { PID::vcfKybd, 0.4f },
                                               { PID::envA, 0.55f }, { PID::envD, 0.7f }, { PID::envS, 0.9f }, { PID::envR, 0.65f },
                                               { PID::chorus, CH_I }, { PID::vcaLevel, 0.45f } });
        add ("PAD Glass Choir",     "Pad", V { { PID::dcoSaw, 1 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.5f }, { PID::dcoPwmMode, PWM_LFO },
                                               { PID::lfoRate, 0.3f }, { PID::hpf, 0.5f }, { PID::vcfFreq, 0.62f }, { PID::vcfRes, 0.3f },
                                               { PID::vcfEnv, 0.15f }, { PID::envA, 0.65f }, { PID::envD, 0.7f }, { PID::envS, 0.8f },
                                               { PID::envR, 0.72f }, { PID::chorus, CH_II }, { PID::vcaLevel, 0.4f } });
        add ("PAD Slow Sweep",      "Pad", V { { PID::dcoSaw, 1 }, { PID::dcoSub, 0.3f }, { PID::vcfFreq, 0.3f }, { PID::vcfRes, 0.35f },
                                               { PID::vcfEnv, 0.45f }, { PID::envA, 0.78f }, { PID::envD, 0.82f }, { PID::envS, 0.5f },
                                               { PID::envR, 0.75f }, { PID::chorus, CH_II }, { PID::vcaLevel, 0.45f } });
        add ("PAD Dark Velvet",     "Pad", V { { PID::dcoSaw, 1 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.35f }, { PID::dcoPwmMode, PWM_LFO },
                                               { PID::lfoRate, 0.25f }, { PID::vcfFreq, 0.4f }, { PID::vcfEnv, 0.15f }, { PID::vcfKybd, 0.5f },
                                               { PID::envA, 0.6f }, { PID::envD, 0.7f }, { PID::envS, 0.9f }, { PID::envR, 0.7f },
                                               { PID::chorus, CH_I }, { PID::vcaLevel, 0.5f } });
        add ("PAD Airy Top",        "Pad", V { { PID::dcoRange, R4 }, { PID::dcoSaw, 1 }, { PID::dcoNoise, 0.15f }, { PID::hpf, 0.7f },
                                               { PID::vcfFreq, 0.7f }, { PID::vcfRes, 0.2f }, { PID::vcfEnv, 0.1f }, { PID::envA, 0.7f },
                                               { PID::envD, 0.7f }, { PID::envS, 0.8f }, { PID::envR, 0.75f }, { PID::chorus, CH_II },
                                               { PID::vcaLevel, 0.4f } });
        add ("PAD Noise Wind",      "Pad", V { { PID::dcoSaw, 0 }, { PID::dcoNoise, 1.0f }, { PID::vcfFreq, 0.5f }, { PID::vcfRes, 0.75f },
                                               { PID::vcfLfo, 0.35f }, { PID::lfoRate, 0.12f }, { PID::vcfKybd, 1.0f }, { PID::envA, 0.75f },
                                               { PID::envS, 1.0f }, { PID::envR, 0.75f }, { PID::chorus, CH_II }, { PID::vcaLevel, 0.4f } });
        add ("PAD Shimmer I+II",    "Pad", V { { PID::dcoSaw, 1 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.5f }, { PID::dcoPwmMode, PWM_MAN },
                                               { PID::vcfFreq, 0.6f }, { PID::vcfEnv, 0.1f }, { PID::envA, 0.5f }, { PID::envD, 0.6f },
                                               { PID::envS, 0.85f }, { PID::envR, 0.65f }, { PID::chorus, CH_I_II }, { PID::vcaLevel, 0.42f } });

        // =====================================================================
        //  BRASS / POLY
        // =====================================================================
        add ("POLY Brass Section",  "Poly", V { { PID::dcoSaw, 1 }, { PID::vcfFreq, 0.36f }, { PID::vcfRes, 0.1f }, { PID::vcfEnv, 0.5f },
                                                { PID::vcfKybd, 0.5f }, { PID::envA, 0.32f }, { PID::envD, 0.55f }, { PID::envS, 0.6f },
                                                { PID::envR, 0.42f }, { PID::chorus, CH_I }, { PID::lfoDelay, 0.5f }, { PID::dcoLfo, 0.1f } });
        add ("POLY Soft Brass",     "Poly", V { { PID::dcoSaw, 1 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.3f }, { PID::dcoPwmMode, PWM_LFO },
                                                { PID::vcfFreq, 0.32f }, { PID::vcfEnv, 0.4f }, { PID::vcfKybd, 0.5f }, { PID::envA, 0.45f },
                                                { PID::envD, 0.6f }, { PID::envS, 0.7f }, { PID::envR, 0.5f }, { PID::chorus, CH_II } });
        add ("POLY Stab Hit",       "Poly", sStabArp + V { { PID::envD, 0.45f }, { PID::envS, 0.0f }, { PID::vcfEnv, 0.55f } });
        add ("POLY Power Chord",    "Poly", V { { PID::dcoRange, R16 }, { PID::dcoSaw, 1 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.2f },
                                                { PID::dcoSub, 0.5f }, { PID::vcfFreq, 0.5f }, { PID::vcfEnv, 0.3f }, { PID::envD, 0.6f },
                                                { PID::envS, 0.7f }, { PID::envR, 0.4f }, { PID::chorus, CH_I }, { PID::vcaLevel, 0.42f } });
        add ("POLY Hoover",         "Poly", sRave + V { { PID::bendDco, 12 }, { PID::dcoRange, R16 }, { PID::envA, 0.15f }, { PID::envR, 0.5f } });
        add ("POLY Reso Brass",     "Poly", V { { PID::dcoSaw, 1 }, { PID::vcfFreq, 0.3f }, { PID::vcfRes, 0.55f }, { PID::vcfEnv, 0.55f },
                                                { PID::envA, 0.3f }, { PID::envD, 0.6f }, { PID::envS, 0.5f }, { PID::envR, 0.45f },
                                                { PID::chorus, CH_I } });

        // =====================================================================
        //  KEYS
        // =====================================================================
        add ("KEYS Electric Tines", "Keys", V { { PID::dcoSaw, 0 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.15f }, { PID::dcoPwmMode, PWM_MAN },
                                                { PID::dcoSub, 0.3f }, { PID::vcfFreq, 0.42f }, { PID::vcfEnv, 0.35f }, { PID::vcfKybd, 0.6f },
                                                { PID::envD, 0.75f }, { PID::envS, 0.0f }, { PID::envR, 0.55f }, { PID::chorus, CH_II },
                                                { PID::velSens, 0.6f } });
        add ("KEYS Gate Organ",     "Keys", sOrganArp + V { { PID::dcoSaw, 1 }, { PID::vcfFreq, 0.55f } });
        add ("KEYS Clavi Bite",     "Keys", V { { PID::dcoSaw, 0 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.75f }, { PID::dcoPwmMode, PWM_MAN },
                                                { PID::hpf, 0.55f }, { PID::vcfFreq, 0.45f }, { PID::vcfRes, 0.3f }, { PID::vcfEnv, 0.45f },
                                                { PID::vcfKybd, 0.7f }, { PID::envD, 0.5f }, { PID::envS, 0.0f }, { PID::envR, 0.3f },
                                                { PID::chorus, CH_OFF }, { PID::velSens, 0.7f } });
        add ("KEYS Pluck Harp",     "Keys", sPluck + V { { PID::envD, 0.6f }, { PID::envR, 0.62f }, { PID::vcfRes, 0.2f } });
        add ("KEYS Toy Piano",      "Keys", V { { PID::dcoRange, R4 }, { PID::dcoSaw, 0 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.5f },
                                                { PID::dcoPwmMode, PWM_MAN }, { PID::vcfFreq, 0.6f }, { PID::vcfRes, 0.35f }, { PID::vcfEnv, 0.3f },
                                                { PID::envD, 0.5f }, { PID::envS, 0.0f }, { PID::envR, 0.5f }, { PID::chorus, CH_I },
                                                { PID::vcaLevel, 0.42f } });
        add ("KEYS Soft Mallet",    "Keys", V { { PID::dcoSaw, 0 }, { PID::dcoSub, 0.8f }, { PID::dcoPulse, 1 }, { PID::vcfFreq, 0.34f },
                                                { PID::vcfRes, 0.4f }, { PID::vcfEnv, 0.4f }, { PID::vcfKybd, 0.8f }, { PID::envD, 0.55f },
                                                { PID::envS, 0.0f }, { PID::envR, 0.5f }, { PID::chorus, CH_II } });

        // =====================================================================
        //  LEADS
        // =====================================================================
        add ("LEAD Square Solo",    "Lead", V { { PID::voices, 1 }, { PID::dcoSaw, 0 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.2f },
                                                { PID::dcoPwmMode, PWM_MAN }, { PID::vcfFreq, 0.55f }, { PID::vcfRes, 0.2f }, { PID::vcfEnv, 0.3f },
                                                { PID::lfoRate, 0.6f }, { PID::lfoDelay, 0.5f }, { PID::dcoLfo, 0.18f }, { PID::envD, 0.6f },
                                                { PID::envS, 0.7f }, { PID::envR, 0.4f }, { PID::chorus, CH_I }, { PID::modLfo, 0.5f } });
        add ("LEAD Saw Lead",       "Lead", V { { PID::voices, 1 }, { PID::dcoSaw, 1 }, { PID::dcoSub, 0.5f }, { PID::vcfFreq, 0.5f },
                                                { PID::vcfRes, 0.35f }, { PID::vcfEnv, 0.35f }, { PID::lfoRate, 0.6f }, { PID::lfoDelay, 0.55f },
                                                { PID::dcoLfo, 0.16f }, { PID::envD, 0.6f }, { PID::envS, 0.6f }, { PID::envR, 0.4f },
                                                { PID::chorus, CH_I }, { PID::bendDco, 7 } });
        add ("LEAD Whistle",        "Lead", V { { PID::voices, 1 }, { PID::dcoSaw, 0 }, { PID::vcfFreq, 0.488f }, { PID::vcfRes, 1.0f },
                                                { PID::velSens, 0.0f }, { PID::drift, 0.1f },
                                                { PID::vcfKybd, 1.0f }, { PID::vcfEnv, 0.0f }, { PID::lfoRate, 0.6f }, { PID::lfoDelay, 0.5f },
                                                { PID::vcfLfo, 0.04f }, { PID::envA, 0.25f }, { PID::envS, 1.0f }, { PID::envR, 0.5f },
                                                { PID::chorus, CH_II }, { PID::vcaLevel, 0.4f } });
        add ("LEAD PWM Sweep",      "Lead", V { { PID::voices, 1 }, { PID::dcoSaw, 0 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.9f },
                                                { PID::dcoPwmMode, PWM_ENV }, { PID::vcfFreq, 0.5f }, { PID::vcfRes, 0.3f }, { PID::vcfEnv, 0.4f },
                                                { PID::envD, 0.7f }, { PID::envS, 0.3f }, { PID::envR, 0.45f }, { PID::chorus, CH_I } });
        add ("LEAD Mono Bass Lead", "Lead", V { { PID::voices, 1 }, { PID::dcoRange, R16 }, { PID::dcoSaw, 1 }, { PID::dcoPulse, 1 },
                                                { PID::dcoSub, 0.7f }, { PID::vcfFreq, 0.38f }, { PID::vcfRes, 0.4f }, { PID::vcfEnv, 0.5f },
                                                { PID::envD, 0.5f }, { PID::envS, 0.4f }, { PID::envR, 0.3f }, { PID::chorus, CH_OFF } });

        // =====================================================================
        //  FX
        // =====================================================================
        add ("FX Wind Sweep",       "FX", V { { PID::dcoSaw, 0 }, { PID::dcoNoise, 1.0f }, { PID::vcfFreq, 0.2f }, { PID::vcfRes, 0.7f },
                                              { PID::vcfEnv, 0.75f }, { PID::envA, 0.85f }, { PID::envD, 0.85f }, { PID::envS, 0.2f },
                                              { PID::envR, 0.85f }, { PID::chorus, CH_II }, { PID::vcaLevel, 0.4f } });
        add ("FX Laser Zap",        "FX", V { { PID::dcoSaw, 1 }, { PID::vcfFreq, 0.3f }, { PID::vcfRes, 0.85f }, { PID::vcfEnv, 0.9f },
                                              { PID::envD, 0.38f }, { PID::envS, 0.0f }, { PID::envR, 0.3f }, { PID::chorus, CH_I_II },
                                              { PID::vcaLevel, 0.4f } });
        add ("FX Siren",            "FX", V { { PID::voices, 1 }, { PID::dcoSaw, 0 }, { PID::dcoPulse, 1 }, { PID::dcoLfo, 0.75f },
                                              { PID::lfoRate, 0.2f }, { PID::vcfFreq, 0.6f }, { PID::vcfEnv, 0.0f }, { PID::envS, 1.0f },
                                              { PID::envR, 0.5f }, { PID::chorus, CH_I }, { PID::vcaLevel, 0.4f } });
        add ("FX Space Drone",      "FX", V { { PID::dcoRange, R16 }, { PID::dcoSaw, 1 }, { PID::dcoPulse, 1 }, { PID::dcoPwm, 0.9f },
                                              { PID::dcoPwmMode, PWM_LFO }, { PID::lfoRate, 0.05f }, { PID::dcoSub, 0.5f }, { PID::vcfFreq, 0.35f },
                                              { PID::vcfRes, 0.6f }, { PID::vcfLfo, 0.3f }, { PID::envA, 0.8f }, { PID::envS, 1.0f },
                                              { PID::envR, 0.85f }, { PID::chorus, CH_II }, { PID::vcaLevel, 0.42f } });
        add ("FX Self-Osc Bells",   "FX", V { { PID::dcoSaw, 0 }, { PID::vcfFreq, 0.5f }, { PID::vcfRes, 1.0f }, { PID::vcfKybd, 1.0f },
                                              { PID::vcfEnv, 0.15f }, { PID::envD, 0.7f }, { PID::envS, 0.0f }, { PID::envR, 0.7f },
                                              { PID::chorus, CH_II }, { PID::vcaLevel, 0.4f } });

        // Loudness-match the bank (see PresetLevels.h).
        for (auto& preset : p)
        {
            const auto it = presetLevels().find (preset.name);
            if (it != presetLevels().end()) preset.values.push_back ({ PID::vcaLevel, it->second });
        }
        return p;
    }
}

const std::vector<Preset>& all()
{
    static const std::vector<Preset> presets = build();
    return presets;
}

int count() { return (int) all().size(); }

juce::String name (int index)
{
    return juce::isPositiveAndBelow (index, count()) ? all()[(size_t) index].name : juce::String();
}

void apply (juce::AudioProcessorValueTreeState& apvts, int index)
{
    if (! juce::isPositiveAndBelow (index, count())) return;
    const auto& preset = all()[(size_t) index];

    // Start from defaults so presets are fully deterministic.
    for (auto* param : apvts.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            rp->setValueNotifyingHost (rp->getDefaultValue());

    for (const auto& [id, value] : preset.values)
    {
        if (auto* rp = apvts.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
        else
            jassertfalse;   // unknown parameter id in preset
    }
}
}
