#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "../math/Matrix4.h"

namespace engine {

enum class AnimationPath : std::uint8_t {
    Translation,
    Rotation,
    Scale,
    Weights
};

enum class AnimationInterpolation : std::uint8_t {
    Step,
    Linear,
    CubicSpline
};

struct AnimationNodePose {
    Vector3 translation{0.0f, 0.0f, 0.0f};
    // glTF quaternion component order: x, y, z, w.
    float rotation[4]{0.0f, 0.0f, 0.0f, 1.0f};
    Vector3 scale{1.0f, 1.0f, 1.0f};
};

struct AnimationNode {
    std::string name;
    int parentIndex = -1;
    AnimationNodePose bindPose;
    AnimationNodePose pose;
    Matrix4 localMatrix = Matrix4::identity();
    Matrix4 worldMatrix = Matrix4::identity();
};

struct AnimationChannel {
    std::uint32_t nodeIndex = 0;
    AnimationPath path = AnimationPath::Translation;
    AnimationInterpolation interpolation = AnimationInterpolation::Linear;
    std::uint32_t componentCount = 3;
    std::vector<float> keyTimes;
    // STEP/LINEAR: one value per key. CUBICSPLINE: in-tangent, value,
    // out-tangent for every key, as specified by glTF 2.0.
    std::vector<float> values;
};

struct AnimationClip {
    std::string name;
    float durationSeconds = 0.0f;
    std::vector<AnimationChannel> channels;
};

class AnimationPlayer {
public:
    void setClip(int clipIndex, float durationSeconds, bool loop = true);
    void play();
    void pause();
    void stop();
    void seek(float seconds);
    void setSpeed(float speed);
    void update(float deltaSeconds);

    int clipIndex() const { return clipIndex_; }
    float timeSeconds() const { return timeSeconds_; }
    float durationSeconds() const { return durationSeconds_; }
    float speed() const { return speed_; }
    bool isPlaying() const { return playing_; }
    bool isLooping() const { return loop_; }

private:
    int clipIndex_ = -1;
    float timeSeconds_ = 0.0f;
    float durationSeconds_ = 0.0f;
    float speed_ = 1.0f;
    bool playing_ = false;
    bool loop_ = true;
};

// Samples one glTF animation channel at a clip-local time.
// Returns false for malformed or unsupported channel data.
bool sampleAnimationChannel(const AnimationChannel& channel, float timeSeconds,
                            std::vector<float>& output);

// Builds a column-major TRS matrix from a glTF node pose.
Matrix4 animationPoseMatrix(const AnimationNodePose& pose);

// Normalizes a glTF quaternion in x,y,z,w order.
void normalizeAnimationQuaternion(float rotation[4]);

} // namespace engine
