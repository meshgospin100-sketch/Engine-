#include "Camera.h"
#include <algorithm>
#include <cmath>

namespace engine {
Camera::Camera() = default;

Vector3 Camera::position() const {
    constexpr float toRadians = 0.017453292519943295f;
    const float yaw = yawDegrees_ * toRadians;
    const float pitch = pitchDegrees_ * toRadians;
    const float horizontal = distance_ * std::cos(pitch);
    return target_ + Vector3{horizontal * std::cos(yaw),
                             distance_ * std::sin(pitch),
                             horizontal * std::sin(yaw)};
}

Matrix4 Camera::viewMatrix() const {
    return Matrix4::lookAt(position(), target_, Vector3{0.0f, 1.0f, 0.0f});
}

Matrix4 Camera::projectionMatrix(float aspect) const {
    constexpr float toRadians = 0.017453292519943295f;
    return Matrix4::perspective(fieldOfViewDegrees_ * toRadians, aspect, 0.1f, 250.0f);
}

void Camera::orbit(float deltaX, float deltaY) {
    yawDegrees_ += deltaX * 0.35f;
    pitchDegrees_ = std::clamp(pitchDegrees_ - deltaY * 0.30f, -80.0f, 80.0f);
}

void Camera::zoom(float factor) {
    if (factor <= 0.0f) return;
    distance_ = std::clamp(distance_ / factor, 2.0f, 80.0f);
}
}
