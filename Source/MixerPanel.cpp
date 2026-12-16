#include "MixerPanel.h"
#include "Parameters.h"

MixerPanel::MixerPanel(juce::AudioProcessorValueTreeState& state)
    : apvts(state)
{
    titleLabel.setText("MIXER", juce::dontSendNotification);
    titleLabel.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff38bdf8));
    addAndMakeVisible(titleLabel);

    using namespace ParamIDs;

    addStrip(laserAmount,      "Laser",       juce::Colour(0xff22d3ee));
    addStrip(bezierAmount,     "Bezier",      juce::Colour(0xff22d3ee));
    addStrip(wireframeAmount,  "Wireframe",   juce::Colour(0xff22d3ee));
    addStrip(cloudsAmount,     "Clouds",      juce::Colour(0xffa78bfa));
    addStrip(thunderAmount,    "Thunder",     juce::Colour(0xff22d3ee));
    addStrip(fireAmount,       "Fire",        juce::Colour(0xfffbbf24));
    addStrip(lightLeaksAmount, "Leaks",       juce::Colour(0xfffbbf24));
    addStrip(imageAmount,      "Image",       juce::Colour(0xfffbbf24));
    addStrip(dofAmount,        "DOF",         juce::Colour(0xffa78bfa));
    addStrip(solarizeAmount,   "Solarize",    juce::Colour(0xfff472b6));
    addStrip(heatMapAmount,    "Heat Map",    juce::Colour(0xfffbbf24));
    addStrip(trailsAmount,     "Trails",      juce::Colour(0xff22d3ee));
    addStrip(glitchAmount,     "Glitch",      juce::Colour(0xfff472b6));
    addStrip(smearAmount,      "Smear",       juce::Colour(0xffa78bfa));
    addStrip(warpAmount,       "Warp",        juce::Colour(0xffa78bfa));
    addStrip(turbAmount,       "Turbulence",  juce::Colour(0xfff472b6));
    addStrip(lensAmount,       "Lens",        juce::Colour(0xff22d3ee));
    addStrip(kaleidoAmount,    "Kaleido",     juce::Colour(0xff22d3ee));

    masterLabel.setText("Master", juce::dontSendNotification);
    masterLabel.setFont(juce::FontOptions(12.0f));
    masterLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcbd5e1));
    addAndMakeVisible(masterLabel);

    masterGain.setSliderStyle(juce::Slider::LinearHorizontal);
    masterGain.setTextBoxStyle(juce::Slider::TextBoxRight, false, 48, 18);
    masterGain.setColour(juce::Slider::trackColourId, juce::Colour(0xff16a34a));
    masterGain.setColour(juce::Slider::thumbColourId, juce::Colour(0xff4ade80));
    masterGain.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff1e293b));
    masterGain.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    masterGain.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(masterGain);
    masterAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, ParamIDs::masterBrightness, masterGain);

    initBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff334155));
    initBtn.onClick = [this]
    {
        for (auto& s : strips)
            if (s.slider != nullptr)
                if (auto* p = apvts.getParameter(s.slider->getName()))
                    p->setValueNotifyingHost(p->getDefaultValue());
    };
    addAndMakeVisible(initBtn);
}

void MixerPanel::addStrip(const char* id, const juce::String& name, juce::Colour accent)
{
    Strip s;

    s.label = std::make_unique<juce::Label>();
    s.label->setText(name, juce::dontSendNotification);
    s.label->setFont(juce::FontOptions(11.5f));
    s.label->setColour(juce::Label::textColourId, juce::Colour(0xffcbd5e1));
    addAndMakeVisible(*s.label);

    s.slider = std::make_unique<juce::Slider>();
    s.slider->setSliderStyle(juce::Slider::LinearHorizontal);
    s.slider->setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 18);
    s.slider->setColour(juce::Slider::trackColourId, accent.withAlpha(0.75f));
    s.slider->setColour(juce::Slider::thumbColourId, accent.brighter(0.25f));
    s.slider->setColour(juce::Slider::backgroundColourId, juce::Colour(0xff1e293b));
    s.slider->setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    s.slider->setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    s.slider->setName(id);
    addAndMakeVisible(*s.slider);

    s.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, id, *s.slider);

    strips.push_back(std::move(s));
}

void MixerPanel::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0b1120));
    g.setColour(juce::Colour(0xff1e293b));
    g.drawLine(0.0f, 24.0f, static_cast<float>(getWidth()), 24.0f, 1.0f);
}

void MixerPanel::resized()
{
    auto area = getLocalBounds().reduced(6);
    titleLabel.setBounds(area.removeFromTop(22));
    area.removeFromTop(4);

    auto masterArea = area.removeFromBottom(56);
    masterArea.removeFromTop(8);
    auto masterRow = masterArea.removeFromTop(22);
    masterLabel.setBounds(masterRow.removeFromLeft(80));
    masterGain.setBounds(masterRow);

    auto btnRow = masterArea.removeFromTop(24);
    initBtn.setBounds(btnRow.removeFromLeft(100));

    const int cols = 2;
    const int colW = area.getWidth() / cols;
    const int rowH = 22;

    int idx = 0;
    for (auto& s : strips)
    {
        const int col = idx % cols;
        const int row = idx / cols;
        auto rowArea = juce::Rectangle<int>(
            area.getX() + col * colW,
            area.getY() + row * (rowH + 2),
            colW,
            rowH).reduced(2, 0);

        if (s.label != nullptr)
            s.label->setBounds(rowArea.removeFromLeft(66));
        if (s.slider != nullptr)
            s.slider->setBounds(rowArea);
        ++idx;
    }
}
