#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace ParamIDs
{
    // Global & Audio Sync
    inline constexpr const char* channelSelect    = "channelSelect";
    inline constexpr const char* inputGain        = "inputGain";
    inline constexpr const char* smoothing        = "smoothing";
    inline constexpr const char* beatThreshold    = "beatThreshold";
    inline constexpr const char* masterBrightness = "masterBrightness";
    inline constexpr const char* masterHue        = "masterHue";

    // 1. Laser
    inline constexpr const char* laserAmount      = "laserAmount";
    inline constexpr const char* laserSpeed       = "laserSpeed";
    inline constexpr const char* laserSpread      = "laserSpread";

    // 2. Bezier Curve
    inline constexpr const char* bezierAmount     = "bezierAmount";
    inline constexpr const char* bezierThickness  = "bezierThickness";
    inline constexpr const char* bezierHarmonics  = "bezierHarmonics";

    // 3. Grains
    inline constexpr const char* grainsAmount     = "grainsAmount";
    inline constexpr const char* grainsSize       = "grainsSize";
    inline constexpr const char* grainsSpeed      = "grainsSpeed";

    // 4. Light Leaks
    inline constexpr const char* lightLeaksAmount = "lightLeaksAmount";
    inline constexpr const char* lightLeaksWarmth = "lightLeaksWarmth";
    inline constexpr const char* lightLeaksSpeed  = "lightLeaksSpeed";

    // 5. Geometry
    inline constexpr const char* geometryAmount   = "geometryAmount";
    inline constexpr const char* geometrySides    = "geometrySides";
    inline constexpr const char* geometrySpin     = "geometrySpin";

    // 6. Clouds
    inline constexpr const char* cloudsAmount     = "cloudsAmount";
    inline constexpr const char* cloudsDensity    = "cloudsDensity";
    inline constexpr const char* cloudsSpeed      = "cloudsSpeed";

    // 7. Uploaded Image
    inline constexpr const char* imageAmount      = "imageAmount";
    inline constexpr const char* imageScale       = "imageScale";
    inline constexpr const char* imageWarp        = "imageWarp";

    // 8. Solarize
    inline constexpr const char* solarizeAmount   = "solarizeAmount";
    inline constexpr const char* solarizeThresh   = "solarizeThresh";
    inline constexpr const char* solarizeHue      = "solarizeHue";

    // 9. Heat Map
    inline constexpr const char* heatMapAmount    = "heatMapAmount";
    inline constexpr const char* heatMapSens      = "heatMapSens";
    inline constexpr const char* heatMapPalette   = "heatMapPalette";

    // 10. Depth Map DOF
    inline constexpr const char* dofAmount        = "dofAmount";
    inline constexpr const char* dofFocalDepth    = "dofFocalDepth";
    inline constexpr const char* dofAperture      = "dofAperture";

    // 11. Wireframe
    inline constexpr const char* wireframeAmount  = "wireframeAmount";
    inline constexpr const char* wireframeDensity = "wireframeDensity";
    inline constexpr const char* wireframeTilt    = "wireframeTilt";

    // 12. Thunder
    inline constexpr const char* thunderAmount    = "thunderAmount";
    inline constexpr const char* thunderBolts     = "thunderBolts";
    inline constexpr const char* thunderThresh    = "thunderThresh";

    // 13. Fire
    inline constexpr const char* fireAmount       = "fireAmount";
    inline constexpr const char* fireHeight       = "fireHeight";
    inline constexpr const char* fireTurbulence   = "fireTurbulence";

    // 14. Ripple
    inline constexpr const char* rippleAmount     = "rippleAmount";
    inline constexpr const char* rippleFreq       = "rippleFreq";
    inline constexpr const char* rippleSpeed      = "rippleSpeed";
}

struct VisualParamsSnapshot
{
    float inputGain = 1.0f;
    float smoothing = 0.65f;
    float beatThreshold = 0.35f;
    float masterBrightness = 1.0f;
    float masterHue = 0.0f;

