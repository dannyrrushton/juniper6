#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

namespace ui
{
    namespace Pal
    {
        const juce::Colour panel     { 0xff1d1d20 };
        const juce::Colour panelEdge { 0xff2c2c31 };
        const juce::Colour text      { 0xffe9e5dc };
        const juce::Colour dimText   { 0xff8d8a84 };
        const juce::Colour slot      { 0xff0b0b0c };
        const juce::Colour cap       { 0xffe8e4da };
        const juce::Colour led       { 0xffff3b2f };
        const juce::Colour ledOff    { 0xff4a1612 };

        // Section stripe palette, warm left-to-right like the old Roland panels.
        const juce::Colour red    { 0xffd8432b };
        const juce::Colour orange { 0xffe8702a };
        const juce::Colour amber  { 0xfff09a22 };
        const juce::Colour yellow { 0xffeec23c };
        const juce::Colour cream  { 0xffe6dcb8 };
        const juce::Colour teal   { 0xff4fa3a0 };
    }

    class JunoLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        JunoLookAndFeel();
        void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                               juce::Slider::SliderStyle, juce::Slider&) override;
        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
        void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
        void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
        juce::Font getComboBoxFont (juce::ComboBox&) override;
        juce::Font getPopupMenuFont() override;
        void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
        int getSliderThumbRadius (juce::Slider&) override { return 8; }
    };

    // Vertical panel fader with its label underneath.
    class PanelSlider : public juce::Component
    {
    public:
        PanelSlider (juce::AudioProcessorValueTreeState&, const char* paramId, const juce::String& label, bool showValue = false);
        void resized() override;
        void paint (juce::Graphics&) override;
        juce::Slider slider;
    private:
        juce::String label;
        bool showValue;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    // Rectangular panel key with an LED, bound to a bool parameter.
    class PanelKey : public juce::Component
    {
    public:
        PanelKey (juce::AudioProcessorValueTreeState&, const char* paramId, const juce::String& label);
        void resized() override;
        void paint (juce::Graphics&) override;
        juce::TextButton button;
    private:
        juce::String label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
    };

    // A stack of LED options, like the hardware's selector switches (works for choice and int params).
    class ChoiceSwitch : public juce::Component
    {
    public:
        ChoiceSwitch (juce::AudioProcessorValueTreeState&, const char* paramId, const juce::String& label,
                      const juce::StringArray& options, float firstValue = 0.0f, bool horizontal = false);
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
    private:
        juce::Rectangle<int> optionBounds (int i) const;
        juce::String label;
        juce::StringArray options;
        float firstValue;
        bool horizontal;
        int selected = 0;
        juce::RangedAudioParameter* param;
        std::unique_ptr<juce::ParameterAttachment> attachment;
    };

    // Shows the steps of the current arp pattern and the step being played.
    class PatternDisplay : public juce::Component, private juce::Timer
    {
    public:
        PatternDisplay (Juniper6AudioProcessor&);
        void paint (juce::Graphics&) override;
    private:
        void timerCallback() override;
        Juniper6AudioProcessor& proc;
        int shownPattern = -1, shownStep = -2;
    };
}

class Juniper6AudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit Juniper6AudioProcessorEditor (Juniper6AudioProcessor&);
    ~Juniper6AudioProcessorEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

private:
    class Panel : public juce::Component
    {
    public:
        explicit Panel (Juniper6AudioProcessorEditor& e) : editor (e) {}
        void paint (juce::Graphics&) override;
        void resized() override;
        Juniper6AudioProcessorEditor& editor;
    };

    struct Section { juce::String title; juce::Colour colour; juce::Rectangle<int> bounds; };

    void layout();
    void refreshPresetBox();
    void stepPreset (int delta);

    static constexpr int kWidth = 1280, kHeight = 580;

    Juniper6AudioProcessor& proc;
    ui::JunoLookAndFeel lnf;
    Panel panel { *this };
    std::vector<Section> sections;

    // preset bar
    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" };

    // synth controls
    std::vector<std::unique_ptr<juce::Component>> owned;
    template <typename T, typename... Args> T* make (Args&&... args)
    {
        auto c = std::make_unique<T> (std::forward<Args> (args)...);
        auto* raw = c.get();
        panel.addAndMakeVisible (*raw);
        owned.push_back (std::move (c));
        return raw;
    }

    std::map<juce::String, juce::Component*> ctl;   // by parameter id

    juce::ComboBox arpModeBox, arpDivBox, arpPatternBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> arpModeAtt, arpDivAtt, arpPatternAtt;
    std::unique_ptr<ui::PatternDisplay> patternDisplay;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Juniper6AudioProcessorEditor)
};
