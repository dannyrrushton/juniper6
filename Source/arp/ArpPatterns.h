#pragma once
#include <juce_core/juce_core.h>
#include <vector>

// Step patterns layered on top of the arpeggiator's note order.
// One character per step (spaces are ignored and only used for readability):
//   x  play the next note          X  same, accented
//   .  rest                        -  tie: hold the previous note through this step
//   r  repeat the previous note    R  same, accented
//   ^  next note, one octave up    v  next note, one octave down
namespace ArpPatterns
{
    struct Pattern { const char* name; const char* steps; };

    inline const std::vector<Pattern>& all()
    {
        static const std::vector<Pattern> p {
            { "Straight",           "x" },
            { "Accent 1 of 4",      "Xxxx" },
            { "Accent 1 of 3",      "Xxx" },
            { "Offbeat Accent",     "xX" },
            { "Doubles",            "xr" },
            { "Triples",            "Xrr" },
            { "Ratchet 4",          "Xrrr" },
            { "Gallop",             "x.xx" },
            { "Reverse Gallop",     "xx.x" },
            { "Skip Step",          "xxx." },
            { "Tresillo 3-3-2",     "X..x..x." },
            { "Tresillo Fill",      "X.xx.xx." },
            { "Son Clave",          "X..x..x...x.x..." },
            { "Rumba Clave",        "X..x...x..x.x..." },
            { "Bossa",              "X..x..x...x..x.." },
            { "Dembow",             "X..x..x.X..x..x." },
            { "Dotted 8ths",        "X..x..x..x..x.x." },
            { "Euclid 5/8",         "X.xx.xx." },
            { "Euclid 5/16",        "X...x..x..x..x.." },
            { "Euclid 7/16",        "X..x.x.x..x.x.x." },
            { "Euclid 9/16",        "X.xx.x.x.xx.x.x." },
            { "Euclid 11/16",       "X.xxx.xx.xxx.xx." },
            { "Funk 16ths",         "X.xxx.x.xx.x.xx." },
            { "Breakbeat",          "X.x..xx.x.x..x.x" },
            { "Synco Push",         ".xx.x.xx" },
            { "Synco Lift",         "x.xx.x.x" },
            { "Trance Gate",        "Xx.xx.x.xx.xx.x." },
            { "Trance Gate 2",      "X.xxx.xx.xxx.x.x" },
            { "Pump",               "Xr.rXr.r" },
            { "Octave Jump",        "x^" },
            { "Octave Bounce",      "x^xv" },
            { "Disco Octaves",      "v^v^" },
            { "Octave Accent",      "X^xx" },
            { "Up-Octave Echo",     "x.^." },
            { "Long Ties",          "x--x--x-" },
            { "Legato Pairs",       "x-x-" },
            { "Swell",              "x-x-xxxx" },
            { "Stutter",            "xxr." },
            { "Stutter Build",      "x...x...x.x.xxxx" },
            { "Ratchet End",        "x.x.x.x.x.x.xrrr" },
            { "Ratchet Mid",        "x.x.xrrrx.x.x.x." },
            { "Accent Walk",        "Xxxx xXxx xxXx xxxX" },
            { "Waltz",              "X.x.x." },
            { "Five Feel",          "Xxxxx" },
            { "Seven Feel",         "Xxx Xx Xx" },
            { "Morse",              "xx.x...x.xx.x..." },
            { "Sparse",             "x...x.x." },
            { "Ping",               "X......." },
            { "Cascade",            "xxx.xx.x" },
            { "Heartbeat",          "Xx......" },
        };
        return p;
    }

    inline juce::StringArray names()
    {
        juce::StringArray s;
        for (auto& p : all()) s.add (p.name);
        return s;
    }

    enum class Step : uint8_t { Note, Rest, Tie, Repeat };

    struct StepInfo
    {
        Step type = Step::Note;
        bool accent = false;
        int octave = 0;
    };

    // Parse a pattern string into steps (whitespace ignored).
    inline std::vector<StepInfo> parse (const char* s)
    {
        std::vector<StepInfo> steps;
        for (; *s; ++s)
        {
            StepInfo st;
            switch (*s)
            {
                case 'x': break;
                case 'X': st.accent = true; break;
                case '.': st.type = Step::Rest; break;
                case '-': st.type = Step::Tie; break;
                case 'r': st.type = Step::Repeat; break;
                case 'R': st.type = Step::Repeat; st.accent = true; break;
                case '^': st.octave = 1; break;
                case 'v': st.octave = -1; break;
                default: continue;
            }
            steps.push_back (st);
        }
        if (steps.empty()) steps.push_back ({});
        return steps;
    }
}
