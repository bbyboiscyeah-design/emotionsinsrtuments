#include "PluginEditor.h"
#include "Presets.h"

//==============================================================================
EmotionsAudioProcessorEditor::EmotionsAudioProcessorEditor (EmotionsAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&laf);

    // ---- instrument selector -------------------------------------------------
    juce::StringArray names;
    for (auto& preset : Emotions::getPresets())
        names.add (preset.name);

    instrumentBox.addItemList (names, 1);
    instrumentBox.setJustificationType (juce::Justification::centred);
    instrumentAttach = std::make_unique<ComboAttach> (p.apvts, "instrument", instrumentBox);
    instrumentBox.onChange = [this] { audioProcessor.loadInstrument (instrumentBox.getSelectedItemIndex()); };
    addAndMakeVisible (instrumentBox);

    // ---- waveform selectors (item text is cosmetic; index maps to the parameter) ---
    osc1WaveBox.addItemList ({ "Osc 1: Sine", "Osc 1: Saw", "Osc 1: Square", "Osc 1: Tri" }, 1);
    osc2WaveBox.addItemList ({ "Osc 2: Sine", "Osc 2: Saw", "Osc 2: Square", "Osc 2: Tri" }, 1);
    osc1WaveAttach = std::make_unique<ComboAttach> (p.apvts, "osc1Wave", osc1WaveBox);
    osc2WaveAttach = std::make_unique<ComboAttach> (p.apvts, "osc2Wave", osc2WaveBox);
    addAndMakeVisible (osc1WaveBox);
    addAndMakeVisible (osc2WaveBox);

    // ---- sections + knobs ---------------------------------------------------------
    sections.reserve (8); // references below must stay valid
    sections.push_back ({ "OSCILLATORS",    {}, {} });  // 0
    sections.push_back ({ "FILTER",         {}, {} });  // 1
    sections.push_back ({ "AMP",            {}, {} });  // 2
    sections.push_back ({ "PITCH & MOTION", {}, {} });  // 3
    sections.push_back ({ "GRIT",           {}, {} });  // 4
    sections.push_back ({ "OUT",            {}, {} });  // 5
    sections.push_back ({ "FX",             {}, {} });  // 6

    auto& osc = sections[0];
    addKnob (osc, "osc1Level",  "Osc 1");
    addKnob (osc, "osc2Level",  "Osc 2");
    addKnob (osc, "osc2Semi",   "Osc 2 Semi");
    addKnob (osc, "osc2Detune", "Detune");
    addKnob (osc, "subLevel",   "Sub");
    addKnob (osc, "subOct",     "Sub Oct");
    addKnob (osc, "noiseLevel", "Noise");

    auto& flt = sections[1];
    addKnob (flt, "cutoff", "Cutoff");
    addKnob (flt, "res",    "Reso");
    addKnob (flt, "fltEnv", "Env Amt");
    addKnob (flt, "fltA",   "Attack");
    addKnob (flt, "fltD",   "Decay");
    addKnob (flt, "fltS",   "Sustain");

    auto& amp = sections[2];
    addKnob (amp, "ampA", "Attack");
    addKnob (amp, "ampD", "Decay");
    addKnob (amp, "ampS", "Sustain");
    addKnob (amp, "ampR", "Release");

    auto& pit = sections[3];
    addKnob (pit, "pitchEnv",   "Pitch Env");
    addKnob (pit, "pitchDecay", "P. Decay");
    addKnob (pit, "glide",      "Glide");
    addKnob (pit, "vibRate",    "Vib Rate");
    addKnob (pit, "vibDepth",   "Vib Depth");

    auto& grit = sections[4];
    addKnob (grit, "drive", "Drive");
    addKnob (grit, "crush", "Warp");

    addKnob (sections[5], "master", "Master");

    auto& fx = sections[6];
    addKnob (fx, "delayMix",   "Delay");
    addKnob (fx, "delayTime",  "Time");
    addKnob (fx, "delayFb",    "Feedback");
    addKnob (fx, "reverbMix",  "Reverb");
    addKnob (fx, "reverbSize", "Size");

    // ---- keyboard (handy in the standalone app / for quick auditioning) -------
    keyboard.setAvailableRange (24, 96);
    keyboard.setWantsKeyboardFocus (false);
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, EmotionsLookAndFeel::accent);
    addAndMakeVisible (keyboard);

    setSize (1000, 640);
}

