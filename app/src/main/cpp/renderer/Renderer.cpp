#include "Renderer.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>
#include "../core/Logger.h"
#include "ModelImporter.h"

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
uniform float uMetallic;
uniform float uRoughness;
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
    float roughness = clamp(uRoughness, 0.04, 1.0);
    float metallic = clamp(uMetallic, 0.0, 1.0);
    float exponent = mix(128.0, 2.0, roughness);
    float specular = pow(max(dot(normal, halfDirection), 0.0), exponent);
    vec3 f0 = mix(vec3(0.04), albedo, metallic);
    vec3 diffuseColor = albedo * (1.0 - metallic);
    vec3 illumination = diffuseColor * (uAmbient + diffuse * 0.82);
    illumination += f0 * specular * (1.0 - roughness * 0.65);
    gl_FragColor = vec4(illumination, 1.0);
}
)";
const char* kEditorVertexShader = R"(
attribute vec3 aPosition;
attribute vec3 aColor;
uniform mat4 uMVP;
varying vec3 vColor;
void main() {
    vColor = aColor;
    gl_Position = uMVP * vec4(aPosition, 1.0);
}
)";
const char* kEditorFragmentShader = R"(
precision mediump float;
varying vec3 vColor;
void main() { gl_FragColor = vec4(vColor, 1.0); }
)";

GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok == GL_FALSE) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::string log(static_cast<size_t>(std::max(length, 1)), '\0');
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        Logger::write(LogLevel::Error, "Shader compile failed: " + log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

Vector3 transformPoint(const Matrix4& matrix, const Vector3& point) {
    return {
        matrix.m[0] * point.x + matrix.m[4] * point.y + matrix.m[8] * point.z + matrix.m[12],
        matrix.m[1] * point.x + matrix.m[5] * point.y + matrix.m[9] * point.z + matrix.m[13],
        matrix.m[2] * point.x + matrix.m[6] * point.y + matrix.m[10] * point.z + matrix.m[14]
    };
}

float maxWorldScale(const Matrix4& matrix) {
    const float sx = Vector3{matrix.m[0], matrix.m[1], matrix.m[2]}.length();
    const float sy = Vector3{matrix.m[4], matrix.m[5], matrix.m[6]}.length();
    const float sz = Vector3{matrix.m[8], matrix.m[9], matrix.m[10]}.length();
    return std::max(sx, std::max(sy, sz));
}
}

GLuint Renderer::buildProgram() {
    GLuint vs = compileShader(GL_VERTEX_SHADER, kVertexShader);
    if (!vs) return 0;
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, kFragmentShader);
    if (!fs) { glDeleteShader(vs); return 0; }
    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glBindAttribLocation(program, 0, "aPosition");
    glBindAttribLocation(program, 1, "aNormal");
    glBindAttribLocation(program, 2, "aTexCoord");
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked == GL_FALSE) {
        GLint length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
        std::string log(static_cast<size_t>(std::max(length, 1)), '\0');
        glGetProgramInfoLog(program, length, nullptr, log.data());
        Logger::write(LogLevel::Error, "Shader link failed: " + log);
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

GLuint Renderer::buildEditorProgram() {
    GLuint vs = compileShader(GL_VERTEX_SHADER, kEditorVertexShader);
    if (!vs) return 0;
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, kEditorFragmentShader);
    if (!fs) { glDeleteShader(vs); return 0; }
    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glBindAttribLocation(program, 0, "aPosition");
    glBindAttribLocation(program, 1, "aColor");
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked == GL_FALSE) {
        GLint length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
        std::string log(static_cast<size_t>(std::max(length, 1)), '\0');
        glGetProgramInfoLog(program, length, nullptr, log.data());
        Logger::write(LogLevel::Error, "Editor shader link failed: " + log);
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

void Renderer::initialize() {
    if (initialized_) shutdown();
    program_ = buildProgram();
    editorProgram_ = buildEditorProgram();
    if (!program_ || !editorProgram_) {
        Logger::write(LogLevel::Error, "Renderer shader program creation failed");
        if (program_) glDeleteProgram(program_);
        if (editorProgram_) glDeleteProgram(editorProgram_);
        program_ = editorProgram_ = 0;
        return;
    }
    mvpLocation_ = glGetUniformLocation(program_, "uMVP");
    modelLocation_ = glGetUniformLocation(program_, "uModel");
    colorLocation_ = glGetUniformLocation(program_, "uBaseColor");
    ambientLocation_ = glGetUniformLocation(program_, "uAmbient");
    shininessLocation_ = glGetUniformLocation(program_, "uShininess");
    metallicLocation_ = glGetUniformLocation(program_, "uMetallic");
    roughnessLocation_ = glGetUniformLocation(program_, "uRoughness");
    lightDirectionLocation_ = glGetUniformLocation(program_, "uLightDirection");
    cameraPositionLocation_ = glGetUniformLocation(program_, "uCameraPosition");
    unlitLocation_ = glGetUniformLocation(program_, "uUnlit");
    textureLocation_ = glGetUniformLocation(program_, "uTexture");
    hasTextureLocation_ = glGetUniformLocation(program_, "uHasTexture");
    editorMvpLocation_ = glGetUniformLocation(editorProgram_, "uMVP");
    glGenBuffers(1, &editorVertexBuffer_);

    scene_.buildDefaultScene();
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);
    glClearColor(0.075f, 0.095f, 0.12f, 1.0f);
    initialized_ = true;
    Logger::write(LogLevel::Info, "OpenGL ES editor viewport initialized");
}

