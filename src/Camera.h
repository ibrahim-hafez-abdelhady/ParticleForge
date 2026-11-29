// Camera.h
// Orbit camera: rotates around a target point (drag with the mouse, zoom with the wheel).
#pragma once
#include "MathLib.h"

class OrbitCamera {
public:
    pm::Vec3 target;
    float distance = 10.0f;
    float yaw      = 0.0f;   // rotation around the Y axis (radians)
    float pitch    = 0.3f;   // up/down angle (radians)

    void set(const pm::Vec3& newTarget, float newDistance, float newYaw, float newPitch);

    void rotate(float dxPixels, float dyPixels);
    void zoom(float wheelSteps);

    pm::Vec3 position() const;
    pm::Mat4 viewMatrix() const;
};
