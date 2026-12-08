#include "Scene.h"
#include <utility>
#include "../renderer/Mesh.h"

namespace engine {
void Scene::clear() {
    for (GameObject& object : objects_) {
        if (object.meshRenderer.mesh) object.meshRenderer.mesh->release();
    }
    objects_.clear();
}

void Scene::add(GameObject object) {
    objects_.push_back(std::move(object));
}

void Scene::buildDefaultScene() {
    clear();

    auto floorMesh = std::make_shared<Mesh>(Mesh::createPlane(18.0f));
    GameObject floor("Ground");
    floor.meshRenderer.mesh = floorMesh;
    floor.meshRenderer.material.baseColor = {0.30f, 0.34f, 0.39f};
    floor.meshRenderer.material.ambient = 0.48f;
    add(std::move(floor));

    auto gridMesh = std::make_shared<Mesh>(Mesh::createGrid(18.0f, 1.0f));
    GameObject grid("World Grid");
    grid.meshRenderer.mesh = gridMesh;
    grid.meshRenderer.material.baseColor = {0.13f, 0.18f, 0.23f};
    grid.meshRenderer.material.unlit = true;
    add(std::move(grid));

    auto cubeMesh = std::make_shared<Mesh>(Mesh::createCube());

    GameObject mainCube("Main Cube");
    mainCube.transform.position = {0.0f, 1.0f, 0.0f};
    mainCube.transform.scale = {1.0f, 1.0f, 1.0f};
    mainCube.transform.rotationDegrees = {12.0f, 28.0f, 0.0f};
    mainCube.meshRenderer.mesh = cubeMesh;
    mainCube.meshRenderer.material.baseColor = {0.14f, 0.48f, 0.92f};
    mainCube.meshRenderer.material.shininess = 48.0f;
    add(std::move(mainCube));

    GameObject leftCube("Secondary Cube");
    leftCube.transform.position = {-3.0f, 0.65f, -1.5f};
    leftCube.transform.scale = {0.65f, 0.65f, 0.65f};
    leftCube.meshRenderer.mesh = cubeMesh;
    leftCube.meshRenderer.material.baseColor = {0.95f, 0.48f, 0.13f};
    add(std::move(leftCube));

    GameObject rightCube("Third Cube");
    rightCube.transform.position = {2.7f, 0.85f, -2.0f};
    rightCube.transform.scale = {0.85f, 0.85f, 0.85f};
    rightCube.transform.rotationDegrees = {0.0f, -22.0f, 0.0f};
    rightCube.meshRenderer.mesh = cubeMesh;
    rightCube.meshRenderer.material.baseColor = {0.20f, 0.75f, 0.48f};
    add(std::move(rightCube));
}
}
