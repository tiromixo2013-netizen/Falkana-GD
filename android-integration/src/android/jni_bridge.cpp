#include <jni.h>

#include <cstdint>

#include <axmol/base/Director.h>

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM*, void*) {
    return JNI_VERSION_1_6;
}

// Gate C ABI probe: take the address of a real Axmol method so its object is
// pulled into libfalkana.so, without starting the renderer during JNI loading.
extern "C" JNIEXPORT jlong JNICALL
Java_com_falkana_runtime_NativeBridge_axmolDirectorFactoryAddress(JNIEnv*, jclass) {
    return static_cast<jlong>(
        reinterpret_cast<std::uintptr_t>(&ax::Director::getInstance));
}
