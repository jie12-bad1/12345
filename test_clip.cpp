#include "clip.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

static Vertex makeVertex(float x, float y, float z, float w, const Vec4& color) {
    Vertex v;
    v.position = Vec3{ x, y, z };
    v.normal = Vec3{ 0.0f, 0.0f, 1.0f };
    v.uv = Vec2{ 0.0f, 0.0f };
    v.color = color;
    v.clipPos = Vec4{ x, y, z, w };
    v.worldPos = Vec3{ x, y, z };
    v.worldNormal = Vec3{ 0.0f, 0.0f, 1.0f };
    v.invW = (std::fabs(w) < 1e-6f) ? 0.0f : 1.0f / w;
    return v;
}

int main() {
    // 1) 三角形完全在裁剪体内
    {
        Vertex a = makeVertex(0.0f, 0.0f, 0.0f, 1.0f, Vec4{ 1, 0, 0, 1 });
        Vertex b = makeVertex(0.5f, 0.0f, 0.0f, 1.0f, Vec4{ 0, 1, 0, 1 });
        Vertex c = makeVertex(0.0f, 0.5f, 0.0f, 1.0f, Vec4{ 0, 0, 1, 1 });

        auto poly = clipTriangle(a, b, c);
        assert(poly.size() == 3);
    }

    // 2) 跨 x=1 平面
    {
        Vertex a = makeVertex(0.0f, 0.0f, 0.0f, 1.0f, Vec4{ 1, 0, 0, 1 });
        Vertex b = makeVertex(2.0f, 0.0f, 0.0f, 1.0f, Vec4{ 0, 1, 0, 1 });
        Vertex c = makeVertex(0.0f, 2.0f, 0.0f, 1.0f, Vec4{ 0, 0, 1, 1 });

        auto poly = clipTriangle(a, b, c);
        assert(poly.size() >= 3);
        for (const Vertex& v : poly) {
            float w = v.clipPos.w;
            assert(std::fabs(v.clipPos.x) <= w + 1e-4f);
            assert(std::fabs(v.clipPos.y) <= w + 1e-4f);
            assert(std::fabs(v.clipPos.z) <= w + 1e-4f);
            assert(std::fabs(v.invW - 1.0f / v.clipPos.w) < 1e-4f);
        }
    }

    // 3) 完全在外
    {
        Vertex a = makeVertex(2.0f, 0.0f, 0.0f, 1.0f, Vec4{ 1, 0, 0, 1 });
        Vertex b = makeVertex(3.0f, 0.0f, 0.0f, 1.0f, Vec4{ 1, 0, 0, 1 });
        Vertex c = makeVertex(4.0f, 0.0f, 0.0f, 1.0f, Vec4{ 1, 0, 0, 1 });

        auto poly = clipTriangle(a, b, c);
        assert(poly.empty());
    }

    // 4) 线段 -2 -> 2
    {
        Vertex a = makeVertex(-2.0f, 0.0f, 0.0f, 1.0f, Vec4{ 0, 0, 0, 1 });
        Vertex b = makeVertex(2.0f, 0.0f, 0.0f, 1.0f, Vec4{ 1, 0, 0, 1 });

        auto line = clipLine(a, b);
        assert(line.size() == 2);
        assert(std::fabs(line[0].clipPos.x + 1.0f) < 1e-4f);
        assert(std::fabs(line[1].clipPos.x - 1.0f) < 1e-4f);
        assert(std::fabs(line[0].color.x - 0.25f) < 1e-4f);
        assert(std::fabs(line[1].color.x - 0.75f) < 1e-4f);
    }

    // 5) 完全在外线段
    {
        Vertex a = makeVertex(2.0f, 0.0f, 0.0f, 1.0f, Vec4{ 1, 0, 0, 1 });
        Vertex b = makeVertex(3.0f, 0.0f, 0.0f, 1.0f, Vec4{ 1, 0, 0, 1 });

        auto line = clipLine(a, b);
        assert(line.empty());
    }

    std::cout << "test_clip OK\n";
    return 0;
}