#include "Mesh.h"
#include <cstddef>
#include <utility>

namespace engine {
Mesh::Mesh(std::vector<Vertex> vertices, std::vector<unsigned short> indices, Primitive primitive)
    : vertices_(std::move(vertices)), indices_(std::move(indices)), primitive_(primitive) {}

bool Mesh::upload() {
    if (isUploaded()) return true;
    if (vertices_.empty() || indices_.empty()) return false;
    glGenBuffers(1, &vertexBuffer_);
    glGenBuffers(1, &indexBuffer_);
    if (vertexBuffer_ == 0 || indexBuffer_ == 0) {
        release();
        return false;
    }
    glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices_.size() * sizeof(Vertex)),
                 vertices_.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBuffer_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(indices_.size() * sizeof(unsigned short)),
                 indices_.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    return glGetError() == GL_NO_ERROR;
}

void Mesh::draw() const {
    if (!isUploaded()) return;
    glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer_);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBuffer_);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, position)));
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, normal)));
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, uv)));
    glDrawElements(primitive_ == Primitive::Lines ? GL_LINES : GL_TRIANGLES,
                   static_cast<GLsizei>(indices_.size()), GL_UNSIGNED_SHORT, nullptr);
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(2);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void Mesh::release() {
    if (vertexBuffer_ != 0) glDeleteBuffers(1, &vertexBuffer_);
    if (indexBuffer_ != 0) glDeleteBuffers(1, &indexBuffer_);
    vertexBuffer_ = 0;
    indexBuffer_ = 0;
}

Mesh Mesh::createCube() {
    std::vector<Vertex> vertices;
    std::vector<unsigned short> indices;
    const auto face = [&vertices, &indices](const float p[4][3], const float n[3]) {
        const unsigned short base = static_cast<unsigned short>(vertices.size());
        const float uvs[4][2] = {{0.0f,0.0f},{1.0f,0.0f},{1.0f,1.0f},{0.0f,1.0f}};
        for (int i = 0; i < 4; ++i) {
            vertices.push_back({{p[i][0], p[i][1], p[i][2]},
                                {n[0], n[1], n[2]},
                                {uvs[i][0], uvs[i][1]}});
        }
        const unsigned short local[] = {0, 1, 2, 0, 2, 3};
        for (unsigned short index : local) indices.push_back(static_cast<unsigned short>(base + index));
    };

    const float front[4][3] = {{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}};
    const float back[4][3]  = {{1,-1,-1},{-1,-1,-1},{-1,1,-1},{1,1,-1}};
    const float right[4][3] = {{1,-1,1},{1,-1,-1},{1,1,-1},{1,1,1}};
    const float left[4][3]  = {{-1,-1,-1},{-1,-1,1},{-1,1,1},{-1,1,-1}};
    const float top[4][3]   = {{-1,1,1},{1,1,1},{1,1,-1},{-1,1,-1}};
    const float bottom[4][3]= {{-1,-1,-1},{1,-1,-1},{1,-1,1},{-1,-1,1}};
    const float nf[3]={0,0,1}, nb[3]={0,0,-1}, nr[3]={1,0,0};
    const float nl[3]={-1,0,0}, nt[3]={0,1,0}, nd[3]={0,-1,0};
    face(front,nf); face(back,nb); face(right,nr);
    face(left,nl); face(top,nt); face(bottom,nd);
    return Mesh(std::move(vertices), std::move(indices));
}

Mesh Mesh::createPlane(float halfExtent) {
    const float e = halfExtent;
    std::vector<Vertex> vertices = {
        {{-e,0,e},{0,1,0},{0,0}}, {{e,0,e},{0,1,0},{1,0}},
        {{e,0,-e},{0,1,0},{1,1}}, {{-e,0,-e},{0,1,0},{0,1}}
    };
    return Mesh(std::move(vertices), {0,1,2,0,2,3});
}

Mesh Mesh::createGrid(float halfExtent, float spacing) {
    std::vector<Vertex> vertices;
    std::vector<unsigned short> indices;
    if (spacing <= 0.0f) spacing = 1.0f;
    for (float p = -halfExtent; p <= halfExtent + 0.001f; p += spacing) {
        const unsigned short base = static_cast<unsigned short>(vertices.size());
        vertices.push_back({{p,0.006f,-halfExtent},{0,1,0},{0,0}});
        vertices.push_back({{p,0.006f,halfExtent},{0,1,0},{0,0}});
        vertices.push_back({{-halfExtent,0.006f,p},{0,1,0},{0,0}});
        vertices.push_back({{halfExtent,0.006f,p},{0,1,0},{0,0}});
        for (unsigned short i = 0; i < 4; ++i)
            indices.push_back(static_cast<unsigned short>(base + i));
    }
    return Mesh(std::move(vertices), std::move(indices), Primitive::Lines);
}
}
