# Juniper 6

A six-voice polysynth modelled on the Roland Juno-6, with an extended, host-synced arpeggiator
and 107 factory presets (68 of them arpeggios). Built with JUCE as an Audio Unit for Logic Pro,
plus VST3 and a standalone app.

![Juniper 6](docs/screenshot.png)

## Build and install for Logic Pro

You need **Xcode** (from the App Store, opened once so it installs its components) and **CMake**
(`brew install cmake`, or the installer from cmake.org). JUCE is downloaded automatically on the
first configure.

```bash
cd ~/Documents/Juniper6
cmake -B build -G Xcode
cmake --build build --config Release --target Juniper6_AU
```

The build installs the plugin to `~/Library/Audio/Plug-Ins/Components/Juniper 6.component`.
It is a universal binary, so it runs natively on Apple Silicon and Intel Macs.

Check that macOS accepts it:

```bash
auval -v aumu Jnp6 Drau
```

Then open Logic Pro. If it was already running, quit and reopen it. Logic scans new plugins on launch.
If the plugin doesn't appear, open **Logic Pro → Settings → Plug-in Manager**, find
*DR Audio → Juniper 6*, and click **Reset & Rescan Selection**. To load it, create a Software
Instrument track and choose **AU Instruments → DR Audio → Juniper 6**.

To work on the code in Xcode, open `build/Juniper6.xcodeproj`. Choose the **Juniper6_AU** scheme for
Logic, or **Juniper6_Standalone** for quick testing without a DAW.

> Want a different name or maker? Change `PRODUCT_NAME`, `COMPANY_NAME`, `PLUGIN_MANUFACTURER_CODE`
> and `PLUGIN_CODE` in `CMakeLists.txt`. The two codes are 4 characters, and the manufacturer code needs at least one capital letter.
> Logic tracks plugins by these codes, so change them before you save projects that use the plugin.

## The synth

The signal flow follows the Juno-6 panel:

| Section | Controls | Notes |
|---|---|---|
| **LFO** | Rate, Delay | One global triangle LFO (0.3–20 Hz). Delay fades it in when you start a new phrase, like the hardware. |
| **DCO** | Range 16'/8'/4', LFO, PWM, PWM mode (LFO/MAN/ENV), Pulse, Saw, Sub, Noise | Band-limited (PolyBLEP) saw, pulse, and a square sub-oscillator one octave down that is phase-locked to the main oscillator. The DCOs free-run, so notes don't reset phase. |
| **HPF** | Freq | Non-resonant high-pass on the summed voices, before the chorus. |
| **VCF** | Freq, Res, Env polarity ±, Env, LFO, Kybd | 4-pole OTA cascade in the style of the IR3109. Zero-delay-feedback design with saturated resonance. It self-oscillates at full resonance and loses some bass as resonance rises, like the original. |
| **VCA** | Env / Gate, Level | Gate mode gives an organ-style on/off amplitude. The VCF envelope keeps working in Gate mode. |
| **ENV** | A, D, S, R | Analog-style curves: an RC attack charging toward an overshoot target, with exponential decay and release. |
| **CHORUS** | Off, I, II, I+II | Stereo bucket-brigade model: one triangle LFO drives two anti-phase delay taps (1.66–5.35 ms), and the delayed signal is band-limited like a BBD. I = 0.51 Hz, II = 0.86 Hz, I+II = fast and shallow (9.75 Hz). |

**Performance** controls that the Juno-6 doesn't have: pitch-bend range for the DCO and the VCF,
mod-wheel vibrato depth, velocity sensitivity (amplitude and brightness; set it to 0 for the authentic
response with no velocity), voice count (1–12, default 6), master tune, analog drift (small per-voice
detune and cutoff differences), and master volume.

Voices are assigned in rotation like the Juno's. Playing a note that is still sounding reuses its voice,
and stolen voices continue from their current envelope level, so steals don't click.

## The arpeggiator

