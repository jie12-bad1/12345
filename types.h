#pragma once
#include <vector>
#include <string>
#include <cstdint>

// ============================================================
//  types.h —— 基础类型
// ============================================================

struct Vec2 { float x = 0, y = 0; };
struct Vec3 { float x = 0, y = 0, z = 0; };
struct Vec4 { float x = 0, y = 0, z = 0, w = 1; };
struct Mat4 { float m[4][4] = {}; };   // 列主序 m[col][row]
struct Rect { int x = 0, y = 0, w = 0, h = 0; };

struct Vertex {
    Vec3 position;
    Vec3 normal{ 0, 0, 1 };
    Vec2 uv;
    Vec4 color{ 1, 1, 1, 1 };

    Vec4 clipPos;
    Vec3 worldPos;
    Vec3 worldNormal;
    float invW = 1.0f;
};

struct Mesh {
    std::vector<Vertex> vertices;
};

struct FragmentInput {
    Vec2 uv;
    Vec2 screenUV;
    Vec3 worldPos;
    Vec3 worldNormal;
    Vec3 viewDir;
    Vec4 color;
    float depth = 0;
};