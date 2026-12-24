#pragma once
#pragma once
#include "types.h"
#include "uniforms.h"
#include "framebuffer.h"

void perFragmentOperations(int x, int y, const Vec4& color, float depth,
    FrameBuffer& fb, const PipelineState& s);