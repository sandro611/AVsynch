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

    uploadVidBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff0284c7));
    uploadVidBtn.onClick = [this] { openVideoChooser(); };
    addAndMakeVisible(uploadVidBtn);

    clearVidBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff334155));
    clearVidBtn.onClick = [this]
    {
        proc.clearUploadedVideo();
        proc.clearUploadedImage();
        if (videoPlayer != nullptr)
        {
            videoPlayer->setVisible(false);
            videoPlayer->closeVideo();
        }
    };
    addAndMakeVisible(clearVidBtn);

    exportBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff16a34a));
    exportBtn.onClick = [this]
    {
        if (canvas.isExporting())
        {
            statusLabel.setText("Export already in progress...", juce::dontSendNotification);
            return;
        }
        canvas.beginExport(30, 10.0);
        if (canvas.isExporting())
            statusLabel.setText("Exporting 1024x1024 MP4 (10s)...", juce::dontSendNotification);
        else
            statusLabel.setText("Export failed: ffmpeg not found on PATH", juce::dontSendNotification);
    };
    addAndMakeVisible(exportBtn);

    statusLabel.setFont(juce::FontOptions(11.0f));
    statusLabel.setColour(juce::Label::textColourId, juce::Colour(0xff94a3b8));
    statusLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(statusLabel);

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

    videoPlayer = std::make_unique<juce::VideoComponent>();
    videoPlayer->setVisible(false);
    addChildComponent(*videoPlayer);

    startTimerHz(30);
}

AudioSyncVisualizerEditor::~AudioSyncVisualizerEditor()
{
    stopTimer();
    if (canvas.isExporting())
        canvas.endExport();
}

void AudioSyncVisualizerEditor::timerCallback()
{
    const auto& analyzer = proc.getAudioAnalyzer();
    meterRms  = analyzer.getAtomicRMS();
    meterBeat = analyzer.getAtomicBeat();

    updateVideoFrame();

    if (canvas.isExporting())
        statusLabel.setText("Exporting 1024x1024 MP4...", juce::dontSendNotification);
    else if (statusLabel.getText() == "Exporting 1024x1024 MP4 (10s)..."
          || statusLabel.getText() == "Exporting 1024x1024 MP4...")
        statusLabel.setText("Exported: " + canvas.getLastExportFile().getFullPathName(), juce::dontSendNotification);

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

void AudioSyncVisualizerEditor::openVideoChooser()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Select MP4 Video",
        juce::File::getSpecialLocation(juce::File::userMoviesDirectory),
        "*.mp4;*.mov;*.m4v");

    auto chooserFlags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
    fileChooser->launchAsync(chooserFlags, [this](const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (file.existsAsFile())
        {
            proc.setUploadedVideo(file);
            statusLabel.setText("Loaded video: " + file.getFileName(), juce::dontSendNotification);
        }
    });
}

void AudioSyncVisualizerEditor::updateVideoFrame()
{
    if (!proc.hasUploadedVideo() || videoPlayer == nullptr)
        return;

    const auto file = proc.getUploadedVideoFile();
    if (file != videoPlayer->getVideoFile())
    {
        videoPlayer->load(file);
        videoPlayer->setVisible(true);
    }

    // Grab the current frame into an image and hand it to the processor
    if (videoPlayer->getWidth() > 0 && videoPlayer->getHeight() > 0)
    {
        juce::Image frame(juce::Image::ARGB, videoPlayer->getWidth(), videoPlayer->getHeight(), true);
        {
            juce::Graphics g(frame);
            videoPlayer->paintEntireComponent(g, true);
        }
        proc.setUploadedImage(frame, file.getFullPathName());
    }
}

