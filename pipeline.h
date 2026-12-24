#pragma once
#pragma once
#include "types.h"
#include "uniforms.h"
#include "framebuffer.h"

struct DrawParams {
    bool useViewOverride = false;
    Mat4 viewOverride;
    bool depthOnly = false;
};

void drawMesh(const Mesh& mesh, const Uniforms& u,
    FrameBuffer& fb, const PipelineState& s,
    const DrawParams& dp = {});