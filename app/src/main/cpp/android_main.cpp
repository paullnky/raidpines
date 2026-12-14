// Raidpines - Android-Einstieg (NativeActivity, EGL, Touch, OpenSL ES)
#include <android_native_app_glue.h>
#include <android/log.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <SLES/OpenSLES.h>
#include <SLES/OpenSLES_Android.h>
#include <jni.h>
#include <unistd.h>
#include <sys/stat.h>
#include <time.h>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <string>
#include "game.h"

static android_app* g_app=nullptr;
static Game* g_game=nullptr;

// ------------------------------------------------------------------ Plattform-Funktionen
void logMsg(const char* fmt,...){ va_list a; va_start(a,fmt); __android_log_vprint(ANDROID_LOG_INFO,"Raidpines",fmt,a); va_end(a); }
double nowSeconds(){ timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec+t.tv_nsec*1e-9; }
std::string savePath(){
    static std::string p; if(!p.empty()) return p;
    p = g_app&&g_app->activity->internalDataPath? g_app->activity->internalDataPath : ".";
    mkdir(p.c_str(),0770); // existiert beim ersten Start nicht immer
    return p;
}
void requestQuit(){ if(g_app) ANativeActivity_finish(g_app->activity); }
int cpuCoreCount(){ long n=sysconf(_SC_NPROCESSORS_ONLN); return n>0?(int)n:1; }
MemInfo readMemInfo(){
    MemInfo m; FILE*f=fopen("/proc/meminfo","r");
    if(f){ char k[64]; long v; char u[16]; while(fscanf(f,"%63s %ld %15s",k,&v,u)==3){ if(!strcmp(k,"MemTotal:")) m.totalMB=v/1024; else if(!strcmp(k,"MemAvailable:")) m.availMB=v/1024; } fclose(f); }
    f=fopen("/proc/self/statm","r"); if(f){ long sz,res; if(fscanf(f,"%ld %ld",&sz,&res)==2) m.procMB=res*(sysconf(_SC_PAGESIZE)/1024)/1024; fclose(f); }
    return m;
}
float readProcessCpuPercent(){
    static double lastT=0; static long lastTicks=0;
    FILE*f=fopen("/proc/self/stat","r"); if(!f) return 0;
    char buf[1024]; size_t n=fread(buf,1,sizeof(buf)-1,f); fclose(f); buf[n]=0;
    char*p=strrchr(buf,')'); if(!p) return 0; p+=2;
    long ut=0,st=0; int field=3; char*tok=strtok(p," ");
    while(tok){ if(field==14) ut=atol(tok); if(field==15){ st=atol(tok); break; } tok=strtok(nullptr," "); field++; }
    long ticks=ut+st; double t=nowSeconds(); float pct=0;
    if(lastT>0){ pct=(float)((ticks-lastTicks)/(double)sysconf(_SC_CLK_TCK)/(t-lastT)*100.0); }
    lastT=t; lastTicks=ticks; return pct;
}
GpuTimerFns loadGpuTimer(){
    GpuTimerFns g;
    g.gen=(void(*)(int,unsigned*))eglGetProcAddress("glGenQueriesEXT");
    g.begin=(void(*)(unsigned,unsigned))eglGetProcAddress("glBeginQueryEXT");
    g.end=(void(*)(unsigned))eglGetProcAddress("glEndQueryEXT");
    g.getObjectuiv=(void(*)(unsigned,unsigned,unsigned*))eglGetProcAddress("glGetQueryObjectuivEXT");
    g.getObjectui64v=(void(*)(unsigned,unsigned,uint64_t*))eglGetProcAddress("glGetQueryObjectui64vEXT");
    return g;
}

