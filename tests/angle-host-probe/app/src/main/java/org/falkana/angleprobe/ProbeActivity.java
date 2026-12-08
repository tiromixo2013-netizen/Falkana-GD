package org.falkana.angleprobe;

import android.app.Activity;
import android.os.Bundle;
import android.os.Build;
import java.io.File;
import java.io.FileOutputStream;
import java.nio.charset.StandardCharsets;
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
    private String reportPath;

    static { System.loadLibrary("angle_host_probe"); }

    private native boolean nativeStartAngle(Surface surface, String nativeLibraryDir, String reportPath);
    private static native void nativeResizeAngle(int width, int height);
    private static native void nativeStopAngle();


    // Called on the ANGLE render thread after EGL and the GLES proxy are ready.
    // System.load triggers the original Cocos JNI_OnLoad without starting the game.
    private void loadRetailCocosFromAngleThread(String absolutePath) {
        System.load(absolutePath);
    }

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        nativeLibraryDir = getApplicationInfo().nativeLibraryDir;
        File reportDir = getExternalFilesDir(null);
        if (reportDir == null) reportDir = getFilesDir();
        if (!reportDir.exists()) reportDir.mkdirs();
        File reportFile = new File(reportDir, "falkana-angle-report.txt");
        reportPath = reportFile.getAbsolutePath();
        try (FileOutputStream out = new FileOutputStream(reportFile, false)) {
            String header = "FALKANA ANGLE VULKAN DIAGNOSTIC REPORT\\n"
                    + "MODEL=" + Build.MODEL + "\\n"
                    + "MANUFACTURER=" + Build.MANUFACTURER + "\\n"
                    + "ANDROID_SDK=" + Build.VERSION.SDK_INT + "\\n"
                    + "SUPPORTED_ABIS=" + java.util.Arrays.toString(Build.SUPPORTED_ABIS) + "\\n"
                    + "REPORT_PATH=" + reportPath + "\\n";
            out.write(header.getBytes(StandardCharsets.UTF_8));
        } catch (Exception e) {
            Log.e(TAG, "REPORT_CREATE_FAILED", e);
        }
        FrameLayout root = new FrameLayout(this);
        surface = new SurfaceView(this);
        surface.getHolder().addCallback(this);
        root.addView(surface, new FrameLayout.LayoutParams(-1, -1));
        TextView label = new TextView(this);
        label.setText("Falkana ANGLE Vulkan probe\\nReport: Android/data/" + getPackageName() + "/files/falkana-angle-report.txt");
        label.setTextColor(0xffffffff);
        label.setBackgroundColor(0xaa000000);
        label.setGravity(Gravity.CENTER);
        root.addView(label, new FrameLayout.LayoutParams(-1, -2, Gravity.TOP));
        setContentView(root);
    }

    @Override public void surfaceCreated(SurfaceHolder holder) {
        boolean started = nativeStartAngle(holder.getSurface(), nativeLibraryDir, reportPath);
        Log.i(TAG, "PACKAGED_ANGLE_VULKAN_STARTED=" + started);
        if (!started) Log.e(TAG, "NATIVE_START_FAILED — see falkana-angle-report.txt");
    }
    @Override public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
        nativeResizeAngle(width, height);
    }
    @Override public void surfaceDestroyed(SurfaceHolder holder) { nativeStopAngle(); }
    @Override protected void onPause() { nativeStopAngle(); super.onPause(); }
    @Override protected void onDestroy() { nativeStopAngle(); super.onDestroy(); }
}
