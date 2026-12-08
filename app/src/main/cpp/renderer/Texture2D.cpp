#include "Texture2D.h"
#include <algorithm>
#include <cstdint>
#include <vector>
namespace engine {
Texture2D::~Texture2D(){if(texture_) glDeleteTextures(1,&texture_);}
bool Texture2D::createChecker(int size,int cells){
 size=std::clamp(size,8,1024); cells=std::clamp(cells,2,size);
 std::vector<std::uint8_t> pixels(static_cast<std::size_t>(size*size*4));
 const int cell=std::max(size/cells,1);
 for(int y=0;y<size;++y) for(int x=0;x<size;++x){
  const std::uint8_t v=(((x/cell)+(y/cell))%2)==0?245:105;
  const std::size_t o=static_cast<std::size_t>((y*size+x)*4);
  pixels[o]=v; pixels[o+1]=v; pixels[o+2]=v; pixels[o+3]=255;
 }
 return createRGBA(size,size,pixels.data(),false);
}
bool Texture2D::createRGBA(int w,int h,const std::uint8_t* pixels,bool mipmaps){
 if(w<=0||h<=0||!pixels||w>8192||h>8192)return false;
 if(texture_)glDeleteTextures(1,&texture_); glGenTextures(1,&texture_); if(!texture_)return false;
 glBindTexture(GL_TEXTURE_2D,texture_); glPixelStorei(GL_UNPACK_ALIGNMENT,1);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,mipmaps?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
 if(mipmaps)glGenerateMipmap(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D,0);
 if(glGetError()!=GL_NO_ERROR){glDeleteTextures(1,&texture_);texture_=0;return false;} return true;
}
void Texture2D::bind(GLint unit)const{glActiveTexture(static_cast<GLenum>(GL_TEXTURE0+unit));glBindTexture(GL_TEXTURE_2D,texture_);}
}