#include "MixerPanel.h"
#include "Parameters.h"
#include <algorithm>

MixerPanel::MixerPanel(juce::AudioProcessorValueTreeState& state)
    : apvts(state)
{
    titleLabel.setText("MIXER", juce::dontSendNotification);
    titleLabel.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff38bdf8));
    addAndMakeVisible(titleLabel);

    for (int i = 0; i < numLayers; ++i)
    {
        layerMix[i].store(1.0f);
        layerSolo[i].store(false);
        layerMute[i].store(false);
    }

    using namespace ParamIDs;

    // Assign strips to layers
    addStrip(laserAmount,      "Laser",        juce::Colour(0xff22d3ee), 0);
    addStrip(bezierAmount,     "Bezier",       juce::Colour(0xff22d3ee), 0);
    addStrip(wireframeAmount,  "Wireframe",    juce::Colour(0xff22d3ee), 0);
    addStrip(thunderAmount,    "Thunder",      juce::Colour(0xff22d3ee), 0);

    addStrip(cloudsAmount,     "Clouds",       juce::Colour(0xffa78bfa), 1);
    addStrip(fireAmount,       "Fire",         juce::Colour(0xfffbbf24), 1);
    addStrip(lightLeaksAmount, "Leaks",        juce::Colour(0xfffbbf24), 1);
    addStrip(trailsAmount,     "Trails",       juce::Colour(0xff22d3ee), 1);

    addStrip(imageAmount,      "Image",        juce::Colour(0xfffbbf24), 2);
    addStrip(dofAmount,        "DOF",          juce::Colour(0xffa78bfa), 2);
    addStrip(solarizeAmount,   "Solarize",     juce::Colour(0xfff472b6), 2);
    addStrip(heatMapAmount,    "Heat Map",     juce::Colour(0xfffbbf24), 2);

    addStrip(glitchAmount,     "Glitch",       juce::Colour(0xfff472b6), 3);
    addStrip(smearAmount,      "Smear",        juce::Colour(0xffa78bfa), 3);
    addStrip(warpAmount,       "Warp",         juce::Colour(0xffa78bfa), 3);
    addStrip(turbAmount,       "Turbulence",   juce::Colour(0xfff472b6), 3);
    addStrip(lensAmount,       "Lens",         juce::Colour(0xff22d3ee), 3);
    addStrip(kaleidoAmount,    "Kaleido",      juce::Colour(0xff22d3ee), 3);

    // Layer controls
    const juce::Colour layerCols[numLayers] = {
        juce::Colour(0xff22d3ee), juce::Colour(0xffa78bfa),
        juce::Colour(0xfffbbf24), juce::Colour(0xfff472b6)
    };
    const char* layerNames[numLayers] = { "L0 Beams", "L1 Atmos", "L2 Image", "L3 FX" };

    for (int i = 0; i < numLayers; ++i)
    {
        auto* lbl = new juce::Label();
        lbl->setText(layerNames[i], juce::dontSendNotification);
        lbl->setFont(juce::FontOptions(10.5f, juce::Font::bold));
        lbl->setColour(juce::Label::textColourId, layerCols[i]);
        addAndMakeVisible(*lbl);
        layerLabels[static_cast<size_t>(i)] = lbl;

        auto* sl = new juce::Slider();
        sl->setSliderStyle(juce::Slider::LinearHorizontal);
        sl->setTextBoxStyle(juce::Slider::TextBoxRight, false, 40, 16);
        sl->setRange(0.0, 1.0, 0.001);
        sl->setValue(1.0);
        sl->setColour(juce::Slider::trackColourId, layerCols[i].withAlpha(0.75f));
        sl->setColour(juce::Slider::thumbColourId, layerCols[i].brighter(0.25f));
        sl->setColour(juce::Slider::backgroundColourId, juce::Colour(0xff1e293b));
        sl->setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
        sl->setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        sl->onValueChange = [this, i, sl] { layerMix[static_cast<size_t>(i)].store(static_cast<float>(sl->getValue())); };
        addAndMakeVisible(*sl);
        layerMixSliders[static_cast<size_t>(i)] = sl;

        auto* solo = new juce::TextButton("S");
        solo->setClickingTogglesState(true);
        solo->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff334155));
        solo->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xfffacc15));
        solo->setColour(juce::TextButton::textColourOnId, juce::Colours::black);
        solo->onClick = [this, i, solo] { layerSolo[static_cast<size_t>(i)].store(solo->getToggleState()); };
        addAndMakeVisible(*solo);
        layerSoloBtns[static_cast<size_t>(i)] = solo;

        auto* mute = new juce::TextButton("M");
        mute->setClickingTogglesState(true);
        mute->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff334155));
        mute->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffef4444));
        mute->setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        mute->onClick = [this, i, mute] { layerMute[static_cast<size_t>(i)].store(mute->getToggleState()); };
        addAndMakeVisible(*mute);
        layerMuteBtns[static_cast<size_t>(i)] = mute;
    }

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

void MixerPanel::addStrip(const char* id, const juce::String& name, juce::Colour accent, int layer)
{
    Strip s;
    s.layer = layer;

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

void MixerPanel::applyLayers()
{
    // Determine if any layer is soloed
    bool anySolo = false;
    for (int i = 0; i < numLayers; ++i)
        if (layerSolo[static_cast<size_t>(i)].load())
            anySolo = true;

    for (auto& s : strips)
    {
        if (s.slider == nullptr) continue;

        auto* param = apvts.getParameter(s.slider->getName());
        if (param == nullptr) continue;

        const int L = s.layer;
        const float mix = layerMix[static_cast<size_t>(L)].load();
        const bool muted = layerMute[static_cast<size_t>(L)].load();
        const bool soloed = layerSolo[static_cast<size_t>(L)].load();

        float scale = mix;
        if (muted) scale = 0.0f;
        if (anySolo && !soloed) scale = 0.0f;

        // Apply to the parameter's current value (which the slider already reflects)
        const float baseVal = param->convertFrom0to1(param->getValue());
        const float scaled = baseVal * scale;
        const float norm = param->convertTo0to1(scaled);
        param->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, norm));
    }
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

    // Layer controls at the bottom
    auto layerArea = area.removeFromBottom(24 * numLayers + 8);
    for (int i = 0; i < numLayers; ++i)
    {
        auto row = layerArea.removeFromTop(24);
        if (layerLabels[static_cast<size_t>(i)] != nullptr)
            layerLabels[static_cast<size_t>(i)]->setBounds(row.removeFromLeft(70));
        if (layerMixSliders[static_cast<size_t>(i)] != nullptr)
            layerMixSliders[static_cast<size_t>(i)]->setBounds(row.removeFromLeft(row.getWidth() - 52));
        if (layerSoloBtns[static_cast<size_t>(i)] != nullptr)
            layerSoloBtns[static_cast<size_t>(i)]->setBounds(row.removeFromLeft(24).reduced(1));
        if (layerMuteBtns[static_cast<size_t>(i)] != nullptr)
            layerMuteBtns[static_cast<size_t>(i)]->setBounds(row.removeFromLeft(24).reduced(1));
    }

    // Master
    auto masterArea = area.removeFromBottom(56);
    masterArea.removeFromTop(8);
    auto masterRow = masterArea.removeFromTop(22);
    masterLabel.setBounds(masterRow.removeFromLeft(80));
    masterGain.setBounds(masterRow);

    auto btnRow = masterArea.removeFromTop(24);
    initBtn.setBounds(btnRow.removeFromLeft(100));

    // Strips in 2 columns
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
