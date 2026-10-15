#include "Arpeggiator.h"
#include "../Params.h"

Arpeggiator::Arpeggiator()
{
    physical.reserve (128);
    arpNotes.reserve (128);
    seq.reserve (kMaxHeld * 4 * 2 + 8);
    scratch.reserve (kMaxHeld * 4 * 2 + 8);
    sounding.reserve (256);
    loadPattern (0);
}

void Arpeggiator::prepare (double sampleRate)
{
    sr = sampleRate;
    reset();
}

void Arpeggiator::reset()
{
    physical.clear(); arpNotes.clear(); seq.clear(); sounding.clear();
    lastChord.count = 0;
    seqIndex = 0; lastRandom = -1;
    sampleClock = 0; nextK = 0; lastFiredK = INT64_MIN;
    internalPos = 0.0;
    phraseStart = false; seqDirty = true;
    displayStep = -1;
}

void Arpeggiator::addHeld (std::vector<Held>& v, int note, int vel)
{
    for (auto& h : v) if (h.note == note) { h.vel = vel; return; }
    if (v.size() < (size_t) kMaxHeld) v.push_back ({ note, vel });
}

void Arpeggiator::removeHeld (std::vector<Held>& v, int note)
{
    for (size_t i = 0; i < v.size(); ++i)
        if (v[i].note == note) { v.erase (v.begin() + (long) i); return; }
}

void Arpeggiator::loadPattern (int index)
{
    const auto& all = ArpPatterns::all();
    index = juce::jlimit (0, (int) all.size() - 1, index);
    if (index == loadedPattern) return;
    loadedPattern = index;

    numSteps = 0;
    patternHasAccents = false;
    for (const char* c = all[(size_t) index].steps; *c && numSteps < kMaxSteps; ++c)
    {
        ArpPatterns::StepInfo st;
        switch (*c)
        {
            case 'x': break;
            case 'X': st.accent = true; break;
            case '.': st.type = ArpPatterns::Step::Rest; break;
            case '-': st.type = ArpPatterns::Step::Tie; break;
            case 'r': st.type = ArpPatterns::Step::Repeat; break;
            case 'R': st.type = ArpPatterns::Step::Repeat; st.accent = true; break;
            case '^': st.octave = 1; break;
            case 'v': st.octave = -1; break;
            default: continue;
        }
        patternHasAccents |= st.accent;
        steps[(size_t) numSteps++] = st;
    }
    if (numSteps == 0) { steps[0] = {}; numSteps = 1; }
    patternLength = numSteps;
}

void Arpeggiator::rebuildSequence (const ArpSettings& s)
{
    seq.clear();
    if (arpNotes.empty()) return;

    std::array<Held, kMaxHeld> sorted {};
    const int n = (int) arpNotes.size();
    for (int i = 0; i < n; ++i) sorted[(size_t) i] = arpNotes[(size_t) i];
    std::sort (sorted.begin(), sorted.begin() + n, [] (const Held& a, const Held& b) { return a.note < b.note; });

    const int octaves = juce::jlimit (1, 4, s.octaves);

    auto single = [] (int note, int vel)
    {
        Chord c; c.count = 1; c.note[0] = note; c.vel[0] = vel; return c;
    };
    auto push = [this] (const Chord& c) { if (c.note[0] >= 0 && c.note[0] <= 127) seq.push_back (c); };

    // Ascending list across the octave range (used by most modes).
    std::vector<Chord>& up = seq;   // build in place, then rearrange
    for (int o = 0; o < octaves; ++o)
        for (int i = 0; i < n; ++i)
            push (single (sorted[(size_t) i].note + 12 * o, sorted[(size_t) i].vel));

    const int m = (int) seq.size();
    if (m == 0) return;

    switch (s.mode)
    {
        case Up: case Random: break;

        case Down:
            std::reverse (seq.begin(), seq.end());
            break;

        case UpDown:
            for (int i = m - 2; i >= 1; --i) seq.push_back (up[(size_t) i]);
            break;

        case UpDownIncl:
            for (int i = m - 1; i >= 0; --i) seq.push_back (up[(size_t) i]);
            break;

        case AsPlayed:
            seq.clear();
            for (int o = 0; o < octaves; ++o)
                for (int i = 0; i < n; ++i)
                    push (single (arpNotes[(size_t) i].note + 12 * o, arpNotes[(size_t) i].vel));
            break;

        case ChordMode:
            seq.clear();
            for (int o = 0; o < octaves; ++o)
            {
                Chord c;
                for (int i = 0; i < n; ++i)
                {
                    const int nt = sorted[(size_t) i].note + 12 * o;
                    if (nt <= 127) { c.note[(size_t) c.count] = nt; c.vel[(size_t) c.count] = sorted[(size_t) i].vel; ++c.count; }
                }
                if (c.count > 0) seq.push_back (c);
            }
            break;

        case Converge: case Diverge:
        {
            auto& tmp = scratch;
            tmp.assign (seq.begin(), seq.end());
            seq.clear();
            int lo = 0, hi = m - 1;
            while (lo <= hi)
            {
                seq.push_back (tmp[(size_t) lo++]);
                if (lo <= hi) seq.push_back (tmp[(size_t) hi--]);
            }
            if (s.mode == Diverge) std::reverse (seq.begin(), seq.end());
            break;
        }

        case Thumb: case Pinky:
        {
            if (m < 2) break;
            auto& tmp = scratch;
            tmp.assign (seq.begin(), seq.end());
            seq.clear();
            if (s.mode == Thumb)
                for (int i = 1; i < m; ++i) { seq.push_back (tmp[0]); seq.push_back (tmp[(size_t) i]); }
            else
                for (int i = 0; i < m - 1; ++i) { seq.push_back (tmp[(size_t) i]); seq.push_back (tmp[(size_t) m - 1]); }
            break;
        }

        default: break;
    }
}

