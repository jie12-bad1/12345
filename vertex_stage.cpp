#include "sr/sr.h"
#include <cmath>

// 阶段 1：model → world → clip；顺便算 worldNormal / invW
void runVertexShader(Vertex& v, const Uniforms& u) {
    Vec4 pos{v.position.x, v.position.y, v.position.z, 1.0f};

    Vec4 modelPos = mat4MulVec4(u.model, pos);
    v.worldPos = Vec3{modelPos.x, modelPos.y, modelPos.z};

    Vec4 n{v.normal.x, v.normal.y, v.normal.z, 0.0f};
    Vec4 wn = mat4MulVec4(u.normalMat, n);
    v.worldNormal = normalize(Vec3{wn.x, wn.y, wn.z});

    Vec4 viewPos = mat4MulVec4(u.view, modelPos);
    v.clipPos = mat4MulVec4(u.proj, viewPos);

    v.invW = (std::fabs(v.clipPos.w) > 1e-6f) ? (1.0f / v.clipPos.w) : 0.0f;
}

// 阶段 2：透视除法（w≈0 返回 {0,0,0} 不崩）
Vec3 perspectiveDivide(const Vec4& clip) {
    if (std::fabs(clip.w) < 1e-6f) return Vec3{0.0f, 0.0f, 0.0f};
    float invW = 1.0f / clip.w;
    return Vec3{clip.x * invW, clip.y * invW, clip.z * invW};
}

// 阶段 2：NDC → 屏幕像素坐标；y 翻转；z 映射到 [0,1]
void viewportTransform(Vec3& ndc, int fbW, int fbH, int vx, int vy) {
    float sx = (ndc.x + 1.0f) * 0.5f * static_cast<float>(fbW) + static_cast<float>(vx);
    float sy = (1.0f - (ndc.y + 1.0f) * 0.5f) * static_cast<float>(fbH) + static_cast<float>(vy);
    float sz = (ndc.z + 1.0f) * 0.5f;
    ndc = Vec3{sx, sy, sz};
}