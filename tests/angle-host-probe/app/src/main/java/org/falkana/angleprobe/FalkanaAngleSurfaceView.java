package org.falkana.angleprobe;
import android.content.Context;
import android.content.pm.ApplicationInfo;
import android.os.Build;
import android.util.Log;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.MotionEvent;
import java.io.File;
public final class FalkanaAngleSurfaceView extends SurfaceView implements SurfaceHolder.Callback {
 private static final String TAG="FalkanaRetailANGLE";
 private volatile boolean startPosted;
 public FalkanaAngleSurfaceView(Context context){super(context);setZOrderMediaOverlay(true);setFocusable(false);setFocusableInTouchMode(false);setClickable(true);getHolder().addCallback(this);}
 @Override public boolean onTouchEvent(MotionEvent e){
  if(!FalkanaAngleBridge.isAngleRequested()) return false;\n  int n=e.getPointerCount(); int[] ids=new int[n]; float[] xs=new float[n],ys=new float[n];
  for(int i=0;i<n;i++){ids[i]=e.getPointerId(i);xs[i]=e.getX(i);ys[i]=e.getY(i);}
  long eventTimeNanos = Build.VERSION.SDK_INT >= 34 ? e.getEventTimeNanos() : e.getEventTime() * 1000000L;
  double timestamp = eventTimeNanos / 1000000000.0;
  FalkanaAngleBridge.nativeQueueTouch(e.getAction(),ids,xs,ys,timestamp);
  return true;
 }
 @Override public boolean performClick(){super.performClick();return true;}
 @Override public void surfaceCreated(final SurfaceHolder holder){if(!FalkanaAngleBridge.isAngleRequested()){setVisibility(GONE);return;}if(startPosted)return;startPosted=true;post(new Runnable(){@Override public void run(){try{Context c=getContext();ApplicationInfo info=c.getApplicationInfo();File d=c.getExternalFilesDir(null);if(d==null)d=c.getFilesDir();File report=new File(d,"falkana-angle-report.txt");Class<?> renderer=Class.forName("org.cocos2dx.lib.Cocos2dxRenderer");boolean ok=FalkanaAngleBridge.nativeStartAngle(holder.getSurface(),renderer,info.nativeLibraryDir,report.getAbsolutePath());Log.i(TAG,"RETAIL_ANGLE_START="+ok+" REPORT="+report.getAbsolutePath());}catch(Throwable t){Log.e(TAG,"RETAIL_ANGLE_START_FAILED",t);}}});}
 @Override public void surfaceChanged(SurfaceHolder h,int f,int w,int height){FalkanaAngleBridge.nativeResizeAngle(w,height);}
 @Override public void surfaceDestroyed(SurfaceHolder h){startPosted=false;FalkanaAngleBridge.stopAngle();}
}
