#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    constexpr std::array<const char*, 6> kBandPrefixes {
        "low", "low_mid", "mid", "high_mid", "presence", "high"
    };

    juce::String findParamId(juce::AudioProcessorValueTreeState& apvts,
                               const juce::String& prefix,
                               std::initializer_list<const char*> suffixes)
    {
        for (const char* suffix : suffixes)
        {
            const juce::String candidate = prefix + juce::String(suffix);
            if (apvts.getParameter(candidate) != nullptr)
                return candidate;
        }
        return {};
    }

    juce::String findBypassId(juce::AudioProcessorValueTreeState& apvts)
    {
        for (const char* id : { "bypass", "BYPASS", "Bypass" })
            if (apvts.getParameter(id) != nullptr)
                return id;
        return {};
    }
}

void PKXEQ2AudioProcessorEditor::BandKnobLookAndFeel::drawRotarySlider(
    juce::Graphics& g, int x, int y, int width, int height,
    float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider&)
{
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x),
                                               static_cast<float>(y),
                                               static_cast<float>(width),
                                               static_cast<float>(height)).reduced(4.0f);
    const auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    constexpr int numTicks = 11;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float tickAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle)
                                - juce::MathConstants<float>::halfPi;
        const float tickRadius = radius + 6.0f;
        const float tx = centre.x + std::cos(tickAngle) * tickRadius;
        const float ty = centre.y + std::sin(tickAngle) * tickRadius;

        g.setColour(juce::Colours::white.withAlpha(0.85f));
        g.fillEllipse(tx - 1.7f, ty - 1.7f, 3.4f, 3.4f);
    }

    g.setColour(accentColour);
    g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    g.setColour(juce::Colours::black.withAlpha(0.45f));
    g.drawEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.5f);

    juce::Path pointer;
    const float pointerLength = radius * 0.72f;
    pointer.addRectangle(-1.8f, -pointerLength, 3.6f, pointerLength);
    g.setColour(juce::Colours::black.withAlpha(0.75f));
    g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
}

PKXEQ2AudioProcessorEditor::PKXEQ2AudioProcessorEditor(PKXEQ2AudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    headerTitleLabel.setText("PKX-EQ2", juce::dontSendNotification);
    headerTitleLabel.setFont(juce::FontOptions(24.0f).withStyle("Bold"));
    headerTitleLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(headerTitleLabel);

    headerSubLabel.setText("version - beta 0.1", juce::dontSendNotification);
    headerSubLabel.setFont(juce::FontOptions(12.0f));
    headerSubLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible(headerSubLabel);

    bypassButton.setClickingTogglesState(true);
    addAndMakeVisible(bypassButton);

    const juce::String bypassId = findBypassId(audioProcessor.parameters);
    if (bypassId.isNotEmpty())
        bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            audioProcessor.parameters, bypassId, bypassButton);

    addAndMakeVisible(prevPresetButton);
    addAndMakeVisible(nextPresetButton);
    addAndMakeVisible(presetLabel);

    presetLabel.setJustificationType(juce::Justification::centred);
    presetLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    refreshPresetLabel();

    prevPresetButton.onClick = [this] { selectPreset(-1); };
    nextPresetButton.onClick = [this] { selectPreset(1); };

    const std::array<const char*, 6> titles {
        "LOW", "LOW-MID", "MID", "HIGH-MID", "PRESENCE", "HIGH"
    };

    for (size_t i = 0; i < static_cast<size_t>(PKXEQ2AudioProcessor::NUM_BANDS); ++i)
    {
        auto& b = bands[i];
        auto& laf = bandLookAndFeels[i];

        b.titleLabel.setText(titles[i], juce::dontSendNotification);
        b.titleLabel.setJustificationType(juce::Justification::centred);
        b.titleLabel.setColour(juce::Label::textColourId, juce::Colours::white);
        addAndMakeVisible(b.titleLabel);

        auto setupLabel = [this](juce::Label& lbl, const char* text)
        {
            lbl.setText(text, juce::dontSendNotification);
            lbl.setJustificationType(juce::Justification::centred);
            lbl.setColour(juce::Label::textColourId, juce::Colours::white);
            addAndMakeVisible(lbl);
        };

        setupLabel(b.freqLabel, ".Hz");
        setupLabel(b.qLabel, "Q");
        setupLabel(b.gainLabel, "Gain");

        configureRotarySlider(b.freqSlider, laf);
        configureRotarySlider(b.qSlider, laf);
        configureRotarySlider(b.gainSlider, laf);

        const juce::String prefix = kBandPrefixes[i];

        const juce::String freqId = findParamId(audioProcessor.parameters, prefix, { "_hz", "_freq", "Freq", "Hz" });
        if (freqId.isNotEmpty())
            b.freqAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                audioProcessor.parameters, freqId, b.freqSlider);

        const juce::String qId = findParamId(audioProcessor.parameters, prefix, { "_q", "Q" });
        if (qId.isNotEmpty())
            b.qAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                audioProcessor.parameters, qId, b.qSlider);

        const juce::String gainId = findParamId(audioProcessor.parameters, prefix, { "_gain", "Gain" });
        if (gainId.isNotEmpty())
            b.gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                audioProcessor.parameters, gainId, b.gainSlider);
    }

    setSize(520, 880);
    startTimerHz(15);
}

