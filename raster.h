#pragma once
#pragma once
#include "types.h"
#include "uniforms.h"
#include "framebuffer.h"

struct ScreenVertex {
    float sx = 0, sy = 0, sz = 0;
    float invW = 1.0f;
    Vec3 worldPos, worldNormal;
    Vec2 uv;
    Vec4 color;
};

void rasterizeTriangle(const ScreenVertex& v0, const ScreenVertex& v1,
    const ScreenVertex& v2,
    FrameBuffer& fb, const Uniforms& u, const PipelineState& s);

void rasterizeLine(const ScreenVertex& a, const ScreenVertex& b,
    FrameBuffer& fb, const Uniforms& u, const PipelineState& s);

void rasterizePoint(const ScreenVertex& v,
    FrameBuffer& fb, const Uniforms& u, const PipelineState& s);