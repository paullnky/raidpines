// Testlauf des kompletten Spiels mit gescripteten Eingaben + Screenshots (nur Entwicklung)
#include "egl_min.h"
#define private public
#include "game.h"
#undef private
#include <cstdio>
#include <vector>
#include <string>
static int W=1600, H=720;
static void shot(const char*name){
    std::vector<unsigned char> px(W*H*4); glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
    char fn[256]; snprintf(fn,256,"/tmp/g_%s.ppm",name); FILE*f=fopen(fn,"wb"); fprintf(f,"P6\n%d %d\n255\n",W,H);
    for(int y=H-1;y>=0;y--) for(int x=0;x<W;x++) fwrite(&px[(y*W+x)*4],1,3,f); fclose(f); printf("shot %s\n",name);
}
int main(int argc,char**argv){
    EGLDisplay d=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,nullptr,nullptr); EGLint ma,mi; eglInitialize(d,&ma,&mi);
    EGLint ca[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_NONE}; EGLConfig cfg; EGLint n; eglChooseConfig(d,ca,&cfg,1,&n);
    eglBindAPI(EGL_OPENGL_ES_API); EGLint cx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    EGLContext ctx=eglCreateContext(d,n?cfg:nullptr,nullptr,cx); eglMakeCurrent(d,nullptr,nullptr,ctx);
    system("mkdir -p /tmp/raidpines_save; rm -f /tmp/raidpines_save/*");
    // eigener Bildschirm-Framebuffer
    GLuint fb,cb,db; glGenFramebuffers(1,&fb); glBindFramebuffer(GL_FRAMEBUFFER,fb);
    glGenRenderbuffers(1,&cb); glBindRenderbuffer(GL_RENDERBUFFER,cb); glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,W,H); glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,cb);
    glGenRenderbuffers(1,&db); glBindRenderbuffer(GL_RENDERBUFFER,db); glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,W,H); glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,db);
    static Game g; g.screenFbo=fb; g.setScreenSize(W,H); g.init();
    g.set.showPerf=false; g.applySettings();
    auto run=[&](int frames,float dt=1/30.0f){ for(int i=0;i<frames;i++){ g.frame(dt); } glBindFramebuffer(GL_FRAMEBUFFER,fb); };
    std::string only=argc>1?argv[1]:"";
    run(3); shot("menu");
    g.startNewGame();
    // In die Siedlung stellen
    g.pl.pos=vec3(300,g.world.height(300,535),535); g.pl.yaw=-0.6f; g.pl.pitch=-0.05f;
    g.pl.inv.add(I_RIFLE,1,30); g.pl.inv.add(I_AMMO_RIFLE,60); g.pl.inv.add(I_PICK_STONE,1); g.pl.inv.add(I_AXE_IRON,1); g.pl.inv.add(I_HAMMER_WOOD,1); g.pl.inv.add(I_SWORD_IRON,1);
    g.pl.inv.add(I_WOOD,500); g.pl.inv.add(I_STONE,300); g.pl.inv.add(I_METAL,50); g.pl.inv.add(I_FIBER,40); g.pl.inv.add(I_CAN_BEANS,2); g.pl.inv.add(I_BACKPACK,1);
    g.timeOfDay=0.3f;
    g.pl.active=2; run(30); shot("hud_rifle");
    g.pl.active=3; g.primaryAction(); run(6); shot("pick_swing");
    // Inventar
    g.screen=SC_INVENTORY; g.selSlot=7; run(2); shot("inventory");
    // Bauen: Fundamente + Wände
    g.screen=SC_PLAY;
    g.pl.pos=vec3(240,0,470); g.pl.pos.y=g.groundAt(240,470,100); g.pl.yaw=0.0f; g.pl.pitch=-0.5f;
    int hs=-1; for(int i=0;i<36;i++) if(g.pl.inv.slot[i].id==I_HAMMER_WOOD) hs=i; std::swap(g.pl.inv.slot[hs],g.pl.inv.slot[4]); g.pl.active=4;
    for(int k=0;k<3;k++){ g.buildType=BP_FOUNDATION; g.buildMat=k==1?M_STONE:M_WOOD; g.pl.yaw=-0.5f+k*0.5f; run(2); g.pl.useT=0; g.placeGhost(); }
    g.pl.yaw=0; g.pl.pitch=-0.45f; g.buildType=BP_WALL; g.buildMat=M_WOOD; run(2); g.pl.useT=0; g.placeGhost();
    g.buildType=BP_WINDOW; g.buildMat=M_STONE; g.pl.yaw=-0.5f; run(2); g.pl.useT=0; g.placeGhost();
    g.buildType=BP_DOORWAY; g.buildMat=M_METAL; g.pl.yaw=0.5f; run(2); g.pl.useT=0; g.placeGhost();
    printf("parts=%d\n",(int)g.parts.size());
    g.pl.pos=g.pl.pos+vec3(-4,0,7); g.pl.pos.y=g.groundAt(g.pl.pos.x,g.pl.pos.z,g.pl.pos.y+2); g.pl.yaw=0.4f; g.pl.pitch=-0.2f; g.buildType=BP_WALL; run(3); shot("build");
    // Settings + Perf
    g.set.showPerf=true; g.screen=SC_SETTINGS; g.prevScreen=SC_PAUSE; g.settingsTab=0; run(20); shot("settings");
    g.settingsTab=1; run(2); shot("settings_sound");
    g.screen=SC_PLAY; g.set.showPerf=true;
    // Tiere: Wolf vor den Spieler
    g.pl.pos=vec3(250,0,420); g.pl.pos.y=g.groundAt(250,420,100); g.pl.yaw=0; g.pl.pitch=0;
    Animal a; a.type=A_WOLF; a.pos=g.pl.pos+vec3(1.5f,0,-7); a.pos.y=g.world.height(a.pos.x,a.pos.z); a.home=a.pos; a.hp=a.maxHp=100; a.state=AS_CHASE; a.yaw=PI;
    g.animals.push_back(a); Animal b2=a; b2.type=A_BEAR; b2.pos=g.pl.pos+vec3(-5,0,-14); b2.pos.y=g.world.height(b2.pos.x,b2.pos.z); b2.hp=b2.maxHp=260; g.animals.push_back(b2);
    Animal c=a; c.type=A_BOAR; c.pos=g.pl.pos+vec3(5,0,-11); c.pos.y=g.world.height(c.pos.x,c.pos.z); c.state=AS_WANDER; g.animals.push_back(c);
    Animal ch=a; ch.type=A_CHICKEN; ch.pos=g.pl.pos+vec3(2.5f,0,-4); ch.pos.y=g.world.height(ch.pos.x,ch.pos.z); ch.state=AS_IDLE; g.animals.push_back(ch);
    for(int i=0;i<36;i++) if(g.pl.inv.slot[i].id==I_RIFLE) g.pl.active=i;
    if(g.pl.active>5){ std::swap(g.pl.inv.slot[g.pl.active],g.pl.inv.slot[1]); g.pl.active=1; }
    g.spawnTimer=999; run(4); shot("animals");
    float hp0=g.pl.hp; run(60); printf("HP nach Wolfangriff: %.0f -> %.0f\n",hp0,g.pl.hp);
    // Schießen auf Wolf
    for(int k=0;k<10;k++){ if(g.animals.empty()) break; vec3 to=g.animals[0].pos+vec3(0,0.7f,0)-(g.pl.pos+vec3(0,1.62f,0)); g.pl.yaw=std::atan2(to.x,-to.z); g.pl.pitch=std::atan2(to.y,std::sqrt(to.x*to.x+to.z*to.z)); g.pl.fireCd=0; g.doShoot(); run(2); }
    printf("Wolf tot: %d, Munition: %d\n",g.animals.size()?(int)g.animals[0].dead:-1,g.pl.inv.slot[g.pl.active].ammo);
    g.animals.clear(); g.pl.hp=100; g.pl.reloadT=0; g.reload(); run(80); printf("Nach Nachladen: %d im Magazin\n",g.pl.inv.slot[g.pl.active].ammo);
    // Airboat
    g.animals.clear();
    if(!g.boats.empty()){ g.pl.boat=0; g.pl.yaw=g.boats[0].yaw; g.pl.yaw=std::atan2(std::sin(g.boats[0].yaw),-std::cos(g.boats[0].yaw)); g.pl.pitch=-0.15f; g.moveInput=vec2(0,1); run(40); g.moveInput=vec2(0,0); printf("Boot-Geschw.: %.1f hp=%.0f\n",g.boats[0].speed,g.pl.hp); shot("airboat"); g.pl.boat=-1; }
    // Nacht + Lagerfeuer
    g.pl.pos=vec3(230,0,500); g.pl.pos.y=g.groundAt(230,500,100); g.pl.yaw=0; g.pl.pitch=-0.25f;
    Deployable fire; fire.type=D_CAMPFIRE; fire.pos=g.pl.pos+vec3(0,0,-3); fire.pos.y=g.groundAt(fire.pos.x,fire.pos.z,fire.pos.y+1); fire.cont.slots.resize(4); fire.cont.add(I_WOOD,20); fire.cont.add(I_RAW_MEAT,3); fire.on=true; g.deploys.push_back(fire);
    g.timeOfDay=0.9f; g.set.showPerf=false; printf("vor Nacht: hp=%.0f alive=%d y=%.1f ground=%.1f water=%.1f\n",g.pl.hp,g.pl.alive,g.pl.pos.y,g.groundAt(g.pl.pos.x,g.pl.pos.z,g.pl.pos.y),g.world.waterLevel(g.pl.pos.x,g.pl.pos.z)); for(int i=0;i<40;i++){ run(1); if(i%10==0) printf("  hp=%.1f vy=%.1f y=%.2f\n",g.pl.hp,g.pl.vel.y,g.pl.pos.y);} shot("night");
    // Container
    g.openDeploy=(int)g.deploys.size()-1; g.screen=SC_CONTAINER; run(2); shot("container");
    g.screen=SC_MAP; run(2); shot("map");
    g.screen=SC_MANUAL; g.prevScreen=SC_PAUSE; g.manualPage=6; run(2); shot("manual");
    g.timeOfDay=0.4f; g.screen=SC_DEAD; g.pl.alive=false; run(2); shot("dead");
    g.save(); printf("save ok, load=%d\n",(int)g.load());
    return 0;
}
