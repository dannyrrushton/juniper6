#include "PluginEditor.h"
#include "presets/FactoryPresets.h"
#include "arp/ArpPatterns.h"

using namespace juce;
using namespace ui;

namespace
{
    Font uiFont (float h, bool bold = true)
    {
        return Font (FontOptions (h, bold ? Font::bold : Font::plain));
    }
}

// =============================================================================
//  LookAndFeel
// =============================================================================
JunoLookAndFeel::JunoLookAndFeel()
{
    setColour (ComboBox::backgroundColourId, Pal::slot);
    setColour (ComboBox::textColourId, Pal::amber);
    setColour (ComboBox::outlineColourId, Pal::panelEdge);
    setColour (ComboBox::arrowColourId, Pal::amber);
    setColour (PopupMenu::backgroundColourId, Colour (0xff141416));
    setColour (PopupMenu::textColourId, Pal::text);
    setColour (PopupMenu::headerTextColourId, Pal::amber);
    setColour (PopupMenu::highlightedBackgroundColourId, Pal::orange.withAlpha (0.85f));
    setColour (PopupMenu::highlightedTextColourId, Pal::slot);
    setColour (TooltipWindow::backgroundColourId, Colour (0xff141416));
    setColour (TooltipWindow::textColourId, Pal::text);
    setColour (BubbleComponent::backgroundColourId, Colour (0xff141416));
    setColour (BubbleComponent::outlineColourId, Pal::amber);
    setColour (TextButton::textColourOffId, Pal::text);
    setColour (TextButton::textColourOnId, Pal::text);
}

void JunoLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                        Slider::SliderStyle, Slider& s)
{
    const float cx = (float) x + (float) w * 0.5f;
    const float top = (float) y, bottom = (float) (y + h);

    // tick marks 0..10
    g.setColour (Pal::dimText);
    for (int i = 0; i <= 10; ++i)
    {
        const float ty = bottom - (bottom - top) * (float) i / 10.0f;
        const float len = (i % 5 == 0) ? 7.0f : 4.0f;
        g.fillRect (cx - 13.0f - len, ty - 0.5f, len, 1.0f);
        g.fillRect (cx + 13.0f, ty - 0.5f, len, 1.0f);
    }

    // slot
    g.setColour (Pal::slot);
    g.fillRoundedRectangle (cx - 3.0f, top - 4.0f, 6.0f, bottom - top + 8.0f, 3.0f);

    // cap
    const auto capColour = s.findColour (Slider::thumbColourId);
    Rectangle<float> capR (cx - 12.0f, pos - 8.0f, 24.0f, 16.0f);
    g.setColour (Pal::slot.withAlpha (0.6f));
    g.fillRoundedRectangle (capR.translated (0, 2.0f), 2.5f);
    g.setGradientFill (ColourGradient (capColour.brighter (0.25f), capR.getX(), capR.getY(),
                                       capColour.darker (0.25f), capR.getX(), capR.getBottom(), false));
    g.fillRoundedRectangle (capR, 2.5f);
    g.setColour (Pal::slot);
    g.fillRect (capR.getX() + 2.0f, pos - 1.0f, capR.getWidth() - 4.0f, 2.0f);
}

void JunoLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    g.setColour (Pal::slot);
    g.fillRoundedRectangle (r.translated (0, 1.5f), 3.0f);
    auto key = Colour (0xff3a3a40).withMultipliedBrightness (down ? 0.8f : (over ? 1.15f : 1.0f));
    g.setGradientFill (ColourGradient (key.brighter (0.15f), r.getX(), r.getY(), key.darker (0.2f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 3.0f);

    if (b.getClickingTogglesState())
    {
        const float d = 7.0f;
        Rectangle<float> led (r.getCentreX() - d * 0.5f, r.getY() + 5.0f, d, d);
        if (on)
        {
            g.setColour (Pal::led.withAlpha (0.35f));
            g.fillEllipse (led.expanded (3.0f));
        }
        g.setColour (on ? Pal::led : Pal::ledOff);
        g.fillEllipse (led);
    }
}

void JunoLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setColour (Pal::text);
    g.setFont (uiFont (13.0f));
    g.drawText (b.getButtonText(), b.getLocalBounds(), Justification::centred);
}

void JunoLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    Rectangle<float> r (0, 0, (float) w, (float) h);
    g.setColour (Pal::slot);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (box.hasKeyboardFocus (false) ? Pal::amber.withAlpha (0.6f) : Pal::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.0f);

    Path arrow;
    const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (Pal::amber);
    g.fillPath (arrow);
}

Font JunoLookAndFeel::getComboBoxFont (ComboBox&) { return uiFont (13.0f); }
Font JunoLookAndFeel::getPopupMenuFont()          { return uiFont (13.0f, false); }

void JunoLookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (6, 1, box.getWidth() - 24, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

// =============================================================================
//  PanelSlider
// =============================================================================
PanelSlider::PanelSlider (AudioProcessorValueTreeState& state, const char* paramId, const String& l, bool show)
    : label (l), showValue (show)
{
    slider.setSliderStyle (Slider::LinearVertical);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setPopupDisplayEnabled (true, true, nullptr);
    slider.setColour (Slider::thumbColourId, Pal::cap);
    slider.setDoubleClickReturnValue (true, (double) state.getParameter (paramId)->convertFrom0to1 (state.getParameter (paramId)->getDefaultValue()));
    addAndMakeVisible (slider);
    attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);
    if (showValue) slider.onValueChange = [this] { repaint(); };
}

void PanelSlider::resized()
{
    auto r = getLocalBounds();
    r.removeFromBottom (showValue ? 42 : 26);
    slider.setBounds (r.reduced (0, 8));
}

void PanelSlider::paint (Graphics& g)
{
    auto r = getLocalBounds();
    auto valueArea = showValue ? r.removeFromBottom (16) : Rectangle<int>();
    auto labelArea = r.removeFromBottom (26);
    g.setColour (Pal::text);
    g.setFont (uiFont (10.0f));
    g.drawFittedText (label, labelArea, Justification::centred, 2);
    if (showValue)
    {
        g.setColour (Pal::amber);
        g.setFont (uiFont (10.5f, false));
        g.drawFittedText (slider.getTextFromValue (slider.getValue()), valueArea, Justification::centredTop, 1);
    }
}

// =============================================================================
//  PanelKey
// =============================================================================
PanelKey::PanelKey (AudioProcessorValueTreeState& state, const char* paramId, const String& l) : label (l)
{
    button.setClickingTogglesState (true);
    addAndMakeVisible (button);
    attachment = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (state, paramId, button);
}

void PanelKey::resized()
{
    auto r = getLocalBounds();
    r.removeFromBottom (16);
    button.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth(), 46), r.getHeight()));
}

void PanelKey::paint (Graphics& g)
{
    g.setColour (Pal::text);
    g.setFont (uiFont (10.5f));
    g.drawFittedText (label, getLocalBounds().removeFromBottom (15), Justification::centred, 1);
}

// =============================================================================
//  ChoiceSwitch
// =============================================================================
ChoiceSwitch::ChoiceSwitch (AudioProcessorValueTreeState& state, const char* paramId, const String& l,
                            const StringArray& opts, float first, bool horiz)
    : label (l), options (opts), firstValue (first), horizontal (horiz), param (state.getParameter (paramId))
{
    jassert (param != nullptr);
    attachment = std::make_unique<ParameterAttachment> (*param, [this] (float v)
    {
        selected = jlimit (0, options.size() - 1, roundToInt (v - firstValue));
        repaint();
    });
    attachment->sendInitialUpdate();
}

Rectangle<int> ChoiceSwitch::optionBounds (int i) const
{
    auto r = getLocalBounds();
    r.removeFromBottom (18);
    const int n = options.size();
    if (horizontal)
    {
        const int w = r.getWidth() / n;
        return { r.getX() + i * w, r.getY(), w, r.getHeight() };
    }
    const int rowH = jmin (24, r.getHeight() / n);
    const int top = r.getY() + (r.getHeight() - rowH * n) / 2;
    return { r.getX(), top + (n - 1 - i) * rowH, r.getWidth(), rowH };   // first option at the bottom, like the hardware
}

