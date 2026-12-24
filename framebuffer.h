#pragma once
#pragma once
#include <vector>
#include <cstdint>
#include "types.h"

struct FrameBuffer {
    int width = 0, height = 0;
    std::vector<Vec4>    color;
    std::vector<float>   depth;
    std::vector<uint8_t> stencil;

    void resize(int w, int h);
    void clear(Vec4 c, float d = 1e9f, uint8_t s = 0);
};