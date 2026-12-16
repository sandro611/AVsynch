#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>

AudioSyncVisualizerProcessor::AudioSyncVisualizerProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)
                         .withInput("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts(*this, nullptr, "PARAMS", createParameterLayout())
{
    auto bind = [this](const char* id) { return apvts.getRawParameterValue(id); };

    pChannelSelect    = bind(ParamIDs::channelSelect);
    pInputGain        = bind(ParamIDs::inputGain);
    pSmoothing        = bind(ParamIDs::smoothing);
    pBeatThreshold    = bind(ParamIDs::beatThreshold);
    pMasterBrightness = bind(ParamIDs::masterBrightness);
    pMasterHue        = bind(ParamIDs::masterHue);
    pMasterContrast   = bind(ParamIDs::masterContrast);
    pMasterSaturation = bind(ParamIDs::masterSaturation);
    pReactSensitivity = bind(ParamIDs::reactSensitivity);
    pSceneRotateX     = bind(ParamIDs::sceneRotateX);
    pSceneRotateY     = bind(ParamIDs::sceneRotateY);
    pSceneRotateZ     = bind(ParamIDs::sceneRotateZ);
    pSyncDepth        = bind(ParamIDs::syncDepth);

    pTrailsAmount     = bind(ParamIDs::trailsAmount);
    pTrailsDecay      = bind(ParamIDs::trailsDecay);

    pLaserAmount      = bind(ParamIDs::laserAmount);
    pLaserSpeed       = bind(ParamIDs::laserSpeed);
    pLaserSpread      = bind(ParamIDs::laserSpread);
    pLaserContrast    = bind(ParamIDs::laserContrast);
    pLaserColorPick   = bind(ParamIDs::laserColorPick);

    pBezierAmount     = bind(ParamIDs::bezierAmount);
    pBezierThickness  = bind(ParamIDs::bezierThickness);
    pBezierHarmonics  = bind(ParamIDs::bezierHarmonics);
    pBezierContrast   = bind(ParamIDs::bezierContrast);

    pLightLeaksAmount = bind(ParamIDs::lightLeaksAmount);
    pLightLeaksWarmth = bind(ParamIDs::lightLeaksWarmth);
    pLightLeaksSpeed  = bind(ParamIDs::lightLeaksSpeed);

    pCloudsAmount     = bind(ParamIDs::cloudsAmount);
    pCloudsDensity    = bind(ParamIDs::cloudsDensity);
    pCloudsSpeed      = bind(ParamIDs::cloudsSpeed);
    pCloudsSharpness  = bind(ParamIDs::cloudsSharpness);
    pCloudsColorMix   = bind(ParamIDs::cloudsColorMix);
    pCloudsLayers     = bind(ParamIDs::cloudsLayers);
    pCloudsContrast   = bind(ParamIDs::cloudsContrast);

    pImageAmount      = bind(ParamIDs::imageAmount);
    pImageScale       = bind(ParamIDs::imageScale);
    pImageWarp        = bind(ParamIDs::imageWarp);
    pImageContrast    = bind(ParamIDs::imageContrast);
    pImageSaturation  = bind(ParamIDs::imageSaturation);
    pImageBlur        = bind(ParamIDs::imageBlur);
    pImageEdgeGlow    = bind(ParamIDs::imageEdgeGlow);
    pImageInvert      = bind(ParamIDs::imageInvert);
    pImageTint        = bind(ParamIDs::imageTint);
    pImageParallaxX   = bind(ParamIDs::imageParallaxX);
    pImageParallaxY   = bind(ParamIDs::imageParallaxY);
    pImageParallaxDepth = bind(ParamIDs::imageParallaxDepth);

    pSolarizeAmount   = bind(ParamIDs::solarizeAmount);
    pSolarizeThresh   = bind(ParamIDs::solarizeThresh);
    pSolarizeHue      = bind(ParamIDs::solarizeHue);

    pHeatMapAmount    = bind(ParamIDs::heatMapAmount);
    pHeatMapSens      = bind(ParamIDs::heatMapSens);
    pHeatMapPalette   = bind(ParamIDs::heatMapPalette);

    pDofAmount        = bind(ParamIDs::dofAmount);
    pDofFocalDepth    = bind(ParamIDs::dofFocalDepth);
    pDofAperture      = bind(ParamIDs::dofAperture);

    pWireframeAmount  = bind(ParamIDs::wireframeAmount);
    pWireframeDensity = bind(ParamIDs::wireframeDensity);
    pWireframeTilt    = bind(ParamIDs::wireframeTilt);

    pThunderAmount    = bind(ParamIDs::thunderAmount);
    pThunderBolts     = bind(ParamIDs::thunderBolts);
    pThunderThresh    = bind(ParamIDs::thunderThresh);

    pFireAmount       = bind(ParamIDs::fireAmount);
    pFireHeight       = bind(ParamIDs::fireHeight);
    pFireTurbulence   = bind(ParamIDs::fireTurbulence);
    pFireContrast     = bind(ParamIDs::fireContrast);

    pGlitchAmount     = bind(ParamIDs::glitchAmount);
    pGlitchBlock      = bind(ParamIDs::glitchBlock);
    pGlitchRGB        = bind(ParamIDs::glitchRGB);
    pGlitchSpeed      = bind(ParamIDs::glitchSpeed);
    pGlitchHue        = bind(ParamIDs::glitchHue);

    pSmearAmount      = bind(ParamIDs::smearAmount);
    pSmearDirection   = bind(ParamIDs::smearDirection);
    pSmearLength      = bind(ParamIDs::smearLength);
    pSmearHue         = bind(ParamIDs::smearHue);

    pWarpAmount       = bind(ParamIDs::warpAmount);
    pWarpScale        = bind(ParamIDs::warpScale);
    pWarpSpeed        = bind(ParamIDs::warpSpeed);
    pWarpHue          = bind(ParamIDs::warpHue);

    pTurbAmount       = bind(ParamIDs::turbAmount);
    pTurbScale        = bind(ParamIDs::turbScale);
    pTurbOctaves      = bind(ParamIDs::turbOctaves);
    pTurbSpeed        = bind(ParamIDs::turbSpeed);
    pTurbHue          = bind(ParamIDs::turbHue);

    pLensAmount       = bind(ParamIDs::lensAmount);
    pLensStrength     = bind(ParamIDs::lensStrength);
    pLensChromatic    = bind(ParamIDs::lensChromatic);
    pLensHue          = bind(ParamIDs::lensHue);

    pKaleidoAmount    = bind(ParamIDs::kaleidoAmount);
    pKaleidoSegments  = bind(ParamIDs::kaleidoSegments);
    pKaleidoRotation  = bind(ParamIDs::kaleidoRotation);
    pKaleidoZoom      = bind(ParamIDs::kaleidoZoom);
    pKaleidoHue       = bind(ParamIDs::kaleidoHue);

    pDeconAmount      = bind(ParamIDs::deconAmount);
    pDeconBlock       = bind(ParamIDs::deconBlock);
    pDeconJitter      = bind(ParamIDs::deconJitter);
    pDeconColor       = bind(ParamIDs::deconColor);
    pDeconHue         = bind(ParamIDs::deconHue);

    pMaskAmount       = bind(ParamIDs::maskAmount);
    pMaskShape        = bind(ParamIDs::maskShape);
    pMaskSize         = bind(ParamIDs::maskSize);
    pMaskFeather      = bind(ParamIDs::maskFeather);
    pMaskInvert       = bind(ParamIDs::maskInvert);
    pMaskHue          = bind(ParamIDs::maskHue);

    pWireWaveAmount   = bind(ParamIDs::wireWaveAmount);
    pWireWaveFreq     = bind(ParamIDs::wireWaveFreq);
    pWireWaveSpeed    = bind(ParamIDs::wireWaveSpeed);

    pLaserHue         = bind(ParamIDs::laserHue);
    pBezierHue        = bind(ParamIDs::bezierHue);
    pLightLeaksHue    = bind(ParamIDs::lightLeaksHue);
    pCloudsHue        = bind(ParamIDs::cloudsHue);
    pWireframeHue     = bind(ParamIDs::wireframeHue);
    pThunderHue       = bind(ParamIDs::thunderHue);
    pFireHue          = bind(ParamIDs::fireHue);
    pSolarizeHueShift = bind(ParamIDs::solarizeHueShift);
    pHeatMapHue       = bind(ParamIDs::heatMapHue);

    auto addSync = [this](const char* id, std::atomic<float>* basePtr, float VisualParamsSnapshot::* field)
    {
        if (const auto* d = findSyncableParam(id))
        {
            syncSpecs.push_back({ basePtr,
                                  apvts.getRawParameterValue(ParamIDs::syncIdFor(id)),
                                  apvts.getRawParameterValue(ParamIDs::srcIdFor(id)),
                                  d->minV, d->maxV, field });
        }
        else
        {
            jassertfalse;
        }
    };

    addSync(ParamIDs::trailsAmount,     pTrailsAmount,     &VisualParamsSnapshot::trailsAmount);
    addSync(ParamIDs::trailsDecay,      pTrailsDecay,      &VisualParamsSnapshot::trailsDecay);

    addSync(ParamIDs::laserAmount,      pLaserAmount,      &VisualParamsSnapshot::laserAmount);
    addSync(ParamIDs::laserSpeed,       pLaserSpeed,       &VisualParamsSnapshot::laserSpeed);
    addSync(ParamIDs::laserSpread,      pLaserSpread,      &VisualParamsSnapshot::laserSpread);
    addSync(ParamIDs::laserContrast,    pLaserContrast,    &VisualParamsSnapshot::laserContrast);
    addSync(ParamIDs::laserColorPick,   pLaserColorPick,   &VisualParamsSnapshot::laserColorPick);

    addSync(ParamIDs::bezierAmount,     pBezierAmount,     &VisualParamsSnapshot::bezierAmount);
    addSync(ParamIDs::bezierThickness,  pBezierThickness,  &VisualParamsSnapshot::bezierThickness);
    addSync(ParamIDs::bezierHarmonics,  pBezierHarmonics,  &VisualParamsSnapshot::bezierHarmonics);
    addSync(ParamIDs::bezierContrast,   pBezierContrast,   &VisualParamsSnapshot::bezierContrast);

    addSync(ParamIDs::lightLeaksAmount, pLightLeaksAmount, &VisualParamsSnapshot::lightLeaksAmount);
    addSync(ParamIDs::lightLeaksWarmth, pLightLeaksWarmth, &VisualParamsSnapshot::lightLeaksWarmth);
    addSync(ParamIDs::lightLeaksSpeed,  pLightLeaksSpeed,  &VisualParamsSnapshot::lightLeaksSpeed);

    addSync(ParamIDs::cloudsAmount,     pCloudsAmount,     &VisualParamsSnapshot::cloudsAmount);
    addSync(ParamIDs::cloudsDensity,    pCloudsDensity,    &VisualParamsSnapshot::cloudsDensity);
    addSync(ParamIDs::cloudsSpeed,      pCloudsSpeed,      &VisualParamsSnapshot::cloudsSpeed);
    addSync(ParamIDs::cloudsSharpness,  pCloudsSharpness,  &VisualParamsSnapshot::cloudsSharpness);
    addSync(ParamIDs::cloudsColorMix,   pCloudsColorMix,   &VisualParamsSnapshot::cloudsColorMix);
    addSync(ParamIDs::cloudsLayers,     pCloudsLayers,     &VisualParamsSnapshot::cloudsLayers);
    addSync(ParamIDs::cloudsContrast,   pCloudsContrast,   &VisualParamsSnapshot::cloudsContrast);

    addSync(ParamIDs::imageAmount,      pImageAmount,      &VisualParamsSnapshot::imageAmount);
    addSync(ParamIDs::imageScale,       pImageScale,       &VisualParamsSnapshot::imageScale);
    addSync(ParamIDs::imageWarp,        pImageWarp,        &VisualParamsSnapshot::imageWarp);
    addSync(ParamIDs::imageContrast,    pImageContrast,    &VisualParamsSnapshot::imageContrast);
    addSync(ParamIDs::imageSaturation,  pImageSaturation,  &VisualParamsSnapshot::imageSaturation);
    addSync(ParamIDs::imageBlur,        pImageBlur,        &VisualParamsSnapshot::imageBlur);
    addSync(ParamIDs::imageEdgeGlow,    pImageEdgeGlow,    &VisualParamsSnapshot::imageEdgeGlow);
    addSync(ParamIDs::imageInvert,      pImageInvert,      &VisualParamsSnapshot::imageInvert);
    addSync(ParamIDs::imageTint,        pImageTint,        &VisualParamsSnapshot::imageTint);
    addSync(ParamIDs::imageParallaxX,   pImageParallaxX,   &VisualParamsSnapshot::imageParallaxX);
    addSync(ParamIDs::imageParallaxY,   pImageParallaxY,   &VisualParamsSnapshot::imageParallaxY);
    addSync(ParamIDs::imageParallaxDepth, pImageParallaxDepth, &VisualParamsSnapshot::imageParallaxDepth);

    addSync(ParamIDs::solarizeAmount,   pSolarizeAmount,   &VisualParamsSnapshot::solarizeAmount);
    addSync(ParamIDs::solarizeThresh,   pSolarizeThresh,   &VisualParamsSnapshot::solarizeThresh);
    addSync(ParamIDs::solarizeHue,      pSolarizeHue,      &VisualParamsSnapshot::solarizeHue);

    addSync(ParamIDs::heatMapAmount,    pHeatMapAmount,    &VisualParamsSnapshot::heatMapAmount);
    addSync(ParamIDs::heatMapSens,      pHeatMapSens,      &VisualParamsSnapshot::heatMapSens);
    addSync(ParamIDs::heatMapPalette,   pHeatMapPalette,   &VisualParamsSnapshot::heatMapPalette);

    addSync(ParamIDs::dofAmount,        pDofAmount,        &VisualParamsSnapshot::dofAmount);
    addSync(ParamIDs::dofFocalDepth,    pDofFocalDepth,    &VisualParamsSnapshot::dofFocalDepth);
    addSync(ParamIDs::dofAperture,      pDofAperture,      &VisualParamsSnapshot::dofAperture);

    addSync(ParamIDs::wireframeAmount,  pWireframeAmount,  &VisualParamsSnapshot::wireframeAmount);
    addSync(ParamIDs::wireframeDensity, pWireframeDensity, &VisualParamsSnapshot::wireframeDensity);
    addSync(ParamIDs::wireframeTilt,    pWireframeTilt,    &VisualParamsSnapshot::wireframeTilt);

    addSync(ParamIDs::thunderAmount,    pThunderAmount,    &VisualParamsSnapshot::thunderAmount);
    addSync(ParamIDs::thunderBolts,     pThunderBolts,     &VisualParamsSnapshot::thunderBolts);
    addSync(ParamIDs::thunderThresh,    pThunderThresh,    &VisualParamsSnapshot::thunderThresh);

    addSync(ParamIDs::fireAmount,       pFireAmount,       &VisualParamsSnapshot::fireAmount);
    addSync(ParamIDs::fireHeight,       pFireHeight,       &VisualParamsSnapshot::fireHeight);
    addSync(ParamIDs::fireTurbulence,   pFireTurbulence,   &VisualParamsSnapshot::fireTurbulence);
    addSync(ParamIDs::fireContrast,     pFireContrast,     &VisualParamsSnapshot::fireContrast);

    addSync(ParamIDs::glitchAmount,     pGlitchAmount,     &VisualParamsSnapshot::glitchAmount);
    addSync(ParamIDs::glitchBlock,      pGlitchBlock,      &VisualParamsSnapshot::glitchBlock);
    addSync(ParamIDs::glitchRGB,        pGlitchRGB,        &VisualParamsSnapshot::glitchRGB);
    addSync(ParamIDs::glitchSpeed,      pGlitchSpeed,      &VisualParamsSnapshot::glitchSpeed);
    addSync(ParamIDs::glitchHue,        pGlitchHue,        &VisualParamsSnapshot::glitchHue);

    addSync(ParamIDs::smearAmount,      pSmearAmount,      &VisualParamsSnapshot::smearAmount);
    addSync(ParamIDs::smearDirection,   pSmearDirection,   &VisualParamsSnapshot::smearDirection);
    addSync(ParamIDs::smearLength,      pSmearLength,      &VisualParamsSnapshot::smearLength);
    addSync(ParamIDs::smearHue,         pSmearHue,         &VisualParamsSnapshot::smearHue);

    addSync(ParamIDs::warpAmount,       pWarpAmount,       &VisualParamsSnapshot::warpAmount);
    addSync(ParamIDs::warpScale,        pWarpScale,        &VisualParamsSnapshot::warpScale);
    addSync(ParamIDs::warpSpeed,        pWarpSpeed,        &VisualParamsSnapshot::warpSpeed);
    addSync(ParamIDs::warpHue,          pWarpHue,          &VisualParamsSnapshot::warpHue);

    addSync(ParamIDs::turbAmount,       pTurbAmount,       &VisualParamsSnapshot::turbAmount);
    addSync(ParamIDs::turbScale,        pTurbScale,        &VisualParamsSnapshot::turbScale);
    addSync(ParamIDs::turbOctaves,      pTurbOctaves,      &VisualParamsSnapshot::turbOctaves);
    addSync(ParamIDs::turbSpeed,        pTurbSpeed,        &VisualParamsSnapshot::turbSpeed);
    addSync(ParamIDs::turbHue,          pTurbHue,          &VisualParamsSnapshot::turbHue);

    addSync(ParamIDs::lensAmount,       pLensAmount,       &VisualParamsSnapshot::lensAmount);
    addSync(ParamIDs::lensStrength,     pLensStrength,     &VisualParamsSnapshot::lensStrength);
    addSync(ParamIDs::lensChromatic,    pLensChromatic,    &VisualParamsSnapshot::lensChromatic);
    addSync(ParamIDs::lensHue,          pLensHue,          &VisualParamsSnapshot::lensHue);

    addSync(ParamIDs::kaleidoAmount,    pKaleidoAmount,    &VisualParamsSnapshot::kaleidoAmount);
    addSync(ParamIDs::kaleidoSegments,  pKaleidoSegments,  &VisualParamsSnapshot::kaleidoSegments);
    addSync(ParamIDs::kaleidoRotation,  pKaleidoRotation,  &VisualParamsSnapshot::kaleidoRotation);
    addSync(ParamIDs::kaleidoZoom,      pKaleidoZoom,      &VisualParamsSnapshot::kaleidoZoom);
    addSync(ParamIDs::kaleidoHue,       pKaleidoHue,       &VisualParamsSnapshot::kaleidoHue);

    addSync(ParamIDs::deconAmount,     pDeconAmount,     &VisualParamsSnapshot::deconAmount);
    addSync(ParamIDs::deconBlock,      pDeconBlock,      &VisualParamsSnapshot::deconBlock);
    addSync(ParamIDs::deconJitter,     pDeconJitter,     &VisualParamsSnapshot::deconJitter);
    addSync(ParamIDs::deconColor,      pDeconColor,      &VisualParamsSnapshot::deconColor);
    addSync(ParamIDs::deconHue,        pDeconHue,        &VisualParamsSnapshot::deconHue);

    addSync(ParamIDs::maskAmount,      pMaskAmount,      &VisualParamsSnapshot::maskAmount);
    addSync(ParamIDs::maskShape,       pMaskShape,       &VisualParamsSnapshot::maskShape);
    addSync(ParamIDs::maskSize,        pMaskSize,        &VisualParamsSnapshot::maskSize);
    addSync(ParamIDs::maskFeather,     pMaskFeather,     &VisualParamsSnapshot::maskFeather);
    addSync(ParamIDs::maskInvert,      pMaskInvert,      &VisualParamsSnapshot::maskInvert);
    addSync(ParamIDs::maskHue,         pMaskHue,         &VisualParamsSnapshot::maskHue);

    addSync(ParamIDs::wireWaveAmount,  pWireWaveAmount,  &VisualParamsSnapshot::wireWaveAmount);
    addSync(ParamIDs::wireWaveFreq,    pWireWaveFreq,    &VisualParamsSnapshot::wireWaveFreq);
    addSync(ParamIDs::wireWaveSpeed,   pWireWaveSpeed,   &VisualParamsSnapshot::wireWaveSpeed);
}

void AudioSyncVisualizerProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    analyzer.setSampleRate(sampleRate);
    monoScratch.resize(static_cast<size_t>(std::max(512, samplesPerBlock)), 0.0f);
}

