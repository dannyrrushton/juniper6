// Offline checks: every preset renders cleanly, the arpeggiator keeps time, and CPU is sane.
#include <juce_audio_formats/juce_audio_formats.h>
#include "PluginProcessor.h"
#include "presets/FactoryPresets.h"
#include "PluginEditor.h"

using namespace juce;

namespace
{
    int failures = 0;
    void check (bool ok, const String& what)
    {
        if (! ok) { ++failures; std::cout << "  FAIL: " << what << "\n"; }
    }

    struct FakePlayHead : AudioPlayHead
    {
        double bpm = 120.0, ppq = 0.0; bool playing = true;
        Optional<PositionInfo> getPosition() const override
        {
            PositionInfo info;
            info.setBpm (bpm);
            info.setPpqPosition (ppq);
            info.setIsPlaying (playing);
            return info;
        }
    };

    struct RenderResult { float peak = 0, rms = 0, holdRms = 0; bool finite = true; int voicesAtEnd = 0; AudioBuffer<float> audio; };

    // Plays a chord for holdSec, then lets it ring for tailSec.
    RenderResult render (Juniper6AudioProcessor& proc, FakePlayHead& ph, const std::vector<int>& notes,
                         double holdSec, double tailSec, double sr = 48000.0, int block = 512, bool keep = false)
    {
        RenderResult r;
        const int total = (int) ((holdSec + tailSec) * sr);
        const int offAt = (int) (holdSec * sr);
        if (keep) r.audio.setSize (2, total);
        AudioBuffer<float> buf (2, block);
        MidiBuffer midi;
        double sumSq = 0, holdSq = 0; long count = 0, holdCount = 0;
        for (int pos = 0; pos < total; pos += block)
        {
            const int n = jmin (block, total - pos);
            buf.setSize (2, n, false, false, true);
            midi.clear();
            if (pos == 0) for (int nt : notes) midi.addEvent (MidiMessage::noteOn (1, nt, (uint8) 100), 0);
            if (offAt >= pos && offAt < pos + n) for (int nt : notes) midi.addEvent (MidiMessage::noteOff (1, nt), offAt - pos);
            proc.processBlock (buf, midi);
            ph.ppq += (double) n / sr * ph.bpm / 60.0;
            for (int ch = 0; ch < 2; ++ch)
            {
                auto* d = buf.getReadPointer (ch);
                for (int i = 0; i < n; ++i)
                {
                    if (! std::isfinite (d[i])) r.finite = false;
                    r.peak = jmax (r.peak, std::abs (d[i]));
                    sumSq += d[i] * d[i]; ++count;
                    if (pos + i < offAt) { holdSq += d[i] * d[i]; ++holdCount; }
                }
                if (keep) r.audio.copyFrom (ch, pos, buf, ch, 0, n);
            }
        }
        r.rms = (float) std::sqrt (sumSq / jmax (1L, count));
        r.holdRms = (float) std::sqrt (holdSq / jmax (1L, holdCount));
        return r;
    }

    void writeWav (const AudioBuffer<float>& b, const File& f, double sr)
    {
        f.deleteFile();
        WavAudioFormat wav;
        if (auto out = std::unique_ptr<FileOutputStream> (f.createOutputStream()))
            if (auto* w = wav.createWriterFor (out.get(), sr, 2, 24, {}, 0))
            {
                out.release();
                std::unique_ptr<AudioFormatWriter> writer (w);
                writer->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
            }
    }

