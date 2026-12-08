#include "Animation.h"

#include <algorithm>
#include <cmath>

namespace engine {
namespace {

float clampTime(float value, float minimum, float maximum) {
    return std::max(minimum, std::min(value, maximum));
}

void slerp(const float a[4], const float b[4], float t, float out[4]) {
    float end[4] = {b[0], b[1], b[2], b[3]};
    float dot = a[0]*end[0] + a[1]*end[1] + a[2]*end[2] + a[3]*end[3];
    if (dot < 0.0f) {
        dot = -dot;
        for (float& component : end) component = -component;
    }
    dot = clampTime(dot, -1.0f, 1.0f);
    if (dot > 0.9995f) {
        for (int i = 0; i < 4; ++i) out[i] = a[i] + t * (end[i] - a[i]);
        normalizeAnimationQuaternion(out);
        return;
    }
    const float angle = std::acos(dot);
    const float sine = std::sin(angle);
    if (std::fabs(sine) < 1.0e-7f) {
        for (int i = 0; i < 4; ++i) out[i] = a[i];
        return;
    }
    const float wa = std::sin((1.0f - t) * angle) / sine;
    const float wb = std::sin(t * angle) / sine;
    for (int i = 0; i < 4; ++i) out[i] = wa*a[i] + wb*end[i];
    normalizeAnimationQuaternion(out);
}

bool validChannel(const AnimationChannel& channel) {
    if (channel.keyTimes.empty() || channel.componentCount == 0) return false;
    if (channel.path == AnimationPath::Rotation && channel.componentCount != 4) return false;
    if ((channel.path == AnimationPath::Translation || channel.path == AnimationPath::Scale)
        && channel.componentCount != 3) return false;
    if (!std::is_sorted(channel.keyTimes.begin(), channel.keyTimes.end())) return false;
    const std::size_t multiplier = channel.interpolation == AnimationInterpolation::CubicSpline ? 3u : 1u;
    return channel.values.size() == channel.keyTimes.size()
        * static_cast<std::size_t>(channel.componentCount) * multiplier;
}

} // namespace

void normalizeAnimationQuaternion(float rotation[4]) {
    const float lengthSquared = rotation[0]*rotation[0] + rotation[1]*rotation[1]
        + rotation[2]*rotation[2] + rotation[3]*rotation[3];
    if (lengthSquared <= 1.0e-16f) {
        rotation[0] = rotation[1] = rotation[2] = 0.0f;
        rotation[3] = 1.0f;
        return;
    }
    const float inverseLength = 1.0f / std::sqrt(lengthSquared);
    for (int i = 0; i < 4; ++i) rotation[i] *= inverseLength;
}

bool sampleAnimationChannel(const AnimationChannel& channel, float timeSeconds,
                            std::vector<float>& output) {
    if (!validChannel(channel)) return false;
    const std::size_t count = channel.keyTimes.size();
    const std::size_t components = channel.componentCount;
    output.assign(components, 0.0f);

    if (count == 1 || timeSeconds <= channel.keyTimes.front()) {
        const std::size_t base = channel.interpolation == AnimationInterpolation::CubicSpline
            ? components : 0u;
        std::copy_n(channel.values.begin() + static_cast<std::ptrdiff_t>(base),
                    components, output.begin());
        if (channel.path == AnimationPath::Rotation) normalizeAnimationQuaternion(output.data());
        return true;
    }
    if (timeSeconds >= channel.keyTimes.back()) {
        const std::size_t keyBase = (count - 1) * components
            * (channel.interpolation == AnimationInterpolation::CubicSpline ? 3u : 1u);
        const std::size_t base = keyBase
            + (channel.interpolation == AnimationInterpolation::CubicSpline ? components : 0u);
        std::copy_n(channel.values.begin() + static_cast<std::ptrdiff_t>(base),
                    components, output.begin());
        if (channel.path == AnimationPath::Rotation) normalizeAnimationQuaternion(output.data());
        return true;
    }

    const auto upper = std::upper_bound(channel.keyTimes.begin(), channel.keyTimes.end(), timeSeconds);
    const std::size_t right = static_cast<std::size_t>(upper - channel.keyTimes.begin());
    const std::size_t left = right - 1;
    const float startTime = channel.keyTimes[left];
    const float endTime = channel.keyTimes[right];
    const float duration = endTime - startTime;
    if (duration <= 1.0e-8f) return false;
    const float t = clampTime((timeSeconds - startTime) / duration, 0.0f, 1.0f);

    if (channel.interpolation == AnimationInterpolation::Step) {
        const std::size_t base = left * components;
        std::copy_n(channel.values.begin() + static_cast<std::ptrdiff_t>(base),
                    components, output.begin());
        return true;
    }

    if (channel.interpolation == AnimationInterpolation::Linear) {
        const std::size_t leftBase = left * components;
        const std::size_t rightBase = right * components;
        if (channel.path == AnimationPath::Rotation) {
            float a[4], b[4], result[4];
            std::copy_n(channel.values.begin() + static_cast<std::ptrdiff_t>(leftBase), 4, a);
            std::copy_n(channel.values.begin() + static_cast<std::ptrdiff_t>(rightBase), 4, b);
            slerp(a, b, t, result);
            std::copy_n(result, 4, output.begin());
        } else {
            for (std::size_t c = 0; c < components; ++c)
                output[c] = channel.values[leftBase+c]
                    + (channel.values[rightBase+c] - channel.values[leftBase+c]) * t;
        }
        return true;
    }

    // glTF CUBICSPLINE uses Hermite interpolation with tangents measured
    // per second. Tangents are scaled by the key interval duration.
    const std::size_t stride = components * 3u;
    const std::size_t leftBase = left * stride;
    const std::size_t rightBase = right * stride;
    const float t2 = t*t;
    const float t3 = t2*t;
    const float h00 = 2.0f*t3 - 3.0f*t2 + 1.0f;
    const float h10 = t3 - 2.0f*t2 + t;
    const float h01 = -2.0f*t3 + 3.0f*t2;
    const float h11 = t3 - t2;
    for (std::size_t c = 0; c < components; ++c) {
        const float outTangent = channel.values[leftBase + components*2u + c];
        const float inTangent = channel.values[rightBase + c];
        const float startValue = channel.values[leftBase + components + c];
        const float endValue = channel.values[rightBase + components + c];
        output[c] = h00*startValue + h10*duration*outTangent
            + h01*endValue + h11*duration*inTangent;
    }
    if (channel.path == AnimationPath::Rotation) normalizeAnimationQuaternion(output.data());
    return true;
}

Matrix4 animationPoseMatrix(const AnimationNodePose& pose) {
    float q[4] = {pose.rotation[0], pose.rotation[1], pose.rotation[2], pose.rotation[3]};
    normalizeAnimationQuaternion(q);
    const float x=q[0], y=q[1], z=q[2], w=q[3];
    Matrix4 rotation = Matrix4::identity();
    rotation.m[0] = 1.0f - 2.0f*(y*y + z*z);
    rotation.m[1] = 2.0f*(x*y + z*w);
    rotation.m[2] = 2.0f*(x*z - y*w);
    rotation.m[4] = 2.0f*(x*y - z*w);
    rotation.m[5] = 1.0f - 2.0f*(x*x + z*z);
    rotation.m[6] = 2.0f*(y*z + x*w);
    rotation.m[8] = 2.0f*(x*z + y*w);
    rotation.m[9] = 2.0f*(y*z - x*w);
    rotation.m[10] = 1.0f - 2.0f*(x*x + y*y);
    return Matrix4::multiply(
        Matrix4::multiply(Matrix4::translation(pose.translation), rotation),
        Matrix4::scaling(pose.scale));
}

void AnimationPlayer::setClip(int clipIndex, float durationSeconds, bool loop) {
    clipIndex_ = clipIndex;
    durationSeconds_ = std::max(0.0f, durationSeconds);
    timeSeconds_ = 0.0f;
    loop_ = loop;
    playing_ = false;
}

void AnimationPlayer::play() {
    if (clipIndex_ >= 0 && durationSeconds_ > 0.0f) playing_ = true;
}

void AnimationPlayer::pause() { playing_ = false; }

void AnimationPlayer::stop() {
    playing_ = false;
    timeSeconds_ = 0.0f;
}

void AnimationPlayer::seek(float seconds) {
    if (durationSeconds_ <= 0.0f) {
        timeSeconds_ = 0.0f;
        return;
    }
    timeSeconds_ = loop_ ? std::fmod(std::max(0.0f, seconds), durationSeconds_)
                         : clampTime(seconds, 0.0f, durationSeconds_);
}

void AnimationPlayer::setSpeed(float speed) {
    if (std::isfinite(speed)) speed_ = clampTime(speed, -4.0f, 4.0f);
}

void AnimationPlayer::update(float deltaSeconds) {
    if (!playing_ || durationSeconds_ <= 0.0f || !std::isfinite(deltaSeconds)
        || deltaSeconds < 0.0f) return;
    timeSeconds_ += deltaSeconds * speed_;
    if (loop_) {
        timeSeconds_ = std::fmod(timeSeconds_, durationSeconds_);
        if (timeSeconds_ < 0.0f) timeSeconds_ += durationSeconds_;
    } else if (timeSeconds_ >= durationSeconds_) {
        timeSeconds_ = durationSeconds_;
        playing_ = false;
    } else if (timeSeconds_ <= 0.0f && speed_ < 0.0f) {
        timeSeconds_ = 0.0f;
        playing_ = false;
    }
}

} // namespace engine
