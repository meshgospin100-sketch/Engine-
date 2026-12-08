#include "Texture2D.h"
#include <algorithm>
#include <cstdint>
#include <vector>

namespace engine {
namespace {
bool isPowerOfTwo(int value) {
    return value > 0 && (value & (value - 1)) == 0;
}
}

Texture2D::~Texture2D() {
    if (texture_) glDeleteTextures(1, &texture_);
}

bool Texture2D::createChecker(int size, int cells) {
    size = std::clamp(size, 8, 1024);
    cells = std::clamp(cells, 2, size);
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(size) * size * 4);
    const int cell = std::max(size / cells, 1);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const std::uint8_t value = (((x / cell) + (y / cell)) % 2) == 0 ? 245 : 105;
            const std::size_t offset = (static_cast<std::size_t>(y) * size + x) * 4;
            pixels[offset] = value;
            pixels[offset + 1] = value;
            pixels[offset + 2] = value;
            pixels[offset + 3] = 255;
        }
    }
    return createRGBA(size, size, pixels.data(), false);
}

bool Texture2D::createRGBA(int width, int height, const std::uint8_t* pixels, bool mipmaps) {
    if (width <= 0 || height <= 0 || !pixels) return false;

    GLint maxTextureSize = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTextureSize);
    if (maxTextureSize <= 0 || width > maxTextureSize || height > maxTextureSize) return false;

    // OpenGL ES 2.0 requires clamp-to-edge and a non-mipmap minification
    // filter for non-power-of-two textures. GLB textures are commonly NPOT.
    const bool powerOfTwo = isPowerOfTwo(width) && isPowerOfTwo(height);
    const bool useMipmaps = mipmaps && powerOfTwo;

    while (glGetError() != GL_NO_ERROR) {}

    GLuint candidate = 0;
    glGenTextures(1, &candidate);
    if (!candidate || glGetError() != GL_NO_ERROR) return false;

    glBindTexture(GL_TEXTURE_2D, candidate);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    const GLint wrap = powerOfTwo ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    useMipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, pixels);

    GLenum error = glGetError();
    if (error == GL_NO_ERROR && useMipmaps) {
        glGenerateMipmap(GL_TEXTURE_2D);
        error = glGetError();
    }
    glBindTexture(GL_TEXTURE_2D, 0);

    if (error != GL_NO_ERROR) {
        glDeleteTextures(1, &candidate);
        return false;
    }

    const GLuint previous = texture_;
    texture_ = candidate;
    if (previous) glDeleteTextures(1, &previous);
    return true;
}

void Texture2D::bind(GLint unit) const {
    glActiveTexture(static_cast<GLenum>(GL_TEXTURE0 + unit));
    glBindTexture(GL_TEXTURE_2D, texture_);
}
}
