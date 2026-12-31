#include "sr/sr.h"
#include <cmath>
#include <algorithm>

Vec3 Camera::forward() const {
    float cp = std::cos(pitch);
    return Vec3{cp * std::sin(yaw), std::sin(pitch), -cp * std::cos(yaw)};
}

Vec3 Camera::right() const {
    Vec3 f = forward();
    Vec3 r = cross(f, worldUp);
    if (length(r) < 1e-6f) return Vec3{1.0f, 0.0f, 0.0f};
    return normalize(r);
}

Vec3 Camera::up() const {
    return cross(right(), forward());
}

Mat4 Camera::view() const {
    return lookAt(eye, eye + forward(), up());
}

// W/S 前后、A/D 左右、Q/E 上下；dt 秒
void Camera::move(float dt, bool w, bool s, bool a, bool d, bool q, bool e) {
    Vec3 f = forward();
    Vec3 r = right();
    Vec3 u = up();

    Vec3 delta{0, 0, 0};
    if (w) delta = delta + f;
    if (s) delta = delta - f;
    if (d) delta = delta + r;
    if (a) delta = delta - r;
    if (e) delta = delta + u;
    if (q) delta = delta - u;

    float len = length(delta);
    if (len > 1e-6f) {
        delta = delta * (1.0f / len);
        eye = eye + delta * (moveSpeed * dt);
    }
}

void Camera::setPose(Vec3 newEye, float yawRad, float pitchRad) {
    eye = newEye;
    yaw = yawRad;
    const float limit = 89.0f * 3.14159265f / 180.0f;
    pitch = std::clamp(pitchRad, -limit, limit);
}