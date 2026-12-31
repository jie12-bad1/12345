#include "sr/sr.h"
#include <cmath>
#include <cstdio>

// ---------------- 向量 ----------------
Vec3 operator+(Vec3 a, Vec3 b) { return Vec3{a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 operator-(Vec3 a, Vec3 b) { return Vec3{a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 operator*(Vec3 a, float s) { return Vec3{a.x * s, a.y * s, a.z * s}; }

float dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 cross(Vec3 a, Vec3 b) {
    return Vec3{
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

float length(Vec3 v) {
    return std::sqrt(dot(v, v));
}

Vec3 normalize(Vec3 v) {
    float len = length(v);
    if (len < 1e-12f) return Vec3{0.0f, 0.0f, 1.0f};  // 约定兜底
    float inv = 1.0f / len;
    return Vec3{v.x * inv, v.y * inv, v.z * inv};
}

// ---------------- 矩阵（列主序 m[col][row]） ----------------
Mat4 identity() {
    Mat4 m{};
    m.m[0][0] = 1.0f;
    m.m[1][1] = 1.0f;
    m.m[2][2] = 1.0f;
    m.m[3][3] = 1.0f;
    return m;
}

// 按 M * v
Vec4 mat4MulVec4(const Mat4& M, const Vec4& v) {
    return Vec4{
        M.m[0][0] * v.x + M.m[1][0] * v.y + M.m[2][0] * v.z + M.m[3][0] * v.w,
        M.m[0][1] * v.x + M.m[1][1] * v.y + M.m[2][1] * v.z + M.m[3][1] * v.w,
        M.m[0][2] * v.x + M.m[1][2] * v.y + M.m[2][2] * v.z + M.m[3][2] * v.w,
        M.m[0][3] * v.x + M.m[1][3] * v.y + M.m[2][3] * v.z + M.m[3][3] * v.w
    };
}

Mat4 mat4MulMat4(const Mat4& A, const Mat4& B) {
    Mat4 C{};
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            float sum = 0.0f;
            for (int k = 0; k < 4; ++k) {
                sum += A.m[k][row] * B.m[col][k];
            }
            C.m[col][row] = sum;
        }
    }
    return C;
}

Mat4 transpose(const Mat4& M) {
    Mat4 T{};
    for (int col = 0; col < 4; ++col)
        for (int row = 0; row < 4; ++row)
            T.m[col][row] = M.m[row][col];
    return T;
}

// 通用 4x4 逆：内部转行主序用余子式求逆，再转回列主序
Mat4 inverse(const Mat4& M) {
    float a[4][4];
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            a[r][c] = M.m[c][r];

    float inv[4][4] = {};
    inv[0][0] =  a[1][1]*a[2][2]*a[3][3] - a[1][1]*a[2][3]*a[3][2] - a[1][2]*a[2][1]*a[3][3]
                + a[1][2]*a[2][3]*a[3][1] + a[1][3]*a[2][1]*a[3][2] - a[1][3]*a[2][2]*a[3][1];
    inv[0][1] = -a[0][1]*a[2][2]*a[3][3] + a[0][1]*a[2][3]*a[3][2] + a[0][2]*a[2][1]*a[3][3]
                - a[0][2]*a[2][3]*a[3][1] - a[0][3]*a[2][1]*a[3][2] + a[0][3]*a[2][2]*a[3][1];
    inv[0][2] =  a[0][1]*a[1][2]*a[3][3] - a[0][1]*a[1][3]*a[3][2] - a[0][2]*a[1][1]*a[3][3]
                + a[0][2]*a[1][3]*a[3][1] + a[0][3]*a[1][1]*a[3][2] - a[0][3]*a[1][2]*a[3][1];
    inv[0][3] = -a[0][1]*a[1][2]*a[2][3] + a[0][1]*a[1][3]*a[2][2] + a[0][2]*a[1][1]*a[2][3]
                - a[0][2]*a[1][3]*a[2][1] - a[0][3]*a[1][1]*a[2][2] + a[0][3]*a[1][2]*a[2][1];

    inv[1][0] = -a[1][0]*a[2][2]*a[3][3] + a[1][0]*a[2][3]*a[3][2] + a[1][2]*a[2][0]*a[3][3]
                - a[1][2]*a[2][3]*a[3][0] - a[1][3]*a[2][0]*a[3][2] + a[1][3]*a[2][2]*a[3][0];
    inv[1][1] =  a[0][0]*a[2][2]*a[3][3] - a[0][0]*a[2][3]*a[3][2] - a[0][2]*a[2][0]*a[3][3]
                + a[0][2]*a[2][3]*a[3][0] + a[0][3]*a[2][0]*a[3][2] - a[0][3]*a[2][2]*a[3][0];
    inv[1][2] = -a[0][0]*a[1][2]*a[3][3] + a[0][0]*a[1][3]*a[3][2] + a[0][2]*a[1][0]*a[3][3]
                - a[0][2]*a[1][3]*a[3][0] - a[0][3]*a[1][0]*a[3][2] + a[0][3]*a[1][2]*a[3][0];
    inv[1][3] =  a[0][0]*a[1][2]*a[2][3] - a[0][0]*a[1][3]*a[2][2] - a[0][2]*a[1][0]*a[2][3]
                + a[0][2]*a[1][3]*a[2][0] + a[0][3]*a[1][0]*a[2][2] - a[0][3]*a[1][2]*a[2][0];

    inv[2][0] =  a[1][0]*a[2][1]*a[3][3] - a[1][0]*a[2][3]*a[3][1] - a[1][1]*a[2][0]*a[3][3]
                + a[1][1]*a[2][3]*a[3][0] + a[1][3]*a[2][0]*a[3][1] - a[1][3]*a[2][1]*a[3][0];
    inv[2][1] = -a[0][0]*a[2][1]*a[3][3] + a[0][0]*a[2][3]*a[3][1] + a[0][1]*a[2][0]*a[3][3]
                - a[0][1]*a[2][3]*a[3][0] - a[0][3]*a[2][0]*a[3][1] + a[0][3]*a[2][1]*a[3][0];
    inv[2][2] =  a[0][0]*a[1][1]*a[3][3] - a[0][0]*a[1][3]*a[3][1] - a[0][1]*a[1][0]*a[3][3]
                + a[0][1]*a[1][3]*a[3][0] + a[0][3]*a[1][0]*a[3][1] - a[0][3]*a[1][1]*a[3][0];
    inv[2][3] = -a[0][0]*a[1][1]*a[2][3] + a[0][0]*a[1][3]*a[2][1] + a[0][1]*a[1][0]*a[2][3]
                - a[0][1]*a[1][3]*a[2][0] - a[0][3]*a[1][0]*a[2][1] + a[0][3]*a[1][1]*a[2][0];

    inv[3][0] = -a[1][0]*a[2][1]*a[3][2] + a[1][0]*a[2][2]*a[3][1] + a[1][1]*a[2][0]*a[3][2]
                - a[1][1]*a[2][2]*a[3][0] - a[1][2]*a[2][0]*a[3][1] + a[1][2]*a[2][1]*a[3][0];
    inv[3][1] =  a[0][0]*a[2][1]*a[3][2] - a[0][0]*a[2][2]*a[3][1] - a[0][1]*a[2][0]*a[3][2]
                + a[0][1]*a[2][2]*a[3][0] + a[0][2]*a[2][0]*a[3][1] - a[0][2]*a[2][1]*a[3][0];
    inv[3][2] = -a[0][0]*a[1][1]*a[3][2] + a[0][0]*a[1][2]*a[3][1] + a[0][1]*a[1][0]*a[3][2]
                - a[0][1]*a[1][2]*a[3][0] - a[0][2]*a[1][0]*a[3][1] + a[0][2]*a[1][1]*a[3][0];
    inv[3][3] =  a[0][0]*a[1][1]*a[2][2] - a[0][0]*a[1][2]*a[2][1] - a[0][1]*a[1][0]*a[2][2]
                + a[0][1]*a[1][2]*a[2][0] + a[0][2]*a[1][0]*a[2][1] - a[0][2]*a[1][1]*a[2][0];

    float det = a[0][0]*inv[0][0] + a[0][1]*inv[1][0] + a[0][2]*inv[2][0] + a[0][3]*inv[3][0];
    if (std::fabs(det) < 1e-12f) {
        std::fprintf(stderr, "[math] inverse: singular matrix, return identity\n");
        return identity();
    }

    float invDet = 1.0f / det;
    Mat4 out{};
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            out.m[c][r] = inv[r][c] * invDet;
    return out;
}

// ---------------- 相机 / 投影（OpenGL 风格，NDC z ∈ [-1,1]） ----------------
Mat4 lookAt(Vec3 eye, Vec3 center, Vec3 up) {
    Vec3 f = normalize(center - eye);
    Vec3 s = normalize(cross(f, up));
    Vec3 u = cross(s, f);

    Mat4 M = identity();
    M.m[0][0] =  s.x;  M.m[1][0] =  s.y;  M.m[2][0] =  s.z;  M.m[3][0] = -dot(s, eye);
    M.m[0][1] =  u.x;  M.m[1][1] =  u.y;  M.m[2][1] =  u.z;  M.m[3][1] = -dot(u, eye);
    M.m[0][2] = -f.x;  M.m[1][2] = -f.y;  M.m[2][2] = -f.z;  M.m[3][2] =  dot(f, eye);
    return M;
}

Mat4 perspective(float fovyRad, float aspect, float nearZ, float farZ) {
    Mat4 M{};
    float f = 1.0f / std::tan(fovyRad * 0.5f);
    M.m[0][0] = f / aspect;
    M.m[1][1] = f;
    M.m[2][2] = (farZ + nearZ) / (nearZ - farZ);
    M.m[2][3] = -1.0f;
    M.m[3][2] = (2.0f * farZ * nearZ) / (nearZ - farZ);
    return M;
}

Mat4 ortho(float l, float r, float b, float t, float nearZ, float farZ) {
    Mat4 M = identity();
    M.m[0][0] = 2.0f / (r - l);
    M.m[1][1] = 2.0f / (t - b);
    M.m[2][2] = -2.0f / (farZ - nearZ);
    M.m[3][0] = -(r + l) / (r - l);
    M.m[3][1] = -(t + b) / (t - b);
    M.m[3][2] = -(farZ + nearZ) / (farZ - nearZ);
    return M;
}

Mat4 normalMatrix(const Mat4& model) {
    return transpose(inverse(model));
}