void AudioSyncVisualizerEditor::applyPreset(int presetId)
{
    auto setVal = [this](const char* id, float val)
    {
        if (auto* p = proc.getAPVTS().getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(val));
    };

    const char* allMixes[] = {
        ParamIDs::laserAmount, ParamIDs::bezierAmount, ParamIDs::grainsAmount,
        ParamIDs::lightLeaksAmount, ParamIDs::geometryAmount, ParamIDs::cloudsAmount,
        ParamIDs::imageAmount, ParamIDs::solarizeAmount, ParamIDs::heatMapAmount,
        ParamIDs::dofAmount, ParamIDs::wireframeAmount, ParamIDs::thunderAmount,
        ParamIDs::fireAmount, ParamIDs::rippleAmount
    };
    for (const char* id : allMixes)
        setVal(id, 0.0f);

    if (presetId == 1)
    {
        setVal(ParamIDs::laserAmount, 0.85f);
        setVal(ParamIDs::bezierAmount, 0.90f);
        setVal(ParamIDs::wireframeAmount, 0.75f);
        setVal(ParamIDs::geometryAmount, 0.65f);
        setVal(ParamIDs::grainsAmount, 0.25f);
        setVal(ParamIDs::rippleAmount, 0.20f);
    }
    else if (presetId == 2)
    {
        setVal(ParamIDs::thunderAmount, 1.15f);
        setVal(ParamIDs::cloudsAmount, 0.85f);
        setVal(ParamIDs::heatMapAmount, 0.85f);
        setVal(ParamIDs::solarizeAmount, 0.35f);
        setVal(ParamIDs::rippleAmount, 0.45f);
    }
    else if (presetId == 3)
    {
        setVal(ParamIDs::fireAmount, 1.0f);
        setVal(ParamIDs::cloudsAmount, 0.70f);
        setVal(ParamIDs::lightLeaksAmount, 0.65f);
        setVal(ParamIDs::geometryAmount, 0.50f);
        setVal(ParamIDs::grainsAmount, 0.35f);
    }
    else if (presetId == 4)
    {
        setVal(ParamIDs::imageAmount, 1.0f);
        setVal(ParamIDs::imageWarp, 0.55f);
        setVal(ParamIDs::dofAmount, 0.75f);
        setVal(ParamIDs::rippleAmount, 0.35f);
        setVal(ParamIDs::lightLeaksAmount, 0.45f);
        setVal(ParamIDs::bezierAmount, 0.55f);
    }
}

void AudioSyncVisualizerEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff020617));

    g.setColour(juce::Colour(0xff0f172a));
    g.fillRect(0, 0, getWidth(), 54);
    g.setColour(juce::Colour(0xff1e293b));
    g.drawLine(0.0f, 54.0f, static_cast<float>(getWidth()), 54.0f, 1.0f);

    const int meterX = 202;
    const int meterY = 34;
    g.setColour(juce::Colour(0xff1e293b));
    g.fillRoundedRectangle(static_cast<float>(meterX), static_cast<float>(meterY), 120.0f, 8.0f, 3.0f);
    g.setColour(juce::Colour(0xff22d3ee));
    g.fillRoundedRectangle(static_cast<float>(meterX), static_cast<float>(meterY),
                           std::clamp(meterRms, 0.0f, 1.0f) * 120.0f, 8.0f, 3.0f);

    g.setColour(meterBeat > 0.35f ? juce::Colour(0xfff43f5e) : juce::Colour(0xff334155));
    g.fillEllipse(static_cast<float>(meterX + 126), static_cast<float>(meterY - 1), 10.0f, 10.0f);
}

void AudioSyncVisualizerEditor::resized()
{
    auto area = getLocalBounds();
    auto header = area.removeFromTop(54).reduced(10, 6);

    auto leftBrand = header.removeFromLeft(190);
    titleLabel.setBounds(leftBrand.removeFromTop(24));

    auto routeCol = header.removeFromLeft(170);
    channelBox.setBounds(routeCol.removeFromTop(24));

    header.removeFromLeft(8);
    presetBox.setBounds(header.removeFromLeft(155).withHeight(26));
    header.removeFromLeft(8);
    uploadImgBtn.setBounds(header.removeFromLeft(98).withHeight(26));
    header.removeFromLeft(4);
    clearImgBtn.setBounds(header.removeFromLeft(54).withHeight(26));
    header.removeFromLeft(4);
    uploadVidBtn.setBounds(header.removeFromLeft(98).withHeight(26));
    header.removeFromLeft(4);
    clearVidBtn.setBounds(header.removeFromLeft(80).withHeight(26));
    header.removeFromLeft(4);
    exportBtn.setBounds(header.removeFromLeft(120).withHeight(26));

    // Status label spans the remaining header area (if any)
    if (header.getWidth() > 80)
        statusLabel.setBounds(header);

    auto placeKnob = [&header](juce::Label& lbl, juce::Slider& s)
    {
        auto slot = header.removeFromRight(52);
        lbl.setBounds(slot.removeFromBottom(12));
        s.setBounds(slot);
    };
    placeKnob(hueLbl,    hueSlider);
    placeKnob(brightLbl, brightSlider);
    placeKnob(threshLbl, threshSlider);
    placeKnob(smoothLbl, smoothSlider);
    placeKnob(gainLbl,   gainSlider);

    const int panelWidth = std::clamp(getWidth() / 3, 330, 430);
    controlsPanel.setBounds(area.removeFromRight(panelWidth));
    canvas.setBounds(area);
}