// ------------------------------------------------------------------ Audio (OpenSL ES)
static SLObjectItf slEngineObj=nullptr, slMixObj=nullptr, slPlayerObj=nullptr;
static SLAndroidSimpleBufferQueueItf slQueue=nullptr; static SLPlayItf slPlay=nullptr;
static int16_t slBuf[2][1024*2]; static int slCur=0;
static void slCallback(SLAndroidSimpleBufferQueueItf q,void*){
    g_audio.mix(slBuf[slCur],1024); (*q)->Enqueue(q,slBuf[slCur],sizeof(slBuf[0])); slCur^=1;
}
static void audioStart(){
    if(slEngineObj) return;
    SLEngineItf eng;
    if(slCreateEngine(&slEngineObj,0,nullptr,0,nullptr,nullptr)!=SL_RESULT_SUCCESS) return;
    (*slEngineObj)->Realize(slEngineObj,SL_BOOLEAN_FALSE); (*slEngineObj)->GetInterface(slEngineObj,SL_IID_ENGINE,&eng);
    (*eng)->CreateOutputMix(eng,&slMixObj,0,nullptr,nullptr); (*slMixObj)->Realize(slMixObj,SL_BOOLEAN_FALSE);
    SLDataLocator_AndroidSimpleBufferQueue loc={SL_DATALOCATOR_ANDROIDSIMPLEBUFFERQUEUE,2};
    SLDataFormat_PCM fmt={SL_DATAFORMAT_PCM,2,SL_SAMPLINGRATE_44_1,SL_PCMSAMPLEFORMAT_FIXED_16,SL_PCMSAMPLEFORMAT_FIXED_16,SL_SPEAKER_FRONT_LEFT|SL_SPEAKER_FRONT_RIGHT,SL_BYTEORDER_LITTLEENDIAN};
    SLDataSource src={&loc,&fmt}; SLDataLocator_OutputMix out={SL_DATALOCATOR_OUTPUTMIX,slMixObj}; SLDataSink sink={&out,nullptr};
    const SLInterfaceID ids[1]={SL_IID_BUFFERQUEUE}; const SLboolean req[1]={SL_BOOLEAN_TRUE};
    if((*eng)->CreateAudioPlayer(eng,&slPlayerObj,&src,&sink,1,ids,req)!=SL_RESULT_SUCCESS) return;
    (*slPlayerObj)->Realize(slPlayerObj,SL_BOOLEAN_FALSE);
    (*slPlayerObj)->GetInterface(slPlayerObj,SL_IID_PLAY,&slPlay); (*slPlayerObj)->GetInterface(slPlayerObj,SL_IID_BUFFERQUEUE,&slQueue);
    (*slQueue)->RegisterCallback(slQueue,slCallback,nullptr);
    memset(slBuf,0,sizeof(slBuf)); (*slQueue)->Enqueue(slQueue,slBuf[0],sizeof(slBuf[0])); (*slQueue)->Enqueue(slQueue,slBuf[1],sizeof(slBuf[1]));
    (*slPlay)->SetPlayState(slPlay,SL_PLAYSTATE_PLAYING);
}
static void audioPause(bool p){ if(slPlay) (*slPlay)->SetPlayState(slPlay,p?SL_PLAYSTATE_PAUSED:SL_PLAYSTATE_PLAYING); }

// ------------------------------------------------------------------ Vollbild
static void setImmersive(android_app* app){
    JNIEnv* env; app->activity->vm->AttachCurrentThread(&env,nullptr);
    jclass act=env->GetObjectClass(app->activity->clazz);
    jobject win=env->CallObjectMethod(app->activity->clazz,env->GetMethodID(act,"getWindow","()Landroid/view/Window;"));
    jclass wc=env->GetObjectClass(win);
    jobject view=env->CallObjectMethod(win,env->GetMethodID(wc,"getDecorView","()Landroid/view/View;"));
    jclass vc=env->GetObjectClass(view);
    int flags=0x00000002|0x00000004|0x00000100|0x00000200|0x00000400|0x00001000; // HIDE_NAV|FULLSCREEN|LAYOUT_STABLE|LAYOUT_HIDE_NAV|LAYOUT_FULLSCREEN|IMMERSIVE_STICKY
    env->CallVoidMethod(view,env->GetMethodID(vc,"setSystemUiVisibility","(I)V"),flags);
    // Displayausschnitt (Kamera-Loch) mitnutzen
    env->CallVoidMethod(win,env->GetMethodID(wc,"addFlags","(I)V"),0x00000080); // FLAG_KEEP_SCREEN_ON
    if(env->ExceptionCheck()) env->ExceptionClear();
    app->activity->vm->DetachCurrentThread();
}