void AudioSyncVisualizerProcessor::releaseResources()
{
}

bool AudioSyncVisualizerProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto mainIn  = layouts.getMainInputChannelSet();
    const auto mainOut = layouts.getMainOutputChannelSet();

    if (mainIn != mainOut)
        return false;

    if (mainIn != juce::AudioChannelSet::mono() && mainIn != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.inputBuses.size() > 1)
    {
        const auto scIn = layouts.inputBuses[1];
        if (!scIn.isDisabled() && scIn != juce::AudioChannelSet::mono() && scIn != juce::AudioChannelSet::stereo())
            return false;
    }

    return true;
}

void AudioSyncVisualizerProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
        return;

    if (static_cast<int>(monoScratch.size()) < numSamples)
        return;

    auto mainBus = getBusBuffer(buffer, true, 0);
    auto scBus   = (getBusCount(true) > 1) ? getBusBuffer(buffer, true, 1) : mainBus;

    const int mode = static_cast<int>(pChannelSelect->load(std::memory_order_relaxed) + 0.5f);
    const bool useSidechain = (mode >= 5) && (scBus.getNumChannels() > 0);
    const auto& srcBus = useSidechain ? scBus : mainBus;
    const int srcChans = srcBus.getNumChannels();

    if (srcChans > 0)
    {
        const float* ch0 = srcBus.getReadPointer(0);
        const float* ch1 = (srcChans > 1) ? srcBus.getReadPointer(1) : ch0;

        switch (mode)
        {
            case 1: case 6: std::copy_n(ch0, numSamples, monoScratch.data()); break;
            case 2: case 7: std::copy_n(ch1, numSamples, monoScratch.data()); break;
            case 4:
                for (int i = 0; i < numSamples; ++i)
                    monoScratch[static_cast<size_t>(i)] = 0.5f * (ch0[i] - ch1[i]);
                break;
            default:
                for (int i = 0; i < numSamples; ++i)
                    monoScratch[static_cast<size_t>(i)] = 0.5f * (ch0[i] + ch1[i]);
                break;
        }

        analyzer.pushSamples(monoScratch.data(), numSamples);
    }

    const int totalIn  = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    for (int ch = totalIn; ch < totalOut; ++ch)
        buffer.clear(ch, 0, numSamples);
}

