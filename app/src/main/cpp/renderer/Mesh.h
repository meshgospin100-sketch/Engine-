#pragma once
#include <GLES2/gl2.h>
#include <vector>

namespace engine {
struct Vertex {
    float position[3];
    float normal[3];
    float uv[2];
};

class Mesh {
public:
    enum class Primitive { Triangles, Lines };

    Mesh(std::vector<Vertex> vertices, std::vector<unsigned short> indices,
         Primitive primitive = Primitive::Triangles);
    bool upload();
    void draw() const;
    void release();
    bool isUploaded() const { return vertexBuffer_ != 0 && indexBuffer_ != 0; }

    static Mesh createCube();
    static Mesh createPlane(float halfExtent);
    static Mesh createGrid(float halfExtent, float spacing);

private:
    std::vector<Vertex> vertices_;
    std::vector<unsigned short> indices_;
    Primitive primitive_;
    GLuint vertexBuffer_ = 0;
    GLuint indexBuffer_ = 0;
};
}
