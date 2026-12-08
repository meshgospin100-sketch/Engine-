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

Vector3 Camera::forwardVector() const { return (target_ - position()).normalized(); }
Vector3 Camera::rightVector() const {
    return Vector3::cross(forwardVector(), Vector3{0.0f, 1.0f, 0.0f}).normalized();
}
Vector3 Camera::upVector() const {
    return Vector3::cross(rightVector(), forwardVector()).normalized();
}
Vector3 Camera::rayDirection(float ndcX, float ndcY, float aspect) const {
    constexpr float toRadians = 0.017453292519943295f;
    const float tangent = std::tan(fieldOfViewDegrees_ * toRadians * 0.5f);
    if (aspect <= 0.0f) aspect = 1.0f;
    return (forwardVector()
        + rightVector() * (ndcX * aspect * tangent)
        + upVector() * (ndcY * tangent)).normalized();
}
float Camera::worldUnitsPerPixel(float viewportHeight) const {
    constexpr float toRadians = 0.017453292519943295f;
    const float safeHeight = std::max(viewportHeight, 1.0f);
    return (2.0f * distance_ * std::tan(fieldOfViewDegrees_ * toRadians * 0.5f))
        / safeHeight;
}

Matrix4 Camera::viewMatrix() const {
    return Matrix4::lookAt(position(), target_, Vector3{0.0f, 1.0f, 0.0f});
}

Matrix4 Camera::projectionMatrix(float aspect) const {
    constexpr float toRadians = 0.017453292519943295f;
    return Matrix4::perspective(fieldOfViewDegrees_ * toRadians, aspect, 0.1f, 500.0f);
}

void Camera::orbit(float deltaX, float deltaY) {
    yawDegrees_ += deltaX * 0.35f;
    pitchDegrees_ = std::clamp(pitchDegrees_ - deltaY * 0.30f, -85.0f, 85.0f);
}

void Camera::zoom(float factor) {
    if (factor <= 0.0f) return;
    distance_ = std::clamp(distance_ / factor, 1.0f, 180.0f);
}

void Camera::pan(float deltaX, float deltaY, float viewportHeight) {
    const float scale = worldUnitsPerPixel(viewportHeight);
    target_ = target_ + rightVector() * (-deltaX * scale)
                      + upVector() * (deltaY * scale);
}
}