void Renderer::resize(int width, int height) {
    width_ = std::max(width, 1);
    height_ = std::max(height, 1);
    glViewport(0, 0, width_, height_);
}

void Renderer::drawObject(const GameObject& object, const Matrix4& model,
                          const Matrix4& viewProjection) {
    if (!object.active || !object.meshRenderer.mesh) return;
    Mesh& mesh = *object.meshRenderer.mesh;
    if (!mesh.isUploaded() && !mesh.upload()) {
        Logger::write(LogLevel::Error, "Scene mesh buffer upload failed");
        return;
    }
    const Matrix4 mvp = Matrix4::multiply(viewProjection, model);
    const Material& material = object.meshRenderer.material;
    glUniformMatrix4fv(mvpLocation_, 1, GL_FALSE, mvp.m);
    glUniformMatrix4fv(modelLocation_, 1, GL_FALSE, model.m);
    glUniform3f(colorLocation_, material.baseColor.x, material.baseColor.y, material.baseColor.z);
    glUniform1f(ambientLocation_, material.ambient);
    glUniform1f(shininessLocation_, material.shininess);
    glUniform1f(metallicLocation_, material.metallic);
    glUniform1f(roughnessLocation_, material.roughness);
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

void Renderer::drawEditorOverlay(const Matrix4& viewProjection) {
    if (!editorProgram_ || !editorVertexBuffer_) return;
    struct EditorVertex { float position[3]; float color[3]; };
    std::vector<EditorVertex> vertices;
    vertices.reserve(128);
    const auto addLine = [&vertices](const Vector3& a, const Vector3& b, const Vector3& color) {
        vertices.push_back({{a.x, a.y, a.z}, {color.x, color.y, color.z}});
        vertices.push_back({{b.x, b.y, b.z}, {color.x, color.y, color.z}});
    };

    addLine({0.0f, 0.018f, 0.0f}, {4.0f, 0.018f, 0.0f}, {0.95f, 0.23f, 0.20f});
    addLine({0.0f, 0.018f, 0.0f}, {0.0f, 4.0f, 0.0f}, {0.25f, 0.88f, 0.38f});
    addLine({0.0f, 0.018f, 0.0f}, {0.0f, 0.018f, 4.0f}, {0.25f, 0.55f, 1.0f});

    const GameObject* selected = scene_.objectAt(selectedIndex_);
    if (selected && selected->active && selected->meshRenderer.mesh) {
        const Matrix4 model = scene_.worldMatrix(selectedIndex_);
        const float bounds = 1.035f;
        Vector3 corners[8];
        int corner = 0;
        for (int z = -1; z <= 1; z += 2)
            for (int y = -1; y <= 1; y += 2)
                for (int x = -1; x <= 1; x += 2)
                    corners[corner++] = transformPoint(model,
                        {x * bounds, y * bounds, z * bounds});

        const int edges[12][2] = {
            {0,1},{0,2},{0,4},{1,3},{1,5},{2,3},
            {2,6},{3,7},{4,5},{4,6},{5,7},{6,7}
        };
        for (const auto& edge : edges)
            addLine(corners[edge[0]], corners[edge[1]], {1.0f, 0.78f, 0.18f});

        const Vector3 center{model.m[12], model.m[13], model.m[14]};
        const float axisLength = std::max(1.25f, maxWorldScale(model) * 1.8f);
        addLine(center, center + Vector3{axisLength, 0.0f, 0.0f}, {1.0f, 0.20f, 0.16f});
        addLine(center, center + Vector3{0.0f, axisLength, 0.0f}, {0.20f, 1.0f, 0.35f});
        addLine(center, center + Vector3{0.0f, 0.0f, axisLength}, {0.20f, 0.55f, 1.0f});
    }

    if (vertices.empty()) return;
    glUseProgram(editorProgram_);
    glUniformMatrix4fv(editorMvpLocation_, 1, GL_FALSE, viewProjection.m);
    glBindBuffer(GL_ARRAY_BUFFER, editorVertexBuffer_);
    glBufferData(GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(vertices.size() * sizeof(EditorVertex)),
        vertices.data(), GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(EditorVertex),
        reinterpret_cast<const void*>(offsetof(EditorVertex, position)));
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(EditorVertex),
        reinterpret_cast<const void*>(offsetof(EditorVertex, color)));
    glDepthMask(GL_FALSE);
    glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(vertices.size()));
    glDepthMask(GL_TRUE);
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glUseProgram(0);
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
    drawEditorOverlay(viewProjection);
}

