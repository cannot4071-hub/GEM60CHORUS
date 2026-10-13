#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout BBD60Processor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "on", 1 }, "Chorus On", true));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "type", 1 }, "Type",
                 juce::StringArray { "I", "II", "I+II" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "mix", 1 },   "Mix",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "noise", 1 }, "Noise Level",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "out", 1 },   "Output Level",
                 juce::NormalisableRange<float> (-24.0f, 6.0f, 0.1f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "mono", 1 }, "Mono", false));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "level", 1 }, "Level Section", false));
    // Speed: 0.5x .. 2.0x in exact 0.1 steps, default 1.0x
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "speed", 1 }, "Speed",
                 juce::NormalisableRange<float> (0.5f, 2.0f, 0.1f), 1.0f));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "speedOn", 1 }, "Speed On", true));
    return { p.begin(), p.end() };
}

BBD60Processor::BBD60Processor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    pOn      = apvts.getRawParameterValue ("on");
    pType    = apvts.getRawParameterValue ("type");
    pMix     = apvts.getRawParameterValue ("mix");
    pNoise   = apvts.getRawParameterValue ("noise");
    pOut     = apvts.getRawParameterValue ("out");
    pMono    = apvts.getRawParameterValue ("mono");
    pSpeed   = apvts.getRawParameterValue ("speed");
    pSpeedOn = apvts.getRawParameterValue ("speedOn");
}

void BBD60Processor::prepareToPlay (double sr, int)
{
    engine.prepare (sr);
}

bool BBD60Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    const auto in = l.getMainInputChannelSet();
    return in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono();
}

void BBD60Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();

    if (getTotalNumInputChannels() == 1 && buffer.getNumChannels() > 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, n);

    bbd60::Params p;
    p.on       = pOn->load() > 0.5f;
    p.type     = (int) std::lround (pType->load());
    p.mix      = pMix->load();
    p.noise    = pNoise->load();
    p.outputDb = pOut->load();
    p.mono     = pMono->load() > 0.5f;
    p.speed    = pSpeed->load();
    p.speedOn  = pSpeedOn->load() > 0.5f;
    engine.setParams (p);

    engine.process (buffer.getWritePointer (0), buffer.getWritePointer (1), n);
}

juce::AudioProcessorEditor* BBD60Processor::createEditor() { return new BBD60Editor (*this); }

void BBD60Processor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void BBD60Processor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BBD60Processor(); }
