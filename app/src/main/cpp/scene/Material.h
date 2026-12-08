#pragma once
#include <memory>
#include "../math/Vector3.h"
#include "../renderer/Texture2D.h"
namespace engine {
struct Material {
 Vector3 baseColor{0.75f,0.78f,0.82f};
 float ambient=0.30f, shininess=24.0f, metallic=0.0f, roughness=0.7f;
 bool unlit=false;
 std::shared_ptr<Texture2D> texture;
};
}