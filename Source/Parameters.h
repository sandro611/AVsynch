#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <vector>

namespace ParamIDs
{
    inline constexpr const char* channelSelect    = "channelSelect";
    inline constexpr const char* inputGain        = "inputGain";
    inline constexpr const char* smoothing        = "smoothing";
    inline constexpr const char* beatThreshold    = "beatThreshold";
    inline constexpr const char* masterBrightness = "masterBrightness";
    inline constexpr const char* masterHue        = "masterHue";
    inline constexpr const char* masterContrast   = "masterContrast";
    inline constexpr const char* masterSaturation = "masterSaturation";
    inline constexpr const char* reactSensitivity = "reactSensitivity";
    inline constexpr const char* sceneRotateX     = "sceneRotateX";
    inline constexpr const char* sceneRotateY     = "sceneRotateY";
    inline constexpr const char* sceneRotateZ     = "sceneRotateZ";
    inline constexpr const char* syncDepth        = "syncDepth";

    inline constexpr const char* trailsAmount     = "trailsAmount";
    inline constexpr const char* trailsDecay      = "trailsDecay";

    inline constexpr const char* laserAmount      = "laserAmount";
    inline constexpr const char* laserSpeed       = "laserSpeed";
    inline constexpr const char* laserSpread      = "laserSpread";
    inline constexpr const char* laserContrast    = "laserContrast";
    inline constexpr const char* laserColorPick   = "laserColorPick";

    inline constexpr const char* bezierAmount     = "bezierAmount";
    inline constexpr const char* bezierThickness  = "bezierThickness";
    inline constexpr const char* bezierHarmonics  = "bezierHarmonics";
    inline constexpr const char* bezierContrast   = "bezierContrast";

    inline constexpr const char* lightLeaksAmount = "lightLeaksAmount";
    inline constexpr const char* lightLeaksWarmth = "lightLeaksWarmth";
    inline constexpr const char* lightLeaksSpeed  = "lightLeaksSpeed";

    inline constexpr const char* cloudsAmount     = "cloudsAmount";
    inline constexpr const char* cloudsDensity    = "cloudsDensity";
    inline constexpr const char* cloudsSpeed      = "cloudsSpeed";
    inline constexpr const char* cloudsSharpness  = "cloudsSharpness";
    inline constexpr const char* cloudsColorMix   = "cloudsColorMix";
    inline constexpr const char* cloudsLayers     = "cloudsLayers";
    inline constexpr const char* cloudsContrast   = "cloudsContrast";

    inline constexpr const char* imageAmount        = "imageAmount";
    inline constexpr const char* imageScale         = "imageScale";
    inline constexpr const char* imageWarp          = "imageWarp";
    inline constexpr const char* imageContrast      = "imageContrast";
    inline constexpr const char* imageSaturation    = "imageSaturation";
    inline constexpr const char* imageBlur          = "imageBlur";
    inline constexpr const char* imageEdgeGlow      = "imageEdgeGlow";
    inline constexpr const char* imageInvert        = "imageInvert";
    inline constexpr const char* imageTint          = "imageTint";
    inline constexpr const char* imageParallaxX     = "imageParallaxX";
    inline constexpr const char* imageParallaxY     = "imageParallaxY";
    inline constexpr const char* imageParallaxDepth = "imageParallaxDepth";

    inline constexpr const char* solarizeAmount   = "solarizeAmount";
    inline constexpr const char* solarizeThresh   = "solarizeThresh";
    inline constexpr const char* solarizeHue      = "solarizeHue";

    inline constexpr const char* heatMapAmount    = "heatMapAmount";
    inline constexpr const char* heatMapSens      = "heatMapSens";
    inline constexpr const char* heatMapPalette   = "heatMapPalette";

    inline constexpr const char* dofAmount        = "dofAmount";
    inline constexpr const char* dofFocalDepth    = "dofFocalDepth";
    inline constexpr const char* dofAperture      = "dofAperture";

    inline constexpr const char* wireframeAmount  = "wireframeAmount";
    inline constexpr const char* wireframeDensity = "wireframeDensity";
    inline constexpr const char* wireframeTilt    = "wireframeTilt";

