#include "Texture2D.h"
#include <algorithm>
#include <cstdint>
#include <vector>

namespace engine {
Texture2D::~Texture2D() {
    if (texture_ != 0) glDeleteTextures(1, &texture_);
}

bool Texture2D::createChecker(int size, int cells) {
    size = std::clamp(size, 8, 1024);
    cells = std::clamp(cells, 2, size);
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(size * size * 4));
    const int cellSize = std::max(size / cells, 1);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const bool light = (((x / cellSize) + (y / cellSize)) % 2) == 0;
            const std::uint8_t value = light ? 245 : 105;
            const std::size_t offset = static_cast<std::size_t>((y * size + x) * 4);
            pixels[offset] = value;
            pixels[offset + 1] = value;
            pixels[offset + 2] = value;
            pixels[offset + 3] = 255;
        }
    }
    if (texture_ != 0) glDeleteTextures(1, &texture_);
    glGenTextures(1, &texture_);
    if (texture_ == 0) return false;
    glBindTexture(GL_TEXTURE_2D, texture_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, size, size, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, pixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);
    return glGetError() == GL_NO_ERROR;
}

void Texture2D::bind(GLint unit) const {
    glActiveTexture(static_cast<GLenum>(GL_TEXTURE0 + unit));
    glBindTexture(GL_TEXTURE_2D, texture_);
}
}
