#include "angle_early_bootstrap_api.h"
#include <jni.h>
#include <dlfcn.h>
#include <android/log.h>
#include <atomic>
#include <cstdio>
#include <string>
#include <unistd.h>
#define TAG "FalkanaAngleBootstrap"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,TAG,__VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR,TAG,__VA_ARGS__)
namespace {
FalkanaAngleDiagnosticsV1 diag{FALKANA_ANGLE_BRIDGE_ABI_V1,sizeof(FalkanaAngleDiagnosticsV1),0,0,{},{},{},{},{},{},{}};
std::atomic<std::uint32_t> flags{0};
std::atomic<std::uint32_t> bootRequested{0};
void* proxyHandle=nullptr; void* glesHandle=nullptr; void* eglHandle=nullptr;
std::string reqPath;
void cp(char* d,std::size_t n,const char* s){if(n)std::snprintf(d,n,"%s",s?s:"");}
std::string packageName(){FILE*f=std::fopen("/proc/self/cmdline","rb");if(!f)return{};char b[256]{};auto n=std::fread(b,1,255,f);std::fclose(f);return n?std::string(b):std::string{};}
std::string libDir(){Dl_info i{};if(!dladdr(reinterpret_cast<void*>(&libDir),&i)||!i.dli_fname)return{};std::string p=i.dli_fname;auto n=p.find_last_of('/');return n==std::string::npos?std::string{}:p.substr(0,n);}
bool readRequest(){reqPath="/data/user/0/"+packageName()+"/files/falkana-angle-startup-request";FILE*f=std::fopen(reqPath.c_str(),"rb");if(!f)return false;char c=0;bool ok=std::fread(&c,1,1,f)==1&&c=='1';std::fclose(f);return ok;}
bool writeRequest(bool on){if(reqPath.empty())reqPath="/data/user/0/"+packageName()+"/files/falkana-angle-startup-request";auto n=reqPath.find_last_of('/');if(n==std::string::npos||access(reqPath.substr(0,n).c_str(),W_OK)!=0)return false;FILE*f=std::fopen(reqPath.c_str(),"wb");if(!f)return false;char c=on?'1':'0';bool ok=std::fwrite(&c,1,1,f)==1&&std::fflush(f)==0;std::fclose(f);return ok;}
void fail(const char*m){diag.flags|=FALKANA_ANGLE_INIT_FAILED|FALKANA_ANGLE_FALLBACK_SYSTEM_GLES;cp(diag.last_error,sizeof(diag.last_error),m);flags.store(diag.flags);LOGE("EARLY_BOOTSTRAP=FAIL %s",m);}
bool preload(){auto dir=libDir();if(dir.empty()){fail("cannot locate native library directory");return false;}
 proxyHandle=dlopen((dir+"/libGLESv2.so").c_str(),RTLD_NOW|RTLD_LOCAL);if(!proxyHandle){auto e=dlerror();fail(e?e:"proxy load failed");return false;}
 glesHandle=dlopen((dir+"/libGLESv2_angle.so").c_str(),RTLD_NOW|RTLD_LOCAL);if(!glesHandle){auto e=dlerror();fail(e?e:"ANGLE GLES load failed");return false;}
 eglHandle=dlopen((dir+"/libEGL_angle.so").c_str(),RTLD_NOW|RTLD_LOCAL);if(!eglHandle){auto e=dlerror();fail(e?e:"ANGLE EGL load failed");return false;}
 using GP=void*(*)(const char*);using IP=int(*)(void*,void*);using C=int(*)();
 auto gp=reinterpret_cast<GP>(dlsym(eglHandle,"eglGetProcAddress"));auto ip=reinterpret_cast<IP>(dlsym(proxyHandle,"angle_proxy_initialize"));auto count=reinterpret_cast<C>(dlsym(proxyHandle,"angle_proxy_symbol_count"));
 int expected=count?count():-1,resolved=(gp&&ip)?ip(glesHandle,reinterpret_cast<void*>(gp)):-1;
 if(expected!=84||resolved!=expected){char b[128];std::snprintf(b,sizeof(b),"proxy symbols expected=%d resolved=%d",expected,resolved);fail(b);return false;}
 void* global=dlopen((dir+"/libGLESv2.so").c_str(),RTLD_NOW|RTLD_GLOBAL);if(!global){auto e=dlerror();fail(e?e:"proxy global promotion failed");return false;}proxyHandle=global;
 flags.fetch_or(FALKANA_ANGLE_BOOTSTRAP_LOADED);diag.flags=flags.load();LOGI("EARLY_BOOTSTRAP=PASS initialized_proxy_symbols=%d",resolved);return true;
}
}
extern "C" __attribute__((visibility("default"))) const FalkanaAngleDiagnosticsV1* falkana_angle_get_diagnostics_v1(){diag.flags=flags.load();return &diag;}
extern "C" __attribute__((visibility("default"))) int falkana_angle_set_startup_request_v1(std::uint32_t on){bool ok=writeRequest(on!=0);if(ok){LOGI("STARTUP_REQUEST_PERSIST=%s (applies after full restart)",on?"ON":"OFF");}else cp(diag.last_error,sizeof(diag.last_error),"cannot persist app-private startup request");return ok?1:0;}
extern "C" __attribute__((visibility("default"))) void falkana_angle_mark_v1(std::uint32_t f){flags.fetch_or(f);diag.flags=flags.load();}
extern "C" __attribute__((visibility("default"))) void falkana_angle_set_runtime_info_v1(const char*a,const char*b,const char*c,const char*d,const char*e,const char*f,const char*g){cp(diag.egl_vendor,sizeof(diag.egl_vendor),a);cp(diag.egl_version,sizeof(diag.egl_version),b);cp(diag.gl_vendor,sizeof(diag.gl_vendor),c);cp(diag.gl_renderer,sizeof(diag.gl_renderer),d);cp(diag.gl_version,sizeof(diag.gl_version),e);cp(diag.vulkan_device,sizeof(diag.vulkan_device),f);cp(diag.last_error,sizeof(diag.last_error),g);}
extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM*,void*){reqPath="/data/user/0/"+packageName()+"/files/falkana-angle-startup-request";diag.startup_requested=readRequest()?1u:0u;bootRequested.store(diag.startup_requested,std::memory_order_release);flags.store(FALKANA_ANGLE_BOOTSTRAP_LOADED);LOGI("BOOTSTRAP_LIBRARY=LOADED request=%s",diag.startup_requested?"ON":"OFF");if(diag.startup_requested&&!preload()){diag.startup_requested=0;bootRequested.store(0,std::memory_order_release);writeRequest(false);if(proxyHandle){dlclose(proxyHandle);proxyHandle=nullptr;}}return JNI_VERSION_1_6;}

extern "C" __attribute__((visibility("default"))) int falkana_angle_is_startup_requested_v1() {
    return bootRequested.load(std::memory_order_acquire) ? 1 : 0;
}
