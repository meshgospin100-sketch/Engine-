package com.meshgospin.engine;

import android.content.Context;
import android.opengl.GLSurfaceView;
import android.view.MotionEvent;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

final class EngineSurface extends GLSurfaceView implements GLSurfaceView.Renderer {
    interface SelectionListener {
        void onSelectionChanged(int objectIndex);
    }

    private final SelectionListener selectionListener;
    private float previousX;
    private float previousY;
    private float previousPinchDistance;
    private float downX;
    private float downY;
    private int activeTool = 0;

    EngineSurface(Context context, SelectionListener listener) {
        super(context);
        selectionListener = listener;
        setEGLContextClientVersion(2);
        setPreserveEGLContextOnPause(true);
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

    void importModel(String absolutePath, java.util.function.IntConsumer completion) {
        queueEvent(() -> {
            int importedCount = NativeBridge.nativeImportModel(absolutePath);
            post(() -> completion.accept(importedCount));
        });
    }

    void setEditorTool(int tool) {
        activeTool = Math.max(0, Math.min(3, tool));
        queueEvent(() -> NativeBridge.nativeSetEditorTool(activeTool));
    }

    void selectObject(int objectIndex) {
        queueEvent(() -> {
            NativeBridge.nativeSelectObject(objectIndex);
            int selected = NativeBridge.nativeGetSelectedObjectIndex();
            post(() -> selectionListener.onSelectionChanged(selected));
        });
    }

    private static float pointerDistance(MotionEvent event) {
        if (event.getPointerCount() < 2) return 0.0f;
        float dx = event.getX(0) - event.getX(1);
        float dy = event.getY(0) - event.getY(1);
        return (float) Math.sqrt(dx * dx + dy * dy);
    }

    private static float centerX(MotionEvent event) {
        return (event.getX(0) + event.getX(1)) * 0.5f;
    }

    private static float centerY(MotionEvent event) {
        return (event.getY(0) + event.getY(1)) * 0.5f;
    }

    @Override public boolean onTouchEvent(MotionEvent event) {
        int action = event.getActionMasked();

        if (action == MotionEvent.ACTION_DOWN) {
            previousX = downX = event.getX();
            previousY = downY = event.getY();
            previousPinchDistance = 0.0f;
            if (activeTool != 0) {
                final float px = event.getX();
                final float py = event.getY();
                queueEvent(() -> NativeBridge.nativeBeginManipulation(px, py));
            }
            return true;
        }

        if (action == MotionEvent.ACTION_POINTER_DOWN && event.getPointerCount() >= 2) {
            previousPinchDistance = pointerDistance(event);
            previousX = centerX(event);
            previousY = centerY(event);
            return true;
        }

        if (action == MotionEvent.ACTION_MOVE) {
            if (event.getPointerCount() >= 2) {
                float distance = pointerDistance(event);
                float factor = previousPinchDistance > 0.0f && distance > 0.0f
                        ? distance / previousPinchDistance : 1.0f;
                float x = centerX(event);
                float y = centerY(event);
                float panX = x - previousX;
                float panY = y - previousY;
                previousPinchDistance = distance;
                previousX = x;
                previousY = y;
                queueEvent(() -> {
                    if (Math.abs(factor - 1.0f) > 0.001f) NativeBridge.nativeZoom(factor);
                    if (Math.abs(panX) + Math.abs(panY) > 0.5f) NativeBridge.nativePan(panX, panY);
                });
            } else {
                float x = event.getX();
                float y = event.getY();
                float dx = x - previousX;
                float dy = y - previousY;
                previousX = x;
                previousY = y;
                if (activeTool == 0) {
                    queueEvent(() -> NativeBridge.nativeTouch(dx, dy, 2));
                } else {
                    queueEvent(() -> NativeBridge.nativeManipulate(dx, dy));
                }
            }
            return true;
        }

        if (action == MotionEvent.ACTION_POINTER_UP) {
            int remaining = event.getActionIndex() == 0 ? 1 : 0;
            previousX = event.getX(remaining);
            previousY = event.getY(remaining);
            previousPinchDistance = 0.0f;
            return true;
        }

        if (action == MotionEvent.ACTION_UP) {
            float dx = event.getX() - downX;
            float dy = event.getY() - downY;
            if (dx * dx + dy * dy < 144.0f) {
                final float ndcX = (event.getX() / Math.max(getWidth(), 1)) * 2.0f - 1.0f;
                final float ndcY = 1.0f - (event.getY() / Math.max(getHeight(), 1)) * 2.0f;
                queueEvent(() -> {
                    NativeBridge.nativeTap(ndcX, ndcY);
                    int selected = NativeBridge.nativeGetSelectedObjectIndex();
                    post(() -> selectionListener.onSelectionChanged(selected));
                });
            }
            previousPinchDistance = 0.0f;
            return true;
        }

        if (action == MotionEvent.ACTION_CANCEL) {
            previousPinchDistance = 0.0f;
            return true;
        }
        return true;
    }
}
