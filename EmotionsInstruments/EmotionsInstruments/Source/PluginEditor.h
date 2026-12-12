#pragma once

#include "PluginProcessor.h"

//==============================================================================
class EmotionsLookAndFeel : public juce::LookAndFeel_V4
{
public:
    static inline const juce::Colour accent { 0xffe11d48 };
    static inline const juce::Colour panel  { 0xff15151d };
    static inline const juce::Colour bg     { 0xff0b0b10 };

    EmotionsLookAndFeel()
    {
        setColour (juce::Slider::rotarySliderFillColourId,    accent);
        setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff2a2a36));
        setColour (juce::Slider::thumbColourId,               juce::Colours::white);
        setColour (juce::Slider::textBoxTextColourId,         juce::Colour (0xffd4d4dc));
        setColour (juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
        setColour (juce::Label::textColourId,                 juce::Colour (0xff9a9aaa));
        setColour (juce::ComboBox::backgroundColourId,        juce::Colour (0xff1d1d28));
        setColour (juce::ComboBox::outlineColourId,           juce::Colour (0xff34344a));
        setColour (juce::ComboBox::textColourId,              juce::Colours::white);
        setColour (juce::ComboBox::arrowColourId,             accent);
        setColour (juce::PopupMenu::backgroundColourId,       juce::Colour (0xff1d1d28));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, accent);
    }
};

//==============================================================================
struct Knob : public juce::Component
{
    Knob (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramID, const juce::String& text)
        : slider (juce::Slider::RotaryVerticalDrag, juce::Slider::TextBoxBelow)
    {
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (juce::FontOptions (11.5f));
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
        slider.setDoubleClickReturnValue (true, apvts.getParameter (paramID)->convertFrom0to1 (
                                                    apvts.getParameter (paramID)->getDefaultValue()));
        addAndMakeVisible (label);
        addAndMakeVisible (slider);
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramID, slider);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (16));
        slider.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth(), 92), r.getHeight()));
    }

    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

//==============================================================================
class EmotionsAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit EmotionsAudioProcessorEditor (EmotionsAudioProcessor&);
    ~EmotionsAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Section
    {
        juce::String title;
        std::vector<Knob*> knobs;
        juce::Rectangle<int> bounds;
    };

    Knob* addKnob (Section& s, const juce::String& id, const juce::String& text);

    EmotionsAudioProcessor& audioProcessor;
    EmotionsLookAndFeel laf;

    juce::ComboBox instrumentBox, osc1WaveBox, osc2WaveBox;
    using ComboAttach = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<ComboAttach> instrumentAttach, osc1WaveAttach, osc2WaveAttach;

    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<Section> sections; // 0 OSC, 1 FILTER, 2 AMP, 3 PITCH, 4 GRIT, 5 MASTER, 6 FX

    juce::MidiKeyboardComponent keyboard;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EmotionsAudioProcessorEditor)
};
