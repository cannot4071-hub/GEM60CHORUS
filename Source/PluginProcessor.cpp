#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout BBD60Processor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "on", 1 }, "Chorus On", true));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "type", 1 }, "Type",
                 juce::StringArray { "I", "II", "I+II" }, 0));
    // Mix and Noise are whole numbers 0..100 (shown as "59", not 0.5959...)
    const auto pctAttrs = juce::AudioParameterFloatAttributes()
        .withLabel ("%")
        .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)); })
        .withValueFromStringFunction   ([] (const juce::String& t) { return t.getFloatValue(); });
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "mix", 1 },   "Mix",
                 juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 50.0f, pctAttrs));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "noise", 1 }, "Noise Level",
                 juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 0.0f, pctAttrs));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "out", 1 },   "Output Level",
                 juce::NormalisableRange<float> (-24.0f, 6.0f, 0.1f), kOutputDefaultDb));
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
    p.mix      = pMix->load()   * 0.01f;     // 0..100 -> 0..1 for the engine
    p.noise    = pNoise->load() * 0.01f;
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
    auto state = apvts.copyState();
    state.setProperty ("pctScale", 1, nullptr);      // marks Mix/Noise as 0..100 (older saves were 0..1)
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void BBD60Processor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            if (! vt.hasProperty ("pctScale"))       // preset/project saved when Mix and Noise were 0..1
            {
                for (auto child : vt)
                {
                    const auto id = child.getProperty ("id").toString();
                    if (child.hasType ("PARAM") && (id == "mix" || id == "noise"))
                        child.setProperty ("value", (float) child.getProperty ("value") * 100.0f, nullptr);
                }
                vt.setProperty ("pctScale", 1, nullptr);
            }
            apvts.replaceState (vt);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BBD60Processor(); }
