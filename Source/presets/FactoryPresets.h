#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace FactoryPresets
{
    struct Preset
    {
        juce::String name, category;
        std::vector<std::pair<juce::String, float>> values;   // real (un-normalised) parameter values
    };

    const std::vector<Preset>& all();
    int count();
    juce::String name (int index);

    // Resets every parameter to its default, then applies the preset's values.
    void apply (juce::AudioProcessorValueTreeState& apvts, int index);
}
