#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_graphics/juce_graphics.h>
#include "Parameters.h"
#include "AudioAnalyzer.h"
#include <atomic>
#include <vector>

class AudioSyncVisualizerProcessor : public juce::AudioProcessor
{
public:
    AudioSyncVisualizerProcessor();
    ~AudioSyncVisualizerProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    AudioAnalyzer& getAudioAnalyzer() noexcept { return analyzer; }

    VisualParamsSnapshot getVisualParamsSnapshot() const noexcept;

    void setUploadedImage(const juce::Image& img, const juce::String& filePath);
    void clearUploadedImage();
    uint64_t getImageVersion() const noexcept { return imageVersion.load(std::memory_order_acquire); }
    juce::Image getUploadedImageCopy() const;
    juce::String getUploadedImagePath() const;

private:
    struct SyncSpec
    {
        std::atomic<float>* base;
        std::atomic<float>* syncOn;
        std::atomic<float>* src;
        float minV, maxV;
        float VisualParamsSnapshot::* field;
    };

    juce::AudioProcessorValueTreeState apvts;
    AudioAnalyzer analyzer;
    std::vector<float> monoScratch;

    std::atomic<float>* pChannelSelect = nullptr;
    std::atomic<float>* pInputGain = nullptr;
    std::atomic<float>* pSmoothing = nullptr;
    std::atomic<float>* pBeatThreshold = nullptr;
    std::atomic<float>* pMasterBrightness = nullptr;
    std::atomic<float>* pMasterHue = nullptr;
    std::atomic<float>* pMasterContrast = nullptr;
    std::atomic<float>* pMasterSaturation = nullptr;
    std::atomic<float>* pReactSensitivity = nullptr;
    std::atomic<float>* pSceneRotateX = nullptr;
    std::atomic<float>* pSceneRotateY = nullptr;
    std::atomic<float>* pSceneRotateZ = nullptr;
    std::atomic<float>* pSyncDepth = nullptr;

    std::atomic<float>* pTrailsAmount = nullptr;
    std::atomic<float>* pTrailsDecay = nullptr;

    std::atomic<float>* pLaserAmount = nullptr;
    std::atomic<float>* pLaserSpeed = nullptr;
    std::atomic<float>* pLaserSpread = nullptr;
    std::atomic<float>* pLaserContrast = nullptr;
    std::atomic<float>* pLaserColorPick = nullptr;

    std::atomic<float>* pBezierAmount = nullptr;
    std::atomic<float>* pBezierThickness = nullptr;
    std::atomic<float>* pBezierHarmonics = nullptr;
    std::atomic<float>* pBezierContrast = nullptr;

    std::atomic<float>* pLightLeaksAmount = nullptr;
    std::atomic<float>* pLightLeaksWarmth = nullptr;
    std::atomic<float>* pLightLeaksSpeed = nullptr;

    std::atomic<float>* pCloudsAmount = nullptr;
    std::atomic<float>* pCloudsDensity = nullptr;
    std::atomic<float>* pCloudsSpeed = nullptr;
    std::atomic<float>* pCloudsSharpness = nullptr;
    std::atomic<float>* pCloudsColorMix = nullptr;
    std::atomic<float>* pCloudsLayers = nullptr;
    std::atomic<float>* pCloudsContrast = nullptr;

    std::atomic<float>* pImageAmount = nullptr;
    std::atomic<float>* pImageScale = nullptr;
    std::atomic<float>* pImageWarp = nullptr;
    std::atomic<float>* pImageContrast = nullptr;
    std::atomic<float>* pImageSaturation = nullptr;
    std::atomic<float>* pImageBlur = nullptr;
    std::atomic<float>* pImageEdgeGlow = nullptr;
    std::atomic<float>* pImageInvert = nullptr;
    std::atomic<float>* pImageTint = nullptr;
    std::atomic<float>* pImageParallaxX = nullptr;
    std::atomic<float>* pImageParallaxY = nullptr;
    std::atomic<float>* pImageParallaxDepth = nullptr;

    std::atomic<float>* pSolarizeAmount = nullptr;
    std::atomic<float>* pSolarizeThresh = nullptr;
    std::atomic<float>* pSolarizeHue = nullptr;