PKXEQ2AudioProcessorEditor::~PKXEQ2AudioProcessorEditor()
{
    stopTimer();
    for (auto& b : bands)
    {
        b.freqSlider.setLookAndFeel(nullptr);
        b.qSlider.setLookAndFeel(nullptr);
        b.gainSlider.setLookAndFeel(nullptr);
    }
}

void PKXEQ2AudioProcessorEditor::configureRotarySlider(juce::Slider& slider, BandKnobLookAndFeel& laf)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                                 juce::MathConstants<float>::pi * 2.75f, true);
    slider.setLookAndFeel(&laf);
    addAndMakeVisible(slider);
}

void PKXEQ2AudioProcessorEditor::refreshPresetLabel()
{
    const int idx = audioProcessor.getCurrentProgram();
    lastProgramIndex = idx;
    const auto name = audioProcessor.getProgramName(idx);
    presetLabel.setText(name.isNotEmpty() ? name : ("Preset " + juce::String(idx + 1)),
                        juce::dontSendNotification);
}

void PKXEQ2AudioProcessorEditor::selectPreset(int delta)
{
    const int count = juce::jmax(1, audioProcessor.getNumPrograms());
    const int next = (audioProcessor.getCurrentProgram() + delta + count) % count;
    audioProcessor.setCurrentProgram(next);
    refreshPresetLabel();
}

void PKXEQ2AudioProcessorEditor::timerCallback()
{
    if (audioProcessor.getCurrentProgram() != lastProgramIndex)
        refreshPresetLabel();
}

void PKXEQ2AudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff2b2e33));

    auto area = getLocalBounds().reduced(16);
    area.removeFromTop(104);

    const int colGap = 12;
    const int colW = (area.getWidth() - colGap * 2) / 3;

    g.setColour(juce::Colour(0xff141619).withAlpha(0.88f));
    for (int c = 0; c < 3; ++c)
    {
        const int x = area.getX() + c * (colW + colGap);
        g.fillRoundedRectangle(static_cast<float>(x),
                               static_cast<float>(area.getY()),
                               static_cast<float>(colW),
                               static_cast<float>(area.getHeight()),
                               14.0f);
    }
}

void PKXEQ2AudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(16);

    auto headerRow = area.removeFromTop(42);
    headerTitleLabel.setBounds(headerRow.removeFromLeft(160));
    headerSubLabel.setBounds(headerRow);

    auto topBar = area.removeFromTop(58);
    auto bypassArea = topBar.removeFromLeft(topBar.getWidth() / 3).reduced(6, 8);
    bypassButton.setBounds(bypassArea);

    auto presetArea = topBar.reduced(12, 8);
    prevPresetButton.setBounds(presetArea.removeFromLeft(36));
    nextPresetButton.setBounds(presetArea.removeFromRight(36));
    presetLabel.setBounds(presetArea);

    area.removeFromTop(10);

    const int colGap = 12;
    const int colW = (area.getWidth() - colGap * 2) / 3;

    const std::array<std::array<size_t, 2>, 3> columns {{
        { 0, 3 },
        { 2, 5 },
        { 1, 4 }
    }};

    auto layoutBand = [](BandControls& b, juce::Rectangle<int> box)
    {
        b.titleLabel.setBounds(box.removeFromTop(26));
        const int rowH = box.getHeight() / 3;

        auto placeKnobRow = [&](juce::Slider& s, juce::Label& lbl, juce::Rectangle<int> row)
        {
            lbl.setBounds(row.removeFromBottom(20));
            const int knobSize = juce::jmin(row.getWidth(), row.getHeight()) - 8;
            s.setBounds(row.withSizeKeepingCentre(knobSize, knobSize));
        };

        placeKnobRow(b.freqSlider, b.freqLabel, box.removeFromTop(rowH));
        placeKnobRow(b.qSlider, b.qLabel, box.removeFromTop(rowH));
        placeKnobRow(b.gainSlider, b.gainLabel, box);
    };

    for (size_t c = 0; c < 3; ++c)
    {
        const int x = area.getX() + static_cast<int>(c) * (colW + colGap);
        juce::Rectangle<int> colRect(x, area.getY(), colW, area.getHeight());

        const int topBandH = static_cast<int>(static_cast<float>(colRect.getHeight()) * 0.52f);
        layoutBand(bands[columns[c][0]], colRect.removeFromTop(topBandH).reduced(6));
        colRect.removeFromTop(8);
        layoutBand(bands[columns[c][1]], colRect.reduced(6));
    }
}
