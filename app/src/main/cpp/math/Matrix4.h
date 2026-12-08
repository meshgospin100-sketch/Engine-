#pragma once
#include <cmath>
#include "Vector3.h"

namespace engine {
struct Matrix4 {
    float m[16]{};

    static Matrix4 identity() {
        Matrix4 r;
        r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
        return r;
    }
    static Matrix4 multiply(const Matrix4& a, const Matrix4& b) {
        Matrix4 r;
        for (int col = 0; col < 4; ++col)
            for (int row = 0; row < 4; ++row)
                for (int k = 0; k < 4; ++k)
                    r.m[col * 4 + row] += a.m[k * 4 + row] * b.m[col * 4 + k];
        return r;
    }
    static Matrix4 translation(const Vector3& p) {
        Matrix4 r = identity();
        r.m[12] = p.x; r.m[13] = p.y; r.m[14] = p.z;
        return r;
    }
    static Matrix4 scaling(const Vector3& s) {
        Matrix4 r = identity();
        r.m[0] = s.x; r.m[5] = s.y; r.m[10] = s.z;
        return r;
    }
    static Matrix4 rotationX(float radians) {
        Matrix4 r = identity();
        const float c = std::cos(radians), s = std::sin(radians);
        r.m[5] = c; r.m[9] = -s; r.m[6] = s; r.m[10] = c;
        return r;
    }
    static Matrix4 rotationY(float radians) {
        Matrix4 r = identity();
        const float c = std::cos(radians), s = std::sin(radians);
        r.m[0] = c; r.m[8] = s; r.m[2] = -s; r.m[10] = c;
        return r;
    }
    static Matrix4 rotationZ(float radians) {
        Matrix4 r = identity();
        const float c = std::cos(radians), s = std::sin(radians);
        r.m[0] = c; r.m[4] = -s; r.m[1] = s; r.m[5] = c;
        return r;
    }
    static Matrix4 perspective(float fovRadians, float aspect, float nearPlane, float farPlane) {
        Matrix4 r;
        if (aspect <= 0.0f) aspect = 1.0f;
        const float f = 1.0f / std::tan(fovRadians * 0.5f);
        r.m[0] = f / aspect;
        r.m[5] = f;
        r.m[10] = (farPlane + nearPlane) / (nearPlane - farPlane);
        r.m[11] = -1.0f;
        r.m[14] = (2.0f * farPlane * nearPlane) / (nearPlane - farPlane);
        return r;
    }
    static Matrix4 lookAt(const Vector3& eye, const Vector3& target, const Vector3& up) {
        const Vector3 forward = (target - eye).normalized();
        const Vector3 side = Vector3::cross(forward, up).normalized();
        const Vector3 correctedUp = Vector3::cross(side, forward);
        Matrix4 r = identity();
        r.m[0] = side.x; r.m[4] = side.y; r.m[8] = side.z;
        r.m[1] = correctedUp.x; r.m[5] = correctedUp.y; r.m[9] = correctedUp.z;
        r.m[2] = -forward.x; r.m[6] = -forward.y; r.m[10] = -forward.z;
        r.m[12] = -Vector3::dot(side, eye);
        r.m[13] = -Vector3::dot(correctedUp, eye);
        r.m[14] = Vector3::dot(forward, eye);
        return r;
    }
};
}