    inline constexpr const char* thunderAmount    = "thunderAmount";
    inline constexpr const char* thunderBolts     = "thunderBolts";
    inline constexpr const char* thunderThresh    = "thunderThresh";

    inline constexpr const char* fireAmount       = "fireAmount";
    inline constexpr const char* fireHeight       = "fireHeight";
    inline constexpr const char* fireTurbulence   = "fireTurbulence";
    inline constexpr const char* fireContrast     = "fireContrast";

    inline constexpr const char* glitchAmount     = "glitchAmount";
    inline constexpr const char* glitchBlock      = "glitchBlock";
    inline constexpr const char* glitchRGB        = "glitchRGB";
    inline constexpr const char* glitchSpeed      = "glitchSpeed";
    inline constexpr const char* glitchHue        = "glitchHue";

    inline constexpr const char* smearAmount      = "smearAmount";
    inline constexpr const char* smearDirection   = "smearDirection";
    inline constexpr const char* smearLength      = "smearLength";
    inline constexpr const char* smearHue         = "smearHue";

    inline constexpr const char* warpAmount       = "warpAmount";
    inline constexpr const char* warpScale        = "warpScale";
    inline constexpr const char* warpSpeed        = "warpSpeed";
    inline constexpr const char* warpHue          = "warpHue";

    inline constexpr const char* turbAmount       = "turbAmount";
    inline constexpr const char* turbScale        = "turbScale";
    inline constexpr const char* turbOctaves      = "turbOctaves";
    inline constexpr const char* turbSpeed        = "turbSpeed";
    inline constexpr const char* turbHue          = "turbHue";

    inline constexpr const char* lensAmount       = "lensAmount";
    inline constexpr const char* lensStrength     = "lensStrength";
    inline constexpr const char* lensChromatic    = "lensChromatic";
    inline constexpr const char* lensHue          = "lensHue";

    inline constexpr const char* kaleidoAmount    = "kaleidoAmount";
    inline constexpr const char* kaleidoSegments  = "kaleidoSegments";
    inline constexpr const char* kaleidoRotation  = "kaleidoRotation";
    inline constexpr const char* kaleidoZoom      = "kaleidoZoom";
    inline constexpr const char* kaleidoHue       = "kaleidoHue";

    inline constexpr const char* deconAmount      = "deconAmount";
    inline constexpr const char* deconBlock       = "deconBlock";
    inline constexpr const char* deconJitter      = "deconJitter";
    inline constexpr const char* deconColor       = "deconColor";
    inline constexpr const char* deconHue         = "deconHue";

    inline constexpr const char* maskAmount       = "maskAmount";
    inline constexpr const char* maskShape        = "maskShape";
    inline constexpr const char* maskSize         = "maskSize";
    inline constexpr const char* maskFeather      = "maskFeather";
    inline constexpr const char* maskInvert       = "maskInvert";
    inline constexpr const char* maskHue          = "maskHue";

    inline constexpr const char* wireWaveAmount   = "wireWaveAmount";
    inline constexpr const char* wireWaveFreq     = "wireWaveFreq";
    inline constexpr const char* wireWaveSpeed    = "wireWaveSpeed";

    inline constexpr const char* laserHue         = "laserHue";
    inline constexpr const char* bezierHue        = "bezierHue";
    inline constexpr const char* lightLeaksHue    = "lightLeaksHue";
    inline constexpr const char* cloudsHue        = "cloudsHue";
    inline constexpr const char* wireframeHue     = "wireframeHue";
    inline constexpr const char* thunderHue       = "thunderHue";
    inline constexpr const char* fireHue          = "fireHue";
    inline constexpr const char* solarizeHueShift = "solarizeHueShift";
    inline constexpr const char* heatMapHue       = "heatMapHue";

    inline juce::String syncIdFor(const char* paramId)   { return juce::String(paramId) + "_sync"; }
    inline juce::String srcIdFor(const char* paramId)    { return juce::String(paramId) + "_src"; }

    inline constexpr int numSyncSources = 6;
    inline const char* const syncSourceNames[numSyncSources] = { "Bass", "Mid", "High", "RMS", "Peak", "Beat" };
    enum SyncSource { bass = 0, mid, high, rms, peak, beat };
}

struct SyncableParamDesc
{
    const char* id;
    const char* name;
    float minV, maxV, defV, step;
};

