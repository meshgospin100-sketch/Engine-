package com.meshgospin.engine;

final class NativeBridge {
    static { System.loadLibrary("engine"); }
    private NativeBridge() {}
    static native void nativeInit();
    static native void nativeResize(int width, int height);
    static native void nativeRender();
    static native void nativeShutdown();
    static native int nativeImportModel(String absolutePath);
    static native void nativeTouch(float deltaX, float deltaY, int action);
    static native void nativeZoom(float factor);
    static native void nativePan(float deltaX, float deltaY);
    static native void nativeTap(float ndcX, float ndcY);
    static native void nativeSelectObject(int objectIndex);
    static native int nativeGetSelectedObjectIndex();
    static native void nativeSetEditorTool(int tool);
    static native void nativeBeginManipulation(float pixelX, float pixelY);
    static native void nativeManipulate(float deltaX, float deltaY);
    static native void nativeSetTerrainBrush(int brush);
    static native boolean nativeSculptTerrainAt(float ndcX, float ndcY, float deltaSeconds);
}
