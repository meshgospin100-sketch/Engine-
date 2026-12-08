#define CGLTF_IMPLEMENTATION
#include "../third_party/cgltf.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#include "../third_party/stb_image.h"
#include "ModelImporter.h"
#include "Mesh.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <limits>
#include <memory>
#include <vector>

namespace engine {
namespace {
std::shared_ptr<Texture2D> decodeTexture(const cgltf_texture* texture,const std::string& modelPath,std::string& error){
 if(!texture||!texture->image)return {};
 const cgltf_image* image=texture->image; int w=0,h=0,channels=0; stbi_uc* pixels=nullptr;
 if(image->buffer_view){
  const auto* view=image->buffer_view;
  const auto* bytes=static_cast<const unsigned char*>(cgltf_buffer_view_data(view));
  if(!bytes||view->size>static_cast<cgltf_size>(std::numeric_limits<int>::max())){error="Invalid embedded image";return {};}
  pixels=stbi_load_from_memory(bytes,static_cast<int>(view->size),&w,&h,&channels,4);
 }else if(image->uri&&std::strncmp(image->uri,"data:",5)!=0){
  const auto full=std::filesystem::path(modelPath).parent_path()/image->uri;
  std::FILE* f=std::fopen(full.string().c_str(),"rb");
  if(!f){error="Cannot open texture: "+full.string();return {};}
  std::fseek(f,0,SEEK_END); long n=std::ftell(f); std::rewind(f);
  if(n<=0||n>64L*1024L*1024L){std::fclose(f);error="Texture file size outside supported range";return {};}
  std::vector<unsigned char> bytes(static_cast<std::size_t>(n));
  const bool ok=std::fread(bytes.data(),1,bytes.size(),f)==bytes.size(); std::fclose(f);
  if(!ok){error="Texture file read failed";return {};}
  pixels=stbi_load_from_memory(bytes.data(),static_cast<int>(bytes.size()),&w,&h,&channels,4);
 }else{error="Data URI images are not supported";return {};}
 if(!pixels){error="Image decoding failed";return {};}
 auto result=std::make_shared<Texture2D>(); const bool ok=result->createRGBA(w,h,pixels,true); stbi_image_free(pixels);
 if(!ok){error="OpenGL texture upload failed";return {};} return result;
}
}
ModelImportResult ModelImporter::loadGLTF(const std::string& path){
 ModelImportResult out; cgltf_options options{}; cgltf_data* raw=nullptr;
 if(cgltf_parse_file(&options,path.c_str(),&raw)!=cgltf_result_success||!raw){out.error="GLTF/GLB parsing failed";return out;}
 std::unique_ptr<cgltf_data,decltype(&cgltf_free)> data(raw,&cgltf_free);
 if(cgltf_load_buffers(&options,data.get(),path.c_str())!=cgltf_result_success){out.error="GLTF buffer loading failed; external .bin files must be beside the model";return out;}
 if(cgltf_validate(data.get())!=cgltf_result_success){out.error="GLTF validation failed";return out;}
 for(cgltf_size mi=0;mi<data->meshes_count;++mi){
  const cgltf_mesh& src=data->meshes[mi];
  for(cgltf_size pi=0;pi<src.primitives_count;++pi){
   const cgltf_primitive& prim=src.primitives[pi]; if(prim.type!=cgltf_primitive_type_triangles)continue;
   const cgltf_accessor *pos=nullptr,*norm=nullptr,*uv=nullptr;
   for(cgltf_size ai=0;ai<prim.attributes_count;++ai){
    const auto& a=prim.attributes[ai];
    if(a.type==cgltf_attribute_type_position)pos=a.data;
    else if(a.type==cgltf_attribute_type_normal)norm=a.data;
    else if(a.type==cgltf_attribute_type_texcoord&&a.index==0)uv=a.data;
   }
   if(!pos||!pos->count||pos->count>65535)continue;
   std::vector<Vertex> verts(pos->count);
   for(cgltf_size vi=0;vi<pos->count;++vi){
    float p[3]{},n[3]={0,1,0},t[2]{};
    if(!cgltf_accessor_read_float(pos,vi,p,3)){out.error="Invalid vertex position data";return out;}
    if(norm)cgltf_accessor_read_float(norm,vi,n,3); if(uv)cgltf_accessor_read_float(uv,vi,t,2);
    verts[vi]={{p[0],p[1],p[2]},{n[0],n[1],n[2]},{t[0],t[1]}};
   }
   std::vector<unsigned short> inds;
   if(prim.indices){
    if(prim.indices->count>static_cast<cgltf_size>(std::numeric_limits<GLsizei>::max())){out.error="Mesh index count exceeds the OpenGL draw limit";return out;}
    inds.reserve(prim.indices->count);
    for(cgltf_size ii=0;ii<prim.indices->count;++ii){
     const cgltf_size ix=cgltf_accessor_read_index(prim.indices,ii);
     if(ix>=verts.size()){out.error="Mesh index out of range";return out;}
     inds.push_back(static_cast<unsigned short>(ix));
    }
   }else{
    if(verts.size()%3)continue; inds.reserve(verts.size());
    for(std::size_t ii=0;ii<verts.size();++ii)inds.push_back(static_cast<unsigned short>(ii));
   }
   if(inds.empty()||inds.size()%3)continue;
   GameObject object(src.name&&src.name[0]?src.name:"Imported Mesh");
   object.meshRenderer.mesh=std::make_shared<Mesh>(std::move(verts),std::move(inds));
   if(prim.material&&prim.material->has_pbr_metallic_roughness){
    const auto& pbr=prim.material->pbr_metallic_roughness;
    object.meshRenderer.material.baseColor={pbr.base_color_factor[0],pbr.base_color_factor[1],pbr.base_color_factor[2]};
    object.meshRenderer.material.metallic=pbr.metallic_factor;
    object.meshRenderer.material.roughness=pbr.roughness_factor;
    if(pbr.base_color_texture.texture){
     std::string textureError; object.meshRenderer.material.texture=decodeTexture(pbr.base_color_texture.texture,path,textureError);
     if(!textureError.empty())out.error=textureError;
    }
   }
   out.objects.push_back(std::move(object));
  }
 }
 if(out.objects.empty()){if(out.error.empty())out.error="No supported triangle meshes found";return out;}
 out.success=true; return out;
}
}