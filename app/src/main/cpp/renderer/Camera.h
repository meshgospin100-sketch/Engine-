#pragma once
#include "../math/Matrix4.h"

namespace engine {
class Camera {
public:
    Camera();
    Matrix4 viewMatrix() const;
    Matrix4 projectionMatrix(float aspect) const;
    Vector3 position() const;
    void orbit(float deltaX, float deltaY);
    void zoom(float factor);
    void setTarget(const Vector3& target) { target_ = target; }
private:
    Vector3 target_{0.0f, 0.8f, 0.0f};
    float yawDegrees_ = 45.0f;
    float pitchDegrees_ = 28.0f;
    float distance_ = 10.0f;
    float fieldOfViewDegrees_ = 55.0f;
};
}