    std::atomic<float>* pHeatMapAmount = nullptr;
    std::atomic<float>* pHeatMapSens = nullptr;
    std::atomic<float>* pHeatMapPalette = nullptr;

    std::atomic<float>* pDofAmount = nullptr;
    std::atomic<float>* pDofFocalDepth = nullptr;
    std::atomic<float>* pDofAperture = nullptr;

    std::atomic<float>* pWireframeAmount = nullptr;
    std::atomic<float>* pWireframeDensity = nullptr;
    std::atomic<float>* pWireframeTilt = nullptr;

    std::atomic<float>* pThunderAmount = nullptr;
    std::atomic<float>* pThunderBolts = nullptr;
    std::atomic<float>* pThunderThresh = nullptr;

    std::atomic<float>* pFireAmount = nullptr;
    std::atomic<float>* pFireHeight = nullptr;
    std::atomic<float>* pFireTurbulence = nullptr;
    std::atomic<float>* pFireContrast = nullptr;

    std::atomic<float>* pGlitchAmount = nullptr;
    std::atomic<float>* pGlitchBlock = nullptr;
    std::atomic<float>* pGlitchRGB = nullptr;
    std::atomic<float>* pGlitchSpeed = nullptr;
    std::atomic<float>* pGlitchHue = nullptr;

    std::atomic<float>* pSmearAmount = nullptr;
    std::atomic<float>* pSmearDirection = nullptr;
    std::atomic<float>* pSmearLength = nullptr;
    std::atomic<float>* pSmearHue = nullptr;

    std::atomic<float>* pWarpAmount = nullptr;
    std::atomic<float>* pWarpScale = nullptr;
    std::atomic<float>* pWarpSpeed = nullptr;
    std::atomic<float>* pWarpHue = nullptr;

    std::atomic<float>* pTurbAmount = nullptr;
    std::atomic<float>* pTurbScale = nullptr;
    std::atomic<float>* pTurbOctaves = nullptr;
    std::atomic<float>* pTurbSpeed = nullptr;
    std::atomic<float>* pTurbHue = nullptr;

    std::atomic<float>* pLensAmount = nullptr;
    std::atomic<float>* pLensStrength = nullptr;
    std::atomic<float>* pLensChromatic = nullptr;
    std::atomic<float>* pLensHue = nullptr;

    std::atomic<float>* pKaleidoAmount = nullptr;
    std::atomic<float>* pKaleidoSegments = nullptr;
    std::atomic<float>* pKaleidoRotation = nullptr;
    std::atomic<float>* pKaleidoZoom = nullptr;
    std::atomic<float>* pKaleidoHue = nullptr;

    std::atomic<float>* pDeconAmount = nullptr;
    std::atomic<float>* pDeconBlock = nullptr;
    std::atomic<float>* pDeconJitter = nullptr;
    std::atomic<float>* pDeconColor = nullptr;
    std::atomic<float>* pDeconHue = nullptr;

    std::atomic<float>* pMaskAmount = nullptr;
    std::atomic<float>* pMaskShape = nullptr;
    std::atomic<float>* pMaskSize = nullptr;
    std::atomic<float>* pMaskFeather = nullptr;
    std::atomic<float>* pMaskInvert = nullptr;
    std::atomic<float>* pMaskHue = nullptr;

    std::atomic<float>* pWireWaveAmount = nullptr;
    std::atomic<float>* pWireWaveFreq = nullptr;
    std::atomic<float>* pWireWaveSpeed = nullptr;

    std::atomic<float>* pLaserHue = nullptr;
    std::atomic<float>* pBezierHue = nullptr;
    std::atomic<float>* pLightLeaksHue = nullptr;
    std::atomic<float>* pCloudsHue = nullptr;
    std::atomic<float>* pWireframeHue = nullptr;
    std::atomic<float>* pThunderHue = nullptr;
    std::atomic<float>* pFireHue = nullptr;
    std::atomic<float>* pSolarizeHueShift = nullptr;
    std::atomic<float>* pHeatMapHue = nullptr;

    std::vector<SyncSpec> syncSpecs;

    mutable juce::CriticalSection imageLock;
    juce::Image uploadedImage;
    juce::String uploadedImagePath;
    std::atomic<uint64_t> imageVersion { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioSyncVisualizerProcessor)
};
