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

    // Uploaded image thread-safe access
    void setUploadedImage(const juce::Image& img, const juce::String& filePath);
    void clearUploadedImage();
    uint64_t getImageVersion() const noexcept { return imageVersion.load(std::memory_order_acquire); }
    juce::Image getUploadedImageCopy() const;
    juce::String getUploadedImagePath() const;

    // Uploaded video thread-safe access
    void setUploadedVideo(const juce::File& videoFile);
    void clearUploadedVideo();
    juce::File getUploadedVideoFile() const;
    bool hasUploadedVideo() const noexcept { return videoFileExists.load(std::memory_order_acquire); }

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

    // Cached atomic parameter pointers
    std::atomic<float>* pChannelSelect = nullptr;
    std::atomic<float>* pInputGain = nullptr;
    std::atomic<float>* pSmoothing = nullptr;
    std::atomic<float>* pBeatThreshold = nullptr;
    std::atomic<float>* pMasterBrightness = nullptr;
    std::atomic<float>* pMasterHue = nullptr;
    std::atomic<float>* pSyncDepth = nullptr;

    std::atomic<float>* pLaserAmount = nullptr;
    std::atomic<float>* pLaserSpeed = nullptr;
    std::atomic<float>* pLaserSpread = nullptr;

    std::atomic<float>* pBezierAmount = nullptr;
    std::atomic<float>* pBezierThickness = nullptr;
    std::atomic<float>* pBezierHarmonics = nullptr;

    std::atomic<float>* pGrainsAmount = nullptr;
    std::atomic<float>* pGrainsSize = nullptr;
    std::atomic<float>* pGrainsSpeed = nullptr;

    std::atomic<float>* pLightLeaksAmount = nullptr;
    std::atomic<float>* pLightLeaksWarmth = nullptr;
    std::atomic<float>* pLightLeaksSpeed = nullptr;

    std::atomic<float>* pGeometryAmount = nullptr;
    std::atomic<float>* pGeometrySides = nullptr;
    std::atomic<float>* pGeometrySpin = nullptr;

    std::atomic<float>* pCloudsAmount = nullptr;
    std::atomic<float>* pCloudsDensity = nullptr;
    std::atomic<float>* pCloudsSpeed = nullptr;

    std::atomic<float>* pImageAmount = nullptr;
    std::atomic<float>* pImageScale = nullptr;
    std::atomic<float>* pImageWarp = nullptr;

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

    std::atomic<float>* pRippleAmount = nullptr;
    std::atomic<float>* pRippleFreq = nullptr;
    std::atomic<float>* pRippleSpeed = nullptr;

    std::atomic<float>* pLaserHue = nullptr;
    std::atomic<float>* pBezierHue = nullptr;
    std::atomic<float>* pGrainsHue = nullptr;
    std::atomic<float>* pLightLeaksHue = nullptr;
    std::atomic<float>* pGeometryHue = nullptr;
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

    mutable juce::CriticalSection videoLock;
    juce::File uploadedVideoFile;
    std::atomic<bool> videoFileExists { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioSyncVisualizerProcessor)
};
