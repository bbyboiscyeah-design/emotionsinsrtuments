#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout EmotionsAudioProcessor::createLayout()
{
    using Range = juce::NormalisableRange<float>;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto addF = [&layout] (const char* id, const char* name, float lo, float hi, float def,
                           float step = 0.0f, float skew = 1.0f, const char* unit = "")
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, Range (lo, hi, step, skew), def,
            juce::AudioParameterFloatAttributes().withLabel (unit)));
    };

    auto addC = [&layout] (const char* id, const char* name, juce::StringArray choices, int def)
    {
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { id, 1 }, name, choices, def));
    };

    juce::StringArray presetNames;
    for (auto& p : Emotions::getPresets())
        presetNames.add (p.name);

    const juce::StringArray waves { "Sine", "Saw", "Square", "Triangle" };

    addC ("instrument", "Instrument", presetNames, 0);

    // Oscillators
    addC ("osc1Wave",   "Osc 1 Wave",   waves, 1);
    addC ("osc2Wave",   "Osc 2 Wave",   waves, 1);
    addF ("osc1Level",  "Osc 1 Level",  0.0f, 1.0f, 0.8f);
    addF ("osc2Level",  "Osc 2 Level",  0.0f, 1.0f, 0.0f);
    addF ("osc2Semi",   "Osc 2 Semi",   -24.0f, 24.0f, 0.0f, 1.0f, 1.0f, " st");
    addF ("osc2Detune", "Osc 2 Detune", -100.0f, 100.0f, 0.0f, 0.1f, 1.0f, " ct");
    addF ("subLevel",   "Sub Level",    0.0f, 1.0f, 0.0f);
    addF ("subOct",     "Sub Octave",   -2.0f, 0.0f, -1.0f, 1.0f);
    addF ("noiseLevel", "Noise",        0.0f, 1.0f, 0.0f);

    // Filter
    addF ("cutoff", "Cutoff",     20.0f, 20000.0f, 12000.0f, 0.0f, 0.3f, " Hz");
    addF ("res",    "Resonance",  0.0f, 1.0f, 0.2f);
    addF ("fltEnv", "Filter Env", -6.0f, 6.0f, 0.0f, 0.01f, 1.0f, " oct");
    addF ("fltA",   "Flt Attack", 0.001f, 5.0f, 0.001f, 0.0f, 0.3f, " s");
    addF ("fltD",   "Flt Decay",  0.001f, 5.0f, 0.3f,   0.0f, 0.3f, " s");
    addF ("fltS",   "Flt Sustain", 0.0f, 1.0f, 0.5f);

    // Amp
    addF ("ampA", "Attack",  0.001f, 5.0f, 0.005f, 0.0f, 0.3f, " s");
    addF ("ampD", "Decay",   0.001f, 5.0f, 0.3f,   0.0f, 0.3f, " s");
    addF ("ampS", "Sustain", 0.0f, 1.0f, 0.8f);
    addF ("ampR", "Release", 0.005f, 8.0f, 0.2f,   0.0f, 0.3f, " s");

    // Pitch / mod
    addF ("pitchEnv",   "Pitch Env",   -48.0f, 48.0f, 0.0f, 0.1f, 1.0f, " st");
    addF ("pitchDecay", "Pitch Decay", 0.005f, 2.0f, 0.1f, 0.0f, 0.4f, " s");
    addF ("glide",      "Glide",       0.0f, 1.0f, 0.0f, 0.0f, 0.4f, " s");
    addF ("vibRate",    "Vib Rate",    0.1f, 12.0f, 5.0f, 0.0f, 1.0f, " Hz");
    addF ("vibDepth",   "Vib Depth",   0.0f, 100.0f, 0.0f, 0.1f, 1.0f, " ct");

    // Grit
    addF ("drive", "Drive", 0.0f, 1.0f, 0.0f);
    addF ("crush", "Warp (Crush)", 0.0f, 1.0f, 0.0f);

    // FX
    addF ("delayMix",   "Delay Mix",      0.0f, 1.0f, 0.0f);
    addF ("delayTime",  "Delay Time",     0.02f, 1.5f, 0.375f, 0.0f, 0.5f, " s");
    addF ("delayFb",    "Delay Feedback", 0.0f, 0.95f, 0.35f);
    addF ("reverbMix",  "Reverb Mix",     0.0f, 1.0f, 0.15f);
    addF ("reverbSize", "Reverb Size",    0.0f, 1.0f, 0.5f);

    // Master
    addF ("master", "Master", 0.0f, 1.5f, 0.7f);

    return layout;
}