    // Run the arpeggiator alone and return note-on sample positions.
    std::vector<std::pair<int64, int>> arpNoteOns (ArpSettings s, ArpClock clock, const std::vector<int>& notes,
                                                     int startSample, int lengthSamples, double sr = 48000.0, int block = 480,
                                                     std::vector<int64>* offs = nullptr, int releaseAt = -1)
    {
        Arpeggiator arp;
        arp.prepare (sr);
        std::vector<std::pair<int64, int>> ons;
        MidiBuffer in, out;
        const double ppqPerSample = clock.bpm / 60.0 / sr;
        const double ppq0 = clock.ppqAtBlockStart;
        for (int pos = 0; pos < lengthSamples; pos += block)
        {
            in.clear();
            if (startSample >= pos && startSample < pos + block)
                for (int nt : notes) in.addEvent (MidiMessage::noteOn (1, nt, (uint8) 90), startSample - pos);
            if (releaseAt >= pos && releaseAt < pos + block)
                for (int nt : notes) in.addEvent (MidiMessage::noteOff (1, nt), releaseAt - pos);
            ArpClock c = clock;
            c.ppqAtBlockStart = ppq0 + pos * ppqPerSample;
            arp.process (in, out, block, s, c);
            for (const auto m : out)
            {
                if (m.getMessage().isNoteOn()) ons.push_back ({ (int64) pos + m.samplePosition, m.getMessage().getNoteNumber() });
                else if (m.getMessage().isNoteOff() && offs) offs->push_back ((int64) pos + m.samplePosition);
            }
        }
        return ons;
    }
}

