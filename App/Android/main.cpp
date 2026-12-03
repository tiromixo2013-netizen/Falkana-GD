#include <memory>

#include <android/log.h>
#include <jni.h>

#include "AppDelegate.h"

#define LOG_TAG "Falkana"
#define LOGD(...) __android_log_print(ANDROID_LOG_DEBUG, LOG_TAG, __VA_ARGS__)

namespace
{
std::unique_ptr<FalkanaAppDelegate> appDelegate;
}

void axmol_android_app_init(JNIEnv* env)
{
    (void)env;
    LOGD("Falkana Android native entry initialized");
    appDelegate = std::make_unique<FalkanaAppDelegate>();
}