VisualParamsSnapshot AudioSyncVisualizerProcessor::getVisualParamsSnapshot() const noexcept
{
    auto ld = [](const std::atomic<float>* p) { return p->load(std::memory_order_relaxed); };
    VisualParamsSnapshot s;
    s.inputGain        = ld(pInputGain);
    s.smoothing        = ld(pSmoothing);
    s.beatThreshold    = ld(pBeatThreshold);
    s.masterBrightness = ld(pMasterBrightness);
    s.masterHue        = ld(pMasterHue);
    s.masterContrast   = ld(pMasterContrast);
    s.masterSaturation = ld(pMasterSaturation);
    s.reactSensitivity = ld(pReactSensitivity);
    s.sceneRotateX     = ld(pSceneRotateX);
    s.sceneRotateY     = ld(pSceneRotateY);
    s.sceneRotateZ     = ld(pSceneRotateZ);
    s.syncDepth        = ld(pSyncDepth);

    s.trailsAmount     = ld(pTrailsAmount);
    s.trailsDecay      = ld(pTrailsDecay);

    s.laserAmount      = ld(pLaserAmount);
    s.laserSpeed       = ld(pLaserSpeed);
    s.laserSpread      = ld(pLaserSpread);
    s.laserContrast    = ld(pLaserContrast);
    s.laserColorPick   = ld(pLaserColorPick);

    s.bezierAmount     = ld(pBezierAmount);
    s.bezierThickness  = ld(pBezierThickness);
    s.bezierHarmonics  = ld(pBezierHarmonics);
    s.bezierContrast   = ld(pBezierContrast);

    s.lightLeaksAmount = ld(pLightLeaksAmount);
    s.lightLeaksWarmth = ld(pLightLeaksWarmth);
    s.lightLeaksSpeed  = ld(pLightLeaksSpeed);

    s.cloudsAmount     = ld(pCloudsAmount);
    s.cloudsDensity    = ld(pCloudsDensity);
    s.cloudsSpeed      = ld(pCloudsSpeed);
    s.cloudsSharpness  = ld(pCloudsSharpness);
    s.cloudsColorMix   = ld(pCloudsColorMix);
    s.cloudsLayers     = ld(pCloudsLayers);
    s.cloudsContrast   = ld(pCloudsContrast);

    s.imageAmount      = ld(pImageAmount);
    s.imageScale       = ld(pImageScale);
    s.imageWarp        = ld(pImageWarp);
    s.imageContrast    = ld(pImageContrast);
    s.imageSaturation  = ld(pImageSaturation);
    s.imageBlur        = ld(pImageBlur);
    s.imageEdgeGlow    = ld(pImageEdgeGlow);
    s.imageInvert      = ld(pImageInvert);
    s.imageTint        = ld(pImageTint);
    s.imageParallaxX   = ld(pImageParallaxX);
    s.imageParallaxY   = ld(pImageParallaxY);
    s.imageParallaxDepth = ld(pImageParallaxDepth);

    s.solarizeAmount   = ld(pSolarizeAmount);
    s.solarizeThresh   = ld(pSolarizeThresh);
    s.solarizeHue      = ld(pSolarizeHue);

    s.heatMapAmount    = ld(pHeatMapAmount);
    s.heatMapSens      = ld(pHeatMapSens);
    s.heatMapPalette   = ld(pHeatMapPalette);

    s.dofAmount        = ld(pDofAmount);
    s.dofFocalDepth    = ld(pDofFocalDepth);
    s.dofAperture      = ld(pDofAperture);

    s.wireframeAmount  = ld(pWireframeAmount);
    s.wireframeDensity = ld(pWireframeDensity);
    s.wireframeTilt    = ld(pWireframeTilt);

    s.thunderAmount    = ld(pThunderAmount);
    s.thunderBolts     = ld(pThunderBolts);
    s.thunderThresh    = ld(pThunderThresh);

    s.fireAmount       = ld(pFireAmount);
    s.fireHeight       = ld(pFireHeight);
    s.fireTurbulence   = ld(pFireTurbulence);
    s.fireContrast     = ld(pFireContrast);

    s.glitchAmount     = ld(pGlitchAmount);
    s.glitchBlock      = ld(pGlitchBlock);
    s.glitchRGB        = ld(pGlitchRGB);
    s.glitchSpeed      = ld(pGlitchSpeed);
    s.glitchHue        = ld(pGlitchHue);

    s.smearAmount      = ld(pSmearAmount);
    s.smearDirection   = ld(pSmearDirection);
    s.smearLength      = ld(pSmearLength);
    s.smearHue         = ld(pSmearHue);

    s.warpAmount       = ld(pWarpAmount);
    s.warpScale        = ld(pWarpScale);
    s.warpSpeed        = ld(pWarpSpeed);
    s.warpHue          = ld(pWarpHue);

    s.turbAmount       = ld(pTurbAmount);
    s.turbScale        = ld(pTurbScale);
    s.turbOctaves      = ld(pTurbOctaves);
    s.turbSpeed        = ld(pTurbSpeed);
    s.turbHue          = ld(pTurbHue);

    s.lensAmount       = ld(pLensAmount);
    s.lensStrength     = ld(pLensStrength);
    s.lensChromatic    = ld(pLensChromatic);
    s.lensHue          = ld(pLensHue);

    s.kaleidoAmount    = ld(pKaleidoAmount);
    s.kaleidoSegments  = ld(pKaleidoSegments);
    s.kaleidoRotation  = ld(pKaleidoRotation);
    s.kaleidoZoom      = ld(pKaleidoZoom);
    s.kaleidoHue       = ld(pKaleidoHue);

    s.deconAmount      = ld(pDeconAmount);
    s.deconBlock       = ld(pDeconBlock);
    s.deconJitter      = ld(pDeconJitter);
    s.deconColor       = ld(pDeconColor);
    s.deconHue         = ld(pDeconHue);

    s.maskAmount       = ld(pMaskAmount);
    s.maskShape        = ld(pMaskShape);
    s.maskSize         = ld(pMaskSize);
    s.maskFeather      = ld(pMaskFeather);
    s.maskInvert       = ld(pMaskInvert);
    s.maskHue          = ld(pMaskHue);

    s.wireWaveAmount   = ld(pWireWaveAmount);
    s.wireWaveFreq     = ld(pWireWaveFreq);
    s.wireWaveSpeed    = ld(pWireWaveSpeed);

    s.laserHue         = ld(pLaserHue);
    s.bezierHue        = ld(pBezierHue);
    s.lightLeaksHue    = ld(pLightLeaksHue);
    s.cloudsHue        = ld(pCloudsHue);
    s.wireframeHue     = ld(pWireframeHue);
    s.thunderHue       = ld(pThunderHue);
    s.fireHue          = ld(pFireHue);
    s.solarizeHueShift = ld(pSolarizeHueShift);
    s.heatMapHue       = ld(pHeatMapHue);

    const auto metrics = analyzer.getMetrics();
    auto sourceValue = [](int src, const AudioAnalyzer::Metrics& m) -> float
    {
        switch (src)
        {
            case ParamIDs::SyncSource::mid:  return m.mid;
            case ParamIDs::SyncSource::high: return m.high;
            case ParamIDs::SyncSource::rms:  return m.rms;
            case ParamIDs::SyncSource::peak: return m.peak;
            case ParamIDs::SyncSource::beat: return m.beat;
            case ParamIDs::SyncSource::bass:
            default:                          return m.bass;
        }
    };

    const float depth = std::clamp(s.syncDepth, 0.0f, 1.0f);
    for (const auto& sp : syncSpecs)
    {
        if (sp.syncOn->load(std::memory_order_relaxed) < 0.5f)
            continue;

        const int srcIdx = static_cast<int>(sp.src->load(std::memory_order_relaxed) + 0.5f);
        const float sig  = std::clamp(sourceValue(srcIdx, metrics), 0.0f, 1.0f);
        float v = (s.*sp.field) + (sp.maxV - (s.*sp.field)) * sig * depth;
        (s.*sp.field) = std::clamp(v, sp.minV, sp.maxV);
    }

    return s;
}

