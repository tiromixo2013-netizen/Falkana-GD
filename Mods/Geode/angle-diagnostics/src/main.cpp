#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <dlfcn.h>
#include <time.h>
#include <atomic>
#include <cstdint>
#include <string>
using namespace geode::prelude;

namespace {
using EDisplay=void*; using EContext=void*; using ESurface=void*; using EConfig=void*; using EBool=unsigned int; using EInt=int; using EEnum=unsigned int;
using GetDisplay=EDisplay(*)(void*); using GetCurrentDisplay=EDisplay(*)(); using Initialize=EBool(*)(EDisplay,EInt*,EInt*);
using CreateContext=EContext(*)(EDisplay,EConfig,EContext,const EInt*);
using MakeCurrent=EBool(*)(EDisplay,ESurface,ESurface,EContext);
using CreateWindowSurface=ESurface(*)(EDisplay,EConfig,void*,const EInt*);
using SwapBuffers=EBool(*)(EDisplay,ESurface); using GetProc=void*(*)(const char*);
using GetString=const unsigned char*(*)(EEnum); using DrawArrays=void(*)(EEnum,int,int);
using DrawElements=void(*)(EEnum,int,EEnum,const void*); using Clear=void(*)(EEnum);
constexpr EInt EFALKANA_GL_VENDOR=0x3053, EFALKANA_GL_VERSION=0x3054;
constexpr EEnum FALKANA_GL_VENDOR=0x1F00, FALKANA_GL_RENDERER=0x1F01, FALKANA_GL_VERSION=0x1F02;
std::atomic<std::uint64_t> loaded{0}, nGetDisplay{0}, nInitialize{0}, nCreateContext{0}, nMakeCurrent{0}, nCreateSurface{0}, nSwap{0}, nGetProc{0}, nGetString{0}, nDrawArrays{0}, nDrawElements{0}, nClear{0};
GetDisplay oGetDisplay{}; Initialize oInitialize{}; CreateContext oCreateContext{}; MakeCurrent oMakeCurrent{};
CreateWindowSurface oCreateSurface{}; SwapBuffers oSwap{}; GetProc oGetProc{};
GetString oGetString{}; DrawArrays oDrawArrays{}; DrawElements oDrawElements{}; Clear oClear{};

std::uint64_t nowNs(){ timespec t{}; if(clock_gettime(CLOCK_MONOTONIC,&t)) return 0; return std::uint64_t(t.tv_sec)*1000000000ull+std::uint64_t(t.tv_nsec); }
void event(const char* name){ auto t=nowNs(), b=loaded.load(); log::info("FALKANA_PROBE event={} monotonic_ns={} geode_to_event_ms={:.3f}",name,t,b&&t>=b?double(t-b)/1e6:-1.0); }
bool angle(const char* s){ return s&&(std::string(s).find("ANGLE")!=std::string::npos||std::string(s).find("Angle")!=std::string::npos); }
void currentContext(const char* stage){
 auto gd=reinterpret_cast<GetCurrentDisplay>(dlsym(RTLD_DEFAULT,"eglGetCurrentDisplay"));
 auto gc=reinterpret_cast<EContext(*)()>(dlsym(RTLD_DEFAULT,"eglGetCurrentContext"));
 auto qe=reinterpret_cast<const char*(*)(EDisplay,EInt)>(dlsym(RTLD_DEFAULT,"eglQueryString"));
 auto gs=oGetString ? oGetString : reinterpret_cast<GetString>(dlsym(RTLD_DEFAULT,"glGetString"));
 if(!gd||!gc||!qe||!gs){log::warn("FALKANA_PROBE {} current EGL/GL query exports unavailable",stage);return;}
 auto d=gd(); auto c=gc(); if(!d||!c){log::warn("FALKANA_PROBE {} no current EGL context on this thread",stage);return;}
 auto ev=qe(d,EFALKANA_GL_VENDOR); auto ver=qe(d,EFALKANA_GL_VERSION);
 auto gv=reinterpret_cast<const char*>(gs(FALKANA_GL_VENDOR)); auto gr=reinterpret_cast<const char*>(gs(FALKANA_GL_RENDERER)); auto glv=reinterpret_cast<const char*>(gs(FALKANA_GL_VERSION));
 log::info("FALKANA_PROBE {} EGL_vendor={} EGL_version={}",stage,ev?ev:"unknown",ver?ver:"unknown");
 log::info("FALKANA_PROBE {} GL_vendor={} renderer={} version={} identity={}",stage,gv?gv:"unknown",gr?gr:"unknown",glv?glv:"unknown",angle(ev)||angle(gv)||angle(gr)?"ANGLE_REPORTED_ONLY":"NON_ANGLE_OR_UNKNOWN");
}
void caller(const char* api, void* p){ Dl_info i{}; if(p&&dladdr(p,&i)&&i.dli_fname) log::info("FALKANA_PROBE {} first_caller={} address={}",api,i.dli_fname,p); else log::info("FALKANA_PROBE {} first_caller=unknown address={}",api,p); }

template<class Fn> bool hookApi(const char* name,Fn detour,Fn& original){
 void* address=dlsym(RTLD_DEFAULT,name); if(!address){log::warn("FALKANA_PROBE missing export {}",name);return false;}
 tulip::hook::WrapperMetadata md{.m_convention=geode::hook::createConvention(tulip::hook::TulipConvention::Cdecl),.m_abstract=tulip::hook::AbstractFunction::from(Fn{})};
 auto wrapped=geode::hook::createWrapper(address,md); if(wrapped.isErr()){log::error("FALKANA_PROBE wrapper failed {}: {}",name,wrapped.unwrapErr());return false;}
 original=reinterpret_cast<Fn>(wrapped.unwrap());
 auto h=Mod::get()->hook(address,detour,name,tulip::hook::TulipConvention::Cdecl);
 if(h.isErr()){original=nullptr;log::error("FALKANA_PROBE hook failed {}: {}",name,h.unwrapErr());return false;}
 log::info("FALKANA_PROBE hook installed {} at {}",name,address); return true;
}
EDisplay dGetDisplay(void* p){if(++nGetDisplay==1)event("FIRST_EGL_GET_DISPLAY");return oGetDisplay?oGetDisplay(p):nullptr;}
EBool dInitialize(EDisplay d,EInt* a,EInt* b){auto n=++nInitialize;if(n==1)event("FIRST_EGL_INITIALIZE");auto r=oInitialize?oInitialize(d,a,b):0;if(n==1)log::info("FALKANA_PROBE eglInitialize={} version={}.{}",r,a?*a:-1,b?*b:-1);return r;}
EContext dCreateContext(EDisplay d,EConfig c,EContext s,const EInt* a){if(++nCreateContext==1)event("FIRST_EGL_CREATE_CONTEXT");auto r=oCreateContext?oCreateContext(d,c,s,a):nullptr;if(nCreateContext==1)log::info("FALKANA_PROBE eglCreateContext result={}",r);return r;}
EBool dMakeCurrent(EDisplay d,ESurface a,ESurface b,EContext c){auto n=++nMakeCurrent;if(n==1)event("FIRST_EGL_MAKE_CURRENT");auto r=oMakeCurrent?oMakeCurrent(d,a,b,c):0;if(n==1){log::info("FALKANA_PROBE eglMakeCurrent={} context={}",r,c);if(r)currentContext("FIRST_EGL_MAKE_CURRENT_SUCCESS");}return r;}
ESurface dCreateSurface(EDisplay d,EConfig c,void* w,const EInt* a){if(++nCreateSurface==1)event("FIRST_EGL_CREATE_WINDOW_SURFACE");auto r=oCreateSurface?oCreateSurface(d,c,w,a):nullptr;if(nCreateSurface==1)log::info("FALKANA_PROBE eglCreateWindowSurface result={}",r);return r;}
EBool dSwap(EDisplay d,ESurface s){auto n=++nSwap;if(n==1)event("FIRST_EGL_SWAP_BUFFERS");auto r=oSwap?oSwap(d,s):0;if(n==1)log::info("FALKANA_PROBE first eglSwapBuffers result={}",r);return r;}
void* dGetProc(const char* s){auto n=++nGetProc;auto r=oGetProc?oGetProc(s):nullptr;if(n==1)event("FIRST_EGL_GET_PROC_ADDRESS");if(s&&(std::string(s).find("glDraw")==0||std::string(s)=="glGetString"||std::string(s)=="glClear"))log::info("FALKANA_PROBE eglGetProcAddress {} -> {}",s,r);return r;}
const unsigned char* dGetString(EEnum e){auto n=++nGetString;auto r=oGetString?oGetString(e):nullptr;if(n==1){event("FIRST_GL_GET_STRING");currentContext("FIRST_GL_GET_STRING");}return r;}
void dDrawArrays(EEnum m,int f,int c){if(++nDrawArrays==1){event("FIRST_GL_DRAW_ARRAYS");caller("glDrawArrays",__builtin_return_address(0));}if(oDrawArrays)oDrawArrays(m,f,c);}
void dDrawElements(EEnum m,int c,EEnum t,const void* p){if(++nDrawElements==1){event("FIRST_GL_DRAW_ELEMENTS");caller("glDrawElements",__builtin_return_address(0));}if(oDrawElements)oDrawElements(m,c,t,p);}
void dClear(EEnum m){if(++nClear==1){event("FIRST_GL_CLEAR");caller("glClear",__builtin_return_address(0));}if(oClear)oClear(m);}
void install(){
 log::info("FALKANA_PROBE installing diagnostic hooks only; renderer remains unchanged");
 hookApi("eglGetDisplay",&dGetDisplay,oGetDisplay); hookApi("eglInitialize",&dInitialize,oInitialize);
 hookApi("eglCreateContext",&dCreateContext,oCreateContext); hookApi("eglMakeCurrent",&dMakeCurrent,oMakeCurrent);
 hookApi("eglCreateWindowSurface",&dCreateSurface,oCreateSurface); hookApi("eglSwapBuffers",&dSwap,oSwap);
 hookApi("eglGetProcAddress",&dGetProc,oGetProc); hookApi("glGetString",&dGetString,oGetString);
 hookApi("glDrawArrays",&dDrawArrays,oDrawArrays); hookApi("glDrawElements",&dDrawElements,oDrawElements); hookApi("glClear",&dClear,oClear);
 log::info("FALKANA_PROBE hook installation point recorded; calls before this point are unobservable.");
}
void summary(){log::info("FALKANA_PROBE EGL_COUNTS getDisplay={} initialize={} createContext={} makeCurrent={} createSurface={} swap={} getProc={}",nGetDisplay.load(),nInitialize.load(),nCreateContext.load(),nMakeCurrent.load(),nCreateSurface.load(),nSwap.load(),nGetProc.load());log::info("FALKANA_PROBE GLES_COUNTS getString={} drawArrays={} drawElements={} clear={}",nGetString.load(),nDrawArrays.load(),nDrawElements.load(),nClear.load());}
}
class $modify(FalkanaProbeDirector,CCDirector){void drawScene(){static std::atomic<bool> once{false};if(!once.exchange(true)){log::info("FALKANA_PROBE FIRST_COCOS_DRAW");currentContext("FIRST_COCOS_DRAW");}CCDirector::drawScene();}};
$on_mod(Loaded){loaded.store(nowNs());event("GEODE_MOD_LOADED");install();log::info("FALKANA_PROBE exported-symbol hooks do not prove every Cocos PLT/GLES dispatch uses ANGLE; no EGL replacement or live switch is attempted.");}
