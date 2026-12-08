#pragma once
#include "../renderer/Renderer.h"
namespace engine {
class Engine {
public:
    void initialize(); void resize(int width, int height);
    void update(double deltaSeconds); void render();
    void orbitCamera(float deltaX, float deltaY); void zoomCamera(float factor);
    void shutdown();
private:
    Renderer renderer_;
    bool running_ = false;
};
}
