#pragma once
#include <JuceHeader.h>
#include "Widener.h"

class LeccProcessor : public juce::AudioProcessor
{
public:
    LeccProcessor()
        : AudioProcessor (BusesProperties().withInput ("In", juce::AudioChannelSet::stereo())
                                           .withOutput ("Out", juce::AudioChannelSet::stereo())),
          apvts (*this, nullptr, "STATE", layout()) {}

    static juce::AudioProcessorValueTreeState::ParameterLayout layout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout p;
        p.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "width", 1 }, "Ancho",
               juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 50.0f));
        p.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false));
        return p;
    }
    void prepareToPlay (double sr, int) override { engine.prepare (sr); }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& b) const override
    {
        const auto in = b.getMainInputChannelSet();
        return b.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
            && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
    }
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;
        if (b.getNumChannels() < 2) return;
        if (getTotalNumInputChannels() == 1) b.copyFrom (1, 0, b, 0, 0, b.getNumSamples());
        engine.width = apvts.getRawParameterValue ("width")->load() / 100.0f;
        engine.bypass = apvts.getRawParameterValue ("bypass")->load() > 0.5f;
        engine.process (b.getWritePointer (0), b.getWritePointer (1), b.getNumSamples());
        correlation = engine.correlation;
    }
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter ("bypass"); }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "LECC"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& d) override
    {
        if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, d);
    }
    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size)) apvts.replaceState (juce::ValueTree::fromXml (*xml));
    }

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> correlation { 1.0f };

private:
    Widener engine;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LeccProcessor)
};

class LeccEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LeccEditor (LeccProcessor& processor) : AudioProcessorEditor (processor), proc (processor)
    {
        fader.setSliderStyle (juce::Slider::LinearVertical);
        fader.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        fader.setPopupDisplayEnabled (true, false, this);
        fader.setColour (juce::Slider::trackColourId, accent);
        fader.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff2a2d35));
        fader.setColour (juce::Slider::thumbColourId, juce::Colours::white);
        addAndMakeVisible (fader);
        widthLink = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "width", fader);
        fader.textFromValueFunction = [] (double v) { return juce::String ((int) v) + " %"; };

        button.setClickingTogglesState (true);
        button.setColour (juce::TextButton::buttonColourId, accent);
        button.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff2a2d35));
        button.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff0f1115));
        button.setColour (juce::TextButton::textColourOnId, juce::Colours::grey);
        addAndMakeVisible (button);
        bypassLink = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "bypass", button);
        setSize (240, 360);
        startTimerHz (30);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff0f1115));
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
        g.drawText ("L E C C", 14, 10, 90, 18, juce::Justification::centredLeft);

        const juce::Rectangle<float> m (24.0f, 328.0f, 192.0f, 5.0f);
        g.setColour (juce::Colour (0xff2a2d35));
        g.fillRoundedRectangle (m, 2.5f);
        g.setColour (shown < 0 ? juce::Colours::red : accent);
        const float x = m.getX() + (shown + 1.0f) * 0.5f * m.getWidth();
        g.fillEllipse (x - 5.0f, m.getCentreY() - 5.0f, 10.0f, 10.0f);
        g.setColour (juce::Colours::grey);
        g.setFont (juce::FontOptions (10.0f));
        g.drawText ("-1", 14, 340, 20, 12, juce::Justification::centred);
        g.drawText ("0", 110, 340, 20, 12, juce::Justification::centred);
        g.drawText ("+1", 206, 340, 20, 12, juce::Justification::centred);
    }
    void resized() override
    {
        fader.setBounds (90, 40, 60, 210);
        button.setBounds (24, 264, 192, 48);
    }

private:
    void timerCallback() override
    {
        shown += 0.3f * (proc.correlation.load() - shown);
        repaint (0, 318, getWidth(), 40);
    }
    LeccProcessor& proc;
    const juce::Colour accent { 0xff35e0c2 };
    juce::Slider fader;
    juce::TextButton button { "BYPASS" };
    float shown = 1.0f;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> widthLink;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassLink;
};
