package org.falkana.angleprobe;

import android.app.Activity;
import android.opengl.GLSurfaceView;
import android.opengl.EGL14;
import android.opengl.EGLDisplay;
import android.os.Bundle;
import android.util.Log;
import android.view.Gravity;
import android.widget.TextView;
import android.widget.FrameLayout;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;
import android.opengl.GLSurfaceView.Renderer;

public final class ProbeActivity extends Activity {
    private static final String TAG = "FalkanaAngleProbe";
    private GLSurfaceView surface;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        System.loadLibrary("angle_host_probe");
        FrameLayout root = new FrameLayout(this);
        surface = new GLSurfaceView(this);
        surface.setEGLContextClientVersion(2);
        surface.setPreserveEGLContextOnPause(true);
        surface.setRenderer(new ProbeRenderer());
        surface.setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);
        root.addView(surface, new FrameLayout.LayoutParams(-1, -1));
        TextView label = new TextView(this);
        label.setText("Falkana ANGLE host probe — inspect logcat: FalkanaAngleProbe");
        label.setTextColor(0xffffffff);
        label.setBackgroundColor(0xaa000000);
        label.setGravity(Gravity.CENTER);
        FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(-1, -2, Gravity.TOP);
        root.addView(label, lp);
        setContentView(root);
    }

    @Override protected void onPause() { if (surface != null) surface.onPause(); super.onPause(); }
    @Override protected void onResume() { super.onResume(); if (surface != null) surface.onResume(); }

    private static native void nativeRenderFrame();
    private static native String nativeGlInfo();

    private final class ProbeRenderer implements Renderer {
        private boolean logged;
        @Override public void onSurfaceCreated(GL10 gl, EGLConfig config) {
            EGLDisplay d = EGL14.eglGetCurrentDisplay();
            String eglVendor = EGL14.eglQueryString(d, EGL14.EGL_VENDOR);
            String eglVersion = EGL14.eglQueryString(d, EGL14.EGL_VERSION);
            Log.i(TAG, "EGL_VENDOR=" + eglVendor);
            Log.i(TAG, "EGL_VERSION=" + eglVersion);
            Log.i(TAG, "GL_INFO=" + nativeGlInfo());
            logged = false;
        }
        @Override public void onSurfaceChanged(GL10 gl, int width, int height) {
            Log.i(TAG, "SURFACE=" + width + "x" + height);
        }
        @Override public void onDrawFrame(GL10 gl) {
            nativeRenderFrame();
            if (!logged) {
                Log.i(TAG, "FIRST_NATIVE_GLES_FRAME=SUBMITTED_TO_FRAMEWORK_EGL_SURFACE");
                logged = true;
            }
        }
    }
}
