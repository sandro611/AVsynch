#include "EffectControlsPanel.h"
#include "Parameters.h"

EffectCard::EffectCard(juce::AudioProcessorValueTreeState& apvts,
                       const juce::String& title,
                       juce::Colour accent,
                       const char* p1Id, const juce::String& p1Label,
                       const char* p2Id, const juce::String& p2Label,
                       const char* p3Id, const juce::String& p3Label)
    : cardTitle(title), accentColour(accent)
{
    const char* ids[3] = { p1Id, p2Id, p3Id };
    const juce::String labels[3] = { p1Label, p2Label, p3Label };

    for (int i = 0; i < 3; ++i)
    {
        auto& r = rows[static_cast<size_t>(i)];

        r.label.setText(labels[i], juce::dontSendNotification);
        r.label.setFont(juce::FontOptions(12.0f));
        r.label.setColour(juce::Label::textColourId, juce::Colour(0xffcbd5e1));
        addAndMakeVisible(r.label);

        r.slider.setSliderStyle(juce::Slider::LinearHorizontal);
        r.slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 48, 18);
        r.slider.setColour(juce::Slider::trackColourId, accent.withAlpha(0.75f));
        r.slider.setColour(juce::Slider::thumbColourId, accent.brighter(0.25f));
        r.slider.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff1e293b));
        r.slider.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
        r.slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible(r.slider);

        r.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, ids[i], r.slider);

        r.syncBtn.setClickingTogglesState(true);
        r.syncBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff334155));
        r.syncBtn.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xfff59e0b));
        r.syncBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff94a3b8));
        r.syncBtn.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
        addAndMakeVisible(r.syncBtn);

        r.syncAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            apvts, ParamIDs::syncIdFor(ids[i]), r.syncBtn);

        r.srcBox.addItemList(juce::StringArray(ParamIDs::syncSourceNames, ParamIDs::numSyncSources), 1);
        r.srcBox.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff1e293b));
        r.srcBox.setColour(juce::ComboBox::textColourId, juce::Colour(0xffcbd5e1));
        r.srcBox.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff334155));
        r.srcBox.setColour(juce::ComboBox::arrowColourId, juce::Colour(0xff94a3b8));
        addAndMakeVisible(r.srcBox);

        r.srcAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, ParamIDs::srcIdFor(ids[i]), r.srcBox);
    }
}

void EffectCard::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(2.0f);
    g.setColour(juce::Colour(0xff111827));
    g.fillRoundedRectangle(bounds, 7.0f);

    g.setColour(accentColour.withAlpha(0.35f));
    g.drawRoundedRectangle(bounds, 7.0f, 1.0f);

    g.setColour(accentColour);
    g.fillRoundedRectangle(bounds.getX() + 6.0f, bounds.getY() + 7.0f, 3.0f, 14.0f, 1.5f);

    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(13.5f, juce::Font::bold));
    g.drawText(cardTitle, static_cast<int>(bounds.getX()) + 15, static_cast<int>(bounds.getY()) + 4,
               static_cast<int>(bounds.getWidth()) - 20, 20, juce::Justification::centredLeft);
}

void EffectCard::resized()
{
    auto area = getLocalBounds().reduced(10, 6);
    area.removeFromTop(22);

    const int rowH = 22;
    for (auto& r : rows)
    {
        auto rowArea = area.removeFromTop(rowH);
        r.label.setBounds(rowArea.removeFromLeft(95));

        auto srcArea  = rowArea.removeFromRight(58);
        auto syncArea = rowArea.removeFromRight(40);
        r.slider.setBounds(rowArea);
        r.syncBtn.setBounds(syncArea.reduced(1, 1));
        r.srcBox.setBounds(srcArea.reduced(1, 1));

        area.removeFromTop(2);
    }
}

