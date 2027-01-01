#pragma once

#include <JuceHeader.h>
#include <array>
#include "PluginProcessor.h"

class PKXEQ2AudioProcessorEditor : public juce::AudioProcessorEditor,
                                   private juce::Timer
{
public:
    explicit PKXEQ2AudioProcessorEditor(PKXEQ2AudioProcessor&);
    ~PKXEQ2AudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    struct BandControls
    {
        juce::Slider freqSlider;
        juce::Slider qSlider;
        juce::Slider gainSlider;

        juce::Label titleLabel;
        juce::Label freqLabel;
        juce::Label qLabel;
        juce::Label gainLabel;

        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> freqAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> qAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;
    };

    struct BandKnobLookAndFeel : public juce::LookAndFeel_V4
    {
        juce::Colour accentColour;
        explicit BandKnobLookAndFeel(juce::Colour c) : accentColour(c) {}

        void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                              float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                              juce::Slider& slider) override;
    };

    PKXEQ2AudioProcessor& audioProcessor;

    juce::Label headerTitleLabel;
    juce::Label headerSubLabel;

    juce::TextButton bypassButton { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    juce::TextButton prevPresetButton { "<" };
    juce::TextButton nextPresetButton { ">" };
    juce::Label presetLabel;
    int lastProgramIndex = -1;

    std::array<BandKnobLookAndFeel, PKXEQ2AudioProcessor::NUM_BANDS> bandLookAndFeels {
        BandKnobLookAndFeel(juce::Colour(0xff4caf50)), // LOW
        BandKnobLookAndFeel(juce::Colour(0xff00acc1)), // LOW-MID
        BandKnobLookAndFeel(juce::Colour(0xffe55353)), // MID
        BandKnobLookAndFeel(juce::Colour(0xfff57c00)), // HIGH-MID
        BandKnobLookAndFeel(juce::Colour(0xff8e44ad)), // PRESENCE
        BandKnobLookAndFeel(juce::Colour(0xffd0d3d4))  // HIGH
    };

    std::array<BandControls, PKXEQ2AudioProcessor::NUM_BANDS> bands;

    void configureRotarySlider(juce::Slider& slider, BandKnobLookAndFeel& laf);
    void refreshPresetLabel();
    void selectPreset(int delta);
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PKXEQ2AudioProcessorEditor)
};
