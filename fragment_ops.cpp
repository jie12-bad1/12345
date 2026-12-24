#include "sr.h"
#include <algorithm>
#include <cmath>

namespace {
float blendFactorValue(BlendFactor f, const Vec4& src, const Vec4& dst) {
    switch (f) {
        case ZERO: return 0.0f;
        case ONE: return 1.0f;
        case SRC_ALPHA: return src.w;
        case ONE_MINUS_SRC_ALPHA: return 1.0f - src.w;
    }
    return 0.0f;
}

float clamp01(float v) {
    return std::clamp(v, 0.0f, 1.0f);
}
} // namespace

void perFragmentOperations(int x, int y, const Vec4& color, float depth,
                           FrameBuffer& fb, const PipelineState& s)
{
    if (x < 0 || y < 0 || x >= fb.width || y >= fb.height) return;

    // 1. 剪刀测试
    if (s.scissorTest) {
        if (x < s.scissor.x || x >= s.scissor.x + s.scissor.w ||
            y < s.scissor.y || y >= s.scissor.y + s.scissor.h) {
            return;
        }
    }

    size_t idx = static_cast<size_t>(y) * static_cast<size_t>(fb.width)
               + static_cast<size_t>(x);
    if (idx >= fb.depth.size() || idx >= fb.color.size()) return;

    // 2. 模板测试（简单相等测试）
    if (s.stencilTest && idx < fb.stencil.size()) {
        if (fb.stencil[idx] != s.stencilRef) return;
    }

    // 3. 深度测试
    if (s.depthTest) {
        float oldDepth = fb.depth[idx];
        bool pass = false;
        switch (s.depthFunc) {
            case LESS:   pass = depth < oldDepth; break;
            case LEQUAL: pass = depth <= oldDepth; break;
            case ALWAYS: pass = true; break;
        }
        if (!pass) return;
    }

    // 4. 混合
    Vec4 out = color;
    if (s.blendEnable) {
        Vec4 dst = fb.color[idx];
        float sf = blendFactorValue(s.srcFactor, color, dst);
        float df = blendFactorValue(s.dstFactor, color, dst);

        out.x = clamp01(color.x * sf + dst.x * df);
        out.y = clamp01(color.y * sf + dst.y * df);
        out.z = clamp01(color.z * sf + dst.z * df);
        out.w = clamp01(color.w * sf + dst.w * df);
    } else {
        out.x = clamp01(out.x);
        out.y = clamp01(out.y);
        out.z = clamp01(out.z);
        out.w = clamp01(out.w);
    }

    // 5. 写入帧缓冲
    fb.color[idx] = out;
    if (s.depthTest) fb.depth[idx] = depth;
}