#pragma once
#pragma once
#include "types.h"
#include "uniforms.h"

void runVertexShader(Vertex& v, const Uniforms& u);
Vec3 perspectiveDivide(const Vec4& clip);
void viewportTransform(Vec3& ndc, int fbW, int fbH, int vx = 0, int vy = 0);