void Renderer::orbitCamera(float dx, float dy) { camera_.orbit(dx, dy); }
void Renderer::zoomCamera(float factor) { camera_.zoom(factor); }
void Renderer::panCamera(float dx, float dy) { camera_.pan(dx, dy, static_cast<float>(height_)); }

void Renderer::selectAt(float ndcX, float ndcY) {
    const float aspect = static_cast<float>(width_) / static_cast<float>(height_);
    const Vector3 origin = camera_.position();
    const Vector3 direction = camera_.rayDirection(ndcX, ndcY, aspect);
    float nearestDistance = 1.0e30f;
    int nearestIndex = -1;
    const auto& objects = scene_.objects();
    for (std::size_t i = 0; i < objects.size(); ++i) {
        const GameObject& object = objects[i];
        if (!object.active || !object.selectable || !object.meshRenderer.mesh) continue;
        const Matrix4 model = scene_.worldMatrix(static_cast<int>(i));
        const Vector3 center{model.m[12], model.m[13], model.m[14]};
        const float radius = maxWorldScale(model) * 1.78f;
        const Vector3 offset = origin - center;
        const float b = Vector3::dot(offset, direction);
        const float c = Vector3::dot(offset, offset) - radius * radius;
        const float discriminant = b * b - c;
        if (discriminant < 0.0f) continue;
        const float root = std::sqrt(discriminant);
        float distance = -b - root;
        if (distance < 0.0f) distance = -b + root;
        if (distance >= 0.0f && distance < nearestDistance) {
            nearestDistance = distance;
            nearestIndex = static_cast<int>(i);
        }
    }
    selectedIndex_ = nearestIndex;
}

void Renderer::selectObject(int objectIndex) {
    const GameObject* object = scene_.objectAt(objectIndex);
    selectedIndex_ = (object && object->active && object->selectable
        && object->meshRenderer.mesh) ? objectIndex : -1;
}

int Renderer::importModel(const std::string& path) {
    ModelImportResult imported = ModelImporter::loadGLTF(path);
    if (!imported.success) {
        Logger::write(LogLevel::Error, "Model import failed: " + imported.error);
        return 0;
    }
    int firstIndex = -1;
    for (GameObject& object : imported.objects) {
        const int index = scene_.add(std::move(object));
        if (firstIndex < 0) firstIndex = index;
    }
    selectedIndex_ = firstIndex;
    Logger::write(LogLevel::Info, "Imported model objects: " + std::to_string(imported.objects.size()));
    return static_cast<int>(imported.objects.size());
}

void Renderer::setEditorTool(int tool) {
    editorTool_ = std::clamp(tool, 0, 3);
    selectedAxis_ = -1;
}