//==============================================================================
EmotionsAudioProcessor::EmotionsAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    synthParams.bind (apvts);

    synth.addSound (new Emotions::EmotionSound());
    for (int i = 0; i < 12; ++i)
        synth.addVoice (new Emotions::EmotionVoice (synthParams));

    synth.setNoteStealingEnabled (true);

    // Fresh instance: make the knobs match the selected instrument.
    // (A saved session overrides this via setStateInformation.)
    loadInstrument (0);
}

//==============================================================================
void EmotionsAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    synth.setCurrentPlaybackSampleRate (sampleRate);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    delay.setMaximumDelayInSamples ((int) (sampleRate * 1.6) + 8);
    delay.prepare (spec);
    delay.reset();
    delayDamp[0] = delayDamp[1] = 0.0f;

    delayTimeSmoothed.reset (sampleRate, 0.08);
    delayTimeSmoothed.setCurrentAndTargetValue (apvts.getRawParameterValue ("delayTime")->load() * (float) sampleRate);

    reverb.setSampleRate (sampleRate);
    reverb.reset();
}

bool EmotionsAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

//==============================================================================
void EmotionsAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int n = buffer.getNumSamples();
    buffer.clear();

    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    synth.renderNextBlock (buffer, midi, 0, n);

    if (buffer.getNumChannels() < 2)
        return;

    // ---- delay -----------------------------------------------------------
    const float dMix  = apvts.getRawParameterValue ("delayMix")->load();
    const float dFb   = apvts.getRawParameterValue ("delayFb")->load();
    const float dTime = apvts.getRawParameterValue ("delayTime")->load();
    delayTimeSmoothed.setTargetValue (dTime * (float) currentSampleRate);

    for (int i = 0; i < n; ++i)
    {
        const float delaySamples = delayTimeSmoothed.getNextValue();

        for (int ch = 0; ch < 2; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            const float in  = data[i];
            const float wet = delay.popSample (ch, delaySamples);

            delayDamp[ch] += 0.45f * (wet - delayDamp[ch]); // darker repeats
            delay.pushSample (ch, in + delayDamp[ch] * dFb);

            data[i] = in + wet * dMix;
        }
    }

    // ---- reverb ----------------------------------------------------------
    const float rMix = apvts.getRawParameterValue ("reverbMix")->load();

    juce::Reverb::Parameters rp;
    rp.roomSize   = apvts.getRawParameterValue ("reverbSize")->load();
    rp.damping    = 0.55f;
    rp.wetLevel   = rMix * 0.45f;
    rp.dryLevel   = 0.5f;
    rp.width      = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
    reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), n);

    // ---- master + soft clip ----------------------------------------------
    const float master = apvts.getRawParameterValue ("master")->load();

    for (int ch = 0; ch < 2; ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        for (int i = 0; i < n; ++i)
            data[i] = std::tanh (data[i] * master);
    }
}

//==============================================================================
void EmotionsAudioProcessor::loadInstrument (int index)
{
    const auto& presets = Emotions::getPresets();

    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
        return;

    // 1) back to defaults (keeps instrument selection + master volume untouched)
    for (auto* param : getParameters())
    {
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
        {
            if (rp->paramID == "instrument" || rp->paramID == "master")
                continue;

            rp->beginChangeGesture();
            rp->setValueNotifyingHost (rp->getDefaultValue());
            rp->endChangeGesture();
        }
    }

    // 2) apply this instrument's overrides
    for (auto& [id, value] : presets[(size_t) index].values)
    {
        if (auto* rp = apvts.getParameter (id))
        {
            rp->beginChangeGesture();
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
            rp->endChangeGesture();
        }
    }
}

//==============================================================================
juce::AudioProcessorEditor* EmotionsAudioProcessor::createEditor()
{
    return new EmotionsAudioProcessorEditor (*this);
}

void EmotionsAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void EmotionsAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EmotionsAudioProcessor();
}
