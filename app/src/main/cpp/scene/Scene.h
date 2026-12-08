#pragma once
#include <memory>
#include <vector>
#include "GameObject.h"

namespace engine {
class Scene {
public:
    void buildDefaultScene();
    void clear();
    void add(GameObject object);
    const std::vector<GameObject>& objects() const { return objects_; }
private:
    std::vector<GameObject> objects_;
};
}