// WLAN-Multicast-Sperre: viele Geräte verwerfen sonst Broadcast-Pakete (Spielsuche)
static void acquireMulticastLock(android_app* app){
    JNIEnv* env; app->activity->vm->AttachCurrentThread(&env,nullptr);
    jobject act=app->activity->clazz; jclass ac=env->GetObjectClass(act);
    jmethodID getSys=env->GetMethodID(ac,"getSystemService","(Ljava/lang/String;)Ljava/lang/Object;");
    jobject wifi= getSys? env->CallObjectMethod(act,getSys,env->NewStringUTF("wifi")) : nullptr;
    if(env->ExceptionCheck()) env->ExceptionClear();
    if(wifi){ jclass wc=env->GetObjectClass(wifi);
        jmethodID cml=env->GetMethodID(wc,"createMulticastLock","(Ljava/lang/String;)Landroid/net/wifi/WifiManager$MulticastLock;");
        jobject lock= cml? env->CallObjectMethod(wifi,cml,env->NewStringUTF("raidpines")) : nullptr;
        if(env->ExceptionCheck()) env->ExceptionClear();
        if(lock){ jclass lc=env->GetObjectClass(lock); jmethodID acq=env->GetMethodID(lc,"acquire","()V"); if(acq) env->CallVoidMethod(lock,acq); env->NewGlobalRef(lock); } }
    if(env->ExceptionCheck()) env->ExceptionClear();
    app->activity->vm->DetachCurrentThread();
}

// ------------------------------------------------------------------ EGL
struct Egl { EGLDisplay d=EGL_NO_DISPLAY; EGLSurface s=EGL_NO_SURFACE; EGLContext c=EGL_NO_CONTEXT; EGLConfig cfg=nullptr; int w=0,h=0; } egl;
static bool eglInitSurface(ANativeWindow* win){
    if(egl.d==EGL_NO_DISPLAY){
        egl.d=eglGetDisplay(EGL_DEFAULT_DISPLAY); eglInitialize(egl.d,nullptr,nullptr);
        const EGLint at[]={EGL_RENDERABLE_TYPE,0x40,EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_DEPTH_SIZE,24,EGL_NONE};
        EGLint n=0; eglChooseConfig(egl.d,at,&egl.cfg,1,&n);
        if(n==0){ const EGLint at2[]={EGL_RENDERABLE_TYPE,0x40,EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_DEPTH_SIZE,16,EGL_NONE}; eglChooseConfig(egl.d,at2,&egl.cfg,1,&n); }
    }
    egl.s=eglCreateWindowSurface(egl.d,egl.cfg,win,nullptr);
    bool fresh=false;
    if(egl.c==EGL_NO_CONTEXT){ const EGLint ca[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE}; egl.c=eglCreateContext(egl.d,egl.cfg,EGL_NO_CONTEXT,ca); fresh=true; }
    if(!eglMakeCurrent(egl.d,egl.s,egl.s,egl.c)){
        if(eglGetError()==EGL_CONTEXT_LOST){ const EGLint ca[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE}; egl.c=eglCreateContext(egl.d,egl.cfg,EGL_NO_CONTEXT,ca); eglMakeCurrent(egl.d,egl.s,egl.s,egl.c); if(g_game) g_game->onContextLost(); fresh=true; }
        else return false;
    }
    eglQuerySurface(egl.d,egl.s,EGL_WIDTH,&egl.w); eglQuerySurface(egl.d,egl.s,EGL_HEIGHT,&egl.h);
    return fresh;
}

