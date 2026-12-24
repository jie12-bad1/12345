#pragma once
#include "types.h"

struct Camera {
    Vec3 eye{ 0, 0, 5 };
    Vec3 worldUp{ 0, 1, 0 };
    float yaw = 0, pitch = 0;
    float moveSpeed = 3.0f;

    Vec3 forward() const;
    Vec3 right()   const;
    Vec3 up()      const;
    Mat4 view()    const;

    void move(float dt, bool w, bool s, bool a, bool d, bool q, bool e);
    void setPose(Vec3 eye, float yawRad, float pitchRad);
};