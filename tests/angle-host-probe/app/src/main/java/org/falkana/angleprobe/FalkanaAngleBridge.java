package org.falkana.angleprobe;
import android.view.Surface;
public final class FalkanaAngleBridge {
 private FalkanaAngleBridge() {}
 public static native boolean nativeStartAngle(Surface surface, Class<?> rendererClass, String nativeLibraryDir, String reportPath);
 public static native void nativeResizeAngle(int width,int height);
 public static native void nativeQueueTouch(int action,int[] ids,float[] xs,float[] ys,double timestamp);
 public static native void nativeStopAngle();
 public static native boolean nativeIsAngleRequested();
 public static boolean isAngleRequested(){ return nativeIsAngleRequested(); }
 public static native void nativePauseAngle();
 public static native void nativeResumeAngle();
 public static void pauseAngle(){nativePauseAngle();}
 public static void resumeAngle(){nativeResumeAngle();}
 public static void stopAngle(){nativeStopAngle();}
}
