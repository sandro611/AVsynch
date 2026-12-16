#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <vector>

namespace ParamIDs
{
    // Global & Audio Sync
    inline constexpr const char* channelSelect    = "channelSelect";
    inline constexpr const char* inputGain        = "inputGain";
    inline constexpr const char* smoothing        = "smoothing";
    inline constexpr const char* beatThreshold    = "beatThreshold";
    inline constexpr const char* masterBrightness = "masterBrightness";
    inline constexpr const char* masterHue        = "masterHue";
    inline constexpr const char* syncDepth        = "syncDepth";   // NEW: global audio-sync modulation depth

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

    // ---- NEW: per-effect colour (hue rotation, 0 = original palette) ----
    inline constexpr const char* laserHue         = "laserHue";
    inline constexpr const char* bezierHue        = "bezierHue";
    inline constexpr const char* grainsHue        = "grainsHue";
    inline constexpr const char* lightLeaksHue    = "lightLeaksHue";
    inline constexpr const char* geometryHue      = "geometryHue";
    inline constexpr const char* cloudsHue        = "cloudsHue";
    inline constexpr const char* wireframeHue     = "wireframeHue";
    inline constexpr const char* thunderHue       = "thunderHue";
    inline constexpr const char* fireHue          = "fireHue";
    inline constexpr const char* solarizeHueShift = "solarizeHueShift"; // extra rotation added to Solarize's own hue param
    inline constexpr const char* heatMapHue       = "heatMapHue";

    // ---- NEW: audio-sync helper IDs (suffixed per parameter) ----
    inline juce::String syncIdFor(const char* paramId)   { return juce::String(paramId) + "_sync"; }
    inline juce::String srcIdFor(const char* paramId)    { return juce::String(paramId) + "_src"; }

    // Audio sources available for per-parameter sync
    inline constexpr int numSyncSources = 6;
    inline const char* const syncSourceNames[numSyncSources] = { "Bass", "Mid", "High", "RMS", "Peak", "Beat" };
    enum SyncSource { bass = 0, mid, high, rms, peak, beat };
}

// Single source of truth for every sync-able effect parameter.
// Each entry automatically gets two companion parameters:
//   <id>_sync  (AudioParameterBool toggle button)
//   <id>_src   (AudioParameterChoice: Bass/Mid/High/RMS/Peak/Beat)
struct SyncableParamDesc
{
    const char* id;
    const char* name;
    float minV, maxV, defV, step;
};

inline const std::vector<SyncableParamDesc>& getSyncableParams()
{
    static const std::vector<SyncableParamDesc> list = {
        // 1. Laser
        { ParamIDs::laserAmount,      "Laser Mix",        0.0f, 1.5f, 0.65f, 0.001f },
        { ParamIDs::laserSpeed,       "Laser Speed",      0.0f, 3.0f, 1.0f,  0.001f },
        { ParamIDs::laserSpread,      "Laser Spread",     0.1f, 1.0f, 0.55f, 0.001f },
        // 2. Bezier Curve
        { ParamIDs::bezierAmount,     "Bezier Mix",       0.0f, 1.5f, 0.85f, 0.001f },
        { ParamIDs::bezierThickness,  "Bezier Glow",      0.1f, 1.0f, 0.45f, 0.001f },
        { ParamIDs::bezierHarmonics,  "Bezier Curves",    1.0f, 6.0f, 3.0f,  1.0f },
        // 3. Grains
        { ParamIDs::grainsAmount,     "Grains Mix",       0.0f, 1.0f, 0.25f, 0.001f },
        { ParamIDs::grainsSize,       "Grains Density",   0.1f, 1.0f, 0.45f, 0.001f },
        { ParamIDs::grainsSpeed,      "Grains Sparkle",   0.0f, 3.0f, 1.1f,  0.001f },
        // 4. Light Leaks
        { ParamIDs::lightLeaksAmount, "Light Leaks Mix",  0.0f, 1.5f, 0.35f, 0.001f },
        { ParamIDs::lightLeaksWarmth, "Leaks Warmth",     0.0f, 1.0f, 0.55f, 0.001f },
        { ParamIDs::lightLeaksSpeed,  "Leaks Speed",      0.0f, 3.0f, 0.7f,  0.001f },
        // 5. Geometry
        { ParamIDs::geometryAmount,   "Geometry Mix",     0.0f, 1.5f, 0.55f, 0.001f },
        { ParamIDs::geometrySides,    "Geometry Sides",   3.0f, 12.0f, 6.0f, 1.0f },
        { ParamIDs::geometrySpin,     "Geometry Spin",   -2.0f, 2.0f, 0.6f,  0.001f },
        // 6. Clouds
        { ParamIDs::cloudsAmount,     "Clouds Mix",       0.0f, 1.5f, 0.50f, 0.001f },
        { ParamIDs::cloudsDensity,    "Clouds Density",   0.1f, 1.0f, 0.55f, 0.001f },
        { ParamIDs::cloudsSpeed,      "Clouds Speed",     0.0f, 3.0f, 0.45f, 0.001f },
        // 7. Uploaded Image
        { ParamIDs::imageAmount,      "Image Mix",        0.0f, 1.5f, 0.90f, 0.001f },
        { ParamIDs::imageScale,       "Image Scale",      0.3f, 2.5f, 1.0f,  0.001f },
        { ParamIDs::imageWarp,        "Image Audio Warp", 0.0f, 1.0f, 0.35f, 0.001f },
        // 8. Solarize
        { ParamIDs::solarizeAmount,   "Solarize Mix",     0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::solarizeThresh,   "Solarize Thresh",  0.1f, 0.9f, 0.50f, 0.001f },
        { ParamIDs::solarizeHue,      "Solarize Hue",     0.0f, 1.0f, 0.30f, 0.001f },
        // 9. Heat Map
        { ParamIDs::heatMapAmount,    "Heat Map Mix",     0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::heatMapSens,      "Heat Sensitivity", 0.3f, 3.0f, 1.2f,  0.001f },
        { ParamIDs::heatMapPalette,   "Heat Palette",     0.0f, 1.0f, 0.0f,  0.001f },
        // 10. Depth Map DOF
        { ParamIDs::dofAmount,        "DOF Blur Mix",     0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::dofFocalDepth,    "DOF Focal Plane",  0.0f, 1.0f, 0.45f, 0.001f },
        { ParamIDs::dofAperture,      "DOF Aperture",     0.1f, 1.5f, 0.7f,  0.001f },
        // 11. Wireframe
        { ParamIDs::wireframeAmount,  "Wireframe Mix",    0.0f, 1.5f, 0.60f, 0.001f },
        { ParamIDs::wireframeDensity, "Wireframe Grid",   0.1f, 1.0f, 0.50f, 0.001f },
        { ParamIDs::wireframeTilt,    "Wireframe Tilt",   0.1f, 1.0f, 0.45f, 0.001f },
        // 12. Thunder
        { ParamIDs::thunderAmount,    "Thunder Mix",      0.0f, 1.5f, 0.40f, 0.001f },
        { ParamIDs::thunderBolts,     "Thunder Bolts",    1.0f, 5.0f, 2.0f,  1.0f },
        { ParamIDs::thunderThresh,    "Thunder Sens",     0.05f, 0.95f, 0.35f, 0.001f },
        // 13. Fire
        { ParamIDs::fireAmount,       "Fire Mix",         0.0f, 1.5f, 0.0f,  0.001f },
        { ParamIDs::fireHeight,       "Fire Height",      0.2f, 1.2f, 0.6f,  0.001f },
        { ParamIDs::fireTurbulence,   "Fire Turbulence",  0.1f, 1.5f, 0.6f,  0.001f },
        // 14. Ripple
        { ParamIDs::rippleAmount,     "Ripple Mix",       0.0f, 1.0f, 0.25f, 0.001f },
        { ParamIDs::rippleFreq,       "Ripple Freq",      0.1f, 1.0f, 0.45f, 0.001f },
        { ParamIDs::rippleSpeed,      "Ripple Speed",     0.1f, 3.0f, 1.0f,  0.001f },
    };
    return list;
}