EffectControlsPanel::EffectControlsPanel(juce::AudioProcessorValueTreeState& apvts)
{
    auto setupTab = [this](juce::TextButton& btn, int cat)
    {
        btn.setClickingTogglesState(false);
        btn.onClick = [this, cat] { setCategoryFilter(cat); };
        addAndMakeVisible(btn);
    };

    setupTab(tabAll, 0);
    setupTab(tabGen, 1);
    setupTab(tabAtm, 2);
    setupTab(tabImg, 3);

    auto addCard = [this, &apvts](int cat, const juce::String& title, juce::Colour col,
                                  const char* id1, const char* l1,
                                  const char* id2, const char* l2,
                                  const char* id3, const char* l3)
    {
        CardEntry entry;
        entry.category = cat;
        entry.card = std::make_unique<EffectCard>(apvts, title, col, id1, l1, id2, l2, id3, l3);
        cardsContainer.addAndMakeVisible(*entry.card);
        cards.push_back(std::move(entry));
    };

    using namespace ParamIDs;
    const juce::Colour cCyan  (0xff22d3ee);
    const juce::Colour cPink  (0xfff472b6);
    const juce::Colour cAmber (0xfffbbf24);
    const juce::Colour cViolet(0xffa78bfa);

    addCard(1, "1. Laser",          cCyan,   laserAmount,      "Mix",        laserSpeed,       "Speed",     laserSpread,      "Spread");
    addCard(1, "2. Bezier Curve",   cCyan,   bezierAmount,     "Mix",        bezierThickness,  "Glow",      bezierHarmonics,  "Curves");
    addCard(1, "5. Geometry",       cPink,   geometryAmount,   "Mix",        geometrySides,    "Sides",     geometrySpin,     "Spin");
    addCard(1, "11. Wireframe",     cCyan,   wireframeAmount,  "Mix",        wireframeDensity, "Grid",      wireframeTilt,    "Tilt");

    addCard(2, "6. Clouds",         cViolet, cloudsAmount,     "Mix",        cloudsDensity,    "Density",   cloudsSpeed,      "Speed");
    addCard(2, "12. Thunder",       cCyan,   thunderAmount,    "Mix",        thunderBolts,     "Bolts",     thunderThresh,    "Trigger");
    addCard(2, "13. Fire",          cAmber,  fireAmount,       "Mix",        fireHeight,       "Height",    fireTurbulence,   "Turbulence");
    addCard(2, "14. Ripple",        cViolet, rippleAmount,     "Mix",        rippleFreq,       "Frequency", rippleSpeed,      "Speed");
    addCard(2, "4. Light Leaks",    cAmber,  lightLeaksAmount, "Mix",        lightLeaksWarmth, "Warmth",    lightLeaksSpeed,  "Speed");
    addCard(2, "3. Grains",         cPink,   grainsAmount,     "Mix",        grainsSize,       "Density",   grainsSpeed,      "Sparkle");

    addCard(3, "7. Uploaded Image", cAmber,  imageAmount,      "Mix",        imageScale,       "Zoom",      imageWarp,        "Audio Warp");
    addCard(3, "10. Depth Map DOF", cViolet, dofAmount,        "Blur Mix",   dofFocalDepth,    "Focal Plane",dofAperture,     "Aperture");
    addCard(3, "8. Solarize",       cPink,   solarizeAmount,   "Mix",        solarizeThresh,   "Threshold", solarizeHue,      "Hue Shift");
    addCard(3, "9. Heat Map",       cAmber,  heatMapAmount,    "Mix",        heatMapSens,      "Sensitivity",heatMapPalette,  "Palette");

    addCard(3, "15. Trails",        cCyan,   trailsAmount,     "Mix",        trailsDecay,      "Decay",     trailsDecay,      "Decay");

      // Category 1: Beams & Geo
    addCard(1, "1. Laser",          cCyan,   laserAmount,      "Mix",        laserSpeed,       "Speed",     laserSpread,      "Spread");
    addCard(1, "2. Bezier Curve",   cCyan,   bezierAmount,     "Mix",        bezierThickness,  "Glow",      bezierHarmonics,  "Curves");
    addCard(1, "5. Geometry 3D",    cPink,   geometryAmount,   "Mix",        geometrySides,    "Detail",    geometrySpin,     "Spin");
    addCard(1, "11. Wireframe",     cCyan,   wireframeAmount,  "Mix",        wireframeDensity, "Grid",      wireframeTilt,    "Tilt");

    // Category 2: Atmosphere & 3D
    addCard(2, "6. Clouds",         cViolet, cloudsAmount,     "Mix",        cloudsDensity,    "Density",   cloudsSpeed,      "Speed");
    addCard(2, "12. Thunder",       cCyan,   thunderAmount,    "Mix",        thunderBolts,     "Bolts",     thunderThresh,    "Trigger");
    addCard(2, "13. Fire",          cAmber,  fireAmount,       "Mix",        fireHeight,       "Height",    fireTurbulence,   "Turbulence");
    addCard(2, "14. Ripple",        cViolet, rippleAmount,     "Mix",        rippleFreq,       "Frequency", rippleSpeed,      "Speed");
    addCard(2, "4. Light Leaks",    cAmber,  lightLeaksAmount, "Mix",        lightLeaksWarmth, "Warmth",    lightLeaksSpeed,  "Speed");
    addCard(2, "3. Grains",         cPink,   grainsAmount,     "Mix",        grainsSize,       "Density",   grainsSpeed,      "Sparkle");

    // Category 3: Image & Post-FX
    addCard(3, "7. Uploaded Image", cAmber,  imageAmount,      "Mix",        imageScale,       "Zoom",      imageWarp,        "Audio Warp");
    addCard(3, "10. Depth Map DOF", cViolet, dofAmount,        "Blur Mix",   dofFocalDepth,    "Focal Plane",dofAperture,     "Aperture");
    addCard(3, "8. Solarize",       cPink,   solarizeAmount,   "Mix",        solarizeThresh,   "Threshold", solarizeHue,      "Hue Shift");
    addCard(3, "9. Heat Map",       cAmber,  heatMapAmount,    "Mix",        heatMapSens,      "Sensitivity",heatMapPalette,  "Palette");

    addCard(3, "15. Trails",        cCyan,   trailsAmount,     "Mix",        trailsDecay,      "Decay",     trailsDecay,      "Decay");

      // Extra cards exposing the new options (category 3 = Post-FX)
    addCard(3, "16. Laser Contrast", cCyan,  laserContrast, "Contrast", laserColorPick, "Colour", laserAmount, "Mix");
    addCard(3, "17. Bezier Contrast",cCyan,  bezierContrast,"Contrast", bezierAmount,   "Mix",    bezierThickness, "Glow");
    addCard(3, "18. Clouds Extra",   cViolet,cloudsSharpness,"Sharpness", cloudsColorMix, "Colour Mix", cloudsLayers, "Layers");
    addCard(3, "19. Clouds Contrast",cViolet,cloudsContrast,"Contrast", cloudsAmount,   "Mix",    cloudsDensity,   "Density");
    addCard(3, "20. Image Contrast", cAmber, imageContrast,  "Contrast", imageSaturation, "Saturation", imageBlur, "Blur");
    addCard(3, "21. Image FX",       cAmber, imageEdgeGlow,  "Edge Glow", imageInvert,   "Invert", imageTint,       "Tint");
    addCard(3, "22. Fire Contrast",  cAmber, fireContrast,   "Contrast", fireAmount,     "Mix",    fireHeight,      "Height");

    viewport.setViewedComponent(&cardsContainer, false);
    viewport.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport);

    setCategoryFilter(0);
}

