#pragma once
#include <GLES2/gl2.h>
#include "Camera.h"
#include "../scene/Scene.h"
namespace engine {
class Renderer {
public:
    void initialize(); void resize(int width, int height); void render(); void shutdown();
    void orbitCamera(float deltaX, float deltaY); void zoomCamera(float factor);
private:
    GLuint buildProgram();
    void drawObject(const GameObject& object, const Matrix4& model, const Matrix4& viewProjection);
    GLuint program_ = 0;
    GLint mvpLocation_ = -1, modelLocation_ = -1, colorLocation_ = -1;
    GLint ambientLocation_ = -1, shininessLocation_ = -1;
    GLint lightDirectionLocation_ = -1, cameraPositionLocation_ = -1, unlitLocation_ = -1;
    GLint textureLocation_ = -1, hasTextureLocation_ = -1;
    int width_ = 1, height_ = 1;
    bool initialized_ = false;
    Camera camera_;
    Scene scene_;
};
}
