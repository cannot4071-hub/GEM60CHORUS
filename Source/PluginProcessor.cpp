#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout BBD60Processor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "modeI", 1 },  "Chorus I",  true));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "modeII", 1 }, "Chorus II", false));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "mix", 1 },   "Mix",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "noise", 1 }, "Hiss",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "drive", 1 }, "Drive",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.25f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "out", 1 },   "Output",
                 juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));
    return { p.begin(), p.end() };
}

BBD60Processor::BBD60Processor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    pI     = apvts.getRawParameterValue ("modeI");
    pII    = apvts.getRawParameterValue ("modeII");
    pMix   = apvts.getRawParameterValue ("mix");
    pNoise = apvts.getRawParameterValue ("noise");
    pDrive = apvts.getRawParameterValue ("drive");
    pOut   = apvts.getRawParameterValue ("out");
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
    p.modeI    = pI->load()  > 0.5f;
    p.modeII   = pII->load() > 0.5f;
    p.mix      = pMix->load();
    p.noise    = pNoise->load();
    p.drive    = pDrive->load();
    p.outputDb = pOut->load();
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
