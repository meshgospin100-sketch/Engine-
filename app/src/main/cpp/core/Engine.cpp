#include "Engine.h"
#include "Logger.h"

namespace engine {
void Engine::initialize() {
    renderer_.initialize();
    running_ = true;
    Logger::write(LogLevel::Info, "Engine initialized");
}
void Engine::resize(int width, int height) {
    renderer_.resize(width, height);
}
void Engine::update(double deltaSeconds) {
    if (!running_ || deltaSeconds < 0.0) return;
    // Engine frame systems will be updated here as they are implemented.
}
void Engine::render() {
    if (running_) renderer_.render();
}
void Engine::shutdown() {
    if (!running_) return;
    renderer_.shutdown();
    running_ = false;
    Logger::write(LogLevel::Info, "Engine shut down");
}
}
