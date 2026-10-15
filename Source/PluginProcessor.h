#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Params.h"
#include "dsp/SynthEngine.h"
#include "arp/Arpeggiator.h"

class Juniper6AudioProcessor : public juce::AudioProcessor
{
public:
    Juniper6AudioProcessor();
    ~Juniper6AudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    // Factory presets are exposed as programs so they show up in Logic's preset menu.
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    const Arpeggiator& getArp() const { return arp; }

    // Lets the editor follow program changes made by the host.
    std::function<void()> onProgramChanged;

private:
    void readParams (SynthParams& sp, ArpSettings& as) const;
    std::atomic<float>* raw (const char* id) const;

    SynthEngine engine;
    Arpeggiator arp;
    juce::MidiBuffer arpOut;
    int currentProgram = 0;
    std::shared_ptr<int> aliveToken = std::make_shared<int> (0);

    // cached parameter pointers
    struct P
    {
        std::atomic<float> *arpOn, *arpMode, *arpRange, *arpSync, *arpDiv, *arpRate, *arpGate, *arpSwing,
                           *arpLatch, *arpPattern, *arpVel, *arpAccent,
                           *lfoRate, *lfoDelay, *dcoRange, *dcoLfo, *dcoPwm, *dcoPwmMode, *dcoPulse, *dcoSaw,
                           *dcoSub, *dcoNoise, *hpf, *vcfFreq, *vcfRes, *vcfEnvPol, *vcfEnv, *vcfLfo, *vcfKybd,
                           *vcaMode, *vcaLevel, *envA, *envD, *envS, *envR, *chorus,
                           *bendDco, *bendVcf, *modLfo, *velSens, *voices, *tune, *drift, *master;
    } p {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Juniper6AudioProcessor)
};
