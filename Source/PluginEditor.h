#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "VisualizerCanvas.h"
#include "EffectControlsPanel.h"
#include "MixerPanel.h"
#include "MatrixWindow.h"
#include <memory>
#include <vector>

class AudioSyncVisualizerEditor : public juce::AudioProcessorEditor,
                                  private juce::Timer
{
public:
    explicit AudioSyncVisualizerEditor(AudioSyncVisualizerProcessor& processor);
    ~AudioSyncVisualizerEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void openImageChooser();
    void openGifChooser();
    void updateGifFrame();
    void applyPreset(int presetId);
    void randomizeAll();
    void savePresetToFile();
    void loadPresetFromFile();
    void initializeAll();
    void openMatrixWindow();

    AudioSyncVisualizerProcessor& proc;

    VisualizerCanvas canvas;
    EffectControlsPanel controlsPanel;

    juce::Label titleLabel { {}, "AUDIOSYNC VISUALIZER" };
    juce::ComboBox channelBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> channelAttach;

    juce::ComboBox presetBox;
    juce::TextButton savePresetBtn { "Save Preset..." };
    juce::TextButton loadPresetBtn { "Load Preset..." };
    juce::TextButton initBtn       { "Initialize" };
    juce::TextButton uploadImgBtn  { "Load Image..." };
    juce::TextButton clearImgBtn   { "Clear" };
    juce::TextButton uploadGifBtn  { "Load GIF..." };
    juce::TextButton clearGifBtn   { "Clear GIF" };
    juce::TextButton randomizeBtn  { "Randomize" };
    juce::TextButton mixerTabBtn   { "Mixer" };
    juce::TextButton matrixBtn     { "Matrix" };
    juce::TextButton exportBtn     { "Export 1024 MP4" };

    juce::Label statusLabel;

    juce::Label gainLbl     { {}, "Gain" };
    juce::Label smoothLbl   { {}, "Smooth" };
    juce::Label threshLbl   { {}, "Beat" };
    juce::Label brightLbl   { {}, "Bright" };
    juce::Label hueLbl      { {}, "Hue" };
    juce::Label contrastLbl { {}, "Contrast" };
    juce::Label satLbl      { {}, "Sat" };
    juce::Label reactLbl    { {}, "React" };
    juce::Label rotXLbl     { {}, "RotX" };
    juce::Label rotYLbl     { {}, "RotY" };

    juce::Slider gainSlider, smoothSlider, threshSlider, brightSlider, hueSlider;
    juce::Slider contrastSlider, satSlider, reactSlider, rotXSlider, rotYSlider;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
        gainAttach, smoothAttach, threshAttach, brightAttach, hueAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
        contrastAttach, satAttach, reactAttach, rotXAttach, rotYAttach;

    std::unique_ptr<juce::FileChooser> fileChooser;
    float meterRms = 0.0f;
    float meterBeat = 0.0f;

    std::vector<juce::Image> gifFrames;
    std::vector<int> gifDelays;
    int gifFrameIndex = 0;
    double gifNextFrameMs = 0.0;
    bool gifActive = false;

    std::unique_ptr<MixerPanel> mixerPanel;
    bool mixerVisible = false;

    std::unique_ptr<MatrixWindow> matrixWindow;

    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioSyncVisualizerEditor)
};