| Control | What it does |
|---|---|
| **ARP ON / LATCH / SYNC** | Latch holds the chord after you let go. A new chord replaces it once every key is up. |
| **Mode** | Up, Down, Up & Down, Up & Down+ (repeats the top and bottom notes, Juno-style), Random, As Played, Chord, Converge, Diverge, Thumb (repeats the lowest note between the others), Pinky (repeats the highest note). |
| **Range** | 1–4 octaves |
| **Sync rate** | 1/1 … 1/32, including dotted and triplet values |
| **Free rate** | Unsynced rate (0.5–30 Hz) used when SYNC is off, like the hardware's RATE slider |
| **Gate** | Note length as a share of the step. At 100% the notes play legato. |
| **Swing** | 50–75% |
| **Accent** | How much accented steps stand out from the others |
| **Velocity** | *As Played*, or a fixed velocity |
| **Pattern** | 50 rhythm patterns layered on the note order. The display shows the steps and lights the one playing. |

**Timing in Logic.** When Logic is playing, the arp locks to Logic's bar grid, and the pattern stays
aligned to the bar. If you press a key slightly after a grid line, the step fires immediately instead of
waiting for the next one. When Logic is stopped, the arp runs at the project tempo and starts the moment
you press a key.

### Pattern syntax

Patterns are defined in `Source/arp/ArpPatterns.h`, one character per step (spaces are ignored):

```
x  next note        X  next note, accented
.  rest             -  tie (hold the previous note through this step)
r  repeat previous  R  repeat previous, accented
^  next note +1 oct v  next note -1 oct
```

For example, `{ "Gallop", "x.xx" }`. Add a line to the list and it appears in the menu.

## Presets

Presets appear in Logic's preset menu at the top of the plugin window, and in the plugin's own
**PROGRAM** menu, grouped as Arp, Bass, Pad, Poly, Keys, Lead and FX. Logic saves your own presets as
`.aupreset` files as usual.

To add or edit a factory preset, see `Source/presets/FactoryPresets.cpp`. Each preset lists only the
settings that differ from the init patch, and many presets share sound recipes such as `sPluck`, `sGlass`
and `sSubBass`. `PresetLevels.h` sets each preset's level so the bank plays at a similar loudness. After
you add presets, regenerate it by running the tests below and turning `renders/levels.tsv` into new
entries.

## Tests

`Tests/RenderTests.cpp` does the following:
- checks arp timing to the sample: grid lock, late-press handling, swing, rests, ties, latch, and every mode's note order
- renders every preset to check for NaN, clipping, silence, and notes that keep sounding after release
- measures CPU use
- writes demo WAVs

```bash
cmake -B build-tests -DJUNIPER_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-tests --target Juniper6Tests
./build-tests/Juniper6Tests_artefacts/Release/Juniper6Tests     # on macOS the binary is inside the .app bundle
```

Worst case, rendering is about 3% of one core in real time (6 voices, chorus on).

## Layout

```
Source/
  PluginProcessor.*    parameter plumbing, playhead -> arp -> synth, presets as programs, state
  PluginEditor.*       Juno-style panel UI (resizable, fixed aspect ratio)
  Params.*             parameter definitions and ranges
  dsp/SynthEngine.*    voices, DCO, VCF, envelopes, LFO, HPF, output stage
  dsp/JunoChorus.h     BBD chorus model
  dsp/DspUtils.h       PolyBLEP, ZDF ladder, envelope, one-pole filters
  arp/Arpeggiator.*    MIDI-in -> MIDI-out arpeggiator
  arp/ArpPatterns.h    rhythm pattern bank
  presets/             factory presets and loudness levels
Tests/RenderTests.cpp  offline tests and demo renders
```

## License

Juniper 6 is free software under the GNU Affero General Public License v3.0 (see `LICENSE`), the open-source
licence of the JUCE framework it is built on.

"Juno" is a trademark of Roland Corporation. This project is not affiliated with or endorsed by Roland.
