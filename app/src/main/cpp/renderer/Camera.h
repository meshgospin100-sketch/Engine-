#pragma once
#include "../math/Matrix4.h"

namespace engine {
class Camera {
public:
    Camera();
    Matrix4 viewMatrix() const;
    Matrix4 projectionMatrix(float aspect) const;
    Vector3 position() const;
    Vector3 target() const { return target_; }
    Vector3 forwardVector() const;
    Vector3 rightVector() const;
    Vector3 upVector() const;
    Vector3 rayDirection(float ndcX, float ndcY, float aspect) const;
    float worldUnitsPerPixel(float viewportHeight) const;
    void orbit(float deltaX, float deltaY);
    void zoom(float factor);
    void pan(float deltaX, float deltaY, float viewportHeight);
    void setTarget(const Vector3& target) { target_ = target; }
private:
    Vector3 target_{0.0f, 0.8f, 0.0f};
    float yawDegrees_ = 45.0f;
    float pitchDegrees_ = 28.0f;
    float distance_ = 10.0f;
    float fieldOfViewDegrees_ = 55.0f;
};
}
