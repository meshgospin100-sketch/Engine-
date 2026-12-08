#include "Renderer.h"
#include <GLES2/gl2.h>

namespace engine {
void Renderer::initialize() {
    glClearColor(0.055f, 0.075f, 0.11f, 1.0f);
    initialized_ = true;
}
void Renderer::resize(int width, int height) {
    glViewport(0, 0, width, height);
}
void Renderer::render() {
    if (!initialized_) return;
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}
void Renderer::shutdown() {
    initialized_ = false;
}
}
