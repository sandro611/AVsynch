#include "PluginEditor.h"
#include "Parameters.h"
#include "GifDecoder.h"

AudioSyncVisualizerEditor::AudioSyncVisualizerEditor(AudioSyncVisualizerProcessor& processor)
    : AudioProcessorEditor(&processor),
      proc(processor),
      canvas(processor),
      controlsPanel(processor.getAPVTS())
{
    setResizable(true, true);
    setResizeLimits(1100, 660, 2560, 1440);
    setSize(1360, 780);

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

    savePresetBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1e40af));
    savePresetBtn.onClick = [this] { savePresetToFile(); };
    addAndMakeVisible(savePresetBtn);

    loadPresetBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1e40af));
    loadPresetBtn.onClick = [this] { loadPresetFromFile(); };
    addAndMakeVisible(loadPresetBtn);

    initBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff334155));
    initBtn.onClick = [this] { initializeAll(); };
    addAndMakeVisible(initBtn);

    uploadImgBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff0284c7));
    uploadImgBtn.onClick = [this] { openImageChooser(); };
    addAndMakeVisible(uploadImgBtn);

    clearImgBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff334155));
    clearImgBtn.onClick = [this]
    {
        gifFrames.clear();
        gifDelays.clear();
        gifFrameIndex = 0;
        gifActive = false;
        proc.clearUploadedImage();
    };
    addAndMakeVisible(clearImgBtn);

    uploadGifBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff7c3aed));
    uploadGifBtn.onClick = [this] { openGifChooser(); };
    addAndMakeVisible(uploadGifBtn);

    clearGifBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff334155));
    clearGifBtn.onClick = [this]
    {
        gifFrames.clear();
        gifDelays.clear();
        gifFrameIndex = 0;
        gifActive = false;
        proc.clearUploadedImage();
    };
    addAndMakeVisible(clearGifBtn);

    randomizeBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xffb45309));
    randomizeBtn.onClick = [this] { randomizeAll(); };
    addAndMakeVisible(randomizeBtn);

    mixerTabBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff0f766e));
    mixerTabBtn.onClick = [this]
    {
        mixerVisible = !mixerVisible;
        if (mixerVisible && mixerPanel == nullptr)
        {
            mixerPanel = std::make_unique<MixerPanel>(proc.getAPVTS());
            addAndMakeVisible(*mixerPanel);
        }
        if (mixerPanel != nullptr)
            mixerPanel->setVisible(mixerVisible);
        controlsPanel.setVisible(!mixerVisible);
        resized();
    };
    addAndMakeVisible(mixerTabBtn);

    matrixBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff7c3aed));
    matrixBtn.onClick = [this] { openMatrixWindow(); };
    addAndMakeVisible(matrixBtn);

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

    setupTopKnob(gainLbl,      gainSlider,      gainAttach,      ParamIDs::inputGain);
    setupTopKnob(smoothLbl,    smoothSlider,    smoothAttach,    ParamIDs::smoothing);
    setupTopKnob(threshLbl,    threshSlider,    threshAttach,    ParamIDs::beatThreshold);
    setupTopKnob(brightLbl,    brightSlider,    brightAttach,    ParamIDs::masterBrightness);
    setupTopKnob(hueLbl,       hueSlider,       hueAttach,       ParamIDs::masterHue);
    setupTopKnob(contrastLbl,  contrastSlider,  contrastAttach,  ParamIDs::masterContrast);
    setupTopKnob(satLbl,       satSlider,       satAttach,       ParamIDs::masterSaturation);
    setupTopKnob(reactLbl,     reactSlider,     reactAttach,     ParamIDs::reactSensitivity);
    setupTopKnob(rotXLbl,      rotXSlider,      rotXAttach,      ParamIDs::sceneRotateX);
    setupTopKnob(rotYLbl,      rotYSlider,      rotYAttach,      ParamIDs::sceneRotateY);

    startTimerHz(60);
}

AudioSyncVisualizerEditor::~AudioSyncVisualizerEditor()
{
    stopTimer();
    if (canvas.isExporting())
        canvas.endExport();
    if (matrixWindow != nullptr)
        matrixWindow->setVisible(false);
}