int main (int argc, char* argv[])
{
    ScopedJuceInitialiser_GUI init;

    if (argc > 2 && String (argv[1]) == "--snapshot")
    {
        // Renders the editor to a PNG (needs a display, e.g. xvfb-run).
        Juniper6AudioProcessor proc;
        proc.setCurrentProgram (argc > 3 ? String (argv[3]).getIntValue() : 1);
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (1280, 580);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        File f (argv[2]); f.deleteFile();
        FileOutputStream os (f);
        PNGImageFormat().writeImageToStream (img, os);
        return 0;
    }
    const File outDir = File::getCurrentWorkingDirectory().getChildFile ("renders");
    outDir.createDirectory();
    const double sr = 48000.0;

    // ------------------------------------------------------------------ arp timing
    std::cout << "Arpeggiator timing\n";
    {
        ArpSettings s; s.on = true; s.mode = Arpeggiator::Up; s.octaves = 1; s.sync = true; s.division = 9; // 1/16
        ArpClock c; c.bpm = 120.0; c.hostPlaying = true; c.ppqAtBlockStart = 0.0;
        auto ons = arpNoteOns (s, c, { 60, 64, 67 }, 0, (int) sr);
        // 120 bpm 1/16 = 0.125 s = 6000 samples
        check (ons.size() == 8, "8 sixteenths in one second at 120 bpm (got " + String ((int) ons.size()) + ")");
        for (size_t i = 0; i < ons.size(); ++i)
            check (ons[i].first == (int64) i * 6000, "step " + String ((int) i) + " at " + String (ons[i].first));
        if (ons.size() >= 4)
            check (ons[0].second == 60 && ons[1].second == 64 && ons[2].second == 67 && ons[3].second == 60, "Up order C E G C");

        // Host grid alignment: notes pressed mid-step wait for the next 16th
        c.ppqAtBlockStart = 0.1;   // 0.4 of a 16th in
        ons = arpNoteOns (s, c, { 60 }, 0, (int) sr);
        // next 16th boundary at ppq 0.25 -> (0.15 ppq) = 0.075 s = 3600 samples
        check (! ons.empty() && ons[0].first == 3600, "late press quantises to next 16th (got " + String (ons.empty() ? -1 : ons[0].first) + ")");

        // Slightly late press fires immediately (grace window)
        c.ppqAtBlockStart = 0.02;
        ons = arpNoteOns (s, c, { 60 }, 0, (int) sr);
        check (! ons.empty() && ons[0].first == 0, "slightly-late press fires at once");

        // Swing pushes odd steps later: swing 1.0 -> 75%
        ArpSettings sw = s; sw.swing = 1.0f;
        c.ppqAtBlockStart = 0.0;
        ons = arpNoteOns (sw, c, { 60 }, 0, (int) sr);
        check (ons.size() > 2 && ons[1].first == 9000 && ons[2].first == 12000, "swing 75% places step 2 at 9000");

        // Pattern with rests: Gallop "x.xx" -> steps 0,2,3,4,6,7
        ArpSettings g = s; g.pattern = ArpPatterns::names().indexOf ("Gallop");
        ons = arpNoteOns (g, c, { 60 }, 0, (int) sr);
        std::vector<int64> expect { 0, 12000, 18000, 24000, 36000, 42000 };
        bool ok = ons.size() == expect.size();
        for (size_t i = 0; ok && i < expect.size(); ++i) ok = ons[i].first == expect[i];
        check (ok, "Gallop rhythm");

        // Ties: "Long Ties" x--x--x- -> note length spans 3 steps minus gate
        ArpSettings t = s; t.pattern = ArpPatterns::names().indexOf ("Long Ties"); t.gate = 0.5f;
        std::vector<int64> offs;
        ons = arpNoteOns (t, c, { 60, 64 }, 0, (int) sr, sr, 480, &offs);
        check (ons.size() >= 2 && ons[1].first == 18000, "tied step lands 3 steps later");
        check (! offs.empty() && offs[0] == 15000, "tied note held for 2.5 steps (got " + String (offs.empty() ? -1 : offs[0]) + ")");

        // Free-running (no host): starts on key press
        ArpSettings f = s; f.sync = false; f.freeRate = 0.5f;   // 0.5*60^0.5 = 3.873 Hz
        ArpClock stopped; stopped.hostPlaying = false; stopped.bpm = 120;
        ons = arpNoteOns (f, stopped, { 60 }, 1234, (int) sr);
        check (! ons.empty() && ons[0].first == 1234, "free run starts at key press");
        if (ons.size() > 1) check (std::abs ((double) (ons[1].first - ons[0].first) - sr / 3.873) < 2.0, "free run rate");

        // Latch keeps playing after release
        ArpSettings l = s; l.latch = true;
        ons = arpNoteOns (l, c, { 60, 67 }, 0, (int) sr, sr, 480, nullptr, 12000);
        check (ons.size() == 8, "latch keeps running after release");
        ArpSettings nl = s;
        ons = arpNoteOns (nl, c, { 60, 67 }, 0, (int) sr, sr, 480, nullptr, 12000);
        check (ons.size() == 2, "no latch stops on release (got " + String ((int) ons.size()) + ")");

        // Modes produce the right orders
        auto order = [&] (int mode, int oct)
        {
            ArpSettings m = s; m.mode = mode; m.octaves = oct;
            String str;
            for (auto& o : arpNoteOns (m, c, { 64, 60, 67 }, 0, (int) sr)) str << o.second << " ";
            return str.trim();
        };
        check (order (Arpeggiator::Down, 1) == "67 64 60 67 64 60 67 64", "Down: " + order (Arpeggiator::Down, 1));
        check (order (Arpeggiator::UpDown, 1) == "60 64 67 64 60 64 67 64", "UpDown: " + order (Arpeggiator::UpDown, 1));
        check (order (Arpeggiator::UpDownIncl, 1) == "60 64 67 67 64 60 60 64", "UpDown+: " + order (Arpeggiator::UpDownIncl, 1));
        check (order (Arpeggiator::AsPlayed, 1) == "64 60 67 64 60 67 64 60", "AsPlayed: " + order (Arpeggiator::AsPlayed, 1));
        check (order (Arpeggiator::Up, 2) == "60 64 67 72 76 79 60 64", "Up 2 oct: " + order (Arpeggiator::Up, 2));
        check (order (Arpeggiator::Converge, 1) == "60 67 64 60 67 64 60 67", "Converge: " + order (Arpeggiator::Converge, 1));
        check (order (Arpeggiator::Thumb, 1) == "60 64 60 67 60 64 60 67", "Thumb: " + order (Arpeggiator::Thumb, 1));
        check (order (Arpeggiator::Pinky, 1) == "60 67 64 67 60 67 64 67", "Pinky: " + order (Arpeggiator::Pinky, 1));
        String chord = order (Arpeggiator::ChordMode, 1);
        check (chord.startsWith ("60 64 67 60 64 67"), "Chord: " + chord);
    }

    // ------------------------------------------------------------------ presets
    std::cout << "Rendering " << FactoryPresets::count() << " presets\n";
    const StringArray demo { "ARP Classic Sixteenths", "ARP Up & Down Glow", "ARP Clave Bells", "ARP Trance Gate Pad",
                             "ARP Gallop Bass", "PAD Warm Strings", "POLY Brass Section", "BASS Rubber", "LEAD Whistle", "ARP Free Run Classic" };
    {
        double worstRtf = 0;
        String levelLog;
        for (int i = 0; i < FactoryPresets::count(); ++i)
        {
            Juniper6AudioProcessor proc;
            FakePlayHead ph;
            proc.setPlayHead (&ph);
            proc.setCurrentProgram (i);
            proc.prepareToPlay (sr, 512);
            const auto name = FactoryPresets::name (i);
            const bool isLead = name.startsWith ("LEAD");
            const std::vector<int> notes = isLead ? std::vector<int> { 72 } : std::vector<int> { 48, 55, 60, 63, 67 };
            const bool keep = demo.contains (name);

            const auto t0 = Time::getHighResolutionTicks();
            auto r = render (proc, ph, notes, 3.0, 4.0, sr, 512, keep);
            const double secs = Time::highResolutionTicksToSeconds (Time::getHighResolutionTicks() - t0);
            worstRtf = jmax (worstRtf, secs / 7.0);

            // Let everything finish ringing, then count voices
            // Everything should be silent once the release has finished (latched arps keep going by design).
            const bool latched = proc.apvts.getRawParameterValue (PID::arpLatch)->load() > 0.5f;
            render (proc, ph, {}, 0.0, 12.0);
            const auto after = render (proc, ph, {}, 0.0, 0.5);
            if (! latched) check (after.peak < 1.0e-3f, name + " still sounding after release (" + String (after.peak) + ")");

            const float level = proc.apvts.getRawParameterValue (PID::vcaLevel)->load();
            std::printf ("  %-26s peak %5.2f  hold rms %6.1f dB  level %.2f -> %.3f %s\n", name.toRawUTF8(), r.peak,
                         Decibels::gainToDecibels (r.holdRms, -120.0f), level, level * 0.5f / jmax (1.0e-4f, r.peak),
                         r.finite ? "" : "NaN!");
            levelLog << name << "\t" << String (level * 0.5f / jmax (1.0e-4f, r.peak), 3) << "\n";
            check (r.finite, name + " produced NaN/inf");
            check (r.holdRms > Decibels::decibelsToGain (-45.0f), name + " is nearly silent");
            check (r.peak < 0.95f, name + " is too hot (peak " + String (r.peak, 2) + ")");

            if (keep) writeWav (r.audio, outDir.getChildFile (name.replaceCharacters (" &/", "___") + ".wav"), sr);
        }
        outDir.getChildFile ("levels.tsv").replaceWithText (levelLog);
        std::printf ("  worst-case CPU: %.1f%% of real time (5-note chords, debug-free build)\n", worstRtf * 100.0);
    }

    // ------------------------------------------------------------------ stuck notes
    std::cout << "Stuck-note checks\n";
    {
        Juniper6AudioProcessor proc;
        FakePlayHead ph; proc.setPlayHead (&ph);
        proc.setCurrentProgram (1);   // ARP Classic Sixteenths
        proc.prepareToPlay (sr, 256);
        render (proc, ph, { 60, 64, 67 }, 2.0, 0.0, sr, 256);
        // toggle arp off while keys are held, then release
        proc.apvts.getParameter (PID::arpOn)->setValueNotifyingHost (0.0f);
        AudioBuffer<float> b (2, 256); MidiBuffer m;
        proc.processBlock (b, m);
        m.addEvent (MidiMessage::noteOff (1, 60), 0); m.addEvent (MidiMessage::noteOff (1, 64), 0); m.addEvent (MidiMessage::noteOff (1, 67), 0);
        proc.processBlock (b, m);
        render (proc, ph, {}, 0.0, 1.5, sr, 256);          // let the release tail finish
        auto r = render (proc, ph, {}, 0.0, 3.0, sr, 256);
        check (r.peak < 1.0e-3f, "silence after arp off + release (peak " + String (r.peak) + ")");
    }

    std::cout << (failures == 0 ? "ALL TESTS PASSED\n" : String (failures) + " FAILURE(S)\n");
    return failures == 0 ? 0 : 1;
}
