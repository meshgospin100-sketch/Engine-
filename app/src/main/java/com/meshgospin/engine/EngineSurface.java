package com.meshgospin.engine;

import android.content.Context;
import android.opengl.GLSurfaceView;
import android.view.MotionEvent;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

final class EngineSurface extends GLSurfaceView implements GLSurfaceView.Renderer {
    private float previousX, previousY, previousPinchDistance;

    EngineSurface(Context context) {
        super(context);
        setEGLContextClientVersion(2);
        setPreserveEGLContextOnPause(true);
        setRenderer(this);
        setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);
        setFocusable(true);
    }
    @Override public void onSurfaceCreated(GL10 gl, EGLConfig config) { NativeBridge.nativeInit(); }
    @Override public void onSurfaceChanged(GL10 gl, int width, int height) { NativeBridge.nativeResize(width, height); }
    @Override public void onDrawFrame(GL10 gl) { NativeBridge.nativeRender(); }

    private static float pointerDistance(MotionEvent e) {
        if (e.getPointerCount() < 2) return 0.0f;
        float dx=e.getX(0)-e.getX(1), dy=e.getY(0)-e.getY(1);
        return (float)Math.sqrt(dx*dx+dy*dy);
    }
    @Override public boolean onTouchEvent(MotionEvent event) {
        int action=event.getActionMasked();
        if (action==MotionEvent.ACTION_DOWN) {
            previousX=event.getX(); previousY=event.getY(); previousPinchDistance=0.0f; return true;
        }
        if (action==MotionEvent.ACTION_POINTER_DOWN) {
            previousPinchDistance=pointerDistance(event); return true;
        }
        if (action==MotionEvent.ACTION_MOVE) {
            if (event.getPointerCount()>=2) {
                float distance=pointerDistance(event);
                if (previousPinchDistance>0.0f && distance>0.0f) {
                    float factor=distance/previousPinchDistance;
                    queueEvent(() -> NativeBridge.nativeZoom(factor));
                }
                previousPinchDistance=distance;
            } else {
                float x=event.getX(), y=event.getY();
                float dx=x-previousX, dy=y-previousY; previousX=x; previousY=y;
                queueEvent(() -> NativeBridge.nativeTouch(dx,dy,MotionEvent.ACTION_MOVE));
            }
            return true;
        }
        if (action==MotionEvent.ACTION_POINTER_UP || action==MotionEvent.ACTION_UP
                || action==MotionEvent.ACTION_CANCEL) previousPinchDistance=0.0f;
        return true;
    }
}