void AudioSyncVisualizerEditor::timerCallback()
{
    const auto& analyzer = proc.getAudioAnalyzer();
    meterRms  = analyzer.getAtomicRMS();
    meterBeat = analyzer.getAtomicBeat();

    updateGifFrame();

    if (matrixWindow != nullptr && matrixWindow->isVisible())
        matrixWindow->applyMatrixModulation();

    if (canvas.isExporting())
        statusLabel.setText("Exporting 1024x1024 MP4...", juce::dontSendNotification);
    else if (statusLabel.getText() == "Exporting 1024x1024 MP4 (10s)..."
          || statusLabel.getText() == "Exporting 1024x1024 MP4...")
        statusLabel.setText("Exported: " + canvas.getLastExportFile().getFullPathName(), juce::dontSendNotification);

    repaint(0, 0, getWidth(), 92);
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
            {
                gifFrames.clear();
                gifDelays.clear();
                gifActive = false;
                proc.setUploadedImage(img, file.getFullPathName());
            }
        }
    });
}

void AudioSyncVisualizerEditor::openGifChooser()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Select GIF for Audio Visualizer",
        juce::File::getSpecialLocation(juce::File::userPicturesDirectory),
        "*.gif");

    auto chooserFlags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
    fileChooser->launchAsync(chooserFlags, [this](const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (!file.existsAsFile()) return;

        auto anim = GifDecoder::decode(file);
        if (!anim.valid || anim.frames.empty())
        {
            statusLabel.setText("Failed to decode GIF", juce::dontSendNotification);
            return;
        }

        gifFrames = std::move(anim.frames);
        gifDelays = std::move(anim.delaysMs);
        gifFrameIndex = 0;
        gifNextFrameMs = 0.0;
        gifActive = true;

        proc.setUploadedImage(gifFrames[0], file.getFullPathName());
        statusLabel.setText("Loaded GIF: " + juce::String(gifFrames.size()) + " frames", juce::dontSendNotification);
    });
}

void AudioSyncVisualizerEditor::updateGifFrame()
{
    if (!gifActive || gifFrames.empty())
        return;

    const double now = juce::Time::getMillisecondCounterHiRes();
    if (gifNextFrameMs == 0.0)
        gifNextFrameMs = now + gifDelays[static_cast<size_t>(gifFrameIndex)];

    if (now < gifNextFrameMs)
        return;

    gifFrameIndex = (gifFrameIndex + 1) % static_cast<int>(gifFrames.size());
    gifNextFrameMs = now + gifDelays[static_cast<size_t>(gifFrameIndex)];
    proc.setUploadedImage(gifFrames[static_cast<size_t>(gifFrameIndex)], {});
}

void AudioSyncVisualizerEditor::openMatrixWindow()
{
    if (matrixWindow == nullptr)
    {
        matrixWindow = std::make_unique<MatrixWindow>(proc);
        matrixWindow->setSize(820, 580);
        matrixWindow->setVisible(true);
        matrixWindow->toFront(true);
    }
    else
    {
        matrixWindow->setVisible(true);
        matrixWindow->toFront(true);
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
        ParamIDs::laserAmount, ParamIDs::bezierAmount,
        ParamIDs::lightLeaksAmount, ParamIDs::cloudsAmount,
        ParamIDs::imageAmount, ParamIDs::solarizeAmount, ParamIDs::heatMapAmount,
        ParamIDs::dofAmount, ParamIDs::wireframeAmount, ParamIDs::thunderAmount,
        ParamIDs::fireAmount,
        ParamIDs::glitchAmount, ParamIDs::smearAmount,
        ParamIDs::warpAmount, ParamIDs::turbAmount, ParamIDs::lensAmount,
        ParamIDs::kaleidoAmount
    };
    for (const char* id : allMixes)
        setVal(id, 0.0f);

    if (presetId == 1)
    {
        setVal(ParamIDs::laserAmount,     0.85f);
        setVal(ParamIDs::bezierAmount,    0.90f);
        setVal(ParamIDs::wireframeAmount, 0.75f);
        setVal(ParamIDs::glitchAmount,    0.25f);
        setVal(ParamIDs::smearAmount,     0.15f);
    }
    else if (presetId == 2)
    {
        setVal(ParamIDs::thunderAmount,   1.15f);
        setVal(ParamIDs::cloudsAmount,    0.85f);
        setVal(ParamIDs::heatMapAmount,   0.85f);
        setVal(ParamIDs::solarizeAmount,  0.35f);
        setVal(ParamIDs::turbAmount,      0.40f);
    }
    else if (presetId == 3)
    {
        setVal(ParamIDs::fireAmount,       1.00f);
        setVal(ParamIDs::cloudsAmount,     0.70f);
        setVal(ParamIDs::lightLeaksAmount, 0.65f);
        setVal(ParamIDs::smearAmount,      0.35f);
        setVal(ParamIDs::warpAmount,       0.30f);
    }
    else if (presetId == 4)
    {
        setVal(ParamIDs::imageAmount,      1.00f);
        setVal(ParamIDs::imageWarp,        0.55f);
        setVal(ParamIDs::dofAmount,        0.75f);
        setVal(ParamIDs::lensAmount,       0.45f);
        setVal(ParamIDs::lightLeaksAmount, 0.45f);
        setVal(ParamIDs::bezierAmount,     0.55f);
    }
}