Arpeggiator::Chord Arpeggiator::nextChord (const ArpSettings& s)
{
    const int m = (int) seq.size();
    if (m == 0) return {};

    if (s.mode == Random)
    {
        int idx = random.nextInt (m);
        if (m > 1 && idx == lastRandom) idx = (idx + 1 + random.nextInt (m - 1)) % m;
        lastRandom = idx;
        return seq[(size_t) idx];
    }

    const Chord c = seq[(size_t) (seqIndex % m)];
    seqIndex = (seqIndex + 1) % m;
    return c;
}

void Arpeggiator::flushSounding (juce::MidiBuffer& out, int sample)
{
    for (auto& snd : sounding) out.addEvent (juce::MidiMessage::noteOff (1, snd.note), sample);
    sounding.clear();
}

void Arpeggiator::fireStep (int64_t k, int sample, juce::MidiBuffer& out, const ArpSettings& s, double sps)
{
    const int si = stepIndex (k);
    displayStep.store (si, std::memory_order_relaxed);
    lastFiredK = k;

    const auto& st = steps[(size_t) si];
    if (st.type == ArpPatterns::Step::Rest || st.type == ArpPatterns::Step::Tie) return;

    Chord chord;
    if (st.type == ArpPatterns::Step::Repeat && lastChord.count > 0)
        chord = lastChord;
    else
    {
        chord = nextChord (s);
        if (chord.count == 0) return;
        if (st.octave != 0)
            for (int i = 0; i < chord.count; ++i) chord.note[(size_t) i] += 12 * st.octave;
        lastChord = chord;
    }

    // Length: this step plus any tied steps that follow, with the gate applied to the final one.
    int64_t j = k + 1;
    while (steps[(size_t) stepIndex (j)].type == ArpPatterns::Step::Tie && (j - k) < numSteps) ++j;
    const double total = stepTime (j) - stepTime (k);
    const double lastLen = stepTime (j) - stepTime (j - 1);
    const double gate = juce::jlimit (0.05, 1.0, (double) s.gate);
    const double durSteps = gate >= 0.99 ? total : total - (1.0 - gate) * lastLen;
    const int64_t durSamples = juce::jmax ((int64_t) 1, (int64_t) std::llround (durSteps / juce::jmax (1.0e-9, sps)));

    for (int i = 0; i < chord.count; ++i)
    {
        const int note = chord.note[(size_t) i];
        if (note < 0 || note > 127) continue;

        double vel = s.fixedVelocity > 0 ? (double) s.fixedVelocity : (double) chord.vel[(size_t) i];
        if (patternHasAccents)
            vel = st.accent ? juce::jmin (127.0, vel * (1.0 + 0.15 * s.accent) + 8.0 * s.accent)
                            : vel * (1.0 - 0.35 * s.accent);
        const auto v = (juce::uint8) juce::jlimit (1, 127, (int) std::lround (vel));

        // Retrigger: end a still-sounding copy of this pitch first.
        for (size_t q = 0; q < sounding.size(); ++q)
            if (sounding[q].note == note)
            {
                out.addEvent (juce::MidiMessage::noteOff (1, note), sample);
                sounding.erase (sounding.begin() + (long) q);
                break;
            }

        if (sounding.size() >= sounding.capacity()) continue;   // never expected; avoids a hung note
        out.addEvent (juce::MidiMessage::noteOn (1, note, v), sample);
        sounding.push_back ({ note, sampleClock + sample + durSamples });
    }
}

