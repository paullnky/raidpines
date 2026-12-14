// Rendert Testbilder der Welt (nur Entwicklung)
#include "egl_min.h"
#include "gl_inc.h"
#include "platform.h"
#include "world.h"
#include "models.h"
#include "scene.h"
#include <cstdio>
#include <vector>
#include <cstdlib>
static void savePPM(const char*fn,int w,int h){
    std::vector<unsigned char> px(w*h*4); glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
    FILE*f=fopen(fn,"wb"); fprintf(f,"P6\n%d %d\n255\n",w,h);
    for(int y=h-1;y>=0;y--) for(int x=0;x<w;x++) fwrite(&px[(y*w+x)*4],1,3,f); fclose(f);
}
int main(int argc,char**argv){
    EGLDisplay d=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,nullptr,nullptr); EGLint ma,mi; if(!eglInitialize(d,&ma,&mi)){printf("egl init fail\n");return 1;}
    EGLint ca[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_NONE}; EGLConfig cfg; EGLint n; eglChooseConfig(d,ca,&cfg,1,&n);
    eglBindAPI(EGL_OPENGL_ES_API); EGLint cx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    EGLContext ctx=eglCreateContext(d,n?cfg:nullptr,nullptr,cx); if(!ctx){printf("ctx fail %x\n",eglGetError());return 1;}
    eglMakeCurrent(d,nullptr,nullptr,ctx);
    printf("GL: %s | %s\n",glGetString(GL_RENDERER),glGetString(GL_VERSION));
    int W=1280,H=720;
    Renderer r; if(!r.init()) return 1;
    World w; w.generate(); w.buildMeshes();
    Models m; m.build();
    Scene sc; sc.world=&w; sc.models=&m; sc.r=&r;
    r.ensureTarget(W,H);
    struct Cam{float x,z,yaw,pitch,up; const char*name;};
    std::vector<Cam> cams={{300,560,-0.3f,-0.08f,1.7f,"town"},{560,640,0.9f,-0.05f,2.0f,"river"},{250,420,0.4f,-0.02f,1.7f,"forest"},{640,520,-0.8f,0.08f,1.7f,"mountains"},{330,600,0.0f,-0.1f,3.0f,"lake"},{512,512,0.6f,-0.35f,140.0f,"aerial"}};
    if(argc>1){ cams.clear(); cams.push_back({(float)atof(argv[1]),(float)atof(argv[2]),(float)atof(argv[3]),(float)atof(argv[4]),(float)atof(argv[5]),"custom"}); }
    for(auto&c:cams){
        vec3 cam(c.x,w.height(c.x,c.z)+c.up,c.z); if(c.up<5) cam.y=std::max(cam.y,w.waterLevel(c.x,c.z)+1.7f);
        vec3 fwd(std::sin(c.yaw)*std::cos(c.pitch),std::sin(c.pitch),-std::cos(c.yaw)*std::cos(c.pitch));
        mat4 V=mat4::lookDir(cam,fwd,vec3(0,1,0)), P=mat4::perspective(70*PI/180,(float)W/H,0.1f,1500);
        r.env.fogDensity=1.0f/(sc.set.viewDist*0.62f); r.env.time=10;
        for(int k=0;k<3;k++) sc.update(1.0f,cam);
        glBindFramebuffer(GL_FRAMEBUFFER,r.fbo); glViewport(0,0,W,H);
        glClearColor(0,0,0,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST); glEnable(GL_CULL_FACE); glDepthFunc(GL_LEQUAL);
        r.beginScene(V,P,cam); r.stats.reset();
        r.drawSky(); sc.drawOpaque(cam); sc.drawWater(cam);
        glFinish();
        char fn[256]; snprintf(fn,256,"/tmp/shot_%s.ppm",c.name); savePPM(fn,W,H);
        printf("%s: draws=%d tris=%d chunks=%d inst=%d\n",c.name,r.stats.drawCalls,r.stats.tris,r.stats.chunksDrawn,r.stats.instances);
    }
    return 0;
}
