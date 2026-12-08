#pragma once
#include <string>
#include <vector>
#include "../scene/GameObject.h"
namespace engine {
struct ModelImportResult { std::vector<GameObject> objects; std::string error; bool success=false; };
class ModelImporter { public: static ModelImportResult loadGLTF(const std::string& path); };
}