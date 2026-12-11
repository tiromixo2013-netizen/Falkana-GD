# Android touch null-target guard (v1.0.1)

The uploaded crash reports show SIGSEGV in Geode's
`Java_com_geode_launcher_utils_GeodeUtils_internalTouchEvent`, called from
`Cocos2dxGLSurfaceView.onTouchEvent` on the GLThread. The fault address is
null and the same instruction offset reproduces in two reports.

Geode's Android input implementation emits `AndroidRichInputEvent` and then
dereferences `CCDirector::sharedDirector()->getOpenGLView()` without checking
either pointer. This mod registers a high-priority listener before enabling
the ANGLE hooks. It suppresses touch events only when the director or its
OpenGL view is unavailable; all other touch, key, scroll, and joystick events
continue through the original Geode path.

The guard does not patch the APK, change Java input code, redirect EGL, or
change GLES dispatch. Device validation must confirm that the crash no longer
occurs and that normal touch remains responsive.
