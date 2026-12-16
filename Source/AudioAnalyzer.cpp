#include "AudioAnalyzer.h"
#include <algorithm>
#include <cmath>

AudioAnalyzer::AudioAnalyzer()
{
    textureRGBA.fill(0);
    for (int i = 0; i < numBins * 2; ++i)
        textureRGBA[static_cast<size_t>(i) * 4 + 3] = 255;
}

void AudioAnalyzer::pushSamples(const float* data, int numSamples) noexcept
{
    if (data == nullptr || numSamples <= 0)
        return;

    const int toWrite = std::min(numSamples, fifoSize - 1);
    const auto scope = fifo.write(toWrite);

    if (scope.blockSize1 > 0)
        std::copy_n(data, scope.blockSize1, fifoBuffer.data() + scope.startIndex1);

    if (scope.blockSize2 > 0)
        std::copy_n(data + scope.blockSize1, scope.blockSize2, fifoBuffer.data() + scope.startIndex2);
}

void AudioAnalyzer::processAndPackTexture(float inputGain, float smoothing, float beatThreshold)
{
    const int ready = fifo.getNumReady();
    bool hasNewAudio = false;

    if (ready > 0)
    {
        hasNewAudio = true;
        const auto scope = fifo.read(ready);

        auto pushRing = [this](const float* src, int count)
        {
            for (int i = 0; i < count; ++i)
            {
                timeRing[static_cast<size_t>(timeWritePos)] = src[i];
                timeWritePos = (timeWritePos + 1) & (fftSize - 1);
            }
        };

        if (scope.blockSize1 > 0)
            pushRing(fifoBuffer.data() + scope.startIndex1, scope.blockSize1);
        if (scope.blockSize2 > 0)
            pushRing(fifoBuffer.data() + scope.startIndex2, scope.blockSize2);
    }

    // Extract contiguous time-domain frame & compute RMS/Peak
    float sumSq = 0.0f;
    float maxAbs = 0.0f;
    for (int i = 0; i < fftSize; ++i)
    {
        const float s = std::clamp(timeRing[static_cast<size_t>((timeWritePos + i) & (fftSize - 1))] * inputGain, -2.0f, 2.0f);
        fftWorkData[static_cast<size_t>(i)] = s;
        sumSq += s * s;
        maxAbs = std::max(maxAbs, std::abs(s));
    }

    const float rawRms = std::sqrt(sumSq / static_cast<float>(fftSize));

    // Apply Hann window and run 1024-pt real FFT
    hannWindow.multiplyWithWindowingTable(fftWorkData.data(), fftSize);
    std::fill(fftWorkData.begin() + fftSize, fftWorkData.end(), 0.0f);
    forwardFFT.performFrequencyOnlyForwardTransform(fftWorkData.data());

    const double sr = std::max(8000.0, sampleRate.load(std::memory_order_relaxed));
    const float binHz = static_cast<float>(sr) / static_cast<float>(fftSize);

    float bassAcc = 0.0f, midAcc = 0.0f, highAcc = 0.0f;
    int bassCount = 0, midCount = 0, highCount = 0;
    float flux = 0.0f;

    const float smoothCoeff = std::clamp(smoothing, 0.02f, 0.96f);

    for (int i = 0; i < numBins; ++i)
    {
        // Log-compressed magnitude normalized to [0, 1]
        const float mag = fftWorkData[static_cast<size_t>(i)] / static_cast<float>(fftSize / 4);
        const float dbNorm = std::clamp(std::log10(1.0f + mag * 14.0f) * 0.72f, 0.0f, 1.0f);

        const float prev = smoothedSpectrum[static_cast<size_t>(i)];
        const float attack = (dbNorm > prev) ? 0.25f : smoothCoeff;
        const float sm = prev * attack + dbNorm * (1.0f - attack);
        smoothedSpectrum[static_cast<size_t>(i)] = sm;

        peakHoldSpectrum[static_cast<size_t>(i)] = std::max(sm, peakHoldSpectrum[static_cast<size_t>(i)] * 0.975f);

        const float diff = std::max(0.0f, dbNorm - prevSpectrum[static_cast<size_t>(i)]);
        if (i < 160)
            flux += diff;
        prevSpectrum[static_cast<size_t>(i)] = dbNorm;

        const float freq = static_cast<float>(i) * binHz;
        if (freq < 180.0f)       { bassAcc += sm; ++bassCount; }
        else if (freq < 2600.0f) { midAcc  += sm; ++midCount;  }
        else                     { highAcc += sm; ++highCount; }
    }

    const float bassVal = (bassCount > 0) ? (bassAcc / static_cast<float>(bassCount)) : 0.0f;
    const float midVal  = (midCount  > 0) ? (midAcc  / static_cast<float>(midCount))  : 0.0f;
    const float highVal = (highCount > 0) ? (highAcc / static_cast<float>(highCount)) : 0.0f;

    // Spectral flux + low-end transient beat detector
    const float normFlux = flux * 0.08f + std::max(0.0f, bassVal - prevFluxEnergy) * 2.0f;
    prevFluxEnergy = prevFluxEnergy * 0.85f + bassVal * 0.15f;

    float beatVal = currentMetrics.beat * 0.86f;
    if (hasNewAudio && (normFlux > beatThreshold || maxAbs > (beatThreshold * 1.4f)))
        beatVal = 1.0f;

    currentMetrics.rms  = currentMetrics.rms  * smoothCoeff + rawRms * (1.0f - smoothCoeff);
    currentMetrics.peak = currentMetrics.peak * 0.82f + maxAbs * 0.18f;
    currentMetrics.bass = bassVal;
    currentMetrics.mid  = midVal;
    currentMetrics.high = highVal;
    currentMetrics.beat = std::clamp(beatVal, 0.0f, 1.0f);

    uiRms.store(std::clamp(currentMetrics.rms, 0.0f, 1.0f), std::memory_order_relaxed);
    uiBeat.store(currentMetrics.beat, std::memory_order_relaxed);

    // Pack 512x2 RGBA texture:
    // Row 0: Spectrum (R=smoothed, G=peakHold, B=instant delta)
    // Row 1: Waveform (R=signed wave [0..1], G=abs wave, B=0)
    auto toByte = [](float v) -> uint8_t
    {
        return static_cast<uint8_t>(std::clamp(v * 255.0f, 0.0f, 255.0f));
    };

    for (int i = 0; i < numBins; ++i)
    {
        const size_t idx0 = static_cast<size_t>(i) * 4;
        textureRGBA[idx0 + 0] = toByte(smoothedSpectrum[static_cast<size_t>(i)]);
        textureRGBA[idx0 + 1] = toByte(peakHoldSpectrum[static_cast<size_t>(i)]);
        textureRGBA[idx0 + 2] = toByte(prevSpectrum[static_cast<size_t>(i)]);
        textureRGBA[idx0 + 3] = 255;

        const float wSample = std::clamp(timeRing[static_cast<size_t>((timeWritePos + i * 2) & (fftSize - 1))] * inputGain, -1.0f, 1.0f);
        const size_t idx1 = static_cast<size_t>(numBins + i) * 4;
        textureRGBA[idx1 + 0] = toByte(wSample * 0.5f + 0.5f);
        textureRGBA[idx1 + 1] = toByte(std::abs(wSample));
        textureRGBA[idx1 + 2] = 0;
        textureRGBA[idx1 + 3] = 255;
    }
}