void AudioSyncVisualizerProcessor::setUploadedImage(const juce::Image& img, const juce::String& filePath)
{
    juce::Image converted = img;
    if (converted.isValid())
    {
        constexpr int maxDim = 2048;
        if (converted.getWidth() > maxDim || converted.getHeight() > maxDim)
        {
            const float scale = static_cast<float>(maxDim) / static_cast<float>(std::max(converted.getWidth(), converted.getHeight()));
            converted = converted.rescaled(
                std::max(1, juce::roundToInt(converted.getWidth() * scale)),
                std::max(1, juce::roundToInt(converted.getHeight() * scale)));
        }
        converted = converted.convertedToFormat(juce::Image::ARGB);
    }

    {
        const juce::ScopedLock sl(imageLock);
        uploadedImage = converted;
        uploadedImagePath = filePath;
    }
    imageVersion.fetch_add(1, std::memory_order_release);
}

void AudioSyncVisualizerProcessor::clearUploadedImage()
{
    {
        const juce::ScopedLock sl(imageLock);
        uploadedImage = {};
        uploadedImagePath.clear();
    }
    imageVersion.fetch_add(1, std::memory_order_release);
}

juce::Image AudioSyncVisualizerProcessor::getUploadedImageCopy() const
{
    const juce::ScopedLock sl(imageLock);
    return uploadedImage;
}

juce::String AudioSyncVisualizerProcessor::getUploadedImagePath() const
{
    const juce::ScopedLock sl(imageLock);
    return uploadedImagePath;
}

void AudioSyncVisualizerProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    {
        const juce::ScopedLock sl(imageLock);
        state.setProperty("uploadedImagePath", uploadedImagePath, nullptr);
    }
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void AudioSyncVisualizerProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml(*xml);
        const auto savedPath = tree.getProperty("uploadedImagePath").toString();
        apvts.replaceState(tree);

        if (savedPath.isNotEmpty())
        {
            juce::File f(savedPath);
            if (f.existsAsFile())
            {
                auto loaded = juce::ImageFileFormat::loadFrom(f);
                if (loaded.isValid())
                    setUploadedImage(loaded, savedPath);
            }
        }
    }
}

juce::AudioProcessorEditor* AudioSyncVisualizerProcessor::createEditor()
{
    return new AudioSyncVisualizerEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AudioSyncVisualizerProcessor();
}
