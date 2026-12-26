#pragma once
#include "MathLib.h"

class OrbitCamera {
public:
    pm::Vec3 target;
    float distance = 10.0f;
    float yaw      = 0.0f;
    float pitch    = 0.3f;

    void set(const pm::Vec3& newTarget, float newDistance, float newYaw, float newPitch);

    void rotate(float dxPixels, float dyPixels);
    void zoom(float wheelSteps);

    pm::Vec3 position() const;
    pm::Mat4 viewMatrix() const;
};
