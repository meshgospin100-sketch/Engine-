#pragma once
#include <memory>
#include <string>
#include <utility>
#include "../math/Transform.h"
#include "../renderer/Mesh.h"
#include "Material.h"

namespace engine {
class Terrain;

struct MeshRendererComponent {
    std::shared_ptr<Mesh> mesh;
    Material material;
};

class GameObject {
public:
    explicit GameObject(std::string objectName) : name(std::move(objectName)) {}
    std::string name;
    Transform transform;
    int parentIndex = -1;
    MeshRendererComponent meshRenderer;
    std::shared_ptr<Terrain> terrain;
    bool active = true;
    bool selectable = true;
};
}
