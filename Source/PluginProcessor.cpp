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

    pGrainsAmount     = bind(ParamIDs::grainsAmount);
    pGrainsSize       = bind(ParamIDs::grainsSize);
    pGrainsSpeed      = bind(ParamIDs::grainsSpeed);

    pLightLeaksAmount = bind(ParamIDs::lightLeaksAmount);
    pLightLeaksWarmth = bind(ParamIDs::lightLeaksWarmth);
    pLightLeaksSpeed  = bind(ParamIDs::lightLeaksSpeed);

    pGeometryAmount   = bind(ParamIDs::geometryAmount);
    pGeometrySides    = bind(ParamIDs::geometrySides);
    pGeometrySpin     = bind(ParamIDs::geometrySpin);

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

    pRippleAmount     = bind(ParamIDs::rippleAmount);
    pRippleFreq       = bind(ParamIDs::rippleFreq);
    pRippleSpeed      = bind(ParamIDs::rippleSpeed);

    pLaserHue         = bind(ParamIDs::laserHue);
    pBezierHue        = bind(ParamIDs::bezierHue);
    pGrainsHue        = bind(ParamIDs::grainsHue);
    pLightLeaksHue    = bind(ParamIDs::lightLeaksHue);
    pGeometryHue      = bind(ParamIDs::geometryHue);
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

    addSync(ParamIDs::grainsAmount,     pGrainsAmount,     &VisualParamsSnapshot::grainsAmount);
    addSync(ParamIDs::grainsSize,       pGrainsSize,       &VisualParamsSnapshot::grainsSize);
    addSync(ParamIDs::grainsSpeed,      pGrainsSpeed,      &VisualParamsSnapshot::grainsSpeed);

    addSync(ParamIDs::lightLeaksAmount, pLightLeaksAmount, &VisualParamsSnapshot::lightLeaksAmount);
    addSync(ParamIDs::lightLeaksWarmth, pLightLeaksWarmth, &VisualParamsSnapshot::lightLeaksWarmth);
    addSync(ParamIDs::lightLeaksSpeed,  pLightLeaksSpeed,  &VisualParamsSnapshot::lightLeaksSpeed);

    addSync(ParamIDs::geometryAmount,   pGeometryAmount,   &VisualParamsSnapshot::geometryAmount);
    addSync(ParamIDs::geometrySides,    pGeometrySides,    &VisualParamsSnapshot::geometrySides);
    addSync(ParamIDs::geometrySpin,     pGeometrySpin,     &VisualParamsSnapshot::geometrySpin);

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

    addSync(ParamIDs::rippleAmount,     pRippleAmount,     &VisualParamsSnapshot::rippleAmount);
    addSync(ParamIDs::rippleFreq,       pRippleFreq,       &VisualParamsSnapshot::rippleFreq);
    addSync(ParamIDs::rippleSpeed,      pRippleSpeed,      &VisualParamsSnapshot::rippleSpeed);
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
            case 1:
            case 6:
                std::copy_n(ch0, numSamples, monoScratch.data());
                break;

            case 2:
            case 7:
                std::copy_n(ch1, numSamples, monoScratch.data());
                break;

            case 4:
                for (int i = 0; i < numSamples; ++i)
                    monoScratch[static_cast<size_t>(i)] = 0.5f * (ch0[i] - ch1[i]);
                break;

            case 0:
            case 3:
            case 5:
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

    s.grainsAmount     = ld(pGrainsAmount);
    s.grainsSize       = ld(pGrainsSize);
    s.grainsSpeed      = ld(pGrainsSpeed);

    s.lightLeaksAmount = ld(pLightLeaksAmount);
    s.lightLeaksWarmth = ld(pLightLeaksWarmth);
    s.lightLeaksSpeed  = ld(pLightLeaksSpeed);

    s.geometryAmount   = ld(pGeometryAmount);
    s.geometrySides    = ld(pGeometrySides);
    s.geometrySpin     = ld(pGeometrySpin);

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

    s.rippleAmount     = ld(pRippleAmount);
    s.rippleFreq       = ld(pRippleFreq);
    s.rippleSpeed      = ld(pRippleSpeed);

    s.laserHue         = ld(pLaserHue);
    s.bezierHue        = ld(pBezierHue);
    s.grainsHue        = ld(pGrainsHue);
    s.lightLeaksHue    = ld(pLightLeaksHue);
    s.geometryHue      = ld(pGeometryHue);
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
