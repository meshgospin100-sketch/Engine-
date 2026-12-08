#include "Scene.h"
#include <utility>
#include "../renderer/Mesh.h"
#include "../renderer/Terrain.h"
#include "../renderer/Texture2D.h"

namespace engine {
void Scene::clear() {
    for (GameObject& object : objects_) {
        if (object.meshRenderer.mesh) object.meshRenderer.mesh->release();
    }
    objects_.clear();
}

int Scene::add(GameObject object) {
    objects_.push_back(std::move(object));
    return static_cast<int>(objects_.size() - 1);
}

GameObject* Scene::objectAt(int objectIndex) {
    if (objectIndex < 0 || objectIndex >= static_cast<int>(objects_.size())) return nullptr;
    return &objects_[static_cast<std::size_t>(objectIndex)];
}
const GameObject* Scene::objectAt(int objectIndex) const {
    if (objectIndex < 0 || objectIndex >= static_cast<int>(objects_.size())) return nullptr;
    return &objects_[static_cast<std::size_t>(objectIndex)];
}

bool Scene::setParent(int childIndex, int parentIndex) {
    const int count = static_cast<int>(objects_.size());
    if (childIndex < 0 || childIndex >= count) return false;
    if (parentIndex < -1 || parentIndex >= count || childIndex == parentIndex) return false;

    int ancestor = parentIndex;
    while (ancestor >= 0) {
        if (ancestor == childIndex) return false;
        ancestor = objects_[static_cast<std::size_t>(ancestor)].parentIndex;
    }
    objects_[static_cast<std::size_t>(childIndex)].parentIndex = parentIndex;
    return true;
}

Matrix4 Scene::worldMatrix(int objectIndex) const {
    if (objectIndex < 0 || objectIndex >= static_cast<int>(objects_.size()))
        return Matrix4::identity();
    const GameObject& object = objects_[static_cast<std::size_t>(objectIndex)];
    const Matrix4 local = object.transform.matrix();
    if (object.parentIndex < 0) return local;
    return Matrix4::multiply(worldMatrix(object.parentIndex), local);
}

void Scene::buildDefaultScene() {
    clear();

    GameObject root("Scene Root");
    root.selectable = false;
    const int rootIndex = add(std::move(root));

    GameObject landscape("Landscape");
    landscape.terrain = std::make_shared<Terrain>(129, 0.5f);
    landscape.meshRenderer.mesh = std::make_shared<Mesh>(landscape.terrain->buildMesh());
    landscape.meshRenderer.material.baseColor = {0.24f, 0.39f, 0.20f};
    landscape.meshRenderer.material.ambient = 0.72f;
    landscape.meshRenderer.material.roughness = 0.92f;
    const int landscapeIndex = add(std::move(landscape));
    setParent(landscapeIndex, rootIndex);

    auto gridMesh = std::make_shared<Mesh>(Mesh::createGrid(80.0f, 1.0f));
    GameObject grid("World Grid");
    grid.selectable = false;
    grid.meshRenderer.mesh = gridMesh;
    grid.meshRenderer.material.baseColor = {0.15f, 0.19f, 0.24f};
    grid.meshRenderer.material.unlit = true;
    const int gridIndex = add(std::move(grid));
    setParent(gridIndex, rootIndex);

    auto majorGridMesh = std::make_shared<Mesh>(Mesh::createGrid(80.0f, 5.0f));
    GameObject majorGrid("Major Grid");
    majorGrid.selectable = false;
    majorGrid.meshRenderer.mesh = majorGridMesh;
    majorGrid.meshRenderer.material.baseColor = {0.28f, 0.33f, 0.40f};
    majorGrid.meshRenderer.material.unlit = true;
    const int majorGridIndex = add(std::move(majorGrid));
    setParent(majorGridIndex, rootIndex);

    auto cubeMesh = std::make_shared<Mesh>(Mesh::createCube());
    auto checkerTexture = std::make_shared<Texture2D>();
    checkerTexture->createChecker(64, 8);

    GameObject mainCube("Main Cube");
    mainCube.transform.position = {0.0f, 1.0f, 0.0f};
    mainCube.transform.rotationDegrees = {12.0f, 28.0f, 0.0f};
    mainCube.meshRenderer.mesh = cubeMesh;
    mainCube.meshRenderer.material.baseColor = {0.14f, 0.48f, 0.92f};
    mainCube.meshRenderer.material.shininess = 48.0f;
    mainCube.meshRenderer.material.texture = checkerTexture;
    const int mainCubeIndex = add(std::move(mainCube));
    setParent(mainCubeIndex, rootIndex);

    GameObject leftCube("Secondary Cube");
    leftCube.transform.position = {-3.0f, 0.65f, -1.5f};
    leftCube.transform.scale = {0.65f, 0.65f, 0.65f};
    leftCube.meshRenderer.mesh = cubeMesh;
    leftCube.meshRenderer.material.baseColor = {0.95f, 0.48f, 0.13f};
    const int leftCubeIndex = add(std::move(leftCube));
    setParent(leftCubeIndex, rootIndex);

    GameObject rightCube("Third Cube");
    rightCube.transform.position = {2.7f, 0.85f, -2.0f};
    rightCube.transform.scale = {0.85f, 0.85f, 0.85f};
    rightCube.transform.rotationDegrees = {0.0f, -22.0f, 0.0f};
    rightCube.meshRenderer.mesh = cubeMesh;
    rightCube.meshRenderer.material.baseColor = {0.20f, 0.75f, 0.48f};
    rightCube.meshRenderer.material.texture = checkerTexture;
    const int rightCubeIndex = add(std::move(rightCube));
    setParent(rightCubeIndex, rootIndex);
}
}
