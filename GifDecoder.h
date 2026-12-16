#pragma once

#include <juce_graphics/juce_graphics.h>
#include <vector>
#include <cstdint>

struct GifAnimation
{
    std::vector<juce::Image> frames;
    std::vector<int> delaysMs;
    int width = 0, height = 0;
    bool valid = false;
};

class GifDecoder
{
public:
    static GifAnimation decode(const juce::File& file);
    static GifAnimation decode(const void* data, size_t size);
};