#pragma once
#include "types.h"

Vec3 operator+(Vec3 a, Vec3 b);
Vec3 operator-(Vec3 a, Vec3 b);
Vec3 operator*(Vec3 a, float s);
float dot(Vec3 a, Vec3 b);
Vec3  cross(Vec3 a, Vec3 b);
Vec3  normalize(Vec3 v);
float length(Vec3 v);

Mat4 identity();
Vec4 mat4MulVec4(const Mat4& M, const Vec4& v);
Mat4 mat4MulMat4(const Mat4& A, const Mat4& B);
Mat4 transpose(const Mat4& M);
Mat4 inverse(const Mat4& M);

Mat4 lookAt(Vec3 eye, Vec3 center, Vec3 up);
Mat4 perspective(float fovyRad, float aspect, float nearZ, float farZ);
Mat4 ortho(float l, float r, float b, float t, float nearZ, float farZ);

Mat4 normalMatrix(const Mat4& model);