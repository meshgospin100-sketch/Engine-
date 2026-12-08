#include "Renderer.h"
#include <algorithm>
#include <string>
#include "../core/Logger.h"

namespace engine {
namespace {
const char* kVertexShader = R"(
attribute vec3 aPosition;
attribute vec3 aNormal;
attribute vec2 aTexCoord;
uniform mat4 uMVP;
uniform mat4 uModel;
varying vec3 vNormal;
varying vec3 vWorldPosition;
varying vec2 vTexCoord;
void main() {
    vec4 worldPosition = uModel * vec4(aPosition, 1.0);
    vWorldPosition = worldPosition.xyz;
    vNormal = normalize(mat3(uModel) * aNormal);
    vTexCoord = aTexCoord;
    gl_Position = uMVP * vec4(aPosition, 1.0);
}
)";
const char* kFragmentShader = R"(
precision mediump float;
uniform vec3 uBaseColor;
uniform float uAmbient;
uniform float uShininess;
uniform vec3 uLightDirection;
uniform vec3 uCameraPosition;
uniform int uUnlit;
uniform int uHasTexture;
uniform sampler2D uTexture;
varying vec3 vNormal;
varying vec3 vWorldPosition;
varying vec2 vTexCoord;
void main() {
    vec3 texel = vec3(1.0);
    if (uHasTexture == 1) texel = texture2D(uTexture, vTexCoord).rgb;
    vec3 albedo = uBaseColor * texel;
    if (uUnlit == 1) { gl_FragColor = vec4(albedo, 1.0); return; }
    vec3 normal = normalize(vNormal);
    vec3 lightDirection = normalize(-uLightDirection);
    vec3 viewDirection = normalize(uCameraPosition - vWorldPosition);
    vec3 halfDirection = normalize(lightDirection + viewDirection);
    float diffuse = max(dot(normal, lightDirection), 0.0);
    float specular = pow(max(dot(normal, halfDirection), 0.0), max(uShininess, 1.0));
    vec3 illumination = albedo * (uAmbient + diffuse * 0.82);
    illumination += vec3(0.22) * specular * 0.35;
    gl_FragColor = vec4(illumination, 1.0);
}
)";
}

GLuint Renderer::buildProgram() {
    const auto compile = [](GLenum type, const char* source) -> GLuint {
        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);
        GLint ok = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (ok == GL_FALSE) {
            GLint length = 0; glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
            std::string log(static_cast<size_t>(std::max(length, 1)), '\0');
            glGetShaderInfoLog(shader, length, nullptr, log.data());
            Logger::write(LogLevel::Error, "Shader compile failed: " + log);
            glDeleteShader(shader); return 0;
        }
        return shader;
    };
    GLuint vs = compile(GL_VERTEX_SHADER, kVertexShader);
    if (!vs) return 0;
    GLuint fs = compile(GL_FRAGMENT_SHADER, kFragmentShader);
    if (!fs) { glDeleteShader(vs); return 0; }
    GLuint program = glCreateProgram();
    glAttachShader(program, vs); glAttachShader(program, fs);
    glBindAttribLocation(program, 0, "aPosition");
    glBindAttribLocation(program, 1, "aNormal");
    glBindAttribLocation(program, 2, "aTexCoord");
    glLinkProgram(program);
    glDeleteShader(vs); glDeleteShader(fs);
    GLint linked = GL_FALSE; glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked == GL_FALSE) {
        GLint length = 0; glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
        std::string log(static_cast<size_t>(std::max(length, 1)), '\0');
        glGetProgramInfoLog(program, length, nullptr, log.data());
        Logger::write(LogLevel::Error, "Shader link failed: " + log);
        glDeleteProgram(program); return 0;
    }
    return program;
}

void Renderer::initialize() {
    if (initialized_) shutdown();
    program_ = buildProgram();
    if (!program_) { Logger::write(LogLevel::Error, "Renderer shader program creation failed"); return; }
    mvpLocation_ = glGetUniformLocation(program_, "uMVP");
    modelLocation_ = glGetUniformLocation(program_, "uModel");
    colorLocation_ = glGetUniformLocation(program_, "uBaseColor");
    ambientLocation_ = glGetUniformLocation(program_, "uAmbient");
    shininessLocation_ = glGetUniformLocation(program_, "uShininess");
    lightDirectionLocation_ = glGetUniformLocation(program_, "uLightDirection");
    cameraPositionLocation_ = glGetUniformLocation(program_, "uCameraPosition");
    unlitLocation_ = glGetUniformLocation(program_, "uUnlit");
    textureLocation_ = glGetUniformLocation(program_, "uTexture");
    hasTextureLocation_ = glGetUniformLocation(program_, "uHasTexture");
    scene_.buildDefaultScene();
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDisable(GL_CULL_FACE);
    glClearColor(0.39f, 0.57f, 0.72f, 1.0f);
    initialized_ = true;
    Logger::write(LogLevel::Info, "OpenGL ES 2 renderer initialized");
}

void Renderer::resize(int width, int height) {
    width_ = std::max(width, 1); height_ = std::max(height, 1);
    glViewport(0, 0, width_, height_);
}

void Renderer::drawObject(const GameObject& object, const Matrix4& model,
                          const Matrix4& viewProjection) {
    if (!object.active || !object.meshRenderer.mesh) return;
    Mesh& mesh = *object.meshRenderer.mesh;
    if (!mesh.isUploaded() && !mesh.upload()) {
        Logger::write(LogLevel::Error, "Scene mesh buffer upload failed"); return;
    }
    const Matrix4 mvp = Matrix4::multiply(viewProjection, model);
    const Material& material = object.meshRenderer.material;
    glUniformMatrix4fv(mvpLocation_, 1, GL_FALSE, mvp.m);
    glUniformMatrix4fv(modelLocation_, 1, GL_FALSE, model.m);
    glUniform3f(colorLocation_, material.baseColor.x, material.baseColor.y, material.baseColor.z);
    glUniform1f(ambientLocation_, material.ambient);
    glUniform1f(shininessLocation_, material.shininess);
    glUniform3f(lightDirectionLocation_, -0.45f, -1.0f, -0.35f);
    const Vector3 eye = camera_.position();
    glUniform3f(cameraPositionLocation_, eye.x, eye.y, eye.z);
    glUniform1i(unlitLocation_, material.unlit ? 1 : 0);
    const bool hasTexture = material.texture && material.texture->id() != 0;
    glUniform1i(hasTextureLocation_, hasTexture ? 1 : 0);
    glUniform1i(textureLocation_, 0);
    glActiveTexture(GL_TEXTURE0);
    if (hasTexture) material.texture->bind(0);
    else glBindTexture(GL_TEXTURE_2D, 0);
    mesh.draw();
}

void Renderer::render() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (!initialized_) return;
    glUseProgram(program_);
    const Matrix4 viewProjection = Matrix4::multiply(
        camera_.projectionMatrix(static_cast<float>(width_) / static_cast<float>(height_)),
        camera_.viewMatrix());
    const auto& objects = scene_.objects();
    for (std::size_t i = 0; i < objects.size(); ++i)
        drawObject(objects[i], scene_.worldMatrix(static_cast<int>(i)), viewProjection);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
}
void Renderer::orbitCamera(float dx, float dy) { camera_.orbit(dx, dy); }
void Renderer::zoomCamera(float factor) { camera_.zoom(factor); }
void Renderer::shutdown() {
    if (!initialized_ && !program_) return;
    scene_.clear();
    if (program_) glDeleteProgram(program_);
    program_ = 0; initialized_ = false;
    Logger::write(LogLevel::Info, "Renderer shut down");
}
}
