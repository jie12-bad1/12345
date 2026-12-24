#include "sr/framebuffer.h"
#include <cstddef>

void FrameBuffer::clear(Vec4 c, float d, uint8_t s) {
    std::size_t n = 0;
    if (width > 0 && height > 0) {
        n = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    }

    color.assign(n, c);
    depth.assign(n, d);
    stencil.assign(n, s);
}