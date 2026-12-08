#include <jni.h>
#include <chrono>
#include "core/Engine.h"

namespace {
engine::Engine gEngine;
bool gInitialized = false;
auto gLastFrame = std::chrono::steady_clock::now();
}

extern "C" JNIEXPORT void JNICALL
Java_com_meshgospin_engine_NativeBridge_nativeInit(JNIEnv*, jclass) {
    if (!gInitialized) {
        gEngine.initialize();
        gInitialized = true;
        gLastFrame = std::chrono::steady_clock::now();
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_meshgospin_engine_NativeBridge_nativeResize(JNIEnv*, jclass, jint width, jint height) {
    gEngine.resize(width, height);
}

extern "C" JNIEXPORT void JNICALL
Java_com_meshgospin_engine_NativeBridge_nativeRender(JNIEnv*, jclass) {
    const auto now = std::chrono::steady_clock::now();
    const std::chrono::duration<double> elapsed = now - gLastFrame;
    gLastFrame = now;
    gEngine.update(elapsed.count());
    gEngine.render();
}

extern "C" JNIEXPORT void JNICALL
Java_com_meshgospin_engine_NativeBridge_nativeShutdown(JNIEnv*, jclass) {
    if (gInitialized) {
        gEngine.shutdown();
        gInitialized = false;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_meshgospin_engine_NativeBridge_nativeTouch(JNIEnv*, jclass, jfloat, jfloat, jint) {
    // Touch input is received here; input mapping will be implemented in the input phase.
}
