#include "GifDecoder.h"
#include <cstring>

namespace
{
    inline uint16_t rd16(const uint8_t* p) { return static_cast<uint16_t>(p[0] | (p[1] << 8)); }

    struct Reader
    {
        const uint8_t* data;
        size_t size;
        size_t pos = 0;
        bool ok() const { return pos <= size; }
        uint8_t u8() { return (pos < size) ? data[pos++] : 0; }
        uint16_t u16() { uint16_t v = rd16(data + pos); pos += 2; return v; }
        void skip(size_t n) { pos = std::min(size, pos + n); }
    };

    void lzwDecode(Reader& r, std::vector<uint8_t>& out, int minCodeSize, size_t expectedPixels)
    {
        const int clearCode = 1 << minCodeSize;
        const int endCode   = clearCode + 1;
        int codeSize = minCodeSize + 1;
        int nextCode = endCode + 1;

        std::vector<int> prefix(4096, -1);
        std::vector<uint8_t> suffix(4096, 0);
        for (int i = 0; i < clearCode; ++i) { prefix[i] = -1; suffix[i] = static_cast<uint8_t>(i); }

        std::vector<uint8_t> block;
        auto readByte = [&]() -> int
        {
            if (block.empty())
            {
                uint8_t n = r.u8();
                if (n == 0) return -1;
                block.resize(n);
                for (int i = 0; i < n; ++i) block[i] = r.u8();
            }
            uint8_t b = block.front();
            block.erase(block.begin());
            return b;
        };

        int bitBuf = 0, bitCnt = 0;
        auto readCode = [&]() -> int
        {
            while (bitCnt < codeSize)
            {
                int b = readByte();
                if (b < 0) return endCode;
                bitBuf |= (b << bitCnt);
                bitCnt += 8;
            }
            int code = bitBuf & ((1 << codeSize) - 1);
            bitBuf >>= codeSize;
            bitCnt -= codeSize;
            return code;
        };

        std::vector<uint8_t> stack;
        int prevCode = -1;

        while (out.size() < expectedPixels)
        {
            int code = readCode();
            if (code == clearCode)
            {
                codeSize = minCodeSize + 1;
                nextCode = endCode + 1;
                prevCode = -1;
                continue;
            }
            if (code == endCode) break;

            int c = code;
            stack.clear();
            if (c >= nextCode) { stack.push_back(0); c = prevCode; }
            while (c >= 0 && prefix[c] >= 0) { stack.push_back(suffix[c]); c = prefix[c]; }
            if (c >= 0) stack.push_back(suffix[c]);

            if (prevCode >= 0 && nextCode < 4096)
            {
                prefix[nextCode] = prevCode;
                suffix[nextCode] = stack.back();
                ++nextCode;
                if (nextCode == (1 << codeSize) && codeSize < 12) ++codeSize;
            }
            prevCode = code;

            for (auto it = stack.rbegin(); it != stack.rend(); ++it)
            {
                out.push_back(*it);
                if (out.size() >= expectedPixels) break;
            }
        }
    }
}

GifAnimation GifDecoder::decode(const juce::File& file)
{
    juce::MemoryBlock mb;
    if (!file.loadFileAsData(mb)) return {};
    return decode(mb.getData(), mb.getSize());
}

GifAnimation GifDecoder::decode(const void* data, size_t size)
{
    GifAnimation result;
    if (data == nullptr || size < 13) return result;

    Reader r{ static_cast<const uint8_t*>(data), size };
    char sig[6];
    std::memcpy(sig, r.data, 6); r.pos = 6;
    if (std::memcmp(sig, "GIF8", 4) != 0) return result;

    uint16_t screenW = r.u16();
    uint16_t screenH = r.u16();
    uint8_t packed   = r.u8();
    r.u8(); r.u8();
    result.width = screenW; result.height = screenH;

    std::vector<uint8_t> gct;
    if (packed & 0x80)
    {
        int n = 1 << ((packed & 0x07) + 1);
        gct.resize(n * 3);
        for (int i = 0; i < n * 3; ++i) gct[i] = r.u8();
    }

    juce::Image canvas(juce::Image::ARGB, screenW, screenH, true);
    {
        juce::Graphics g(canvas);
        g.fillAll(juce::Colours::transparentBlack);
    }

    int delayMs = 100;
    int disposal = 0;
    int transparentIdx = -1;
    bool hasPendingFrame = false;

    auto pushCanvas = [&]()
    {
        result.frames.push_back(canvas.createCopy());
        result.delaysMs.push_back(delayMs > 0 ? delayMs : 100);
        hasPendingFrame = false;
    };

    while (r.ok())
    {
        uint8_t block = r.u8();
        if (block == 0x3B) break;
        if (block == 0x21)
        {
            uint8_t label = r.u8();
            if (label == 0xF9)
            {
                uint8_t sz = r.u8();
                uint8_t gcePacked = r.u8();
                int d = r.u16();
                uint8_t trans = r.u8();
                r.u8();
                (void)sz;
                disposal = (gcePacked >> 2) & 0x07;
                transparentIdx = (gcePacked & 0x01) ? trans : -1;
                delayMs = d * 10;
            }
            else
            {
                while (true) { uint8_t n = r.u8(); if (n == 0) break; r.skip(n); }
            }
        }
        else if (block == 0x2C)
        {
            uint16_t left = r.u16();
            uint16_t top  = r.u16();
            uint16_t iw   = r.u16();
            uint16_t ih   = r.u16();
            uint8_t ipacked = r.u8();

            bool hasLct = (ipacked & 0x80) != 0;
            std::vector<uint8_t> lct;
            if (hasLct)
            {
                int n = 1 << ((ipacked & 0x07) + 1);
                lct.resize(n * 3);
                for (int i = 0; i < n * 3; ++i) lct[i] = r.u8();
            }
            const auto& ctable = hasLct ? lct : gct;

            uint8_t minCodeSize = r.u8();
            std::vector<uint8_t> indices;
            indices.reserve(static_cast<size_t>(iw) * ih);
            lzwDecode(r, indices, minCodeSize, static_cast<size_t>(iw) * ih);

            juce::Image sub(juce::Image::ARGB, iw, ih, true);
            juce::Image::BitmapData bd(sub, juce::Image::BitmapData::writeOnly);
            for (int y = 0; y < ih; ++y)
            {
                for (int x = 0; x < iw; ++x)
                {
                    size_t idx = static_cast<size_t>(y) * iw + x;
                    uint8_t ci = (idx < indices.size()) ? indices[idx] : 0;
                    uint8_t a = 255, rr = 0, gg = 0, bb = 0;
                    if (transparentIdx >= 0 && ci == transparentIdx) { a = 0; }
                    else if (ci * 3 + 2 < ctable.size())
                    {
                        rr = ctable[ci * 3 + 0];
                        gg = ctable[ci * 3 + 1];
                        bb = ctable[ci * 3 + 2];
                    }
                    bd.setPixelColour(x, y, juce::Colour(rr, gg, bb).withAlpha(a / 255.0f));
                }
            }

            {
                juce::Graphics g(canvas);
                g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);
                g.drawImageAt(sub, left, top);
            }
            hasPendingFrame = true;

            pushCanvas();

            if (disposal == 2)
            {
                juce::Graphics g(canvas);
                g.setColour(juce::Colours::transparentBlack);
                g.fillRect(left, top, iw, ih);
            }
            else if (disposal == 3)
            {
                juce::Graphics g(canvas);
                g.setColour(juce::Colours::transparentBlack);
                g.fillRect(left, top, iw, ih);
            }
        }
    }

    result.valid = !result.frames.empty();
    return result;
}