void AudioSyncVisualizerEditor::randomizeAll()
{
    auto setVal = [this](const char* id, float val)
    {
        if (auto* p = proc.getAPVTS().getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(val));
    };

    auto rnd = [this](float lo, float hi) { return lo + rng.nextFloat() * (hi - lo); };
    auto maybe = [this](float lo, float hi, float chance = 0.6f)
    {
        return (rng.nextFloat() < chance) ? (lo + rng.nextFloat() * (hi - lo)) : 0.0f;
    };

    setVal(ParamIDs::laserAmount,        maybe(0.2f, 1.1f));
    setVal(ParamIDs::bezierAmount,       maybe(0.2f, 1.1f));
    setVal(ParamIDs::lightLeaksAmount,   maybe(0.15f, 1.0f));
    setVal(ParamIDs::cloudsAmount,       maybe(0.15f, 1.1f));
    setVal(ParamIDs::imageAmount,        rnd(0.6f, 1.0f));
    setVal(ParamIDs::solarizeAmount,     maybe(0.0f, 0.8f, 0.4f));
    setVal(ParamIDs::heatMapAmount,      maybe(0.0f, 0.8f, 0.4f));
    setVal(ParamIDs::dofAmount,          maybe(0.0f, 0.8f, 0.5f));
    setVal(ParamIDs::wireframeAmount,    maybe(0.15f, 1.1f));
    setVal(ParamIDs::thunderAmount,      maybe(0.15f, 1.0f, 0.5f));
    setVal(ParamIDs::fireAmount,         maybe(0.0f, 1.0f, 0.4f));
    setVal(ParamIDs::glitchAmount,       maybe(0.0f, 0.9f, 0.4f));
    setVal(ParamIDs::smearAmount,        maybe(0.0f, 0.9f, 0.4f));
    setVal(ParamIDs::warpAmount,         maybe(0.0f, 0.8f, 0.5f));
    setVal(ParamIDs::turbAmount,         maybe(0.0f, 0.8f, 0.5f));
    setVal(ParamIDs::lensAmount,         maybe(0.0f, 0.9f, 0.5f));
    setVal(ParamIDs::kaleidoAmount,      maybe(0.0f, 0.8f, 0.4f));
    setVal(ParamIDs::trailsAmount,       maybe(0.0f, 0.7f, 0.4f));

    setVal(ParamIDs::laserSpeed,         rnd(0.3f, 2.2f));
    setVal(ParamIDs::laserSpread,        rnd(0.2f, 0.9f));
    setVal(ParamIDs::laserContrast,      rnd(0.6f, 1.8f));
    setVal(ParamIDs::laserColorPick,     rnd(0.0f, 1.0f));

    setVal(ParamIDs::bezierThickness,    rnd(0.15f, 0.9f));
    setVal(ParamIDs::bezierHarmonics,    std::round(rnd(1.0f, 6.0f)));
    setVal(ParamIDs::bezierContrast,     rnd(0.6f, 1.8f));

    setVal(ParamIDs::lightLeaksWarmth,   rnd(0.0f, 1.0f));
    setVal(ParamIDs::lightLeaksSpeed,    rnd(0.2f, 2.0f));

    setVal(ParamIDs::cloudsDensity,      rnd(0.2f, 0.9f));
    setVal(ParamIDs::cloudsSpeed,        rnd(0.15f, 2.0f));
    setVal(ParamIDs::cloudsSharpness,    rnd(0.1f, 0.9f));
    setVal(ParamIDs::cloudsColorMix,     rnd(0.0f, 1.0f));
    setVal(ParamIDs::cloudsLayers,       std::round(rnd(2.0f, 5.0f)));
    setVal(ParamIDs::cloudsContrast,     rnd(0.6f, 1.8f));

    setVal(ParamIDs::imageScale,         rnd(0.6f, 1.6f));
    setVal(ParamIDs::imageWarp,          rnd(0.1f, 0.8f));
    setVal(ParamIDs::imageContrast,      rnd(0.7f, 1.6f));
    setVal(ParamIDs::imageSaturation,    rnd(0.4f, 1.8f));
    setVal(ParamIDs::imageBlur,          maybe(0.0f, 0.5f, 0.3f));
    setVal(ParamIDs::imageEdgeGlow,      maybe(0.0f, 0.8f, 0.35f));
    setVal(ParamIDs::imageParallaxX,     rnd(-0.7f, 0.7f));
    setVal(ParamIDs::imageParallaxY,     rnd(-0.7f, 0.7f));
    setVal(ParamIDs::imageParallaxDepth, rnd(0.2f, 0.9f));

    setVal(ParamIDs::dofFocalDepth,      rnd(0.25f, 0.8f));
    setVal(ParamIDs::dofAperture,        rnd(0.3f, 1.3f));

    setVal(ParamIDs::wireframeDensity,   rnd(0.2f, 0.9f));
    setVal(ParamIDs::wireframeTilt,      rnd(0.2f, 0.85f));

    setVal(ParamIDs::thunderBolts,       std::round(rnd(1.0f, 5.0f)));
    setVal(ParamIDs::thunderThresh,      rnd(0.15f, 0.75f));

    setVal(ParamIDs::fireHeight,         rnd(0.3f, 1.0f));
    setVal(ParamIDs::fireTurbulence,     rnd(0.3f, 1.3f));
    setVal(ParamIDs::fireContrast,       rnd(0.6f, 1.8f));

    setVal(ParamIDs::glitchBlock,        rnd(0.08f, 0.6f));
    setVal(ParamIDs::glitchRGB,          rnd(0.2f, 1.2f));
    setVal(ParamIDs::glitchSpeed,        rnd(0.3f, 2.0f));
    setVal(ParamIDs::glitchHue,          rnd(0.0f, 1.0f));

    setVal(ParamIDs::smearDirection,     rnd(0.0f, 1.0f));
    setVal(ParamIDs::smearLength,        rnd(0.15f, 0.8f));
    setVal(ParamIDs::smearHue,           rnd(0.0f, 1.0f));

    setVal(ParamIDs::warpScale,          rnd(1.0f, 6.0f));
    setVal(ParamIDs::warpSpeed,          rnd(0.2f, 2.0f));
    setVal(ParamIDs::warpHue,            rnd(0.0f, 1.0f));

    setVal(ParamIDs::turbScale,          rnd(2.0f, 12.0f));
    setVal(ParamIDs::turbOctaves,        std::round(rnd(2.0f, 5.0f)));
    setVal(ParamIDs::turbSpeed,          rnd(0.3f, 2.0f));
    setVal(ParamIDs::turbHue,            rnd(0.0f, 1.0f));

    setVal(ParamIDs::lensStrength,       rnd(-0.8f, 0.8f));
    setVal(ParamIDs::lensChromatic,      maybe(0.0f, 0.8f, 0.5f));
    setVal(ParamIDs::lensHue,            rnd(0.0f, 1.0f));

    setVal(ParamIDs::kaleidoSegments,    std::round(rnd(3.0f, 16.0f)));
    setVal(ParamIDs::kaleidoRotation,    rnd(0.0f, 1.0f));
    setVal(ParamIDs::kaleidoZoom,        rnd(0.7f, 2.0f));
    setVal(ParamIDs::kaleidoHue,         rnd(0.0f, 1.0f));

    setVal(ParamIDs::trailsDecay,        rnd(0.6f, 0.96f));

    setVal(ParamIDs::deconAmount,        maybe(0.0f, 0.8f, 0.4f));
    setVal(ParamIDs::deconBlock,         rnd(0.04f, 0.3f));
    setVal(ParamIDs::deconJitter,        rnd(0.2f, 0.9f));
    setVal(ParamIDs::deconColor,         rnd(0.0f, 1.0f));
    setVal(ParamIDs::deconHue,           rnd(0.0f, 1.0f));

    setVal(ParamIDs::maskAmount,         maybe(0.0f, 0.8f, 0.4f));
    setVal(ParamIDs::maskShape,          rnd(0.0f, 1.0f));
    setVal(ParamIDs::maskSize,           rnd(0.3f, 1.1f));
    setVal(ParamIDs::maskFeather,        rnd(0.05f, 0.4f));
    setVal(ParamIDs::maskInvert,         rnd(0.0f, 1.0f));
    setVal(ParamIDs::maskHue,            rnd(0.0f, 1.0f));

    setVal(ParamIDs::wireWaveAmount,     maybe(0.0f, 0.8f, 0.4f));
    setVal(ParamIDs::wireWaveFreq,       rnd(0.8f, 6.0f));
    setVal(ParamIDs::wireWaveSpeed,      rnd(0.4f, 2.5f));

    setVal(ParamIDs::laserHue,           rnd(0.0f, 1.0f));
    setVal(ParamIDs::bezierHue,          rnd(0.0f, 1.0f));
    setVal(ParamIDs::lightLeaksHue,      rnd(0.0f, 1.0f));
    setVal(ParamIDs::cloudsHue,          rnd(0.0f, 1.0f));
    setVal(ParamIDs::wireframeHue,       rnd(0.0f, 1.0f));
    setVal(ParamIDs::thunderHue,         rnd(0.0f, 1.0f));
    setVal(ParamIDs::fireHue,            rnd(0.0f, 1.0f));
    setVal(ParamIDs::solarizeHueShift,   rnd(0.0f, 1.0f));
    setVal(ParamIDs::heatMapHue,         rnd(0.0f, 1.0f));

    setVal(ParamIDs::masterBrightness,   rnd(0.85f, 1.35f));
    setVal(ParamIDs::masterHue,          rnd(0.0f, 1.0f));
    setVal(ParamIDs::masterContrast,     rnd(0.8f, 1.5f));
    setVal(ParamIDs::masterSaturation,   rnd(0.7f, 1.5f));
    setVal(ParamIDs::reactSensitivity,   rnd(0.5f, 2.2f));
    setVal(ParamIDs::sceneRotateX,       rnd(-0.4f, 0.4f));
    setVal(ParamIDs::sceneRotateY,       rnd(-0.4f, 0.4f));
    setVal(ParamIDs::sceneRotateZ,       rnd(-0.6f, 0.6f));

    statusLabel.setText("Randomized parameters", juce::dontSendNotification);
}

