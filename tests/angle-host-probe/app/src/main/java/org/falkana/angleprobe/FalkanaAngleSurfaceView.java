package org.falkana.angleprobe;
import android.content.Context;
import android.content.pm.ApplicationInfo;
import android.util.Log;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import java.io.File;
public final class FalkanaAngleSurfaceView extends SurfaceView implements SurfaceHolder.Callback {
 private static final String TAG="FalkanaRetailANGLE";
 private volatile boolean startPosted;
 public FalkanaAngleSurfaceView(Context context){super(context);setZOrderMediaOverlay(true);setFocusable(false);setFocusableInTouchMode(false);setClickable(false);getHolder().addCallback(this);}
 @Override public void surfaceCreated(final SurfaceHolder holder){if(startPosted)return;startPosted=true;post(new Runnable(){@Override public void run(){try{Context c=getContext();ApplicationInfo info=c.getApplicationInfo();File d=c.getExternalFilesDir(null);if(d==null)d=c.getFilesDir();File report=new File(d,"falkana-angle-report.txt");Class<?> renderer=Class.forName("org.cocos2dx.lib.Cocos2dxRenderer");boolean ok=FalkanaAngleBridge.nativeStartAngle(holder.getSurface(),renderer,info.nativeLibraryDir,report.getAbsolutePath());Log.i(TAG,"RETAIL_ANGLE_START="+ok+" REPORT="+report.getAbsolutePath());}catch(Throwable t){Log.e(TAG,"RETAIL_ANGLE_START_FAILED",t);}}});}
 @Override public void surfaceChanged(SurfaceHolder h,int f,int w,int height){FalkanaAngleBridge.nativeResizeAngle(w,height);}
 @Override public void surfaceDestroyed(SurfaceHolder h){startPosted=false;FalkanaAngleBridge.stopAngle();}
}
