#include "Renderer.h"
#include <algorithm>
#include <cmath>
#include "Terrain.h"

namespace engine {
void Renderer::setTerrainBrush(int brush) {
    terrainBrush_ = std::clamp(brush, 0, 3);
}

bool Renderer::sculptTerrainAt(float ndcX, float ndcY, float deltaSeconds) {
    if (!initialized_) return false;
    const Vector3 origin = camera_.position();
    const Vector3 direction = camera_.rayDirection(
        ndcX, ndcY, static_cast<float>(width_) / static_cast<float>(height_));
    const auto& objects = scene_.objects();

    for (std::size_t i = 0; i < objects.size(); ++i) {
        GameObject* object = scene_.objectAt(static_cast<int>(i));
        if (!object || !object->active || !object->terrain || !object->meshRenderer.mesh)
            continue;

        const Vector3 position = object->transform.position;
        const Vector3 scale = object->transform.scale;
        if (std::abs(scale.x) < 1.0e-5f || std::abs(scale.y) < 1.0e-5f
            || std::abs(scale.z) < 1.0e-5f) return false;

        float hitX = 0.0f, hitZ = 0.0f;
        bool hit = false;
        float previousDifference = 1.0e30f;
        for (float distance = 0.1f; distance <= 300.0f; distance += 0.2f) {
            const Vector3 world = origin + direction * distance;
            const float localX = (world.x - position.x) / scale.x;
            const float localY = (world.y - position.y) / scale.y;
            const float localZ = (world.z - position.z) / scale.z;
            const float half = object->terrain->extent() * 0.5f;
            if (localX < -half || localX > half || localZ < -half || localZ > half) {
                previousDifference = 1.0e30f;
                continue;
            }

            const float gx = (localX + half) / object->terrain->spacing();
            const float gz = (localZ + half) / object->terrain->spacing();
            const int x0 = std::clamp(static_cast<int>(std::floor(gx)), 0,
                                      object->terrain->resolution() - 1);
            const int z0 = std::clamp(static_cast<int>(std::floor(gz)), 0,
                                      object->terrain->resolution() - 1);
            const int x1 = std::min(x0 + 1, object->terrain->resolution() - 1);
            const int z1 = std::min(z0 + 1, object->terrain->resolution() - 1);
            const float tx = gx - static_cast<float>(x0);
            const float tz = gz - static_cast<float>(z0);
            const float h0 = object->terrain->heightAt(x0, z0) * (1.0f - tx)
                           + object->terrain->heightAt(x1, z0) * tx;
            const float h1 = object->terrain->heightAt(x0, z1) * (1.0f - tx)
                           + object->terrain->heightAt(x1, z1) * tx;
            const float surface = h0 * (1.0f - tz) + h1 * tz;
            const float difference = localY - surface;
            if (difference <= 0.0f && previousDifference > 0.0f) {
                hitX = localX;
                hitZ = localZ;
                hit = true;
                break;
            }
            previousDifference = difference;
        }

        if (!hit) return false;
        const auto brush = static_cast<Terrain::Brush>(terrainBrush_);
        if (!object->terrain->sculpt(hitX, hitZ, terrainBrushRadius_,
                                     terrainBrushStrength_, deltaSeconds, brush))
            return false;

        object->meshRenderer.mesh->release();
        object->meshRenderer.mesh = std::make_shared<Mesh>(object->terrain->buildMesh());
        selectedIndex_ = static_cast<int>(i);
        return true;
    }
    return false;
}
}
