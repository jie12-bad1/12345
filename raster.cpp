#include "raster.h"
#include "fragment_shader.h"
#include "fragment_ops.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace {

    static inline float edge2(float ax, float ay, float bx, float by, float px, float py) {
        return (bx - ax) * (py - ay) - (by - ay) * (px - ax);
    }

    // 约定：normalize(0) 返回 (0,0,1)
    static inline Vec3 normalizeVec3Local(const Vec3& v) {
        float len2 = v.x * v.x + v.y * v.y + v.z * v.z;
        if (len2 < 1e-12f) return Vec3{ 0.0f, 0.0f, 1.0f };
        float invLen = 1.0f / std::sqrt(len2);
        return Vec3{ v.x * invLen, v.y * invLen, v.z * invLen };
    }

    static inline Vec3 subVec3(const Vec3& a, const Vec3& b) {
        return Vec3{ a.x - b.x, a.y - b.y, a.z - b.z };
    }

    static inline Vec3 viewDirFrom(const Vec3& eye, const Vec3& worldPos) {
        return normalizeVec3Local(subVec3(eye, worldPos));
    }

    static inline Vec2 interpPerspVec2(
        const Vec2& a0, const Vec2& a1, const Vec2& a2,
        float w0, float w1, float w2, float invW)
    {
        if (std::fabs(invW) < 1e-8f) return Vec2{ 0.0f, 0.0f };
        float inv = 1.0f / invW;
        return Vec2{
            (w0 * a0.x + w1 * a1.x + w2 * a2.x) * inv,
            (w0 * a0.y + w1 * a1.y + w2 * a2.y) * inv
        };
    }

    static inline Vec3 interpPerspVec3(
        const Vec3& a0, const Vec3& a1, const Vec3& a2,
        float w0, float w1, float w2, float invW)
    {
        if (std::fabs(invW) < 1e-8f) return Vec3{ 0.0f, 0.0f, 0.0f };
        float inv = 1.0f / invW;
        return Vec3{
            (w0 * a0.x + w1 * a1.x + w2 * a2.x) * inv,
            (w0 * a0.y + w1 * a1.y + w2 * a2.y) * inv,
            (w0 * a0.z + w1 * a1.z + w2 * a2.z) * inv
        };
    }

    static inline Vec4 interpPerspVec4(
        const Vec4& a0, const Vec4& a1, const Vec4& a2,
        float w0, float w1, float w2, float invW)
    {
        if (std::fabs(invW) < 1e-8f) return Vec4{ 0.0f, 0.0f, 0.0f, 0.0f };
        float inv = 1.0f / invW;
        return Vec4{
            (w0 * a0.x + w1 * a1.x + w2 * a2.x) * inv,
            (w0 * a0.y + w1 * a1.y + w2 * a2.y) * inv,
            (w0 * a0.z + w1 * a1.z + w2 * a2.z) * inv,
            (w0 * a0.w + w1 * a1.w + w2 * a2.w) * inv
        };
    }

    // 线：一次透视校正
    static FragmentInput makeLineInput(
        const ScreenVertex& a, const ScreenVertex& b,
        float t, const Uniforms& u, int fbW, int fbH)
    {
        FragmentInput in;

        float w0 = (1.0f - t) * a.invW;
        float w1 = t * b.invW;
        float invW = w0 + w1;

        if (std::fabs(invW) < 1e-8f) {
            // 退化：线性插值
            float k = 1.0f - t;
            in.worldPos = Vec3{
                k * a.worldPos.x + t * b.worldPos.x,
                k * a.worldPos.y + t * b.worldPos.y,
                k * a.worldPos.z + t * b.worldPos.z
            };
            Vec3 n{
                k * a.worldNormal.x + t * b.worldNormal.x,
                k * a.worldNormal.y + t * b.worldNormal.y,
                k * a.worldNormal.z + t * b.worldNormal.z
            };
            in.worldNormal = normalizeVec3Local(n);

            in.uv = Vec2{ k * a.uv.x + t * b.uv.x, k * a.uv.y + t * b.uv.y };
            in.color = Vec4{
                k * a.color.x + t * b.color.x,
                k * a.color.y + t * b.color.y,
                k * a.color.z + t * b.color.z,
                k * a.color.w + t * b.color.w
            };
        }
        else {
            float inv = 1.0f / invW;
            in.worldPos = Vec3{
                (w0 * a.worldPos.x + w1 * b.worldPos.x) * inv,
                (w0 * a.worldPos.y + w1 * b.worldPos.y) * inv,
                (w0 * a.worldPos.z + w1 * b.worldPos.z) * inv
            };
            Vec3 n{
                (w0 * a.worldNormal.x + w1 * b.worldNormal.x) * inv,
                (w0 * a.worldNormal.y + w1 * b.worldNormal.y) * inv,
                (w0 * a.worldNormal.z + w1 * b.worldNormal.z) * inv
            };
            in.worldNormal = normalizeVec3Local(n);

            in.uv = Vec2{
                (w0 * a.uv.x + w1 * b.uv.x) * inv,
                (w0 * a.uv.y + w1 * b.uv.y) * inv
            };
            in.color = Vec4{
                (w0 * a.color.x + w1 * b.color.x) * inv,
                (w0 * a.color.y + w1 * b.color.y) * inv,
                (w0 * a.color.z + w1 * b.color.z) * inv,
                (w0 * a.color.w + w1 * b.color.w) * inv
            };
        }

        in.depth = (1.0f - t) * a.sz + t * b.sz;
        in.viewDir = viewDirFrom(u.eye, in.worldPos);

        float px = a.sx + (b.sx - a.sx) * t;
        float py = a.sy + (b.sy - a.sy) * t;
        float W = static_cast<float>(fbW > 0 ? fbW : 1);
        float H = static_cast<float>(fbH > 0 ? fbH : 1);
        in.screenUV = Vec2{ px / W, py / H };

        return in;
    }

    static FragmentInput makePointInput(
        const ScreenVertex& v, const Uniforms& u, int fbW, int fbH)
    {
        FragmentInput in;
        in.uv = v.uv;
        in.worldPos = v.worldPos;
        in.worldNormal = normalizeVec3Local(v.worldNormal);
        in.color = v.color;
        in.depth = v.sz;
        in.viewDir = viewDirFrom(u.eye, in.worldPos);

        float W = static_cast<float>(fbW > 0 ? fbW : 1);
        float H = static_cast<float>(fbH > 0 ? fbH : 1);
        in.screenUV = Vec2{ v.sx / W, v.sy / H };

        return in;
    }

} // namespace

