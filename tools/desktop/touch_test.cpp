#include "egl_min.h"
#define private public
#include "game.h"
#undef private
#include <cstdio>
static int W=2340/2,H=1080/2;
int main(){
    EGLDisplay d=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,nullptr,nullptr); EGLint ma,mi; eglInitialize(d,&ma,&mi);
    EGLint ca[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_NONE}; EGLConfig cfg; EGLint n; eglChooseConfig(d,ca,&cfg,1,&n);
    eglBindAPI(EGL_OPENGL_ES_API); EGLint cx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE}; EGLContext ctx=eglCreateContext(d,n?cfg:nullptr,nullptr,cx); eglMakeCurrent(d,nullptr,nullptr,ctx);
    GLuint fb,cb,db; glGenFramebuffers(1,&fb); glBindFramebuffer(GL_FRAMEBUFFER,fb);
    glGenRenderbuffers(1,&cb); glBindRenderbuffer(GL_RENDERBUFFER,cb); glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,W,H); glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,cb);
    glGenRenderbuffers(1,&db); glBindRenderbuffer(GL_RENDERBUFFER,db); glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,W,H); glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,db);
    system("rm -f /tmp/raidpines_save/*");
    static Game g; g.screenFbo=fb; g.setScreenSize(W,H); g.init();
    auto run=[&](int k){ for(int i=0;i<k;i++) g.frame(1/30.0f); };
    float s=0; run(2); s=g.ui.scale;
    auto tap=[&](float lx,float ly){ g.touchDown(1,lx*s,ly*s); run(1); g.touchUp(1,lx*s,ly*s); run(1); };
    printf("Logische Größe: %.0f x %.0f\n",g.ui.W,g.ui.H);
    tap(200,230+35); printf("Nach 'Neues Spiel': screen=%d (3=Spielen)\n",(int)g.screen);
    g.pl.inv.add(I_PISTOL,1,12); g.pl.inv.add(I_RIFLE,1,30); g.spawnTimer=1e9f; run(2);
    vec3 p0=g.pl.pos; float yaw0=g.pl.yaw;
    // Joystick nach vorne ziehen
    g.touchDown(2,170*s,(g.ui.H-200)*s); run(1); for(int i=0;i<30;i++){ g.touchMove(2,170*s,(g.ui.H-200-80)*s); run(1);} g.touchUp(2,170*s,(g.ui.H-280)*s); run(1);
    printf("Bewegt: %.1f m\n",dist2D(p0.x,p0.z,g.pl.pos.x,g.pl.pos.z));
    // Umsehen rechts (Bildmitte-rechts)
    g.touchDown(3,g.ui.W*0.6f*s,g.ui.H*0.4f*s); run(1); g.touchMove(3,(g.ui.W*0.6f+100)*s,g.ui.H*0.4f*s); run(1); g.touchUp(3,(g.ui.W*0.6f+100)*s,g.ui.H*0.4f*s); run(1);
    printf("Blick gedreht: %.2f rad\n",g.pl.yaw-yaw0);
    // Hotbar-Platz 3 (Pistole) antippen
    float hs=84,gap=8,hx=g.ui.W*0.5f-(6*hs+5*gap)*0.5f,hy=g.ui.H-hs-14;
    tap(hx+2*(hs+gap)+40,hy+40); printf("Aktiv: %s\n",itemDef(g.pl.inv.slot[g.pl.active].id).name);
    // Feuerknopf tippen (halbautomatisch)
    int a0=g.pl.inv.slot[g.pl.active].ammo; tap(g.ui.W-160,g.ui.H-230); run(5); printf("Pistole Munition %d -> %d\n",a0,g.pl.inv.slot[g.pl.active].ammo);
    // Gewehr: halten = Dauerfeuer
    tap(hx+3*(hs+gap)+40,hy+40); a0=g.pl.inv.slot[g.pl.active].ammo;
    g.touchDown(4,(g.ui.W-160)*s,(g.ui.H-230)*s); run(30); g.touchUp(4,(g.ui.W-160)*s,(g.ui.H-230)*s); run(1);
    printf("Gewehr (%s) gehalten 1s: Munition %d -> %d\n",itemDef(g.pl.inv.slot[g.pl.active].id).name,a0,g.pl.inv.slot[g.pl.active].ammo);
    // Inventar öffnen und schließen
    tap(g.ui.W-282+90,14+32); printf("Inventar: screen=%d (4)\n",(int)g.screen);
    tap(g.ui.W-92+39,14+29); printf("geschlossen: screen=%d (3)\n",(int)g.screen);
    // Pause -> Einstellungen -> Sound-Tab, Regler ziehen
    tap(g.ui.W-92+39,14+32); printf("Pause: screen=%d (6)\n",(int)g.screen);
    g.onBack(); printf("Zurück-Taste: screen=%d (3)\n",(int)g.screen);
    return 0;
}