void Arpeggiator::process (const juce::MidiBuffer& in, juce::MidiBuffer& out, int numSamples,
                           const ArpSettings& s, const ArpClock& clock)
{
    out.clear();
    loadPattern (s.pattern);
    swingOffset = juce::jlimit (0.0, 1.0, (double) s.swing) * 0.5;

    if (s.mode != lastMode || s.octaves != lastOctaves) { seqDirty = true; lastMode = s.mode; lastOctaves = s.octaves; }

    // ---- on/off and latch transitions ----------------------------------
    if (s.on != wasOn)
    {
        if (s.on)
        {
            for (auto& h : physical) out.addEvent (juce::MidiMessage::noteOff (1, h.note), 0);
            arpNotes = physical;
            phraseStart = ! arpNotes.empty();
            seqIndex = 0;
        }
        else
        {
            flushSounding (out, 0);
            arpNotes.clear();
            for (auto& h : physical) out.addEvent (juce::MidiMessage::noteOn (1, h.note, (juce::uint8) juce::jlimit (1, 127, h.vel)), 0);
            displayStep = -1;
        }
        wasOn = s.on;
        seqDirty = true;
    }

    if (wasLatch && ! s.latch)
    {
        arpNotes = physical;
        seqDirty = true;
    }
    wasLatch = s.latch;

    // ---- arp off: pass everything through, but keep track of held keys ----
    if (! s.on)
    {
        for (const auto meta : in)
        {
            const auto msg = meta.getMessage();
            if (msg.isNoteOn()) addHeld (physical, msg.getNoteNumber(), msg.getVelocity());
            else if (msg.isNoteOff()) removeHeld (physical, msg.getNoteNumber());
            else if (msg.isAllNotesOff() || msg.isAllSoundOff()) physical.clear();
            out.addEvent (msg, meta.samplePosition);
        }
        sampleClock += numSamples;
        return;
    }

    // ---- clock ----------------------------------------------------------
    const bool host = s.sync && clock.hostPlaying;
    const double bpm = clock.bpm > 1.0 ? clock.bpm : 120.0;
    const double sps = s.sync ? (bpm / 60.0) / sr / Choices::divisionBeats (s.division)
                              : (0.5 * std::pow (60.0, (double) s.freeRate)) / sr;

    double hostPos0 = 0.0;
    if (host)
    {
        hostPos0 = clock.ppqAtBlockStart / Choices::divisionBeats (s.division);
        int64_t k = (int64_t) std::floor (hostPos0) - 1;
        while (stepTime (k) < hostPos0 - 1.0e-9) ++k;
        nextK = k;
    }
    else if (wasHost)
    {
        // Transport just stopped: carry on free-running from a fresh bar.
        internalPos = 0.0; nextK = 0;
    }
    wasHost = host;

    auto it = in.begin();
    const auto end = in.end();

    for (int i = 0; i < numSamples; ++i)
    {
        // 1) scheduled note-offs
        for (size_t q = 0; q < sounding.size();)
        {
            if (sounding[q].offAt <= sampleClock + i)
            {
                out.addEvent (juce::MidiMessage::noteOff (1, sounding[q].note), i);
                sounding.erase (sounding.begin() + (long) q);
            }
            else ++q;
        }

        // 2) incoming MIDI at this sample
        while (it != end && (*it).samplePosition <= i)
        {
            const auto msg = (*it).getMessage();
            if (msg.isNoteOn())
            {
                const int note = msg.getNoteNumber(), vel = msg.getVelocity();
                if (s.latch)
                {
                    if (physical.empty()) { arpNotes.clear(); phraseStart = true; seqIndex = 0; }
                    addHeld (physical, note, vel);
                    addHeld (arpNotes, note, vel);
                }
                else
                {
                    if (arpNotes.empty()) { phraseStart = true; seqIndex = 0; }
                    addHeld (physical, note, vel);
                    addHeld (arpNotes, note, vel);
                }
                seqDirty = true;
            }
            else if (msg.isNoteOff())
            {
                removeHeld (physical, msg.getNoteNumber());
                if (! s.latch) { removeHeld (arpNotes, msg.getNoteNumber()); seqDirty = true; }
            }
            else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            {
                physical.clear(); arpNotes.clear(); seqDirty = true;
                flushSounding (out, i);
                out.addEvent (msg, i);
            }
            else if (msg.isSustainPedalOn() || msg.isSustainPedalOff())
            {
                // swallowed: the arp's own gate decides note length
            }
            else
                out.addEvent (msg, i);
            ++it;
        }

        if (seqDirty) { rebuildSequence (s); seqDirty = false; }
        if (arpNotes.empty()) displayStep.store (-1, std::memory_order_relaxed);

        // 3) step boundaries
        const double pos = host ? hostPos0 + (double) i * sps : internalPos;

        if (phraseStart && ! arpNotes.empty())
        {
            if (! host)
            {
                internalPos = 0.0;
                nextK = 0;
            }
            else
            {
                // Played slightly late? Fire the current step immediately instead of waiting a whole step.
                const int64_t prevK = nextK - 1;
                if (pos - stepTime (prevK) < 0.25 && lastFiredK != prevK)
                    fireStep (prevK, i, out, s, sps);
            }
            phraseStart = false;
        }

        const double now = host ? pos : internalPos;
        while (stepTime (nextK) <= now + 1.0e-9)
        {
            if (! arpNotes.empty()) fireStep (nextK, i, out, s, sps);
            ++nextK;
        }

        if (! host) internalPos += sps;
    }

    sampleClock += numSamples;
}
