#include "Engine.h"
#include "Logger.h"
namespace engine {
void Engine::initialize(){renderer_.initialize();running_=true;Logger::write(LogLevel::Info,"Engine initialized");}
void Engine::resize(int w,int h){renderer_.resize(w,h);}
void Engine::update(double dt){if(!running_||dt<0.0)return;}
void Engine::render(){if(running_)renderer_.render();}
void Engine::orbitCamera(float x,float y){if(running_)renderer_.orbitCamera(x,y);}
void Engine::zoomCamera(float f){if(running_)renderer_.zoomCamera(f);}
void Engine::panCamera(float x,float y){if(running_)renderer_.panCamera(x,y);}
void Engine::selectAt(float x,float y){if(running_)renderer_.selectAt(x,y);}
void Engine::selectObject(int i){if(running_)renderer_.selectObject(i);}
int Engine::selectedObjectIndex()const{return running_?renderer_.selectedObjectIndex():-1;}
void Engine::setEditorTool(int t){if(running_)renderer_.setEditorTool(t);}
void Engine::beginManipulation(float x,float y){if(running_)renderer_.beginManipulation(x,y);}
void Engine::manipulateSelected(float x,float y){if(running_)renderer_.manipulateSelected(x,y);}
int Engine::importModel(const std::string& path){return running_?renderer_.importModel(path):0;}
void Engine::setTerrainBrush(int brush){if(running_)renderer_.setTerrainBrush(brush);}
bool Engine::sculptTerrainAt(float x,float y,float dt){return running_&&renderer_.sculptTerrainAt(x,y,dt);}
void Engine::shutdown(){if(!running_)return;renderer_.shutdown();running_=false;Logger::write(LogLevel::Info,"Engine shut down");}
}