void EffectControlsPanel::setCategoryFilter(int categoryIndex)
{
    activeCategory = categoryIndex;
    auto updateBtn = [categoryIndex](juce::TextButton& b, int id)
    {
        const bool active = (categoryIndex == id);
        b.setColour(juce::TextButton::buttonColourId, active ? juce::Colour(0xff0284c7) : juce::Colour(0xff1e293b));
        b.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    };
    updateBtn(tabAll, 0);
    updateBtn(tabGen, 1);
    updateBtn(tabAtm, 2);
    updateBtn(tabImg, 3);
    resized();
}

void EffectControlsPanel::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0b1120));
}

void EffectControlsPanel::resized()
{
    auto area = getLocalBounds().reduced(6);
    auto tabRow = area.removeFromTop(28);
    const int tw = tabRow.getWidth() / 4;
    tabAll.setBounds(tabRow.removeFromLeft(tw).reduced(2, 0));
    tabGen.setBounds(tabRow.removeFromLeft(tw).reduced(2, 0));
    tabAtm.setBounds(tabRow.removeFromLeft(tw).reduced(2, 0));
    tabImg.setBounds(tabRow.reduced(2, 0));

    area.removeFromTop(6);
    viewport.setBounds(area);

    const int cardW = std::max(200, area.getWidth() - 18);
    const int cardH = 104;
    int y = 0;

    for (auto& entry : cards)
    {
        const bool visible = (activeCategory == 0 || entry.category == activeCategory);
        entry.card->setVisible(visible);
        if (visible)
        {
            entry.card->setBounds(0, y, cardW, cardH);
            y += cardH + 6;
        }
    }
    cardsContainer.setSize(cardW, std::max(y, area.getHeight()));
}
