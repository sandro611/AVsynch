#pragma once

#include <juce_core/juce_core.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cstdint>

class AudioAnalyzer
{
public:
    static constexpr int fftOrder = 10;
    static constexpr int fftSize  = 1 << fftOrder; // 1024
    static constexpr int numBins  = fftSize / 2;   // 512
    static constexpr int fifoSize = 8192;

    struct Metrics
    {
        float rms  = 0.0f;
        float peak = 0.0f;
        float bass = 0.0f;
        float mid  = 0.0f;
        float high = 0.0f;
        float beat = 0.0f;
    };

    AudioAnalyzer();

    void setSampleRate(double sr) noexcept { sampleRate.store(sr, std::memory_order_relaxed); }

    // Called from audio thread (lock-free)
    void pushSamples(const float* data, int numSamples) noexcept;

    // Called from OpenGL render thread at ~60Hz
    void processAndPackTexture(float inputGain, float smoothing, float beatThreshold);

    const std::array<uint8_t, numBins * 2 * 4>& getTextureBytes() const noexcept { return textureRGBA; }
    Metrics getMetrics() const noexcept { return currentMetrics; }

    float getAtomicRMS() const noexcept  { return uiRms.load(std::memory_order_relaxed); }
    float getAtomicBeat() const noexcept { return uiBeat.load(std::memory_order_relaxed); }

private:
    juce::AbstractFifo fifo { fifoSize };
    std::array<float, fifoSize> fifoBuffer {};
    std::array<float, fftSize> timeRing {};
    int timeWritePos = 0;

    juce::dsp::FFT forwardFFT { fftOrder };
    juce::dsp::WindowingFunction<float> hannWindow { static_cast<size_t>(fftSize), juce::dsp::WindowingFunction<float>::hann };
    std::array<float, fftSize * 2> fftWorkData {};

    std::array<float, numBins> smoothedSpectrum {};
    std::array<float, numBins> peakHoldSpectrum {};
    std::array<float, numBins> prevSpectrum {};
    std::array<uint8_t, numBins * 2 * 4> textureRGBA {};

    std::atomic<double> sampleRate { 48000.0 };
    std::atomic<float>  uiRms  { 0.0f };
    std::atomic<float>  uiBeat { 0.0f };

    Metrics currentMetrics;
    float prevFluxEnergy = 0.0f;
};