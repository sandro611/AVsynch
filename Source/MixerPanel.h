#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include <array>
#include <atomic>
#include <memory>
#include <vector>

class MixerPanel : public juce::Component
{
public:
    explicit MixerPanel(juce::AudioProcessorValueTreeState& apvts);
    void paint(juce::Graphics& g) override;
    void resized() override;

    // Called by the editor timer: apply layer multipliers + solo/mute to the APVTS
    void applyLayers();

private:
    struct Strip
    {
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        int layer = 0;
        float baseValue = 0.0f;
    };

    void addStrip(const char* id, const juce::String& name, juce::Colour accent, int layer);

    juce::AudioProcessorValueTreeState& apvts;
    std::vector<Strip> strips;

    // Layers (max 4)
    static constexpr int numLayers = 4;
    std::array<std::atomic<float>, numLayers> layerMix;
    std::array<std::atomic<bool>, numLayers> layerSolo;
    std::array<std::atomic<bool>, numLayers> layerMute;

    std::array<juce::Slider*, numLayers> layerMixSliders {};
    std::array<juce::TextButton*, numLayers> layerSoloBtns {};
    std::array<juce::TextButton*, numLayers> layerMuteBtns {};
    std::array<juce::Label*, numLayers> layerLabels {};

    juce::Label masterLabel;
    juce::Slider masterGain;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterAttach;

    juce::TextButton initBtn { "Reset Mix" };
    juce::Label titleLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixerPanel)
};
