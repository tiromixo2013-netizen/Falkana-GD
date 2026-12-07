package org.falkana.angleprobe;

import android.app.Activity;
import android.os.Bundle;
import android.util.Log;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.widget.FrameLayout;
import android.widget.TextView;
import android.view.Gravity;

public final class ProbeActivity extends Activity implements SurfaceHolder.Callback {
    private static final String TAG = "FalkanaAngleProbe";
    private SurfaceView surface;
    private String nativeLibraryDir;

    static { System.loadLibrary("angle_host_probe"); }

    private static native boolean nativeStartAngle(Surface surface, String nativeLibraryDir);
    private static native void nativeResizeAngle(int width, int height);
    private static native void nativeStopAngle();

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        nativeLibraryDir = getApplicationInfo().nativeLibraryDir;
        FrameLayout root = new FrameLayout(this);
        surface = new SurfaceView(this);
        surface.getHolder().addCallback(this);
        root.addView(surface, new FrameLayout.LayoutParams(-1, -1));
        TextView label = new TextView(this);
        label.setText("Falkana ANGLE Vulkan runtime probe — see logcat: FalkanaAngleProbe");
        label.setTextColor(0xffffffff);
        label.setBackgroundColor(0xaa000000);
        label.setGravity(Gravity.CENTER);
        root.addView(label, new FrameLayout.LayoutParams(-1, -2, Gravity.TOP));
        setContentView(root);
    }

    @Override public void surfaceCreated(SurfaceHolder holder) {
        boolean started = nativeStartAngle(holder.getSurface(), nativeLibraryDir);
        Log.i(TAG, "PACKAGED_ANGLE_VULKAN_STARTED=" + started);
    }
    @Override public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
        nativeResizeAngle(width, height);
    }
    @Override public void surfaceDestroyed(SurfaceHolder holder) { nativeStopAngle(); }
    @Override protected void onPause() { nativeStopAngle(); super.onPause(); }
    @Override protected void onDestroy() { nativeStopAngle(); super.onDestroy(); }
}