void Renderer::beginManipulation(float pixelX, float pixelY) {
    selectedAxis_ = -1;
    if (editorTool_ == 0) return;
    const GameObject* object = scene_.objectAt(selectedIndex_);
    if (!object || !object->active || !object->selectable) return;
    const Matrix4 model = scene_.worldMatrix(selectedIndex_);
    const Vector3 center{model.m[12], model.m[13], model.m[14]};
    const float axisLength = std::max(1.25f, maxWorldScale(model) * 1.8f);
    const Vector3 axes[3] = {
        {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}
    };
    const Matrix4 vp = Matrix4::multiply(
        camera_.projectionMatrix(static_cast<float>(width_) / static_cast<float>(height_)),
        camera_.viewMatrix());
    const auto project = [this, &vp](const Vector3& point, float& sx, float& sy) {
        const float cx = vp.m[0]*point.x + vp.m[4]*point.y + vp.m[8]*point.z + vp.m[12];
        const float cy = vp.m[1]*point.x + vp.m[5]*point.y + vp.m[9]*point.z + vp.m[13];
        const float cw = vp.m[3]*point.x + vp.m[7]*point.y + vp.m[11]*point.z + vp.m[15];
        if (cw <= 0.001f) return false;
        sx = (cx/cw*0.5f+0.5f)*static_cast<float>(width_);
        sy = (0.5f-cy/cw*0.5f)*static_cast<float>(height_);
        return true;
    };
    float sx=0.0f, sy=0.0f;
    if (!project(center,sx,sy)) return;
    float best=26.0f;
    for (int i=0;i<3;++i) {
        float ex=0.0f, ey=0.0f;
        if (!project(center+axes[i]*axisLength,ex,ey)) continue;
        const float vx=ex-sx, vy=ey-sy, len2=vx*vx+vy*vy;
        if (len2<16.0f) continue;
        const float t=std::clamp(((pixelX-sx)*vx+(pixelY-sy)*vy)/len2,0.0f,1.0f);
        const float px=sx+vx*t, py=sy+vy*t;
        const float d=std::sqrt((pixelX-px)*(pixelX-px)+(pixelY-py)*(pixelY-py));
        if (d<best) {
            best=d; selectedAxis_=i;
            const float len=std::sqrt(len2);
            dragAxisScreen_={vx/len,vy/len,0.0f};
            dragAxisWorld_=axes[i];
        }
    }
    if (selectedAxis_>=0) {
        constexpr float halfFov=55.0f*0.017453292519943295f*0.5f;
        const float depth=(camera_.position()-center).length();
        dragUnitsPerPixel_=(2.0f*depth*std::tan(halfFov))/static_cast<float>(std::max(height_,1));
    }
}

void Renderer::manipulateSelected(float dx, float dy) {
    if (editorTool_ == 0) {
        orbitCamera(dx, dy);
        return;
    }
    GameObject* object = scene_.objectAt(selectedIndex_);
    if (!object || !object->selectable) return;
    if (selectedAxis_ >= 0 && dragUnitsPerPixel_ > 0.0f) {
        const float amount = (dx*dragAxisScreen_.x + dy*dragAxisScreen_.y);
        if (editorTool_ == 1) {
            object->transform.position = object->transform.position
                + dragAxisWorld_ * (amount * dragUnitsPerPixel_);
        } else if (editorTool_ == 2) {
            const float angle=amount*0.55f;
            if (selectedAxis_==0) object->transform.rotationDegrees.x+=angle;
            if (selectedAxis_==1) object->transform.rotationDegrees.y+=angle;
            if (selectedAxis_==2) object->transform.rotationDegrees.z+=angle;
        } else if (editorTool_ == 3) {
            const float factor=std::exp(amount*0.005f);
            if (selectedAxis_==0) object->transform.scale.x=std::clamp(object->transform.scale.x*factor,0.05f,100.0f);
            if (selectedAxis_==1) object->transform.scale.y=std::clamp(object->transform.scale.y*factor,0.05f,100.0f);
            if (selectedAxis_==2) object->transform.scale.z=std::clamp(object->transform.scale.z*factor,0.05f,100.0f);
        }
        return;
    }
    if (editorTool_ == 1) {
        const float units = camera_.worldUnitsPerPixel(static_cast<float>(height_));
        object->transform.position = object->transform.position
            + camera_.rightVector() * (dx * units)
            + camera_.upVector() * (-dy * units);
    } else if (editorTool_ == 2) {
        object->transform.rotationDegrees.y += dx * 0.55f;
        object->transform.rotationDegrees.x += dy * 0.55f;
    } else if (editorTool_ == 3) {
        const float factor = std::exp((dx - dy) * 0.005f);
        object->transform.scale.x = std::clamp(object->transform.scale.x * factor, 0.05f, 100.0f);
        object->transform.scale.y = std::clamp(object->transform.scale.y * factor, 0.05f, 100.0f);
        object->transform.scale.z = std::clamp(object->transform.scale.z * factor, 0.05f, 100.0f);
    }
}

void Renderer::shutdown() {
    if (!initialized_ && !program_ && !editorProgram_) return;
    scene_.clear();
    if (program_) glDeleteProgram(program_);
    if (editorProgram_) glDeleteProgram(editorProgram_);
    if (editorVertexBuffer_) glDeleteBuffers(1, &editorVertexBuffer_);
    program_ = editorProgram_ = editorVertexBuffer_ = 0;
    selectedIndex_ = -1;
    selectedAxis_ = -1;
    initialized_ = false;
    Logger::write(LogLevel::Info, "Editor viewport shut down");
}
}
