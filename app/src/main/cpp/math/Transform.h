#pragma once
#include "Matrix4.h"

namespace engine {
struct Transform {
    Vector3 position{0.0f, 0.0f, 0.0f};
    Vector3 rotationDegrees{0.0f, 0.0f, 0.0f};
    Vector3 scale{1.0f, 1.0f, 1.0f};

    Matrix4 matrix() const {
        constexpr float toRadians = 0.017453292519943295f;
        const Matrix4 rx = Matrix4::rotationX(rotationDegrees.x * toRadians);
        const Matrix4 ry = Matrix4::rotationY(rotationDegrees.y * toRadians);
        const Matrix4 rz = Matrix4::rotationZ(rotationDegrees.z * toRadians);
        return Matrix4::multiply(
            Matrix4::multiply(
                Matrix4::multiply(Matrix4::translation(position), rz),
                Matrix4::multiply(ry, rx)),
            Matrix4::scaling(scale));
    }
};
}