inline const SyncableParamDesc* findSyncableParam(const char* id)
{
    for (const auto& d : getSyncableParams())
        if (juce::String(d.id) == id)
            return &d;
    return nullptr;
}

struct VisualParamsSnapshot
{
    float inputGain = 1.0f;
    float smoothing = 0.65f;
    float beatThreshold = 0.35f;
    float masterBrightness = 1.0f;
    float masterHue = 0.0f;
    float syncDepth = 0.6f; // NEW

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

    // NEW: per-effect colour hue rotations (0 = keep original palette)
    float laserHue = 0.0f, bezierHue = 0.0f, grainsHue = 0.0f;
    float lightLeaksHue = 0.0f, geometryHue = 0.0f, cloudsHue = 0.0f;
    float wireframeHue = 0.0f, thunderHue = 0.0f, fireHue = 0.0f;
    float solarizeHueShift = 0.0f, heatMapHue = 0.0f;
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
    addFloat(ParamIDs::syncDepth,        "Sync Depth",        0.0f, 1.0f, 0.6f);

    // Every effect parameter + its audio-sync companions (_sync toggle, _src source choice)
    for (const auto& d : getSyncableParams())
    {
        addFloat(d.id, d.name, d.minV, d.maxV, d.defV, d.step);

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ ParamIDs::syncIdFor(d.id), 1 },
            juce::String(d.name) + " Sync", false));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ ParamIDs::srcIdFor(d.id), 1 },
            juce::String(d.name) + " Sync Source",
            juce::StringArray(ParamIDs::syncSourceNames, ParamIDs::numSyncSources),
            0));
    }

    // Per-effect colour hue controls (0 = original palette)
    auto addHue = [&addFloat](const char* id, const char* name)
    {
        addFloat(id, name, 0.0f, 1.0f, 0.0f);
    };
    addHue(ParamIDs::laserHue,         "Laser Colour");
    addHue(ParamIDs::bezierHue,        "Bezier Colour");
    addHue(ParamIDs::grainsHue,        "Grains Colour");
    addHue(ParamIDs::lightLeaksHue,    "Leaks Colour");
    addHue(ParamIDs::geometryHue,      "Geometry Colour");
    addHue(ParamIDs::cloudsHue,        "Clouds Colour");
    addHue(ParamIDs::wireframeHue,     "Wireframe Colour");
    addHue(ParamIDs::thunderHue,       "Thunder Colour");
    addHue(ParamIDs::fireHue,          "Fire Colour");
    addHue(ParamIDs::solarizeHueShift, "Solarize Colour");
    addHue(ParamIDs::heatMapHue,       "HeatMap Colour");

    return { params.begin(), params.end() };
}
