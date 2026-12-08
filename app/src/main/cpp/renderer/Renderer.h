#pragma once
#include <GLES2/gl2.h>
#include <string>
#include "Camera.h"
#include "../scene/Scene.h"
namespace engine {
class Renderer {
public:
 void initialize(); void resize(int width,int height); void render(); void shutdown();
 void orbitCamera(float deltaX,float deltaY); void zoomCamera(float factor); void panCamera(float deltaX,float deltaY);
 void selectAt(float ndcX,float ndcY); void selectObject(int objectIndex);
 int selectedObjectIndex()const{return selectedIndex_;}
 void setEditorTool(int tool); void beginManipulation(float pixelX,float pixelY); void manipulateSelected(float deltaX,float deltaY);
 int importModel(const std::string& path);
 void setTerrainBrush(int brush);
 bool sculptTerrainAt(float ndcX,float ndcY,float deltaSeconds);
private:
 GLuint buildProgram(); GLuint buildEditorProgram();
 void drawObject(const GameObject& object,const Matrix4& model,const Matrix4& viewProjection);
 void drawEditorOverlay(const Matrix4& viewProjection);
 GLuint program_=0; GLint mvpLocation_=-1,modelLocation_=-1,colorLocation_=-1;
 GLint ambientLocation_=-1,shininessLocation_=-1,metallicLocation_=-1,roughnessLocation_=-1;
 GLint lightDirectionLocation_=-1,cameraPositionLocation_=-1,unlitLocation_=-1;
 GLint textureLocation_=-1,hasTextureLocation_=-1;
 GLuint editorProgram_=0,editorVertexBuffer_=0; GLint editorMvpLocation_=-1;
 int width_=1,height_=1,selectedIndex_=-1,editorTool_=0,selectedAxis_=-1;
 int terrainBrush_=0;
 float terrainBrushRadius_=3.0f,terrainBrushStrength_=4.0f;
 Vector3 dragAxisWorld_{0,0,0},dragAxisScreen_{0,0,0}; float dragUnitsPerPixel_=0;
 bool initialized_=false; Camera camera_; Scene scene_;
};
}