void ChoiceSwitch::paint (Graphics& g)
{
    for (int i = 0; i < options.size(); ++i)
    {
        auto r = optionBounds (i);
        const bool on = i == selected;
        Rectangle<float> led;
        Rectangle<int> textR;
        if (horizontal)
        {
            led = Rectangle<float> ((float) r.getCentreX() - 4.0f, (float) r.getY() + 3.0f, 8.0f, 8.0f);
            textR = r.withTrimmedTop (13);
        }
        else
        {
            led = Rectangle<float> ((float) r.getX() + 4.0f, (float) r.getCentreY() - 4.0f, 8.0f, 8.0f);
            textR = r.withTrimmedLeft (16);
        }
        if (on) { g.setColour (Pal::led.withAlpha (0.35f)); g.fillEllipse (led.expanded (3.0f)); }
        g.setColour (on ? Pal::led : Pal::ledOff);
        g.fillEllipse (led);
        g.setColour (on ? Pal::text : Pal::dimText);
        g.setFont (uiFont (11.0f, on));
        g.drawText (options[i], textR, horizontal ? Justification::centredTop : Justification::centredLeft);
    }
    g.setColour (Pal::text);
    g.setFont (uiFont (10.5f));
    g.drawFittedText (label, getLocalBounds().removeFromBottom (18), Justification::centred, 1);
}

void ChoiceSwitch::mouseDown (const MouseEvent& e)
{
    for (int i = 0; i < options.size(); ++i)
        if (optionBounds (i).contains (e.getPosition()))
        {
            attachment->setValueAsCompleteGesture (firstValue + (float) i);
            return;
        }
}

// =============================================================================
//  PatternDisplay
// =============================================================================
PatternDisplay::PatternDisplay (Juniper6AudioProcessor& p) : proc (p)
{
    timerCallback();
    startTimerHz (30);
}

void PatternDisplay::timerCallback()
{
    const int pat = roundToInt (proc.apvts.getRawParameterValue (PID::arpPattern)->load());
    const bool on = proc.apvts.getRawParameterValue (PID::arpOn)->load() > 0.5f;
    const int step = on ? proc.getArp().getDisplayStep() : -1;
    if (pat != shownPattern || step != shownStep)
    {
        shownPattern = pat;
        shownStep = step;
        repaint();
    }
}

void PatternDisplay::paint (Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (Pal::slot);
    g.fillRoundedRectangle (bounds, 4.0f);

    const auto& all = ArpPatterns::all();
    if (! isPositiveAndBelow (shownPattern, (int) all.size())) return;
    const auto steps = ArpPatterns::parse (all[(size_t) shownPattern].steps);

    // Short patterns are tiled so the display always shows at least 8 steps.
    const int len = (int) steps.size();
    const int n = len >= 8 ? len : len * ((8 + len - 1) / len);
    const int perRow = jmin (16, n);
    const int rows = (n + perRow - 1) / perRow;
    auto area = bounds.reduced (6.0f);
    const float cw = area.getWidth() / (float) perRow;
    const float ch = area.getHeight() / (float) rows;

    for (int i = 0; i < n; ++i)
    {
        const auto& st = steps[(size_t) (i % len)];
        Rectangle<float> cell (area.getX() + (float) (i % perRow) * cw, area.getY() + (float) (i / perRow) * ch, cw, ch);
        auto c = cell.reduced (2.0f);
        const bool current = shownStep >= 0 && (i % len) == shownStep && (len >= 8 || i < len);

        using ArpPatterns::Step;
        const Colour base = st.accent ? Pal::orange : Pal::amber.withMultipliedBrightness (0.8f);
        switch (st.type)
        {
            case Step::Rest:
                g.setColour (Pal::panelEdge);
                g.drawRoundedRectangle (c, 2.0f, 1.0f);
                break;
            case Step::Tie:
                g.setColour (base.withAlpha (0.45f));
                g.fillRect (c.withSizeKeepingCentre (c.getWidth() + 4.0f, c.getHeight() * 0.3f));
                break;
            case Step::Repeat:
                g.setColour (base.withAlpha (0.7f));
                g.fillRoundedRectangle (c.withTrimmedTop (c.getHeight() * 0.35f), 2.0f);
                break;
            case Step::Note:
            default:
                g.setColour (base);
                g.fillRoundedRectangle (st.accent ? c : c.withTrimmedTop (c.getHeight() * 0.2f), 2.0f);
                break;
        }
        if (st.octave != 0)
        {
            g.setColour (Pal::slot);
            g.setFont (uiFont (11.0f));
            g.drawText (st.octave > 0 ? "+8" : "-8", c, Justification::centred);
        }
        if (current)
        {
            g.setColour (Pal::text);
            g.drawRoundedRectangle (cell.reduced (0.5f), 3.0f, 1.6f);
        }
    }
}

