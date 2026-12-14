// Testlauf Version 0.2: Einzelspieler-Funktionen, Bauen, Treppen, Waffen, Bildschirme, Mehrspieler (Host + Client im selben Prozess)
#include "egl_min.h"
#define private public
#include "game.h"
#undef private
#include <cstdio>
#include <cstdlib>
#include <string>
#include <unistd.h>
static int W=1560,H=720; static GLuint fb;
static void shot(const char*name){ glBindFramebuffer(GL_FRAMEBUFFER,fb); std::vector<unsigned char> px(W*H*4); glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
    char fn[256]; snprintf(fn,256,"/tmp/v_%s.ppm",name); FILE*f=fopen(fn,"wb"); fprintf(f,"P6\n%d %d\n255\n",W,H); for(int y=H-1;y>=0;y--) for(int x=0;x<W;x++) fwrite(&px[(y*W+x)*4],1,3,f); fclose(f); printf("[shot] %s\n",name); }
int main(int argc,char**argv){
    std::string only=argc>1?argv[1]:"all";
    EGLDisplay d=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,nullptr,nullptr); EGLint ma,mi; eglInitialize(d,&ma,&mi);
    EGLint ca[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_NONE}; EGLConfig cfg; EGLint n; eglChooseConfig(d,ca,&cfg,1,&n);
    eglBindAPI(EGL_OPENGL_ES_API); EGLint cx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE}; EGLContext ctx=eglCreateContext(d,n?cfg:nullptr,nullptr,cx); eglMakeCurrent(d,nullptr,nullptr,ctx);
    GLuint cb,db; glGenFramebuffers(1,&fb); glBindFramebuffer(GL_FRAMEBUFFER,fb);
    glGenRenderbuffers(1,&cb); glBindRenderbuffer(GL_RENDERBUFFER,cb); glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,W,H); glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,cb);
    glGenRenderbuffers(1,&db); glBindRenderbuffer(GL_RENDERBUFFER,db); glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,W,H); glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,db);
    if(system("mkdir -p /tmp/raidpines_save; rm -f /tmp/raidpines_save/*")){}

    static Game g; g.screenFbo=fb; g.setScreenSize(W,H); g.init(); g.set.showFps=false; g.set.applyPreset(2); g.applySettings();
    auto run=[&](Game&G,int k){ for(int i=0;i<k;i++){ G.frame(1/30.0f); } glBindFramebuffer(GL_FRAMEBUFFER,fb); };
    run(g,2); g.beginWorld(777,1024,false); run(g,5); g.spawnTimer=1e9f; g.animals.clear(); g.timeOfDay=0.35f;
    // flache Stelle suchen
    vec3 p=g.world.spawnPoints.empty()?vec3(500,0,500):g.world.spawnPoints[0]; float bx=p.x,bz=p.z;
    for(int t=0;t<4000;t++){ float x=200+(t%60)*10, z=200+(t/60)*10; float h0=g.groundAt(x,z,300),h1=g.groundAt(x,z-30,300); if(h0>3&&std::fabs(h0-h1)<0.6f&&h0>g.world.waterLevel(x,z)+1.5f){ bx=x; bz=z; break; } }
    g.pl.pos=vec3(bx,0,bz); g.pl.pos.y=g.groundAt(bx,bz,300); g.pl.yaw=0; g.pl.pitch=0.0f;
    g.pl.inv.clearAll(); g.pl.inv.add(I_BOW,1,1); g.pl.inv.add(I_ARROW,20); for(int i=0;i<36;i++) if(g.pl.inv.slot[i].id==I_BOW) std::swap(g.pl.inv.slot[i],g.pl.inv.slot[0]); g.pl.active=0;
    Animal a; a.type=A_BOAR; a.pos=vec3(bx,0,bz-20); a.pos.y=g.groundAt(a.pos.x,a.pos.z,300); a.home=a.pos; a.hp=a.maxHp=100; a.state=0; a.stateT=100; g.animals.push_back(a);
    run(g,3); shot("bow_idle");
    // auf Tier zielen
    vec3 eye=g.pl.pos+vec3(0,1.62f,0); vec3 tgt=g.animals[0].pos+vec3(0,0.5f,0); vec3 dd=tgt-eye; float hd=std::sqrt(dd.x*dd.x+dd.z*dd.z);
    g.pl.yaw=std::atan2(dd.x,-dd.z); g.pl.pitch=std::atan2(dd.y,hd)+0.012f; g.set.applyPreset(2);
    float hp0=g.animals[0].hp; int ar0=g.pl.inv.count(I_ARROW);
    g.pl.aiming=true; g.primaryAction(); printf("Pfeile im Flug: %zu\n",g.arrows.size()); g.frame(1/30.0f); g.frame(1/30.0f); glBindFramebuffer(GL_FRAMEBUFFER,fb); shot("bow_flight");
    run(g,30); printf("Tier-HP: %.0f -> %.0f, Pfeile im Inventar %d->%d, eingelegt=%d\n",hp0,g.animals[0].hp,ar0,g.pl.inv.count(I_ARROW),g.pl.inv.slot[0].ammo);
    // Pfeil in den Boden schießen, dann hinlaufen und aufsammeln
    g.animals.clear(); g.pl.pitch=-0.25f; g.pl.aiming=false; run(g,25); int before=g.pl.inv.count(I_ARROW); g.primaryAction(); run(g,30);
    int stuck=0; vec3 sp; for(auto&x:g.arrows) if(x.stuck){stuck++; sp=x.pos;} printf("Steckende Pfeile: %d\n",stuck);
    if(stuck){ g.pl.pitch=-0.5f; run(g,2); shot("bow_stuck"); g.pl.pos=vec3(sp.x,g.groundAt(sp.x,sp.z,300),sp.z); run(g,3); printf("Aufgesammelt: %d -> %d (Pfeile in Welt %zu)\n",before-1,g.pl.inv.count(I_ARROW),g.arrows.size()); }
    g.screen=SC_INVENTORY; g.selSlot=-1; run(g,2); shot("bow_craft");
    return 0;
}
