#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "presets/FactoryPresets.h"

Juniper6AudioProcessor::Juniper6AudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Juniper6", createParameterLayout())
{
    p.arpOn = raw (PID::arpOn);         p.arpMode = raw (PID::arpMode);     p.arpRange = raw (PID::arpRange);
    p.arpSync = raw (PID::arpSync);     p.arpDiv = raw (PID::arpDiv);       p.arpRate = raw (PID::arpRate);
    p.arpGate = raw (PID::arpGate);     p.arpSwing = raw (PID::arpSwing);   p.arpLatch = raw (PID::arpLatch);
    p.arpPattern = raw (PID::arpPattern); p.arpVel = raw (PID::arpVel);    p.arpAccent = raw (PID::arpAccent);
    p.lfoRate = raw (PID::lfoRate);     p.lfoDelay = raw (PID::lfoDelay);
    p.dcoRange = raw (PID::dcoRange);   p.dcoLfo = raw (PID::dcoLfo);       p.dcoPwm = raw (PID::dcoPwm);
    p.dcoPwmMode = raw (PID::dcoPwmMode); p.dcoPulse = raw (PID::dcoPulse); p.dcoSaw = raw (PID::dcoSaw);
    p.dcoSub = raw (PID::dcoSub);       p.dcoNoise = raw (PID::dcoNoise);
    p.hpf = raw (PID::hpf);             p.vcfFreq = raw (PID::vcfFreq);     p.vcfRes = raw (PID::vcfRes);
    p.vcfEnvPol = raw (PID::vcfEnvPol); p.vcfEnv = raw (PID::vcfEnv);       p.vcfLfo = raw (PID::vcfLfo);
    p.vcfKybd = raw (PID::vcfKybd);
    p.vcaMode = raw (PID::vcaMode);     p.vcaLevel = raw (PID::vcaLevel);
    p.envA = raw (PID::envA);           p.envD = raw (PID::envD);           p.envS = raw (PID::envS);
    p.envR = raw (PID::envR);           p.chorus = raw (PID::chorus);
    p.bendDco = raw (PID::bendDco);     p.bendVcf = raw (PID::bendVcf);     p.modLfo = raw (PID::modLfo);
    p.velSens = raw (PID::velSens);     p.voices = raw (PID::voices);       p.tune = raw (PID::tune);
    p.drift = raw (PID::drift);         p.master = raw (PID::master);

    // Start on the first factory preset rather than the bare parameter defaults.
    FactoryPresets::apply (apvts, 0);
}

std::atomic<float>* Juniper6AudioProcessor::raw (const char* id) const
{
    auto* v = apvts.getRawParameterValue (id);
    jassert (v != nullptr);
    return v;
}

bool Juniper6AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return layouts.getMainInputChannelSet().isDisabled();
}

void Juniper6AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    SynthParams sp; ArpSettings as;
    readParams (sp, as);
    engine.setParams (sp);
    engine.prepare (sampleRate, samplesPerBlock);
    arp.prepare (sampleRate);
    arpOut.ensureSize (8192);
}

void Juniper6AudioProcessor::readParams (SynthParams& sp, ArpSettings& as) const
{
    auto f = [] (std::atomic<float>* a) { return a->load (std::memory_order_relaxed); };
    auto i = [&] (std::atomic<float>* a) { return (int) std::lround (f (a)); };
    auto b = [&] (std::atomic<float>* a) { return f (a) > 0.5f; };

    as.on = b (p.arpOn);            as.mode = i (p.arpMode);       as.octaves = i (p.arpRange);
    as.sync = b (p.arpSync);        as.division = i (p.arpDiv);    as.freeRate = f (p.arpRate);
    as.gate = f (p.arpGate);        as.swing = f (p.arpSwing);     as.latch = b (p.arpLatch);
    as.pattern = i (p.arpPattern);  as.fixedVelocity = i (p.arpVel); as.accent = f (p.arpAccent);

    sp.lfoRate = f (p.lfoRate);     sp.lfoDelay = f (p.lfoDelay);
    sp.dcoRange = i (p.dcoRange);   sp.dcoLfo = f (p.dcoLfo);      sp.dcoPwm = f (p.dcoPwm);
    sp.pwmMode = i (p.dcoPwmMode);  sp.pulseOn = b (p.dcoPulse);   sp.sawOn = b (p.dcoSaw);
    sp.subLevel = f (p.dcoSub);     sp.noiseLevel = f (p.dcoNoise);
    sp.hpf = f (p.hpf);             sp.vcfFreq = f (p.vcfFreq);    sp.vcfRes = f (p.vcfRes);
    sp.envInvert = i (p.vcfEnvPol) == 1;
    sp.vcfEnv = f (p.vcfEnv);       sp.vcfLfo = f (p.vcfLfo);      sp.vcfKybd = f (p.vcfKybd);
    sp.vcaMode = i (p.vcaMode);     sp.vcaLevel = f (p.vcaLevel);
    sp.envA = f (p.envA);           sp.envD = f (p.envD);          sp.envS = f (p.envS);   sp.envR = f (p.envR);
    sp.chorusMode = i (p.chorus);
    sp.bendDcoSemis = i (p.bendDco); sp.bendVcf = f (p.bendVcf);   sp.modLfo = f (p.modLfo);
    sp.velSens = f (p.velSens);     sp.numVoices = i (p.voices);   sp.tuneCents = f (p.tune);
    sp.drift = f (p.drift);         sp.masterDb = f (p.master);
}

void Juniper6AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    SynthParams sp; ArpSettings as;
    readParams (sp, as);

    ArpClock clock;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm()) clock.bpm = *bpm;
            if (auto ppq = pos->getPpqPosition())
            {
                clock.ppqAtBlockStart = *ppq;
                clock.hostPlaying = pos->getIsPlaying();
            }
        }
    }

    arp.process (midi, arpOut, buffer.getNumSamples(), as, clock);
    engine.setParams (sp);
    engine.process (buffer, arpOut);
    midi.clear();
}

juce::AudioProcessorEditor* Juniper6AudioProcessor::createEditor()
{
    return new Juniper6AudioProcessorEditor (*this);
}

int Juniper6AudioProcessor::getNumPrograms()
{
    return FactoryPresets::count();
}

void Juniper6AudioProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= FactoryPresets::count()) return;
    currentProgram = index;
    FactoryPresets::apply (apvts, index);
    if (onProgramChanged)
        juce::MessageManager::callAsync ([alive = std::weak_ptr<int> (aliveToken), this]
        {
            if (! alive.expired() && onProgramChanged) onProgramChanged();
        });
}

const juce::String Juniper6AudioProcessor::getProgramName (int index)
{
    return FactoryPresets::name (index);
}

void Juniper6AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void Juniper6AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = juce::jlimit (0, juce::jmax (0, FactoryPresets::count() - 1), (int) tree.getProperty ("program", 0));
            apvts.replaceState (tree);
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Juniper6AudioProcessor();
}
