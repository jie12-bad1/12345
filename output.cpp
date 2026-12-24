// src/output.cpp
#include "sr/output.h"
#include "sr/framebuffer.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <string>

namespace {

    uint8_t toByte(float v) {
        v = std::clamp(v, 0.0f, 1.0f);
        long iv = std::lround(v * 255.0f);
        if (iv < 0) iv = 0;
        if (iv > 255) iv = 255;
        return static_cast<uint8_t>(iv);
    }

    void put16(std::ofstream& out, uint16_t v) {
        char b[2] = {
            static_cast<char>(v & 0xFFu),
            static_cast<char>((v >> 8) & 0xFFu)
        };
        out.write(b, 2);
    }

    void put32(std::ofstream& out, uint32_t v) {
        char b[4] = {
            static_cast<char>(v & 0xFFu),
            static_cast<char>((v >> 8) & 0xFFu),
            static_cast<char>((v >> 16) & 0xFFu),
            static_cast<char>((v >> 24) & 0xFFu)
        };
        out.write(b, 4);
    }

} // namespace

void savePPM(const FrameBuffer& fb, const std::string& path) {
    if (fb.width <= 0 || fb.height <= 0) {
        return;
    }
    if (fb.color.size() <
        static_cast<std::size_t>(fb.width) * static_cast<std::size_t>(fb.height)) {
        return;
    }

    std::ofstream out(path, std::ios::binary);
    if (!out) {
        return;
    }

    out << "P6\n" << fb.width << " " << fb.height << "\n255\n";

    for (int y = 0; y < fb.height; ++y) {
        for (int x = 0; x < fb.width; ++x) {
            const Vec4& c =
                fb.color[static_cast<std::size_t>(y) * fb.width + x];
            const uint8_t r = toByte(c.x);
            const uint8_t g = toByte(c.y);
            const uint8_t b = toByte(c.z);

            out.put(static_cast<char>(r));
            out.put(static_cast<char>(g));
            out.put(static_cast<char>(b));
        }
    }
}

void saveBMP(const FrameBuffer& fb, const std::string& path) {
    if (fb.width <= 0 || fb.height <= 0) {
        return;
    }
    if (fb.color.size() <
        static_cast<std::size_t>(fb.width) * static_cast<std::size_t>(fb.height)) {
        return;
    }

    std::ofstream out(path, std::ios::binary);
    if (!out) {
        return;
    }

    const int width = fb.width;
    const int height = fb.height;
    const uint32_t rowSize =
        (static_cast<uint32_t>(width) * 3u + 3u) & ~3u;
    const uint32_t imageSize = rowSize * static_cast<uint32_t>(height);
    const uint32_t fileSize = 14u + 40u + imageSize;

    // BITMAPFILEHEADER 14 bytes
    out.put('B');
    out.put('M');
    put32(out, fileSize);
    put16(out, 0);
    put16(out, 0);
    put32(out, 54u);

    // BITMAPINFOHEADER 40 bytes
    put32(out, 40u);
    put32(out, static_cast<uint32_t>(width));
    put32(out, static_cast<uint32_t>(height)); // positive: bottom-up
    put16(out, 1u);
    put16(out, 24u);
    put32(out, 0u);
    put32(out, imageSize);
    put32(out, 2835u);
    put32(out, 2835u);
    put32(out, 0u);
    put32(out, 0u);

    // BMP 24-bit 默认 bottom-up；FB 第 0 行是顶部，所以倒序写
    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            const Vec4& c =
                fb.color[static_cast<std::size_t>(y) * width + x];
            const uint8_t r = toByte(c.x);
            const uint8_t g = toByte(c.y);
            const uint8_t b = toByte(c.z);

            out.put(static_cast<char>(b));
            out.put(static_cast<char>(g));
            out.put(static_cast<char>(r));
        }

        const uint32_t written =
            static_cast<uint32_t>(width) * 3u;
        for (uint32_t p = written; p < rowSize; ++p) {
            out.put(0);
        }
    }
}