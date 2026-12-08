#pragma once

namespace engine {
class Renderer {
public:
    void initialize();
    void resize(int width, int height);
    void render();
    void shutdown();
private:
    bool initialized_ = false;
};
}