// =============================================================================
//  Editor
// =============================================================================
Juniper6AudioProcessorEditor::Juniper6AudioProcessorEditor (Juniper6AudioProcessor& p)
    : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (panel);
    auto& s = proc.apvts;

    // ---- preset bar ----
    panel.addAndMakeVisible (presetBox);
    panel.addAndMakeVisible (prevButton);
    panel.addAndMakeVisible (nextButton);
    refreshPresetBox();
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0 && idx != proc.getCurrentProgram())
        {
            proc.setCurrentProgram (idx);
            proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withProgramChanged (true));
        }
    };
    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (+1); };
    proc.onProgramChanged = [this] { presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification); };

    auto slider = [&] (const char* id, const String& label, bool showValue = false)
    {
        ctl[id] = make<PanelSlider> (s, id, label, showValue);
    };
    auto key = [&] (const char* id, const String& label) { ctl[id] = make<PanelKey> (s, id, label); };
    auto sw = [&] (const char* id, const String& label, const StringArray& opts, float first = 0.0f, bool horiz = false)
    {
        ctl[id] = make<ChoiceSwitch> (s, id, label, opts, first, horiz);
    };

    // LFO
    slider (PID::lfoRate, "RATE");
    slider (PID::lfoDelay, "DELAY");
    // DCO
    slider (PID::dcoLfo, "LFO");
    slider (PID::dcoPwm, "PWM");
    sw (PID::dcoPwmMode, "PWM MOD", { "LFO", "MAN", "ENV" });
    sw (PID::dcoRange, "RANGE", { "16'", "8'", "4'" });
    key (PID::dcoPulse, "PULSE");
    key (PID::dcoSaw, "SAW");
    slider (PID::dcoSub, "SUB");
    slider (PID::dcoNoise, "NOISE");
    // HPF
    slider (PID::hpf, "FREQ");
    // VCF
    slider (PID::vcfFreq, "FREQ");
    slider (PID::vcfRes, "RES");
    sw (PID::vcfEnvPol, "POL", { "+", "-" });
    slider (PID::vcfEnv, "ENV");
    slider (PID::vcfLfo, "LFO");
    slider (PID::vcfKybd, "KYBD");
    // VCA
    sw (PID::vcaMode, "MODE", { "ENV", "GATE" });
    slider (PID::vcaLevel, "LEVEL");
    // ENV
    slider (PID::envA, "A");
    slider (PID::envD, "D");
    slider (PID::envS, "S");
    slider (PID::envR, "R");
    // Chorus
    sw (PID::chorus, "CHORUS", { "OFF", "I", "II", "I+II" });

    // Arp
    key (PID::arpOn, "ARP ON");
    key (PID::arpLatch, "LATCH");
    key (PID::arpSync, "SYNC");
    sw (PID::arpRange, "RANGE (OCT)", { "1", "2", "3", "4" }, 1.0f, true);
    slider (PID::arpRate, "FREE\nRATE", true);
    slider (PID::arpGate, "GATE", true);
    slider (PID::arpSwing, "SWING", true);
    slider (PID::arpAccent, "ACCENT", true);
    slider (PID::arpVel, "VELOCITY", true);

    for (auto* box : { &arpModeBox, &arpDivBox, &arpPatternBox }) panel.addAndMakeVisible (*box);
    arpModeBox.addItemList (Choices::arpModes, 1);
    arpDivBox.addItemList (Choices::arpDivs, 1);
    arpPatternBox.addItemList (ArpPatterns::names(), 1);
    arpModeAtt    = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (s, PID::arpMode, arpModeBox);
    arpDivAtt     = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (s, PID::arpDiv, arpDivBox);
    arpPatternAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (s, PID::arpPattern, arpPatternBox);
    patternDisplay = std::make_unique<PatternDisplay> (proc);
    panel.addAndMakeVisible (*patternDisplay);

    // Performance
    slider (PID::bendDco, "DCO\nBEND", true);
    slider (PID::bendVcf, "VCF\nBEND", true);
    slider (PID::modLfo, "MOD\nLFO", true);
    slider (PID::velSens, "VELO\nSENS", true);
    slider (PID::voices, "VOICES", true);
    slider (PID::tune, "TUNE", true);
    slider (PID::drift, "DRIFT", true);
    slider (PID::master, "VOLUME", true);

    setResizable (true, true);
    setResizeLimits (kWidth * 6 / 10, kHeight * 6 / 10, kWidth * 16 / 10, kHeight * 16 / 10);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) kWidth / (double) kHeight);
    setSize (kWidth, kHeight);
}