void AudioSyncVisualizerEditor::savePresetToFile()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Save Preset",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("MyVisualizer.avsynchpreset"),
        "*.avsynchpreset");

    auto chooserFlags = juce::FileBrowserComponent::saveMode
                      | juce::FileBrowserComponent::canSelectFiles
                      | juce::FileBrowserComponent::warnAboutOverwriting;

    fileChooser->launchAsync(chooserFlags, [this](const juce::FileChooser& fc)
    {
        auto file = fc.getResult();
        if (file == juce::File()) return;

        if (!file.hasFileExtension("avsynchpreset"))
            file = file.withFileExtension("avsynchpreset");

        juce::MemoryBlock state;
        proc.getStateInformation(state);

        if (file.replaceWithData(state.getData(), state.getSize()))
            statusLabel.setText("Saved preset: " + file.getFileName(), juce::dontSendNotification);
        else
            statusLabel.setText("Failed to save preset", juce::dontSendNotification);
    });
}

void AudioSyncVisualizerEditor::loadPresetFromFile()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Load Preset",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
        "*.avsynchpreset");

    auto chooserFlags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
    fileChooser->launchAsync(chooserFlags, [this](const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (!file.existsAsFile()) return;

        juce::MemoryBlock state;
        if (!file.loadFileAsData(state))
        {
            statusLabel.setText("Failed to read preset file", juce::dontSendNotification);
            return;
        }

        proc.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        statusLabel.setText("Loaded preset: " + file.getFileName(), juce::dontSendNotification);
    });
}