void rasterizeTriangle(
    const ScreenVertex& v0,
    const ScreenVertex& v1,
    const ScreenVertex& v2,
    FrameBuffer& fb,
    const Uniforms& u,
    const PipelineState& state)
{
    if (fb.width <= 0 || fb.height <= 0) return;

    ScreenVertex a = v0;
    ScreenVertex b = v1;
    ScreenVertex c = v2;

    float area2 = edge2(a.sx, a.sy, b.sx, b.sy, c.sx, c.sy);

    // |area2| < 1e-6 跳过光栅
    if (std::fabs(area2) < 1e-6f) return;

    // y 向下：area2 > 0 背面，< 0 正面
    if (state.cull == CULL_BACK && area2 > 0.0f) return;
    if (state.cull == CULL_FRONT && area2 < 0.0f) return;

    // 统一为 area2 > 0，用 edge >= -eps 判内
    if (area2 < 0.0f) {
        std::swap(b, c);
        area2 = -area2;
    }

    float minSx = std::min({ a.sx, b.sx, c.sx });
    float maxSx = std::max({ a.sx, b.sx, c.sx });
    float minSy = std::min({ a.sy, b.sy, c.sy });
    float maxSy = std::max({ a.sy, b.sy, c.sy });

    int minX = static_cast<int>(std::floor(minSx - 1.0f));
    int maxX = static_cast<int>(std::ceil(maxSx + 1.0f));
    int minY = static_cast<int>(std::floor(minSy - 1.0f));
    int maxY = static_cast<int>(std::ceil(maxSy + 1.0f));

    minX = std::max(minX, 0);
    minY = std::max(minY, 0);
    maxX = std::min(maxX, fb.width - 1);
    maxY = std::min(maxY, fb.height - 1);

    const float EPS_EDGE = 1e-6f;
    const float W = static_cast<float>(fb.width);
    const float H = static_cast<float>(fb.height);

    for (int y = minY; y <= maxY; ++y) {
        float py = static_cast<float>(y) + 0.5f;
        for (int x = minX; x <= maxX; ++x) {
            float px = static_cast<float>(x) + 0.5f;

            float e0 = edge2(b.sx, b.sy, c.sx, c.sy, px, py);
            float e1 = edge2(c.sx, c.sy, a.sx, a.sy, px, py);
            float e2 = edge2(a.sx, a.sy, b.sx, b.sy, px, py);

            if (e0 < -EPS_EDGE || e1 < -EPS_EDGE || e2 < -EPS_EDGE) continue;

            float l0 = e0 / area2;
            float l1 = e1 / area2;
            float l2 = e2 / area2;

            // 透视校正：一次
            float w0 = l0 * a.invW;
            float w1 = l1 * b.invW;
            float w2 = l2 * c.invW;
            float invW = w0 + w1 + w2;

            FragmentInput in;

            in.worldPos = interpPerspVec3(a.worldPos, b.worldPos, c.worldPos,
                w0, w1, w2, invW);
            Vec3 n = interpPerspVec3(a.worldNormal, b.worldNormal, c.worldNormal,
                w0, w1, w2, invW);
            in.worldNormal = normalizeVec3Local(n);

            in.uv = interpPerspVec2(a.uv, b.uv, c.uv, w0, w1, w2, invW);
            in.color = interpPerspVec4(a.color, b.color, c.color, w0, w1, w2, invW);

            // 窗口深度 [0,1] 屏幕空间线性插值
            in.depth = l0 * a.sz + l1 * b.sz + l2 * c.sz;

            in.viewDir = viewDirFrom(u.eye, in.worldPos);

            // B 填 screenUV：像素中心 / 画布大小
            in.screenUV = Vec2{ px / W, py / H };

            Vec4 color = fragmentShader(in, u);
            perFragmentOperations(x, y, color, in.depth, fb, state);
        }
    }
}

