package com.meshgospin.engine;

import android.content.Context;
import android.opengl.GLSurfaceView;
import android.view.MotionEvent;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

final class EngineSurface extends GLSurfaceView implements GLSurfaceView.Renderer {
    interface SelectionListener { void onSelectionChanged(int objectIndex); }
    private final SelectionListener selectionListener;
    private float previousX, previousY, previousPinchDistance, downX, downY;
    private int activeTool = 0;
    EngineSurface(Context context, SelectionListener listener) {
        super(context); selectionListener=listener; setEGLContextClientVersion(2);
        setPreserveEGLContextOnPause(true); setRenderer(this);
        setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY); setFocusable(true);
    }
    @Override public void onSurfaceCreated(GL10 gl,EGLConfig config){NativeBridge.nativeInit();}
    @Override public void onSurfaceChanged(GL10 gl,int width,int height){NativeBridge.nativeResize(width,height);}
    @Override public void onDrawFrame(GL10 gl){NativeBridge.nativeRender();}
    void importModel(String path,java.util.function.IntConsumer completion){
        queueEvent(()->{int count=NativeBridge.nativeImportModel(path);post(()->completion.accept(count));});
    }
    void setEditorTool(int tool){
        activeTool=Math.max(0,Math.min(4,tool));final int nativeTool=activeTool==4?0:activeTool;
        queueEvent(()->NativeBridge.nativeSetEditorTool(nativeTool));
    }
    void setTerrainBrush(int brush){queueEvent(()->NativeBridge.nativeSetTerrainBrush(brush));}
    void selectObject(int index){
        queueEvent(()->{NativeBridge.nativeSelectObject(index);int selected=NativeBridge.nativeGetSelectedObjectIndex();post(()->selectionListener.onSelectionChanged(selected));});
    }
    private static float pointerDistance(MotionEvent e){
        if(e.getPointerCount()<2)return 0.0f;float dx=e.getX(0)-e.getX(1),dy=e.getY(0)-e.getY(1);return(float)Math.sqrt(dx*dx+dy*dy);
    }
    private static float centerX(MotionEvent e){return(e.getX(0)+e.getX(1))*0.5f;}
    private static float centerY(MotionEvent e){return(e.getY(0)+e.getY(1))*0.5f;}
    @Override public boolean onTouchEvent(MotionEvent e){
        int action=e.getActionMasked();
        if(action==MotionEvent.ACTION_DOWN){
            previousX=downX=e.getX();previousY=downY=e.getY();previousPinchDistance=0.0f;
            if(activeTool>=1&&activeTool<=3){final float px=e.getX(),py=e.getY();queueEvent(()->NativeBridge.nativeBeginManipulation(px,py));}
            return true;
        }
        if(action==MotionEvent.ACTION_POINTER_DOWN&&e.getPointerCount()>=2){
            previousPinchDistance=pointerDistance(e);previousX=centerX(e);previousY=centerY(e);return true;
        }
        if(action==MotionEvent.ACTION_MOVE){
            if(e.getPointerCount()>=2){
                float distance=pointerDistance(e),factor=previousPinchDistance>0.0f&&distance>0.0f?distance/previousPinchDistance:1.0f;
                float x=centerX(e),y=centerY(e),panX=x-previousX,panY=y-previousY;
                previousPinchDistance=distance;previousX=x;previousY=y;
                queueEvent(()->{if(Math.abs(factor-1.0f)>0.001f)NativeBridge.nativeZoom(factor);if(Math.abs(panX)+Math.abs(panY)>0.5f)NativeBridge.nativePan(panX,panY);});
            }else{
                float x=e.getX(),y=e.getY(),dx=x-previousX,dy=y-previousY;previousX=x;previousY=y;
                if(activeTool==0)queueEvent(()->NativeBridge.nativeTouch(dx,dy,2));
                else if(activeTool==4){
                    final float nx=(x/Math.max(getWidth(),1))*2.0f-1.0f,ny=1.0f-(y/Math.max(getHeight(),1))*2.0f;
                    queueEvent(()->NativeBridge.nativeSculptTerrainAt(nx,ny,0.016f));
                }else queueEvent(()->NativeBridge.nativeManipulate(dx,dy));
            }
            return true;
        }
        if(action==MotionEvent.ACTION_POINTER_UP){
            int remaining=e.getActionIndex()==0?1:0;previousX=e.getX(remaining);previousY=e.getY(remaining);previousPinchDistance=0.0f;return true;
        }
        if(action==MotionEvent.ACTION_UP){
            float dx=e.getX()-downX,dy=e.getY()-downY;
            if(activeTool!=4&&dx*dx+dy*dy<144.0f){
                final float nx=(e.getX()/Math.max(getWidth(),1))*2.0f-1.0f,ny=1.0f-(e.getY()/Math.max(getHeight(),1))*2.0f;
                queueEvent(()->{NativeBridge.nativeTap(nx,ny);int selected=NativeBridge.nativeGetSelectedObjectIndex();post(()->selectionListener.onSelectionChanged(selected));});
            }
            previousPinchDistance=0.0f;return true;
        }
        if(action==MotionEvent.ACTION_CANCEL){previousPinchDistance=0.0f;return true;}
        return true;
    }
}