void AudioSyncVisualizerEditor::initializeAll()
{
    auto& apvts = proc.getAPVTS();
    for (auto* p : apvts.processor.getParameters())
    {
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*>(p))
            rp->setValueNotifyingHost(rp->getDefaultValue());
    }

    gifFrames.clear();
    gifDelays.clear();
    gifFrameIndex = 0;
    gifActive = false;
    proc.clearUploadedImage();

    statusLabel.setText("Initialized all parameters", juce::dontSendNotification);
}

void AudioSyncVisualizerEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff020617));

    g.setColour(juce::Colour(0xff0f172a));
    g.fillRect(0, 0, getWidth(), 92);
    g.setColour(juce::Colour(0xff1e293b));
    g.drawLine(0.0f, 92.0f, static_cast<float>(getWidth()), 92.0f, 1.0f);

    const int meterX = 202;
    const int meterY = 74;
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
    auto header = area.removeFromTop(92).reduced(10, 6);

    // Row 1: brand + channel + preset + preset save/load + init + randomize + mixer + matrix
    auto row1 = header.removeFromTop(30);
    titleLabel.setBounds(row1.removeFromLeft(190).reduced(0, 2));
    channelBox.setBounds(row1.removeFromLeft(170).withHeight(26).reduced(0, 2));
    row1.removeFromLeft(8);
    presetBox.setBounds(row1.removeFromLeft(155).withHeight(26).reduced(0, 2));
    row1.removeFromLeft(4);
    savePresetBtn.setBounds(row1.removeFromLeft(108).withHeight(26).reduced(0, 2));
    row1.removeFromLeft(4);
    loadPresetBtn.setBounds(row1.removeFromLeft(108).withHeight(26).reduced(0, 2));
    row1.removeFromLeft(4);
    initBtn.setBounds(row1.removeFromLeft(84).withHeight(26).reduced(0, 2));
    row1.removeFromLeft(4);
    randomizeBtn.setBounds(row1.removeFromLeft(96).withHeight(26).reduced(0, 2));
    row1.removeFromLeft(4);
    mixerTabBtn.setBounds(row1.removeFromLeft(70).withHeight(26).reduced(0, 2));
    row1.removeFromLeft(4);
    matrixBtn.setBounds(row1.removeFromLeft(70).withHeight(26).reduced(0, 2));

    if (row1.getWidth() > 90)
        statusLabel.setBounds(row1);

    // Row 2: image/gif/export buttons
    auto row2 = header.removeFromTop(28);
    row2.removeFromLeft(190 + 170 + 8 + 155 + 4 + 108 + 4 + 108 + 4 + 84 + 4 + 96 + 4 + 70 + 4 + 70 + 4);
    uploadImgBtn.setBounds(row2.removeFromLeft(98).withHeight(24).reduced(0, 2));
    row2.removeFromLeft(4);
    clearImgBtn.setBounds(row2.removeFromLeft(54).withHeight(24).reduced(0, 2));
    row2.removeFromLeft(4);
    uploadGifBtn.setBounds(row2.removeFromLeft(92).withHeight(24).reduced(0, 2));
    row2.removeFromLeft(4);
    clearGifBtn.setBounds(row2.removeFromLeft(78).withHeight(24).reduced(0, 2));
    row2.removeFromLeft(4);
    exportBtn.setBounds(row2.removeFromLeft(120).withHeight(24).reduced(0, 2));

    // Right side knobs (10 rotary knobs)
    auto knobRow = header;
    auto placeKnob = [&knobRow](juce::Label& lbl, juce::Slider& s)
    {
        auto slot = knobRow.removeFromRight(44);
        lbl.setBounds(slot.removeFromBottom(11));
        s.setBounds(slot);
    };
    placeKnob(rotYLbl,     rotYSlider);
    placeKnob(rotXLbl,     rotXSlider);
    placeKnob(reactLbl,    reactSlider);
    placeKnob(satLbl,      satSlider);
    placeKnob(contrastLbl, contrastSlider);
    placeKnob(hueLbl,      hueSlider);
    placeKnob(brightLbl,   brightSlider);
    placeKnob(threshLbl,   threshSlider);
    placeKnob(smoothLbl,   smoothSlider);
    placeKnob(gainLbl,     gainSlider);

    const int panelWidth = std::clamp(getWidth() / 3, 330, 430);
    auto rightPanel = area.removeFromRight(panelWidth);
    controlsPanel.setBounds(rightPanel);
    if (mixerPanel != nullptr)
        mixerPanel->setBounds(rightPanel);
    canvas.setBounds(area);
}