void rasterizeLine(
    const ScreenVertex& v0,
    const ScreenVertex& v1,
    FrameBuffer& fb,
    const Uniforms& u,
    const PipelineState& state)
{
    if (fb.width <= 0 || fb.height <= 0) return;

    float dx = v1.sx - v0.sx;
    float dy = v1.sy - v0.sy;

    int steps = static_cast<int>(std::ceil(std::max(std::fabs(dx), std::fabs(dy))));
    if (steps < 1) steps = 1;

    int lastX = -1000000;
    int lastY = -1000000;

    for (int i = 0; i <= steps; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(steps);
        float px = v0.sx + dx * t;
        float py = v0.sy + dy * t;

        int x = static_cast<int>(std::floor(px));
        int y = static_cast<int>(std::floor(py));

        if (x == lastX && y == lastY) continue;
        lastX = x;
        lastY = y;

        if (x < 0 || y < 0 || x >= fb.width || y >= fb.height) continue;

        FragmentInput in = makeLineInput(v0, v1, t, u, fb.width, fb.height);
        Vec4 color = fragmentShader(in, u);
        perFragmentOperations(x, y, color, in.depth, fb, state);
    }
}

void rasterizePoint(
    const ScreenVertex& v,
    FrameBuffer& fb,
    const Uniforms& u,
    const PipelineState& state)
{
    if (fb.width <= 0 || fb.height <= 0) return;

    int x = static_cast<int>(std::floor(v.sx));
    int y = static_cast<int>(std::floor(v.sy));

    if (x < 0 || y < 0 || x >= fb.width || y >= fb.height) return;

    FragmentInput in = makePointInput(v, u, fb.width, fb.height);
    Vec4 color = fragmentShader(in, u);
    perFragmentOperations(x, y, color, in.depth, fb, state);
}