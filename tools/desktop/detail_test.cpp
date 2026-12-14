#include "egl_min.h"
#define private public
#include "game.h"
#undef private
#include <cstdio>
static int W=1600,H=720;
static void shot(const char*name){ std::vector<unsigned char> px(W*H*4); glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
    char fn[256]; snprintf(fn,256,"/tmp/d_%s.ppm",name); FILE*f=fopen(fn,"wb"); fprintf(f,"P6\n%d %d\n255\n",W,H); for(int y=H-1;y>=0;y--) for(int x=0;x<W;x++) fwrite(&px[(y*W+x)*4],1,3,f); fclose(f); }
int main(){
    EGLDisplay d=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,nullptr,nullptr); EGLint ma,mi; eglInitialize(d,&ma,&mi);
    EGLint ca[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_NONE}; EGLConfig cfg; EGLint n; eglChooseConfig(d,ca,&cfg,1,&n);
    eglBindAPI(EGL_OPENGL_ES_API); EGLint cx[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE}; EGLContext ctx=eglCreateContext(d,n?cfg:nullptr,nullptr,cx); eglMakeCurrent(d,nullptr,nullptr,ctx);
    GLuint fb,cb,db; glGenFramebuffers(1,&fb); glBindFramebuffer(GL_FRAMEBUFFER,fb);
    glGenRenderbuffers(1,&cb); glBindRenderbuffer(GL_RENDERBUFFER,cb); glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,W,H); glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,cb);
    glGenRenderbuffers(1,&db); glBindRenderbuffer(GL_RENDERBUFFER,db); glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,W,H); glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,db);
    static Game g; g.screenFbo=fb; g.setScreenSize(W,H); g.init(); g.startNewGame(); g.spawnTimer=1e9f; g.set.showFps=false;
    auto run=[&](int k){ for(int i=0;i<k;i++) g.frame(1/30.0f); glBindFramebuffer(GL_FRAMEBUFFER,fb); };
    // 1) Abbau-Geschwindigkeit: Schläge bis ein Baum fällt
    int tree=-1; for(size_t i=0;i<g.world.props.size();i++) if(g.world.props[i].type==P_PINE){ tree=(int)i; break; }
    const char* names[]={"Hand(Stein)","Holzspitzhacke","Steinspitzhacke","Eisenspitzhacke","Holzaxt","Steinaxt","Eisenaxt"};
    int tools[]={I_ROCK,I_PICK_WOOD,I_PICK_STONE,I_PICK_IRON,I_AXE_WOOD,I_AXE_STONE,I_AXE_IRON};
    for(int t=0;t<7;t++){ Prop&p=g.world.props[tree]; p.alive=true; p.hp=p.maxHp; int hits=0; int wood0=g.pl.inv.count(I_WOOD);
        while(p.alive&&hits<200){ g.gather(tree,itemDef(tools[t]),vec3(p.x,p.y+1,p.z)); hits++; }
        printf("%-16s Schläge bis Baum fällt: %2d  Holz: %d\n",names[t],hits,g.pl.inv.count(I_WOOD)-wood0); g.pl.inv.remove(I_WOOD,g.pl.inv.count(I_WOOD)); }
    int node=-1; for(size_t i=0;i<g.world.props.size();i++) if(g.world.props[i].type==P_NODE_IRON){ node=(int)i; break; }
    for(int t=0;t<7;t++){ Prop&p=g.world.props[node]; p.alive=true; p.hp=p.maxHp; int hits=0; int o0=g.pl.inv.count(I_METAL_ORE);
        while(p.alive&&hits<200){ g.gather(node,itemDef(tools[t]),vec3(p.x,p.y+1,p.z)); hits++; }
        printf("%-16s Schläge bis Eisen-Node leer: %2d  Erz: %d\n",names[t],hits,g.pl.inv.count(I_METAL_ORE)-o0); }
    g.notices.clear(); g.pl.inv.clearAll();
    // 2) Bauen: Fundament, 3 Wände, Türrahmen, Decke, Treppe, Tür
    g.pl.inv.add(I_HAMMER_STONE,1); g.pl.inv.add(I_WOOD,2000); g.pl.inv.add(I_STONE,2000); g.pl.inv.add(I_METAL,500); g.pl.inv.add(I_DOOR,1);
    vec3 base(150,0,470); base.y=g.groundAt(base.x,base.z,200); g.pl.pos=base; g.pl.active=0;
    auto place=[&](int type,int mat,float yaw,float pitch,vec3 from){ g.pl.pos=from; g.pl.pos.y=g.groundAt(from.x,from.z,from.y+3); g.pl.yaw=yaw; g.pl.pitch=pitch; g.buildType=type; g.buildMat=mat; g.screen=SC_PLAY; run(1); g.pl.useT=0; bool v=g.ghostValid; g.placeGhost(); return v; };
    int ok=0;
    ok+=place(BP_FOUNDATION,M_STONE,0,-0.6f,base);
    vec3 fp=g.parts.back().pos; printf("Fundament bei %.1f %.1f %.1f\n",fp.x,fp.y,fp.z);
    vec3 inside=fp; 
    ok+=place(BP_WALL,M_WOOD,0,-0.5f,inside+vec3(0,0,0.5f));
    ok+=place(BP_WINDOW,M_STONE,-PI*0.5f,-0.5f,inside+vec3(0.5f,0,0));
    ok+=place(BP_WALL,M_METAL,PI*0.5f,-0.5f,inside+vec3(-0.5f,0,0));
    ok+=place(BP_DOORWAY,M_WOOD,PI,-0.5f,inside+vec3(0,0,-0.5f));
    ok+=place(BP_FLOOR,M_WOOD,0,0.75f,inside);
    printf("Teile gesetzt: %d von 6, Anzahl Teile: %d\n",ok,(int)g.parts.size());
    // Tür
    for(int i=0;i<36;i++) if(g.pl.inv.slot[i].id==I_DOOR){ std::swap(g.pl.inv.slot[i],g.pl.inv.slot[1]); }
    g.pl.active=1; g.pl.pos=fp+vec3(0,0,4); g.pl.pos.y=g.groundAt(g.pl.pos.x,g.pl.pos.z,fp.y+2); g.pl.yaw=PI*0; g.pl.yaw=0; g.pl.pitch=-0.1f; run(1);
    printf("Tür-Vorschau gültig: %d\n",(int)g.ghostValid); g.pl.useT=0; g.placeGhost(); printf("Teile: %d (Tür=%d)\n",(int)g.parts.size(),g.parts.back().type==BP_DOOR);
    g.pl.active=0; g.pl.pos=fp+vec3(5,0,7); g.pl.pos.y=g.groundAt(g.pl.pos.x,g.pl.pos.z,fp.y+4); g.pl.yaw=-0.6f; g.pl.pitch=-0.15f; g.buildType=BP_STAIRS; run(2); shot("house");
    // 3) Tod -> Beutel
    g.pl.inv.add(I_APPLE,5); vec3 dp=g.pl.pos; g.damagePlayer(1000,false); run(1);
    int bags=0; for(auto&dd:g.deploys) if(dd.type==D_LOOTBAG) bags++; printf("Tot: %d, Beutel: %d, Lebensdauer: %.0f s\n",!g.pl.alive,bags,g.deploys.back().life);
    for(int i=0;i<10;i++) g.updateDeployables(200); bags=0; for(auto&dd:g.deploys) if(dd.type==D_LOOTBAG) bags++; printf("Nach 33 min Beutel: %d\n",bags);
    g.respawn(false); (void)dp;
    // 4) Waffen/Werkzeuge in der Hand
    g.pl.inv.clearAll(); g.pl.inv.add(I_SWORD_IRON,1); g.pl.inv.add(I_AXE_STONE,1); g.pl.inv.add(I_PISTOL,1,12); g.pl.inv.add(I_PICK_IRON,1);
    g.pl.pos=vec3(300,0,560); g.pl.pos.y=g.groundAt(300,560,100); g.pl.yaw=0.3f; g.pl.pitch=0; g.timeOfDay=0.35f; g.notices.clear();
    for(int k=0;k<4;k++){ g.pl.active=k; run(2); char nm[32]; snprintf(nm,32,"held%d",k); shot(nm); }
    g.pl.active=0; g.primaryAction(); run(5); shot("swing");
    // 5) Airboat
    if(!g.boats.empty()){ Boat&b=g.boats[1]; g.pl.boat=1; g.pl.yaw=std::atan2(std::sin(b.yaw),-std::cos(b.yaw)); g.pl.pitch=-0.12f; g.moveInput=vec2(0.2f,1); run(90); g.moveInput=vec2(0,0);
        printf("Airboat Tempo %.1f m/s\n",b.speed); shot("boat_drive");
        g.pl.boat=-1; g.pl.pos=b.pos+vec3(6,0,6); g.pl.pos.y=std::max(g.world.waterLevel(g.pl.pos.x,g.pl.pos.z),g.world.height(g.pl.pos.x,g.pl.pos.z))+1; vec3 to=b.pos-g.pl.pos; g.pl.yaw=std::atan2(to.x,-to.z); g.pl.pitch=-0.25f; run(2); shot("boat_view"); }
    return 0;
}
