#include "PluginEditor.h"
#include "Parameters.h"

AudioSyncVisualizerEditor::AudioSyncVisualizerEditor(AudioSyncVisualizerProcessor& processor)
    : AudioProcessorEditor(&processor),
      proc(processor),
      canvas(processor),
      controlsPanel(processor.getAPVTS())
{
    setResizable(true, true);
    setResizeLimits(960, 620, 2560, 1440);
    setSize(1240, 760);

    addAndMakeVisible(canvas);
    addAndMakeVisible(controlsPanel);

    titleLabel.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff38bdf8));
    addAndMakeVisible(titleLabel);

    auto& apvts = proc.getAPVTS();

    channelBox.addItemList({
        "Main Stereo (L+R)", "Main Ch 1 (L)", "Main Ch 2 (R)",
        "Main Mid (L+R)", "Main Side (L-R)",
        "Sidechain Mix", "Sidechain Ch 1 (L)", "Sidechain Ch 2 (R)"
    }, 1);
    addAndMakeVisible(channelBox);
    channelAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        apvts, ParamIDs::channelSelect, channelBox);

    presetBox.addItem("Preset: Cyber Laser",    1);
    presetBox.addItem("Preset: Thermal Storm",  2);
    presetBox.addItem("Preset: Nebula & Fire",  3);
    presetBox.addItem("Preset: Image DOF Warp", 4);
    presetBox.addItem("Preset: Clear All",      5);
    presetBox.setTextWhenNothingSelected("Select Preset...");
    presetBox.onChange = [this]
    {
        if (const int id = presetBox.getSelectedId(); id > 0)
            applyPreset(id);
    };
    addAndMakeVisible(presetBox);

    uploadImgBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff0284c7));
    uploadImgBtn.onClick = [this] { openImageChooser(); };
    addAndMakeVisible(uploadImgBtn);

    clearImgBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff334155));
    clearImgBtn.onClick = [this] { proc.clearUploadedImage(); };
    addAndMakeVisible(clearImgBtn);

    auto setupTopKnob = [this, &apvts](juce::Label& lbl, juce::Slider& s,
                                       std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& att,
                                       const char* paramId)
    {
        lbl.setFont(juce::FontOptions(11.0f));
        lbl.setJustificationType(juce::Justification::centred);
        lbl.setColour(juce::Label::textColourId, juce::Colour(0xff94a3b8));
        addAndMakeVisible(lbl);

        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff22d3ee));
        s.setColour(juce::Slider::thumbColourId, juce::Colours::white);
        addAndMakeVisible(s);

        att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, s);
    };

    setupTopKnob(gainLbl,   gainSlider,   gainAttach,   ParamIDs::inputGain);
    setupTopKnob(smoothLbl, smoothSlider, smoothAttach, ParamIDs::smoothing);
    setupTopKnob(threshLbl, threshSlider, threshAttach, ParamIDs::beatThreshold);
    setupTopKnob(brightLbl, brightSlider, brightAttach, ParamIDs::masterBrightness);
    setupTopKnob(hueLbl,    hueSlider,    hueAttach,    ParamIDs::masterHue);

    startTimerHz(30);
}

AudioSyncVisualizerEditor::~AudioSyncVisualizerEditor()
{
    stopTimer();
}

void AudioSyncVisualizerEditor::timerCallback()
{
    const auto& analyzer = proc.getAudioAnalyzer();
    meterRms  = analyzer.getAtomicRMS();
    meterBeat = analyzer.getAtomicBeat();
    repaint(0, 0, getWidth(), 54);
}

void AudioSyncVisualizerEditor::openImageChooser()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Select Image for Audio Visualizer",
        juce::File::getSpecialLocation(juce::File::userPicturesDirectory),
        "*.png;*.jpg;*.jpeg;*.bmp");

    auto chooserFlags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
    fileChooser->launchAsync(chooserFlags, [this](const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (file.existsAsFile())
        {
            auto img = juce::ImageFileFormat::loadFrom(file);
            if (img.isValid())
                proc.setUploadedImage(img, file.getFullPathName());
        }
    });
}

void AudioSyncVisualizerEditor::applyPreset(int presetId)
{
    auto setVal = [this](const char* id, float val)
    {
        if (auto* p = proc.getAPVTS().getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(val));
    };

    // Zero out all effect mixes first
    const
