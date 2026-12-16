#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include <array>
#include <memory>
#include <vector>

class EffectCard : public juce::Component
{
public:
    EffectCard(juce::AudioProcessorValueTreeState& apvts,
               const juce::String& title,
               juce::Colour accent,
               const char* p1Id, const juce::String& p1Label,
               const char* p2Id, const juce::String& p2Label,
               const char* p3Id, const juce::String& p3Label);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    struct ControlRow
    {
        juce::Label label;
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

        juce::TextButton syncBtn { "SYNC" };
        juce::ComboBox srcBox;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAttach;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> srcAttach;
    };

    juce::String cardTitle;
    juce::Colour accentColour;
    std::array<ControlRow, 3> rows;
};

class EffectControlsPanel : public juce::Component
{
public:
    explicit EffectControlsPanel(juce::AudioProcessorValueTreeState& apvts);
    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void setCategoryFilter(int categoryIndex);

    juce::TextButton tabAll { "All (35)" };
    juce::TextButton tabGen { "Beams & Geo" };
    juce::TextButton tabAtm { "Atmosphere & 3D" };
    juce::TextButton tabImg { "Image & Post-FX" };

    juce::Viewport viewport;
    juce::Component cardsContainer;

    struct CardEntry
    {
        int category;
        std::unique_ptr<EffectCard> card;
    };
    std::vector<CardEntry> cards;
    int activeCategory = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EffectControlsPanel)
};
