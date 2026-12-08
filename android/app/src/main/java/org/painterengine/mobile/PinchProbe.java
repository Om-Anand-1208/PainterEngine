package org.painterengine.mobile;

import android.os.SystemClock;
import android.util.Log;
import android.view.InputDevice;
import android.view.MotionEvent;
import android.view.View;

/** Explicit debug-only test input through SDL's normal Android touch listener. */
final class PinchProbe {
    private PinchProbe() {}
    static void spread(View target,float targetZoom) {
        final int w=target.getWidth(),h=target.getHeight();
        if (w<=0 || h<=0) { Log.e("PainterEngine","PAINTER_PROBE invalid surface size"); return; }
        long down=SystemClock.uptimeMillis();
        send(target,down,MotionEvent.ACTION_DOWN,new float[]{.50f*w},new float[]{.45f*h});
        send(target,down,MotionEvent.ACTION_POINTER_DOWN | (1<<MotionEvent.ACTION_POINTER_INDEX_SHIFT),new float[]{.50f*w,.60f*w},new float[]{.45f*h,.45f*h});
        send(target,down,MotionEvent.ACTION_MOVE,new float[]{.50f*w,.65f*w},new float[]{.45f*h,.45f*h});
        send(target,down,MotionEvent.ACTION_MOVE,new float[]{.50f*w,(.50f+.10f*targetZoom)*w},new float[]{.45f*h,.45f*h});
        send(target,down,MotionEvent.ACTION_POINTER_UP | (1<<MotionEvent.ACTION_POINTER_INDEX_SHIFT),new float[]{.50f*w,(.50f+.10f*targetZoom)*w},new float[]{.45f*h,.45f*h});
        send(target,down,MotionEvent.ACTION_UP,new float[]{.50f*w},new float[]{.45f*h});
        Log.i("PainterEngine","PAINTER_PROBE spread dispatched target="+targetZoom);
    }
    private static void send(View target,long down,int action,float[] xs,float[] ys) {
        MotionEvent.PointerProperties[] properties=new MotionEvent.PointerProperties[xs.length];
        MotionEvent.PointerCoords[] coords=new MotionEvent.PointerCoords[xs.length];
        for (int i=0;i<xs.length;++i) {
            properties[i]=new MotionEvent.PointerProperties();properties[i].id=i;properties[i].toolType=MotionEvent.TOOL_TYPE_FINGER;
            coords[i]=new MotionEvent.PointerCoords();coords[i].x=xs[i];coords[i].y=ys[i];coords[i].pressure=1;coords[i].size=1;
        }
        MotionEvent e=MotionEvent.obtain(down,SystemClock.uptimeMillis(),action,xs.length,properties,coords,0,0,1,1,0,0,InputDevice.SOURCE_TOUCHSCREEN,0);
        try { target.dispatchTouchEvent(e); } finally { e.recycle(); }
    }
}
