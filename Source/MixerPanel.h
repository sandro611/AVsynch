#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include <memory>
#include <vector>

class MixerPanel : public juce::Component
{
public:
    explicit MixerPanel(juce::AudioProcessorValueTreeState& apvts);
    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    struct Strip
    {
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void addStrip(const char* id, const juce::String& name, juce::Colour accent);

    juce::AudioProcessorValueTreeState& apvts;
    std::vector<Strip> strips;

    juce::Label masterLabel;
    juce::Slider masterGain;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterAttach;

    juce::TextButton initBtn { "Reset Mix" };
    juce::Label titleLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixerPanel)
};
