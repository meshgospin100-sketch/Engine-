#include <jni.h>
#include <chrono>
#include "core/Engine.h"
namespace {
engine::Engine gEngine;
auto gLastFrame = std::chrono::steady_clock::now();
}
extern "C" JNIEXPORT void JNICALL Java_com_meshgospin_engine_NativeBridge_nativeInit(JNIEnv*, jclass) {
    gEngine.initialize(); gLastFrame = std::chrono::steady_clock::now();
}
extern "C" JNIEXPORT void JNICALL Java_com_meshgospin_engine_NativeBridge_nativeResize(JNIEnv*, jclass, jint w, jint h) { gEngine.resize(w,h); }
extern "C" JNIEXPORT void JNICALL Java_com_meshgospin_engine_NativeBridge_nativeRender(JNIEnv*, jclass) {
    const auto now=std::chrono::steady_clock::now();
    const std::chrono::duration<double> elapsed=now-gLastFrame; gLastFrame=now;
    gEngine.update(elapsed.count()); gEngine.render();
}
extern "C" JNIEXPORT jint JNICALL Java_com_meshgospin_engine_NativeBridge_nativeImportModel(JNIEnv* env,jclass,jstring path) {
    if(!path)return 0; const char* chars=env->GetStringUTFChars(path,nullptr); if(!chars)return 0;
    const int count=gEngine.importModel(chars); env->ReleaseStringUTFChars(path,chars); return static_cast<jint>(count);
}
extern "C" JNIEXPORT void JNICALL Java_com_meshgospin_engine_NativeBridge_nativeShutdown(JNIEnv*,jclass){gEngine.shutdown();}
extern "C" JNIEXPORT void JNICALL Java_com_meshgospin_engine_NativeBridge_nativeTouch(JNIEnv*,jclass,jfloat dx,jfloat dy,jint action){if(action==2)gEngine.orbitCamera(dx,dy);}
extern "C" JNIEXPORT void JNICALL Java_com_meshgospin_engine_NativeBridge_nativeZoom(JNIEnv*,jclass,jfloat factor){gEngine.zoomCamera(factor);}
extern "C" JNIEXPORT void JNICALL Java_com_meshgospin_engine_NativeBridge_nativePan(JNIEnv*,jclass,jfloat dx,jfloat dy){gEngine.panCamera(dx,dy);}
extern "C" JNIEXPORT void JNICALL Java_com_meshgospin_engine_NativeBridge_nativeTap(JNIEnv*,jclass,jfloat x,jfloat y){gEngine.selectAt(x,y);}
extern "C" JNIEXPORT void JNICALL Java_com_meshgospin_engine_NativeBridge_nativeSelectObject(JNIEnv*,jclass,jint index){gEngine.selectObject(index);}
extern "C" JNIEXPORT jint JNICALL Java_com_meshgospin_engine_NativeBridge_nativeGetSelectedObjectIndex(JNIEnv*,jclass){return static_cast<jint>(gEngine.selectedObjectIndex());}
extern "C" JNIEXPORT void JNICALL Java_com_meshgospin_engine_NativeBridge_nativeSetEditorTool(JNIEnv*,jclass,jint tool){gEngine.setEditorTool(tool);}
extern "C" JNIEXPORT void JNICALL Java_com_meshgospin_engine_NativeBridge_nativeBeginManipulation(JNIEnv*,jclass,jfloat x,jfloat y){gEngine.beginManipulation(x,y);}
extern "C" JNIEXPORT void JNICALL Java_com_meshgospin_engine_NativeBridge_nativeManipulate(JNIEnv*,jclass,jfloat dx,jfloat dy){gEngine.manipulateSelected(dx,dy);}
extern "C" JNIEXPORT void JNICALL Java_com_meshgospin_engine_NativeBridge_nativeSetTerrainBrush(JNIEnv*,jclass,jint brush){gEngine.setTerrainBrush(brush);}
extern "C" JNIEXPORT jboolean JNICALL Java_com_meshgospin_engine_NativeBridge_nativeSculptTerrainAt(JNIEnv*,jclass,jfloat x,jfloat y,jfloat dt){return gEngine.sculptTerrainAt(x,y,dt)?JNI_TRUE:JNI_FALSE;}
