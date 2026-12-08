package com.meshgospin.engine;
final class NativeBridge {
    static { System.loadLibrary("engine"); }
    private NativeBridge() {}
    static native void nativeInit();
    static native void nativeResize(int width, int height);
    static native void nativeRender();
    static native void nativeShutdown();
    static native void nativeTouch(float deltaX, float deltaY, int action);
    static native void nativeZoom(float factor);
}
