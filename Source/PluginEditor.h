#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include "VisualizerCanvas.h"
#include "EffectControlsPanel.h"
#include <memory>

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
    void openVideoChooser();
    void updateVideoFrame();
    void applyPreset(int presetId);

    AudioSyncVisualizerProcessor& proc;

    VisualizerCanvas canvas;
    EffectControlsPanel controlsPanel;

    juce::Label titleLabel { {}, "AUDIOSYNC VISUALIZER" };
    juce::ComboBox channelBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> channelAttach;

    juce::ComboBox presetBox;
    juce::TextButton uploadImgBtn { "Load Image..." };
    juce::TextButton clearImgBtn  { "Clear" };
    juce::TextButton uploadVidBtn { "Load MP4..." };
    juce::TextButton clearVidBtn  { "Clear Video" };
    juce::TextButton exportBtn    { "Export 1024 MP4" };

    juce::Label statusLabel;

    juce::Label gainLbl   { {}, "Gain" },   smoothLbl { {}, "Smooth" },
                threshLbl { {}, "Beat" },   brightLbl { {}, "Bright" }, hueLbl { {}, "Hue" };
    juce::Slider gainSlider, smoothSlider, threshSlider, brightSlider, hueSlider;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
        gainAttach, smoothAttach, threshAttach, brightAttach, hueAttach;

    std::unique_ptr<juce::FileChooser> fileChooser;
    std::unique_ptr<juce::VideoComponent> videoPlayer;

    float meterRms = 0.0f;
    float meterBeat = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioSyncVisualizerEditor)
};
