#pragma once
#include <string>
#include "../renderer/Renderer.h"
namespace engine {
class Engine {
public:
 void initialize(); void resize(int width,int height); void update(double deltaSeconds); void render();
 void orbitCamera(float deltaX,float deltaY); void zoomCamera(float factor); void panCamera(float deltaX,float deltaY);
 void selectAt(float ndcX,float ndcY); void selectObject(int objectIndex); int selectedObjectIndex()const;
 void setEditorTool(int tool); void beginManipulation(float pixelX,float pixelY); void manipulateSelected(float deltaX,float deltaY);
 int importModel(const std::string& path);
 void setTerrainBrush(int brush); bool sculptTerrainAt(float ndcX,float ndcY,float deltaSeconds);
 void shutdown();
private: Renderer renderer_; bool running_=false;
};
}
