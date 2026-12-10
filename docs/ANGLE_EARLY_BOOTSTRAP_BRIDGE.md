# Early ANGLE bootstrap bridge

The Android retail host now loads `angle_host_probe` before `cocos2dcpp`. Its JNI_OnLoad reads the app-private startup request. If enabled, it loads the app-local GLES proxy and pinned ANGLE EGL/GLES libraries, resolves all 84 proxy entry points, and only then promotes the initialized proxy globally. If disabled, the host does not preload the proxy, leaving system GLES available.

The request file is `/data/user/0/com.robtopx.geometryjump/files/falkana-angle-startup-request`. Missing file means OFF. The native exports implement the Geode ABI v1 getter, setter, and runtime status functions.

Runtime flags are evidence-gated. The bootstrap flag means early library initialization ran; EGL context is marked only after ANGLE renderer identification; GLES dispatch only after the retail Cocos relocation and dispatch checks; frame-presented only after a Cocos render and successful swap. Vulkan queue submission, Cocos binary identity verification, and device gameplay remain unproven and are not marked PASS.

CI success is build evidence only. Device runtime logs are still required.
