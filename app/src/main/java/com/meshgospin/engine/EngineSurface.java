package com.meshgospin.engine;

import android.content.Context;
import android.opengl.GLSurfaceView;
import android.view.MotionEvent;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

final class EngineSurface extends GLSurfaceView implements GLSurfaceView.Renderer {
    EngineSurface(Context context) {
        super(context);
        setEGLContextClientVersion(2);
        setRenderer(this);
        setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);
        setFocusable(true);
    }

    @Override public void onSurfaceCreated(GL10 gl, EGLConfig config) {
        NativeBridge.nativeInit();
    }

    @Override public void onSurfaceChanged(GL10 gl, int width, int height) {
        NativeBridge.nativeResize(width, height);
    }

    @Override public void onDrawFrame(GL10 gl) {
        NativeBridge.nativeRender();
    }

    @Override public boolean onTouchEvent(MotionEvent event) {
        NativeBridge.nativeTouch(event.getX(), event.getY(), event.getActionMasked());
        return true;
    }
}