Juniper6AudioProcessorEditor::~Juniper6AudioProcessorEditor()
{
    proc.onProgramChanged = nullptr;
    setLookAndFeel (nullptr);
}

void Juniper6AudioProcessorEditor::refreshPresetBox()
{
    presetBox.clear (dontSendNotification);
    String lastCat;
    const auto& presets = FactoryPresets::all();
    for (int i = 0; i < (int) presets.size(); ++i)
    {
        if (presets[(size_t) i].category != lastCat)
        {
            lastCat = presets[(size_t) i].category;
            presetBox.addSectionHeading (lastCat.toUpperCase());
        }
        presetBox.addItem (presets[(size_t) i].name, i + 1);
    }
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
}

void Juniper6AudioProcessorEditor::stepPreset (int delta)
{
    const int n = FactoryPresets::count();
    const int idx = (proc.getCurrentProgram() + delta + n) % n;
    presetBox.setSelectedId (idx + 1, sendNotificationSync);
}

void Juniper6AudioProcessorEditor::resized()
{
    const float scale = (float) getWidth() / (float) kWidth;
    panel.setBounds (0, 0, kWidth, kHeight);
    panel.setTransform (AffineTransform::scale (scale));
}

void Juniper6AudioProcessorEditor::Panel::resized()
{
    editor.layout();
}

void Juniper6AudioProcessorEditor::layout()
{
    sections.clear();
    constexpr int colW = 46, keyW = 54, swW = 56, header = 24;

    // ---- preset bar ----
    nextButton.setBounds (kWidth - 16 - 30, 16, 30, 28);
    presetBox.setBounds (nextButton.getX() - 6 - 320, 16, 320, 28);
    prevButton.setBounds (presetBox.getX() - 6 - 30, 16, 30, 28);

    // ---- row 1: the voice ----
    const int r1y = 74, r1h = 262;
    int x = 10;
    auto place = [&] (const char* id, int w, int yOff = 0, int h = -1)
    {
        ctl[id]->setBounds (x, r1y + header + 8 + yOff, w, h < 0 ? r1h - header - 14 : h);
        x += w;
    };
    auto section = [&] (const String& title, Colour c, int startX)
    {
        sections.push_back ({ title, c, { startX, r1y, x - startX + 5, r1h } });
        x += 5 + 7;
    };

    int sx = x; x += 5;
    place (PID::lfoRate, colW); place (PID::lfoDelay, colW);
    section ("LFO", Pal::red, sx);

    sx = x; x += 5;
    place (PID::dcoRange, swW, 30, 120);
    place (PID::dcoLfo, colW); place (PID::dcoPwm, colW);
    place (PID::dcoPwmMode, swW, 30, 120);
    {
        const int kx = x;
        const int innerTop = r1y + header + 18;
        ctl[PID::dcoPulse]->setBounds (kx, innerTop + 10, keyW, 64);
        ctl[PID::dcoSaw]->setBounds (kx, innerTop + 90, keyW, 64);
        x += keyW + 4;
    }
    place (PID::dcoSub, colW); place (PID::dcoNoise, colW);
    section ("DCO", Pal::orange, sx);

    sx = x; x += 5;
    place (PID::hpf, colW);
    section ("HPF", Pal::amber, sx);

    sx = x; x += 5;
    place (PID::vcfFreq, colW); place (PID::vcfRes, colW);
    place (PID::vcfEnvPol, 40, 50, 80);
    place (PID::vcfEnv, colW); place (PID::vcfLfo, colW); place (PID::vcfKybd, colW);
    section ("VCF", Pal::amber, sx);

    sx = x; x += 5;
    place (PID::vcaMode, swW, 40, 90);
    place (PID::vcaLevel, colW);
    section ("VCA", Pal::yellow, sx);

    sx = x; x += 5;
    place (PID::envA, colW); place (PID::envD, colW); place (PID::envS, colW); place (PID::envR, colW);
    section ("ENV", Pal::yellow, sx);

    sx = x; x += 5;
    place (PID::chorus, kWidth - 10 - 5 - x, 20, 140);
    section ("CHORUS", Pal::cream, sx);

    // ---- row 2: arpeggiator + performance ----
    const int r2y = r1y + r1h + 14, r2h = kHeight - r2y - 12;
    const int top = r2y + header + 10;
    x = 18;
    sx = 10;
    ctl[PID::arpOn]->setBounds (x, top - 4, keyW, 56);
    ctl[PID::arpLatch]->setBounds (x, top + 58, keyW, 56);
    ctl[PID::arpSync]->setBounds (x, top + 120, keyW, 56);
    x += keyW + 16;

    arpModeBox.setBounds (x, top + 16, 170, 26);
    arpDivBox.setBounds (x, top + 70, 170, 26);
    ctl[PID::arpRange]->setBounds (x, top + 116, 170, 46);
    x += 170 + 16;

    arpPatternBox.setBounds (x, top + 16, 330, 26);
    patternDisplay->setBounds (x, top + 52, 330, 110);
    x += 330 + 14;

    for (auto* id : { PID::arpRate, PID::arpGate, PID::arpSwing, PID::arpAccent, PID::arpVel })
    {
        ctl[id]->setBounds (x, top - 2, colW + 8, r2h - header - 14);
        x += colW + 8;
    }
    sections.push_back ({ "ARPEGGIATOR", Pal::teal, { sx, r2y, x - sx + 8, r2h } });

    x += 18;
    sx = x - 10;
    for (auto* id : { PID::bendDco, PID::bendVcf, PID::modLfo, PID::velSens, PID::voices, PID::tune, PID::drift, PID::master })
    {
        ctl[id]->setBounds (x, top - 2, colW, r2h - header - 14);
        x += colW;
    }
    sections.push_back ({ "PERFORMANCE", Pal::cream, { sx, r2y, kWidth - 10 - sx, r2h } });

    panel.repaint();
}

