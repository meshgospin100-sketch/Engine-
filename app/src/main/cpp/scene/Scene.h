#pragma once
#include <memory>
#include <vector>
#include "GameObject.h"

namespace engine {
class Scene {
public:
    void buildDefaultScene();
    void clear();
    int add(GameObject object);
    bool setParent(int childIndex, int parentIndex);
    Matrix4 worldMatrix(int objectIndex) const;
    GameObject* objectAt(int objectIndex);
    const GameObject* objectAt(int objectIndex) const;
    const std::vector<GameObject>& objects() const { return objects_; }
private:
    std::vector<GameObject> objects_;
};
}
