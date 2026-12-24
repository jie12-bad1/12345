#pragma once
#pragma once
#include <string>
#include "framebuffer.h"

void savePPM(const FrameBuffer& fb, const std::string& path);
void saveBMP(const FrameBuffer& fb, const std::string& path);