    float laserAmount = 0.6f, laserSpeed = 1.0f, laserSpread = 0.5f;
    float bezierAmount = 0.8f, bezierThickness = 0.4f, bezierHarmonics = 3.0f;
    float grainsAmount = 0.2f, grainsSize = 0.4f, grainsSpeed = 1.0f;
    float lightLeaksAmount = 0.3f, lightLeaksWarmth = 0.5f, lightLeaksSpeed = 0.7f;
    float geometryAmount = 0.5f, geometrySides = 6.0f, geometrySpin = 0.6f;
    float cloudsAmount = 0.45f, cloudsDensity = 0.5f, cloudsSpeed = 0.4f;
    float imageAmount = 0.85f, imageScale = 1.0f, imageWarp = 0.35f;
    float solarizeAmount = 0.0f, solarizeThresh = 0.5f, solarizeHue = 0.25f;
    float heatMapAmount = 0.0f, heatMapSens = 1.0f, heatMapPalette = 0.0f;
    float dofAmount = 0.0f, dofFocalDepth = 0.45f, dofAperture = 0.6f;
    float wireframeAmount = 0.55f, wireframeDensity = 0.5f, wireframeTilt = 0.45f;
    float thunderAmount = 0.35f, thunderBolts = 2.0f, thunderThresh = 0.4f;
    float fireAmount = 0.0f, fireHeight = 0.5f, fireTurbulence = 0.5f;
    float rippleAmount = 0.25f, rippleFreq = 0.5f, rippleSpeed = 1.0f;
};

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto addFloat = [&params](const char* id, const char* name, float minV, float maxV, float defV, float step = 0.001f)
    {
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ id, 1 }, name,
            juce::NormalisableRange<float>(minV, maxV, step), defV));
    };

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ ParamIDs::channelSelect, 1 }, "Audio Channel",
        juce::StringArray{
            "Main Stereo (L+R)",
            "Main Ch 1 (Left)",
            "Main Ch 2 (Right)",
            "Main Mid (L+R)",
            "Main Side (L-R)",
            "Sidechain Mix (Aux)",
            "Sidechain Ch 1 (Aux L)",
            "Sidechain Ch 2 (Aux R)"
        }, 0));

    addFloat(ParamIDs::inputGain,        "Input Gain",        0.1f, 5.0f, 1.2f);
    addFloat(ParamIDs::smoothing,        "Smoothing",         0.05f, 0.95f, 0.65f);
    addFloat(ParamIDs::beatThreshold,    "Beat Threshold",    0.05f, 1.0f, 0.32f);
    addFloat(ParamIDs::masterBrightness, "Brightness",        0.2f, 2.5f, 1.05f);
    addFloat(ParamIDs::masterHue,        "Hue Shift",         0.0f, 1.0f, 0.0f);

    // 1. Laser
    addFloat(ParamIDs::laserAmount,      "Laser Mix",         0.0f, 1.5f, 0.65f);
    addFloat(ParamIDs::laserSpeed,       "Laser Speed",       0.0f, 3.0f, 1.0f);
    addFloat(ParamIDs::laserSpread,      "Laser Spread",      0.1f, 1.0f, 0.55f);

    // 2. Bezier Curve
    addFloat(ParamIDs::bezierAmount,     "Bezier Mix",        0.0f, 1.5f, 0.85f);
    addFloat(ParamIDs::bezierThickness,  "Bezier Glow",       0.1f, 1.0f, 0.45f);
    addFloat(ParamIDs::bezierHarmonics,  "Bezier Curves",     1.0f, 6.0f, 3.0f, 1.0f);

    // 3. Grains
    addFloat(ParamIDs::grainsAmount,     "Grains Mix",        0.0f, 1.0f, 0.25f);
    addFloat(ParamIDs::grainsSize,       "Grains Density",    0.1f, 1.0f, 0.45f);
    addFloat(ParamIDs::grainsSpeed,      "Grains Sparkle",    0.0f, 3.0f, 1.1f);

    // 4. Light Leaks
    addFloat(ParamIDs::lightLeaksAmount, "Light Leaks Mix",   0.0f, 1.5f, 0.35f);
    addFloat(ParamIDs::lightLeaksWarmth, "Leaks Warmth",      0.0f, 1.0f, 0.55f);
    addFloat(ParamIDs::lightLeaksSpeed,  "Leaks Speed",       0.0f, 3.0f, 0.7f);

    // 5. Geometry
    addFloat(ParamIDs::geometryAmount,   "Geometry Mix",      0.0f, 1.5f, 0.55f);
    addFloat(ParamIDs::geometrySides,    "Geometry Sides",    3.0f, 12.0f, 6.0f, 1.0f);
    addFloat(ParamIDs::geometrySpin,     "Geometry Spin",     -2.0f, 2.0f, 0.6f);

    // 6. Clouds
    addFloat(ParamIDs::cloudsAmount,     "Clouds Mix",        0.0f, 1.5f, 0.50f);
    addFloat(ParamIDs::cloudsDensity,    "Clouds Density",    0.1f, 1.0f, 0.55f);
    addFloat(ParamIDs::cloudsSpeed,      "Clouds Speed",      0.0f, 3.0f, 0.45f);

    // 7. Uploaded Image
    addFloat(ParamIDs::imageAmount,      "Image Mix",         0.0f, 1.5f, 0.90f);
    addFloat(ParamIDs::imageScale,       "Image Scale",       0.3f, 2.5f, 1.0f);
    addFloat(ParamIDs::imageWarp,        "Image Audio Warp",  0.0f, 1.0f, 0.35f);

    // 8. Solarize
    addFloat(ParamIDs::solarizeAmount,   "Solarize Mix",      0.0f, 1.0f, 0.0f);
    addFloat(ParamIDs::solarizeThresh,   "Solarize Thresh",   0.1f, 0.9f, 0.50f);
    addFloat(ParamIDs::solarizeHue,      "Solarize Hue",      0.0f, 1.0f, 0.30f);

    // 9. Heat Map
    addFloat(ParamIDs::heatMapAmount,    "Heat Map Mix",      0.0f, 1.0f, 0.0f);
    addFloat(ParamIDs::heatMapSens,      "Heat Sensitivity",  0.3f, 3.0f, 1.2f);
    addFloat(ParamIDs::heatMapPalette,   "Heat Palette",      0.0f, 1.0f, 0.0f);

    // 10. Depth Map DOF
    addFloat(ParamIDs::dofAmount,        "DOF Blur Mix",      0.0f, 1.0f, 0.0f);
    addFloat(ParamIDs::dofFocalDepth,    "DOF Focal Plane",   0.0f, 1.0f, 0.45f);
    addFloat(ParamIDs::dofAperture,      "DOF Aperture",      0.1f, 1.5f, 0.7f);

    // 11. Wireframe
    addFloat(ParamIDs::wireframeAmount,  "Wireframe Mix",     0.0f, 1.5f, 0.60f);
    addFloat(ParamIDs::wireframeDensity, "Wireframe Grid",    0.1f, 1.0f, 0.50f);
    addFloat(ParamIDs::wireframeTilt,    "Wireframe Tilt",    0.1f, 1.0f, 0.45f);

    // 12. Thunder
    addFloat(ParamIDs::thunderAmount,    "Thunder Mix",       0.0f, 1.5f, 0.40f);
    addFloat(ParamIDs::thunderBolts,     "Thunder Bolts",     1.0f, 5.0f, 2.0f, 1.0f);
    addFloat(ParamIDs::thunderThresh,    "Thunder Sens",      0.05f, 0.95f, 0.35f);

    // 13. Fire
    addFloat(ParamIDs::fireAmount,       "Fire Mix",          0.0f, 1.5f, 0.0f);
    addFloat(ParamIDs::fireHeight,       "Fire Height",       0.2f, 1.2f, 0.6f);
    addFloat(ParamIDs::fireTurbulence,   "Fire Turbulence",   0.1f, 1.5f, 0.6f);

    // 14. Ripple
    addFloat(ParamIDs::rippleAmount,     "Ripple Mix",        0.0f, 1.0f, 0.25f);
    addFloat(ParamIDs::rippleFreq,       "Ripple Freq",       0.1f, 1.0f, 0.45f);
    addFloat(ParamIDs::rippleSpeed,      "Ripple Speed",      0.1f, 3.0f, 1.0f);

    return { params.begin(), params.end() };
}