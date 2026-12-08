#pragma once
#include <GLES2/gl2.h>
#include <cstdint>
namespace engine {
class Texture2D {
public:
 Texture2D() = default; ~Texture2D();
 Texture2D(const Texture2D&) = delete; Texture2D& operator=(const Texture2D&) = delete;
 bool createChecker(int size,int cells);
 bool createRGBA(int width,int height,const std::uint8_t* pixels,bool generateMipmaps=true);
 void bind(GLint unit=0) const; GLuint id() const { return texture_; }
private: GLuint texture_=0;
};}