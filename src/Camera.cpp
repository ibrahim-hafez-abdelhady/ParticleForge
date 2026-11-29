// Camera.cpp
#include "Camera.h"

void OrbitCamera::set(const pm::Vec3& newTarget, float newDistance, float newYaw, float newPitch) {
    target   = newTarget;
    distance = newDistance;
    yaw      = newYaw;
    pitch    = newPitch;
}

void OrbitCamera::rotate(float dxPixels, float dyPixels) {
    const float sensitivity = 0.005f;
    yaw   -= dxPixels * sensitivity;
    pitch += dyPixels * sensitivity;
    // Keep the camera from flipping over the top or going under the floor too much.
    pitch = pm::clampf(pitch, -0.2f, 1.45f);
}

void OrbitCamera::zoom(float wheelSteps) {
    distance *= std::pow(0.9f, wheelSteps);
    distance = pm::clampf(distance, 1.0f, 60.0f);
}

// Spherical coordinates -> Cartesian position around the target.
pm::Vec3 OrbitCamera::position() const {
    float cp = std::cos(pitch);
    return pm::Vec3(target.x + distance * cp * std::sin(yaw),
                    target.y + distance * std::sin(pitch),
                    target.z + distance * cp * std::cos(yaw));
}

pm::Mat4 OrbitCamera::viewMatrix() const {
    return pm::lookAt(position(), target, pm::Vec3(0.0f, 1.0f, 0.0f));
}
