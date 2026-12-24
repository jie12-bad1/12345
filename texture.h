#pragma once
#pragma once
#include <vector>
#include "types.h"

class Texture2D {
public:
    enum Wrap { REPEAT, CLAMP_TO_EDGE };
    enum Filter { NEAREST, BILINEAR };

    Texture2D();
    Texture2D(int w, int h, std::vector<Vec4> pixels);

    Vec4 sample(Vec2 uv, Wrap w = REPEAT, Filter f = BILINEAR) const;

    int width()  const;
    int height() const;

private:
    int width_ = 0;
    int height_ = 0;
    std::vector<Vec4> pixels_;
};