void Juniper6AudioProcessorEditor::Panel::paint (Graphics& g)
{
    g.fillAll (Pal::panel);

    // brushed top bar
    auto top = getLocalBounds().removeFromTop (60);
    g.setGradientFill (ColourGradient (Colour (0xff2a2a2f), 0, 0, Colour (0xff17171a), 0, 60, false));
    g.fillRect (top);
    g.setColour (Pal::text);
    g.setFont (Font (FontOptions (30.0f, Font::bold)).withExtraKerningFactor (0.08f));
    g.drawText ("JUNIPER 6", 24, 8, 260, 34, Justification::centredLeft);
    g.setColour (Pal::dimText);
    g.setFont (Font (FontOptions (11.0f, Font::bold)).withExtraKerningFactor (0.25f));
    g.drawText ("POLYPHONIC SYNTHESIZER", 26, 40, 300, 14, Justification::centredLeft);
    g.drawText ("PROGRAM", editor.prevButton.getX() - 130, 16, 120, 28, Justification::centredRight);

    // colour stripes under the top bar
    const Colour stripes[] = { Pal::red, Pal::orange, Pal::amber, Pal::yellow, Pal::cream };
    const float sw = (float) getWidth() / 5.0f;
    for (int i = 0; i < 5; ++i)
    {
        g.setColour (stripes[i]);
        g.fillRect ((float) i * sw, 60.0f, sw, 4.0f);
    }

    for (auto& s : editor.sections)
    {
        auto r = s.bounds.toFloat();
        g.setColour (Colour (0xff222226));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (Pal::panelEdge);
        g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);
        auto head = r.removeFromTop (22.0f);
        g.setColour (s.colour);
        g.fillRoundedRectangle (head, 5.0f);
        g.fillRect (head.withTrimmedTop (10.0f));
        g.setColour (Pal::slot);
        g.setFont (Font (FontOptions (12.5f, Font::bold)).withExtraKerningFactor (0.12f));
        g.drawText (s.title, head.toNearestInt(), Justification::centred);
    }

    // labels for arp combo boxes
    g.setColour (Pal::text);
    g.setFont (uiFont (10.5f));
    auto labelAbove = [&] (Component& c, const String& t)
    {
        g.drawText (t, c.getX(), c.getY() - 15, c.getWidth(), 14, Justification::centredLeft);
    };
    labelAbove (editor.arpModeBox, "MODE");
    labelAbove (editor.arpDivBox, "SYNC RATE");
    labelAbove (editor.arpPatternBox, "PATTERN");
}
