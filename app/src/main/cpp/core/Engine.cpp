#include "Engine.h"
#include "Logger.h"
namespace engine {
void Engine::initialize() {
    renderer_.initialize(); running_ = true;
    Logger::write(LogLevel::Info, "Engine initialized");
}
void Engine::resize(int width, int height) { renderer_.resize(width, height); }
void Engine::update(double deltaSeconds) {
    if (!running_ || deltaSeconds < 0.0) return;
}
void Engine::render() { if (running_) renderer_.render(); }
void Engine::orbitCamera(float dx, float dy) { if (running_) renderer_.orbitCamera(dx, dy); }
void Engine::zoomCamera(float factor) { if (running_) renderer_.zoomCamera(factor); }
void Engine::shutdown() {
    if (!running_) return;
    renderer_.shutdown(); running_ = false;
    Logger::write(LogLevel::Info, "Engine shut down");
}
}