inline const std::vector<SyncableParamDesc>& getSyncableParams()
{
    static const std::vector<SyncableParamDesc> list = {
        { ParamIDs::trailsAmount,     "Trails Mix",       0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::trailsDecay,      "Trails Decay",     0.0f, 0.99f, 0.85f, 0.001f },

        { ParamIDs::laserAmount,      "Laser Mix",        0.0f, 1.5f, 0.65f, 0.001f },
        { ParamIDs::laserSpeed,       "Laser Speed",      0.0f, 3.0f, 1.0f,  0.001f },
        { ParamIDs::laserSpread,      "Laser Spread",     0.1f, 1.0f, 0.55f, 0.001f },
        { ParamIDs::laserContrast,    "Laser Contrast",   0.3f, 2.5f, 1.0f,  0.001f },
        { ParamIDs::laserColorPick,   "Laser Colour",     0.0f, 1.0f, 0.30f, 0.001f },

        { ParamIDs::bezierAmount,     "Bezier Mix",       0.0f, 1.5f, 0.85f, 0.001f },
        { ParamIDs::bezierThickness,  "Bezier Glow",      0.1f, 1.0f, 0.45f, 0.001f },
        { ParamIDs::bezierHarmonics,  "Bezier Curves",    1.0f, 6.0f, 3.0f,  1.0f },
        { ParamIDs::bezierContrast,   "Bezier Contrast",  0.3f, 2.5f, 1.0f,  0.001f },

        { ParamIDs::lightLeaksAmount, "Light Leaks Mix",  0.0f, 1.5f, 0.35f, 0.001f },
        { ParamIDs::lightLeaksWarmth, "Leaks Warmth",     0.0f, 1.0f, 0.55f, 0.001f },
        { ParamIDs::lightLeaksSpeed,  "Leaks Speed",      0.0f, 3.0f, 0.7f,  0.001f },

        { ParamIDs::cloudsAmount,     "Clouds Mix",       0.0f, 1.5f, 0.50f, 0.001f },
        { ParamIDs::cloudsDensity,    "Clouds Density",   0.1f, 1.0f, 0.55f, 0.001f },
        { ParamIDs::cloudsSpeed,      "Clouds Speed",     0.0f, 3.0f, 0.45f, 0.001f },
        { ParamIDs::cloudsSharpness,  "Clouds Sharpness", 0.0f, 1.0f, 0.35f, 0.001f },
        { ParamIDs::cloudsColorMix,   "Clouds Colour Mix",0.0f, 1.0f, 0.50f, 0.001f },
        { ParamIDs::cloudsLayers,     "Clouds Layers",    1.0f, 5.0f, 3.0f,  1.0f },
        { ParamIDs::cloudsContrast,   "Clouds Contrast",  0.3f, 2.5f, 1.0f,  0.001f },

        { ParamIDs::imageAmount,        "Image Mix",        0.0f, 1.5f, 0.90f, 0.001f },
        { ParamIDs::imageScale,         "Image Scale",      0.3f, 2.5f, 1.0f,  0.001f },
        { ParamIDs::imageWarp,          "Image Audio Warp", 0.0f, 1.0f, 0.35f, 0.001f },
        { ParamIDs::imageContrast,      "Image Contrast",   0.3f, 2.5f, 1.0f,  0.001f },
        { ParamIDs::imageSaturation,    "Image Saturation", 0.0f, 2.0f, 1.0f,  0.001f },
        { ParamIDs::imageBlur,          "Image Blur",       0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::imageEdgeGlow,      "Image Edge Glow",  0.0f, 1.5f, 0.0f,  0.001f },
        { ParamIDs::imageInvert,        "Image Invert",     0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::imageTint,          "Image Tint",       0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::imageParallaxX,     "Parallax X",      -1.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::imageParallaxY,     "Parallax Y",      -1.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::imageParallaxDepth, "Parallax Depth",   0.0f, 1.0f, 0.5f,  0.001f },

        { ParamIDs::solarizeAmount,   "Solarize Mix",     0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::solarizeThresh,   "Solarize Thresh",  0.1f, 0.9f, 0.50f, 0.001f },
        { ParamIDs::solarizeHue,      "Solarize Hue",     0.0f, 1.0f, 0.30f, 0.001f },

        { ParamIDs::heatMapAmount,    "Heat Map Mix",     0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::heatMapSens,      "Heat Sensitivity", 0.3f, 3.0f, 1.2f,  0.001f },
        { ParamIDs::heatMapPalette,   "Heat Palette",     0.0f, 1.0f, 0.0f,  0.001f },

        { ParamIDs::dofAmount,        "DOF Blur Mix",     0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::dofFocalDepth,    "DOF Focal Plane",  0.0f, 1.0f, 0.45f, 0.001f },
        { ParamIDs::dofAperture,      "DOF Aperture",     0.1f, 1.5f, 0.7f,  0.001f },

        { ParamIDs::wireframeAmount,  "Wireframe Mix",    0.0f, 1.5f, 0.60f, 0.001f },
        { ParamIDs::wireframeDensity, "Wireframe Grid",   0.1f, 1.0f, 0.50f, 0.001f },
        { ParamIDs::wireframeTilt,    "Wireframe Tilt",   0.1f, 1.0f, 0.45f, 0.001f },

        { ParamIDs::thunderAmount,    "Thunder Mix",      0.0f, 1.5f, 0.40f, 0.001f },
        { ParamIDs::thunderBolts,     "Thunder Bolts",    1.0f, 5.0f, 2.0f,  1.0f },
        { ParamIDs::thunderThresh,    "Thunder Sens",     0.05f, 0.95f, 0.35f, 0.001f },

        { ParamIDs::fireAmount,       "Fire Mix",         0.0f, 1.5f, 0.0f,  0.001f },
        { ParamIDs::fireHeight,       "Fire Height",      0.2f, 1.2f, 0.6f,  0.001f },
        { ParamIDs::fireTurbulence,   "Fire Turbulence",  0.1f, 1.5f, 0.6f,  0.001f },
        { ParamIDs::fireContrast,     "Fire Contrast",    0.3f, 2.5f, 1.0f,  0.001f },

        { ParamIDs::glitchAmount,     "Glitch Mix",       0.0f, 1.5f, 0.0f,  0.001f },
        { ParamIDs::glitchBlock,      "Glitch Block",     0.05f, 0.8f, 0.30f, 0.001f },
        { ParamIDs::glitchRGB,        "Glitch RGB Split", 0.0f, 1.5f, 0.60f, 0.001f },
        { ParamIDs::glitchSpeed,      "Glitch Speed",     0.0f, 3.0f, 1.0f,  0.001f },
        { ParamIDs::glitchHue,        "Glitch Hue",       0.0f, 1.0f, 0.0f,  0.001f },

        { ParamIDs::smearAmount,      "Smear Mix",        0.0f, 1.5f, 0.0f,  0.001f },
        { ParamIDs::smearDirection,   "Smear Direction",  0.0f, 1.0f, 0.25f, 0.001f },
        { ParamIDs::smearLength,      "Smear Length",     0.0f, 1.0f, 0.35f, 0.001f },
        { ParamIDs::smearHue,         "Smear Hue",        0.0f, 1.0f, 0.0f,  0.001f },

        { ParamIDs::warpAmount,       "Warp Mix",         0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::warpScale,        "Warp Scale",       0.5f, 8.0f, 2.5f,  0.001f },
        { ParamIDs::warpSpeed,        "Warp Speed",       0.0f, 3.0f, 0.6f,  0.001f },
        { ParamIDs::warpHue,          "Warp Hue",         0.0f, 1.0f, 0.0f,  0.001f },

        { ParamIDs::turbAmount,       "Turbulence Mix",   0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::turbScale,        "Turbulence Scale", 1.0f, 16.0f, 5.0f, 0.001f },
        { ParamIDs::turbOctaves,      "Turbulence Octaves",1.0f, 5.0f, 3.0f, 1.0f },
        { ParamIDs::turbSpeed,        "Turbulence Speed", 0.0f, 3.0f, 1.0f,  0.001f },
        { ParamIDs::turbHue,          "Turbulence Hue",   0.0f, 1.0f, 0.0f,  0.001f },

        { ParamIDs::lensAmount,       "Lens Mix",         0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::lensStrength,     "Lens Strength",   -1.0f, 1.0f, 0.4f,  0.001f },
        { ParamIDs::lensChromatic,    "Lens Chromatic",   0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::lensHue,          "Lens Hue",         0.0f, 1.0f, 0.0f,  0.001f },

        { ParamIDs::kaleidoAmount,    "Kaleido Mix",      0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::kaleidoSegments,  "Kaleido Segments", 3.0f, 24.0f, 6.0f, 1.0f },
        { ParamIDs::kaleidoRotation,  "Kaleido Rotation", 0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::kaleidoZoom,      "Kaleido Zoom",     0.5f, 3.0f, 1.0f,  0.001f },
        { ParamIDs::kaleidoHue,       "Kaleido Hue",      0.0f, 1.0f, 0.0f,  0.001f },

        { ParamIDs::deconAmount,     "Deconstruct Mix",   0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::deconBlock,      "Deconstruct Block", 0.02f, 0.4f, 0.08f, 0.001f },
        { ParamIDs::deconJitter,     "Deconstruct Jitter",0.0f, 1.0f, 0.5f,  0.001f },
        { ParamIDs::deconColor,      "Deconstruct Colour",0.0f, 1.0f, 0.5f,  0.001f },
        { ParamIDs::deconHue,        "Deconstruct Hue",   0.0f, 1.0f, 0.0f,  0.001f },

        { ParamIDs::maskAmount,      "Mask Mix",          0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::maskShape,       "Mask Shape",        0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::maskSize,        "Mask Size",         0.1f, 1.5f, 0.6f,  0.001f },
        { ParamIDs::maskFeather,     "Mask Feather",      0.0f, 1.0f, 0.15f, 0.001f },
        { ParamIDs::maskInvert,      "Mask Invert",       0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::maskHue,         "Mask Hue",          0.0f, 1.0f, 0.0f,  0.001f },

        { ParamIDs::wireWaveAmount,  "Wire Wave Mix",     0.0f, 1.0f, 0.0f,  0.001f },
        { ParamIDs::wireWaveFreq,    "Wire Wave Freq",    0.5f, 8.0f, 2.0f,  0.001f },
        { ParamIDs::wireWaveSpeed,   "Wire Wave Speed",   0.0f, 3.0f, 1.0f,  0.001f },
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
    float masterContrast = 1.0f;
    float masterSaturation = 1.0f;
    float reactSensitivity = 1.0f;
    float sceneRotateX = 0.0f;
    float sceneRotateY = 0.0f;
    float sceneRotateZ = 0.0f;
    float syncDepth = 0.6f;

    float trailsAmount = 0.0f;
    float trailsDecay = 0.85f;

    float laserAmount = 0.6f, laserSpeed = 1.0f, laserSpread = 0.5f;
    float laserContrast = 1.0f, laserColorPick = 0.30f;

    float bezierAmount = 0.8f, bezierThickness = 0.4f, bezierHarmonics = 3.0f, bezierContrast = 1.0f;

    float lightLeaksAmount = 0.3f, lightLeaksWarmth = 0.5f, lightLeaksSpeed = 0.7f;

    float cloudsAmount = 0.45f, cloudsDensity = 0.5f, cloudsSpeed = 0.4f;
    float cloudsSharpness = 0.35f, cloudsColorMix = 0.5f, cloudsLayers = 3.0f, cloudsContrast = 1.0f;

    float imageAmount = 0.85f, imageScale = 1.0f, imageWarp = 0.35f;
    float imageContrast = 1.0f, imageSaturation = 1.0f, imageBlur = 0.0f;
    float imageEdgeGlow = 0.0f, imageInvert = 0.0f, imageTint = 0.0f;
    float imageParallaxX = 0.0f, imageParallaxY = 0.0f, imageParallaxDepth = 0.5f;

    float solarizeAmount = 0.0f, solarizeThresh = 0.5f, solarizeHue = 0.25f;
    float heatMapAmount = 0.0f, heatMapSens = 1.0f, heatMapPalette = 0.0f;
    float dofAmount = 0.0f, dofFocalDepth = 0.45f, dofAperture = 0.6f;
    float wireframeAmount = 0.55f, wireframeDensity = 0.5f, wireframeTilt = 0.45f;
    float thunderAmount = 0.35f, thunderBolts = 2.0f, thunderThresh = 0.4f;
    float fireAmount = 0.0f, fireHeight = 0.5f, fireTurbulence = 0.5f, fireContrast = 1.0f;

    float glitchAmount = 0.0f, glitchBlock = 0.30f, glitchRGB = 0.60f, glitchSpeed = 1.0f, glitchHue = 0.0f;
    float smearAmount = 0.0f, smearDirection = 0.25f, smearLength = 0.35f, smearHue = 0.0f;

    float warpAmount = 0.0f, warpScale = 2.5f, warpSpeed = 0.6f, warpHue = 0.0f;
    float turbAmount = 0.0f, turbScale = 5.0f, turbOctaves = 3.0f, turbSpeed = 1.0f, turbHue = 0.0f;
    float lensAmount = 0.0f, lensStrength = 0.4f, lensChromatic = 0.0f, lensHue = 0.0f;
    float kaleidoAmount = 0.0f, kaleidoSegments = 6.0f, kaleidoRotation = 0.0f, kaleidoZoom = 1.0f, kaleidoHue = 0.0f;

    float deconAmount = 0.0f, deconBlock = 0.08f, deconJitter = 0.5f, deconColor = 0.5f, deconHue = 0.0f;
    float maskAmount = 0.0f, maskShape = 0.0f, maskSize = 0.6f, maskFeather = 0.15f, maskInvert = 0.0f, maskHue = 0.0f;
    float wireWaveAmount = 0.0f, wireWaveFreq = 2.0f, wireWaveSpeed = 1.0f;

    float laserHue = 0.0f, bezierHue = 0.0f;
    float lightLeaksHue = 0.0f;
    float cloudsHue = 0.0f;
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
            "Main Stereo (L+R)", "Main Ch 1 (Left)", "Main Ch 2 (Right)",
            "Main Mid (L+R)", "Main Side (L-R)",
            "Sidechain Mix (Aux)", "Sidechain Ch 1 (Aux L)", "Sidechain Ch 2 (Aux R)"
        }, 0));

    addFloat(ParamIDs::inputGain,        "Input Gain",        0.1f, 5.0f, 1.2f);
    addFloat(ParamIDs::smoothing,        "Smoothing",         0.05f, 0.95f, 0.65f);
    addFloat(ParamIDs::beatThreshold,    "Beat Threshold",    0.05f, 1.0f, 0.32f);
    addFloat(ParamIDs::masterBrightness, "Brightness",        0.2f, 2.5f, 1.05f);
    addFloat(ParamIDs::masterHue,        "Hue Shift",         0.0f, 1.0f, 0.0f);
    addFloat(ParamIDs::masterContrast,   "Contrast",          0.3f, 2.5f, 1.0f);
    addFloat(ParamIDs::masterSaturation, "Saturation",        0.0f, 2.0f, 1.0f);
    addFloat(ParamIDs::reactSensitivity, "Reactivity",        0.0f, 3.0f, 1.0f);
    addFloat(ParamIDs::sceneRotateX,     "Rotate X",         -1.0f, 1.0f, 0.0f);
    addFloat(ParamIDs::sceneRotateY,     "Rotate Y",         -1.0f, 1.0f, 0.0f);
    addFloat(ParamIDs::sceneRotateZ,     "Rotate Z",         -1.0f, 1.0f, 0.0f);
    addFloat(ParamIDs::syncDepth,        "Sync Depth",        0.0f, 1.0f, 0.6f);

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

    auto addHue = [&addFloat](const char* id, const char* name)
    {
        addFloat(id, name, 0.0f, 1.0f, 0.0f);
    };
    addHue(ParamIDs::laserHue,         "Laser Colour");
    addHue(ParamIDs::bezierHue,        "Bezier Colour");
    addHue(ParamIDs::lightLeaksHue,    "Leaks Colour");
    addHue(ParamIDs::cloudsHue,        "Clouds Colour");
    addHue(ParamIDs::wireframeHue,     "Wireframe Colour");
    addHue(ParamIDs::thunderHue,       "Thunder Colour");
    addHue(ParamIDs::fireHue,          "Fire Colour");
    addHue(ParamIDs::solarizeHueShift, "Solarize Colour");
    addHue(ParamIDs::heatMapHue,       "HeatMap Colour");

    return { params.begin(), params.end() };
}