EmotionsAudioProcessorEditor::~EmotionsAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

Knob* EmotionsAudioProcessorEditor::addKnob (Section& s, const juce::String& id, const juce::String& text)
{
    knobs.push_back (std::make_unique<Knob> (audioProcessor.apvts, id, text));
    addAndMakeVisible (*knobs.back());
    s.knobs.push_back (knobs.back().get());
    return knobs.back().get();
}

//==============================================================================
void EmotionsAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (EmotionsLookAndFeel::bg);

    // header
    g.setColour (EmotionsLookAndFeel::accent);
    g.setFont (juce::FontOptions (32.0f, juce::Font::bold));
    g.drawText ("EMOTIONS", 18, 8, 260, 40, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff6e6e80));
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("INSTRUMENTS  -  unofficial fan project, 100% original synthesis",
                18, 42, 460, 14, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff9a9aaa));
    g.setFont (juce::FontOptions (11.5f));
    g.drawText ("INSTRUMENT", instrumentBox.getX() - 90, instrumentBox.getY(), 80, instrumentBox.getHeight(),
                juce::Justification::centredRight);

    // panels
    for (auto& s : sections)
    {
        auto b = s.bounds.toFloat();
        g.setColour (EmotionsLookAndFeel::panel);
        g.fillRoundedRectangle (b, 8.0f);
        g.setColour (juce::Colour (0xff24242f));
        g.drawRoundedRectangle (b.reduced (0.5f), 8.0f, 1.0f);

        g.setColour (EmotionsLookAndFeel::accent.withAlpha (0.9f));
        g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        g.drawText (s.title, s.bounds.reduced (12, 8).removeFromTop (14), juce::Justification::centredLeft);
    }
}

void EmotionsAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (14);

    // header: instrument selector on the right
    auto header = area.removeFromTop (56);
    instrumentBox.setBounds (header.removeFromRight (240).withSizeKeepingCentre (240, 30));

    // keyboard at the bottom
    keyboard.setBounds (area.removeFromBottom (72));
    area.removeFromBottom (8);

    // three rows of sections, row 1 a little taller (it holds the waveform selectors)
    const std::vector<std::vector<int>> rows { { 0, 1 }, { 2, 3, 4, 5 }, { 6 } };
    const float weights[] = { 1.2f, 1.0f, 1.0f };
    const float totalWeight = 3.2f;
    const int gap = 8;

    for (size_t r = 0; r < rows.size(); ++r)
    {
        const int rowH = (int) ((float) (area.getHeight() - gap * 2) * weights[r] / totalWeight);
        auto rowArea = area.removeFromTop (rowH);
        area.removeFromTop (gap);

        int totalKnobs = 0;
        for (int idx : rows[r])
            totalKnobs += (int) sections[(size_t) idx].knobs.size();

        const int usable = rowArea.getWidth() - gap * ((int) rows[r].size() - 1);

        for (int idx : rows[r])
        {
            auto& s = sections[(size_t) idx];
            const int w = usable * (int) s.knobs.size() / totalKnobs;
            s.bounds = rowArea.removeFromLeft (w);
            rowArea.removeFromLeft (gap);

            auto body = s.bounds.reduced (8, 8);
            body.removeFromTop (18); // title

            if (idx == 0)
            {
                auto combos = body.removeFromTop (26);
                osc1WaveBox.setBounds (combos.removeFromLeft (combos.getWidth() / 2).reduced (2, 0));
                osc2WaveBox.setBounds (combos.reduced (2, 0));
                body.removeFromTop (4);
            }

            const int kw = body.getWidth() / juce::jmax (1, (int) s.knobs.size());
            for (auto* k : s.knobs)
                k->setBounds (body.removeFromLeft (kw));
        }
    }
}
