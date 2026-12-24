#include "clip.h"

#include <vector>
#include <cmath>
#include <algorithm>

namespace {

    enum ClipPlane {
        PLANE_LEFT = 0,
        PLANE_RIGHT,
        PLANE_BOTTOM,
        PLANE_TOP,
        PLANE_NEAR,
        PLANE_FAR
    };

    static inline float planeDistance(const Vertex& v, int plane) {
        const Vec4& c = v.clipPos;
        switch (plane) {
        case PLANE_LEFT:   return c.x + c.w;
        case PLANE_RIGHT:  return c.w - c.x;
        case PLANE_BOTTOM: return c.y + c.w;
        case PLANE_TOP:    return c.w - c.y;
        case PLANE_NEAR:   return c.z + c.w;
        case PLANE_FAR:    return c.w - c.z;
        default:           return 1.0f;
        }
    }

    static inline Vec2 lerpVec2(const Vec2& a, const Vec2& b, float t) {
        return Vec2{ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t };
    }

    static inline Vec3 lerpVec3(const Vec3& a, const Vec3& b, float t) {
        return Vec3{ a.x + (b.x - a.x) * t,
                     a.y + (b.y - a.y) * t,
                     a.z + (b.z - a.z) * t };
    }

    static inline Vec4 lerpVec4(const Vec4& a, const Vec4& b, float t) {
        return Vec4{ a.x + (b.x - a.x) * t,
                     a.y + (b.y - a.y) * t,
                     a.z + (b.z - a.z) * t,
                     a.w + (b.w - a.w) * t };
    }

    // clip 空间线性插值，不做透视校正；invW 按新 clipPos.w 重算
    static Vertex lerpVertex(const Vertex& a, const Vertex& b, float t) {
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;

        Vertex out;
        out.position = lerpVec3(a.position, b.position, t);
        out.normal = lerpVec3(a.normal, b.normal, t);
        out.uv = lerpVec2(a.uv, b.uv, t);
        out.color = lerpVec4(a.color, b.color, t);
        out.clipPos = lerpVec4(a.clipPos, b.clipPos, t);
        out.worldPos = lerpVec3(a.worldPos, b.worldPos, t);
        out.worldNormal = lerpVec3(a.worldNormal, b.worldNormal, t);

        if (std::fabs(out.clipPos.w) < 1e-6f) {
            out.invW = 0.0f;
        }
        else {
            out.invW = 1.0f / out.clipPos.w;
        }
        return out;
    }

    static inline float intersectT(float d0, float d1) {
        float den = d0 - d1;
        if (std::fabs(den) < 1e-12f) return 0.5f;
        float t = d0 / den;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        return t;
    }

    static std::vector<Vertex> clipPolygonAgainstPlane(
        const std::vector<Vertex>& poly, int plane)
    {
        std::vector<Vertex> out;
        if (poly.empty()) return out;

        const int n = static_cast<int>(poly.size());
        out.reserve(static_cast<size_t>(n + 2));

        Vertex prev = poly[n - 1];
        float dPrev = planeDistance(prev, plane);
        bool prevInside = (dPrev >= 0.0f);

        for (int i = 0; i < n; ++i) {
            const Vertex& curr = poly[i];
            float dCurr = planeDistance(curr, plane);
            bool currInside = (dCurr >= 0.0f);

            if (currInside) {
                if (!prevInside) {
                    float t = intersectT(dPrev, dCurr);
                    out.push_back(lerpVertex(prev, curr, t));
                }
                out.push_back(curr);
            }
            else {
                if (prevInside) {
                    float t = intersectT(dPrev, dCurr);
                    out.push_back(lerpVertex(prev, curr, t));
                }
            }

            prev = curr;
            dPrev = dCurr;
            prevInside = currInside;
        }
        return out;
    }

} // namespace

std::vector<Vertex> clipTriangle(const Vertex& v0, const Vertex& v1, const Vertex& v2) {
    std::vector<Vertex> poly;
    poly.reserve(8);
    poly.push_back(v0);
    poly.push_back(v1);
    poly.push_back(v2);

    for (int plane = PLANE_LEFT; plane <= PLANE_FAR && !poly.empty(); ++plane) {
        poly = clipPolygonAgainstPlane(poly, plane);
    }
    return poly;
}

std::vector<Vertex> clipLine(const Vertex& v0, const Vertex& v1) {
    Vertex a = v0;
    Vertex b = v1;

    for (int plane = PLANE_LEFT; plane <= PLANE_FAR; ++plane) {
        float da = planeDistance(a, plane);
        float db = planeDistance(b, plane);
        bool inA = (da >= 0.0f);
        bool inB = (db >= 0.0f);

        if (!inA && !inB) return {};

        if (inA && inB) continue;

        float t = intersectT(da, db);
        Vertex inter = lerpVertex(a, b, t);

        if (!inA) a = inter;
        else      b = inter;
    }

    return std::vector<Vertex>{a, b};
}