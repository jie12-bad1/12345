#pragma once
#pragma once
#include <cstdarg>
#include "types.h"
#include "framebuffer.h"

enum DebugMode {
    NONE = 0,
    CLIP_POINT = 1,
    UV_AS_COLOR = 2,
    SHADOW_DBG = 3,
    MIRROR_TEX = 4
};

void debugMarkPixel(FrameBuffer& fb, int x, int y, Vec4 color, int radius = 3);
void debugMarkClipPoint(FrameBuffer& fb, const Vec4& clipPos,
    int fbW, int fbH, Vec4 color);
void debugSaveTexture(const FrameBuffer& tex, const std::string& path);
void debugSaveDepthAsGray(const FrameBuffer& fb, const std::string& path);
void debugPrintf(int mode, const char* fmt, ...);