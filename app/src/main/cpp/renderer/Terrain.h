#pragma once
#include <vector>
#include "Mesh.h"

namespace engine {
class Terrain {
public:
    enum class Brush { Raise = 0, Lower = 1, Smooth = 2, Flatten = 3 };

    explicit Terrain(int resolution = 129, float spacing = 0.5f);
    int resolution() const { return resolution_; }
    float spacing() const { return spacing_; }
    float extent() const { return static_cast<float>(resolution_ - 1) * spacing_; }
    float heightAt(int x, int z) const;
    bool sculpt(float localX, float localZ, float radius, float strength,
                float deltaSeconds, Brush brush);
    Mesh buildMesh() const;

private:
    int index(int x, int z) const;
    float sampleClamped(int x, int z) const;
    int resolution_;
    float spacing_;
    std::vector<float> heights_;
};
}