static int32_t onInput(android_app* app,AInputEvent* ev){
    Game* g=(Game*)app->userData; if(!g) return 0;
    if(AInputEvent_getType(ev)==AINPUT_EVENT_TYPE_KEY){
        if(AKeyEvent_getKeyCode(ev)==AKEYCODE_BACK){ if(AKeyEvent_getAction(ev)==AKEY_EVENT_ACTION_UP) g->onBack(); return 1; }
        return 0;
    }
    if(AInputEvent_getType(ev)!=AINPUT_EVENT_TYPE_MOTION) return 0;
    int32_t a=AMotionEvent_getAction(ev); int act=a&AMOTION_EVENT_ACTION_MASK; int pi=(a&AMOTION_EVENT_ACTION_POINTER_INDEX_MASK)>>AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
    switch(act){
        case AMOTION_EVENT_ACTION_DOWN: case AMOTION_EVENT_ACTION_POINTER_DOWN:
            g->touchDown(AMotionEvent_getPointerId(ev,pi),AMotionEvent_getX(ev,pi),AMotionEvent_getY(ev,pi)); break;
        case AMOTION_EVENT_ACTION_MOVE:
            for(size_t i=0;i<AMotionEvent_getPointerCount(ev);i++) g->touchMove(AMotionEvent_getPointerId(ev,i),AMotionEvent_getX(ev,i),AMotionEvent_getY(ev,i)); break;
        case AMOTION_EVENT_ACTION_UP: case AMOTION_EVENT_ACTION_POINTER_UP:
            g->touchUp(AMotionEvent_getPointerId(ev,pi),AMotionEvent_getX(ev,pi),AMotionEvent_getY(ev,pi)); break;
        case AMOTION_EVENT_ACTION_CANCEL:
            for(size_t i=0;i<AMotionEvent_getPointerCount(ev);i++) g->touchUp(AMotionEvent_getPointerId(ev,i),AMotionEvent_getX(ev,i),AMotionEvent_getY(ev,i)); break;
    }
    return 1;
}

static bool g_hasWindow=false, g_resumed=false, g_inited=false;
static void onCmd(android_app* app,int32_t cmd){
    Game* g=(Game*)app->userData;
    switch(cmd){
    case APP_CMD_INIT_WINDOW:
        if(app->window){ bool fresh=eglInitSurface(app->window); g_hasWindow=true; setImmersive(app);
            g->setScreenSize(egl.w,egl.h);
            if(!g_inited){ g->init(); g_inited=true; } else if(fresh) g->onContextRestored(); }
        break;
    case APP_CMD_TERM_WINDOW:
        g_hasWindow=false; if(egl.s!=EGL_NO_SURFACE){ eglMakeCurrent(egl.d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT); eglDestroySurface(egl.d,egl.s); egl.s=EGL_NO_SURFACE; } break;
    case APP_CMD_GAINED_FOCUS: setImmersive(app); break;
    case APP_CMD_PAUSE: g_resumed=false; if(g_inited) g->onPause(); audioPause(true); break;
    case APP_CMD_RESUME: g_resumed=true; audioPause(false); break;
    case APP_CMD_SAVE_STATE: if(g_inited) g->onPause(); break;
    case APP_CMD_CONFIG_CHANGED: case APP_CMD_WINDOW_RESIZED: break;
    }
}

void android_main(android_app* app){
    g_app=app;
    static Game game; g_game=&game;
    app->userData=&game; app->onAppCmd=onCmd; app->onInputEvent=onInput;
    g_audio.init(); audioStart(); acquireMulticastLock(app);
    double last=nowSeconds();
    while(true){
        int events; android_poll_source* src;
        while(ALooper_pollOnce((g_hasWindow&&g_resumed)?0:-1,nullptr,&events,(void**)&src)>=0){
            if(src) src->process(app,src);
            if(app->destroyRequested){ if(g_inited) game.onPause(); return; }
            if(g_hasWindow&&g_resumed) break;
        }
        if(!g_hasWindow||!g_resumed||!g_inited) { last=nowSeconds(); continue; }
        EGLint w,h; eglQuerySurface(egl.d,egl.s,EGL_WIDTH,&w); eglQuerySurface(egl.d,egl.s,EGL_HEIGHT,&h);
        if(w!=egl.w||h!=egl.h){ egl.w=w; egl.h=h; game.setScreenSize(w,h); }
        double now=nowSeconds(); float dt=(float)(now-last); last=now;
        eglSwapInterval(egl.d,game.swapInterval());
        game.frame(dt);
        if(!eglSwapBuffers(egl.d,egl.s)){ if(eglGetError()==EGL_CONTEXT_LOST){ game.onContextLost(); egl.c=EGL_NO_CONTEXT; eglInitSurface(app->window); game.onContextRestored(); } }
    }
}
