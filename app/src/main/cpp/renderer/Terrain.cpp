#include "Terrain.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace engine {
Terrain::Terrain(int resolution, float spacing)
    : resolution_(std::clamp(resolution, 3, 255)),
      spacing_(std::max(spacing, 0.05f)),
      heights_(static_cast<std::size_t>(resolution_ * resolution_), 0.0f) {}

int Terrain::index(int x, int z) const {
    return z * resolution_ + x;
}

float Terrain::sampleClamped(int x, int z) const {
    x = std::clamp(x, 0, resolution_ - 1);
    z = std::clamp(z, 0, resolution_ - 1);
    return heights_[static_cast<std::size_t>(index(x, z))];
}

float Terrain::heightAt(int x, int z) const {
    if (x < 0 || z < 0 || x >= resolution_ || z >= resolution_) return 0.0f;
    return heights_[static_cast<std::size_t>(index(x, z))];
}

bool Terrain::sculpt(float localX, float localZ, float radius, float strength,
                     float deltaSeconds, Brush brush) {
    radius = std::max(radius, spacing_);
    strength = std::clamp(strength, 0.0f, 100.0f);
    deltaSeconds = std::clamp(deltaSeconds, 0.0f, 0.1f);
    if (strength <= 0.0f || deltaSeconds <= 0.0f) return false;

    const float half = extent() * 0.5f;
    const float gridX = (localX + half) / spacing_;
    const float gridZ = (localZ + half) / spacing_;
    const int minX = std::max(0, static_cast<int>(std::floor(gridX - radius / spacing_)));
    const int maxX = std::min(resolution_ - 1, static_cast<int>(std::ceil(gridX + radius / spacing_)));
    const int minZ = std::max(0, static_cast<int>(std::floor(gridZ - radius / spacing_)));
    const int maxZ = std::min(resolution_ - 1, static_cast<int>(std::ceil(gridZ + radius / spacing_)));
    if (minX > maxX || minZ > maxZ) return false;

    const int centerX = std::clamp(static_cast<int>(std::round(gridX)), 0, resolution_ - 1);
    const int centerZ = std::clamp(static_cast<int>(std::round(gridZ)), 0, resolution_ - 1);
    const float flattenHeight = sampleClamped(centerX, centerZ);
    std::vector<float> smoothed;
    if (brush == Brush::Smooth) smoothed = heights_;

    bool changed = false;
    for (int z = minZ; z <= maxZ; ++z) {
        for (int x = minX; x <= maxX; ++x) {
            const float dx = (static_cast<float>(x) - gridX) * spacing_;
            const float dz = (static_cast<float>(z) - gridZ) * spacing_;
            const float distance = std::sqrt(dx * dx + dz * dz);
            if (distance >= radius) continue;
            const float t = 1.0f - distance / radius;
            const float falloff = t * t * (3.0f - 2.0f * t);
            float& current = heights_[static_cast<std::size_t>(index(x, z))];
            const float before = current;
            if (brush == Brush::Raise) current += strength * deltaSeconds * falloff;
            else if (brush == Brush::Lower) current -= strength * deltaSeconds * falloff;
            else if (brush == Brush::Flatten) {
                const float alpha = std::clamp(strength * deltaSeconds * falloff, 0.0f, 1.0f);
                current += (flattenHeight - current) * alpha;
            } else {
                float sum = 0.0f;
                int count = 0;
                for (int oz = -1; oz <= 1; ++oz)
                    for (int ox = -1; ox <= 1; ++ox) {
                        sum += smoothed[static_cast<std::size_t>(index(
                            std::clamp(x + ox, 0, resolution_ - 1),
                            std::clamp(z + oz, 0, resolution_ - 1)))];
                        ++count;
                    }
                const float average = sum / static_cast<float>(count);
                const float alpha = std::clamp(strength * deltaSeconds * falloff, 0.0f, 1.0f);
                current += (average - current) * alpha;
            }
            changed = changed || std::abs(current - before) > 1.0e-6f;
        }
    }
    return changed;
}

Mesh Terrain::buildMesh() const {
    std::vector<Vertex> vertices;
    std::vector<unsigned short> indices;
    vertices.reserve(static_cast<std::size_t>(resolution_ * resolution_));
    indices.reserve(static_cast<std::size_t>((resolution_ - 1) * (resolution_ - 1) * 6));
    const float half = extent() * 0.5f;

    for (int z = 0; z < resolution_; ++z) {
        for (int x = 0; x < resolution_; ++x) {
            const float left = sampleClamped(x - 1, z);
            const float right = sampleClamped(x + 1, z);
            const float down = sampleClamped(x, z - 1);
            const float up = sampleClamped(x, z + 1);
            const float nx = left - right;
            const float ny = 2.0f * spacing_;
            const float nz = down - up;
            const float length = std::sqrt(nx * nx + ny * ny + nz * nz);
            const float invLength = length > 1.0e-6f ? 1.0f / length : 1.0f;
            vertices.push_back({
                {-half + static_cast<float>(x) * spacing_,
                 sampleClamped(x, z),
                 -half + static_cast<float>(z) * spacing_},
                {nx * invLength, ny * invLength, nz * invLength},
                {static_cast<float>(x) / static_cast<float>(resolution_ - 1),
                 static_cast<float>(z) / static_cast<float>(resolution_ - 1)}
            });
        }
    }

    for (int z = 0; z < resolution_ - 1; ++z) {
        for (int x = 0; x < resolution_ - 1; ++x) {
            const unsigned short a = static_cast<unsigned short>(index(x, z));
            const unsigned short b = static_cast<unsigned short>(index(x + 1, z));
            const unsigned short c = static_cast<unsigned short>(index(x, z + 1));
            const unsigned short d = static_cast<unsigned short>(index(x + 1, z + 1));
            indices.insert(indices.end(), {a, c, b, b, c, d});
        }
    }
    return Mesh(std::move(vertices), std::move(indices));
}
}
