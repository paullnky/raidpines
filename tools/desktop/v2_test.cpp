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
    run(g,3); shot("menu");
    g.newGameMulti=false; g.screen=SC_NEWGAME; g.seedInput="Raidpines"; run(g,2); shot("newgame");
    // Welt erzeugen
    double t0=nowSeconds(); g.beginWorld(12345,1536,false); run(g,1); shot("loading"); run(g,4); printf("Welt geladen in %.1f s, Bildschirm=%d\n",nowSeconds()-t0,(int)g.screen);
    g.spawnTimer=1e9f;
    // Ort finden: erste Siedlung
    TownSite ts=g.world.towns[0]; printf("Siedlung bei %.0f %.0f\n",ts.x,ts.z);
    g.pl.pos=vec3(ts.x+ (ts.alongX?-30:8),0,ts.z+(ts.alongX?8:-30)); g.pl.pos.y=g.groundAt(g.pl.pos.x,g.pl.pos.z,200); g.pl.yaw=ts.alongX?PI*0.5f:PI; g.pl.pitch=-0.05f; g.timeOfDay=0.33f;
    g.pl.inv.clearAll(); g.pl.inv.add(I_AXE_IRON,1); g.pl.inv.add(I_SNIPER,1,5); g.pl.inv.add(I_AMMO_SNIPER,20); g.pl.inv.add(I_HAMMER_STONE,1); g.pl.inv.add(I_C4,2); g.pl.inv.add(I_DOOR,1);
    g.pl.inv.add(I_WOOD,3000); g.pl.inv.add(I_STONE,2000); g.pl.inv.add(I_METAL,500); g.pl.inv.add(I_ARMOR_IRON,1);
    g.pl.active=0; g.notices.clear(); run(g,40); shot("town");
    // Fluss mit Holzbrücke
    if(!g.world.footBridges.empty()){ FootBridge fbg=g.world.footBridges[0]; vec3 m=(fbg.a+fbg.b)*0.5f; bool ax=std::fabs(fbg.a.x-fbg.b.x)>std::fabs(fbg.a.z-fbg.b.z);
        vec3 p=m+(ax?vec3(0,0,-14):vec3(-14,0,0)); g.pl.pos=p; g.pl.pos.y=std::max(g.groundAt(p.x,p.z,200),g.world.waterLevel(p.x,p.z)-1.0f); vec3 to=m-p; g.pl.yaw=std::atan2(to.x,-to.z); g.pl.pitch=-0.12f; run(g,30); shot("bridge"); }
    // Wald
    for(auto&pr:g.world.props) if(pr.type==P_PINE&&g.world.forestMask(pr.x,pr.z)>0.8f){ g.pl.pos=vec3(pr.x+3,0,pr.z+3); g.pl.pos.y=g.groundAt(g.pl.pos.x,g.pl.pos.z,200); break; }
    g.pl.yaw=0.8f; g.pl.pitch=0.05f; run(g,30); shot("forest");
    // See/Wasser nah
    if(!g.world.lakes.empty()){ Lake l=g.world.lakes[0]; vec3 p(l.x+l.r*1.25f,0,l.z); g.pl.pos=p; g.pl.pos.y=g.groundAt(p.x,p.z,200); g.pl.yaw=-PI*0.5f; g.pl.pitch=-0.25f; run(g,20); shot("lake"); }
    // Tiere
    { g.animals.clear(); vec3 b=g.pl.pos; int types[4]={A_WOLF,A_BEAR,A_BOAR,A_CHICKEN}; float off[4][2]={{-2,-7},{-6,-13},{3,-10},{1.5f,-4}};
      g.pl.pos=vec3(b.x+20,0,b.z+20); g.pl.pos.y=g.groundAt(g.pl.pos.x,g.pl.pos.z,200); g.pl.yaw=0; g.pl.pitch=-0.05f;
      for(int k=0;k<4;k++){ Animal a; a.type=types[k]; a.pos=g.pl.pos+vec3(off[k][0],0,off[k][1]); a.pos.y=g.world.height(a.pos.x,a.pos.z); a.home=a.pos; a.hp=a.maxHp=100; a.state=AS_IDLE; a.stateT=99; a.yaw=PI*0.8f; a.netId=(uint16_t)(k+1); g.animals.push_back(a); }
      run(g,3); shot("animals"); g.animals.clear(); }
    // Abbau per Halten (ohne Knopf): Baum vor den Spieler stellen
    { int ti=-1; float bd=1e9f; for(size_t i=0;i<g.world.props.size();i++){ const Prop&p=g.world.props[i]; if(p.type!=P_PINE||!p.alive) continue; float dd=dist2D(p.x,p.z,g.pl.pos.x,g.pl.pos.z); if(dd<bd){bd=dd;ti=(int)i;} }
      Prop&p=g.world.props[ti]; g.pl.pos=vec3(p.x,0,p.z+1.5f); g.pl.pos.y=g.groundAt(g.pl.pos.x,g.pl.pos.z,200); g.pl.yaw=0; g.pl.pitch=-0.25f; g.pl.active=0;
      int w0=g.pl.inv.count(I_WOOD); float s=g.ui.scale;
      g.touchDown(7,(g.ui.W*0.7f)*s,(g.ui.H*0.4f)*s); for(int i=0;i<200&&p.alive;i++){ run(g,1); if(i==8) shot("axe_swing"); } g.touchUp(7,(g.ui.W*0.7f)*s,(g.ui.H*0.4f)*s); run(g,1);
      printf("Halten-zum-Abbauen: Baum gefällt=%d, Holz +%d\n",!p.alive,g.pl.inv.count(I_WOOD)-w0); }
    // Bauen am Hang: Fundamente in Reihe, gleiche Höhe
    { float bx=0,bz=0; Rng tr(5);
      for(int t=0;t<20000&&bx==0;t++){ float x=tr.range(150,1380), z=tr.range(150,1380); vec3 nn=g.world.normal(x,z); float h=g.world.height(x,z);
        if(nn.y>0.97f||nn.y<0.9f||h<5||h>40||g.world.waterLevel(x,z)>0.5f||g.world.distToRoad(x,z)<25) continue;
        bool clear=true; std::vector<int> ids; g.world.propsNear(x+3,z,12,ids); for(int id:ids){ const Prop&pp=g.world.props[id]; if(pp.alive&&pp.type!=P_BUSH&&pp.type!=P_PLANT_FIBER) clear=false; }
        for(auto&bd:g.world.buildings) if(dist2D(bd.x,bd.z,x,z)<30) clear=false;
        if(clear){ bx=x; bz=z; } }
      printf("Bauplatz %.0f %.0f Hangneigung n.y=%.3f\n",bx,bz,g.world.normal(bx,bz).y);
      g.pl.pos=vec3(bx,0,bz); g.pl.pos.y=g.groundAt(bx,bz,200); for(int i=0;i<36;i++) if(g.pl.inv.slot[i].id==I_HAMMER_STONE){ std::swap(g.pl.inv.slot[i],g.pl.inv.slot[3]); }
      g.pl.active=3;
      std::vector<float> ys;
      for(int k=0;k<3;k++){ g.buildType=BP_FOUNDATION; g.buildMat=M_STONE; g.pl.pos=vec3(bx+k*3.0f,0,bz+5); g.pl.pos.y=g.groundAt(g.pl.pos.x,g.pl.pos.z,200)+0.01f; g.pl.yaw=0; g.pl.pitch=-0.65f; g.screen=SC_PLAY; run(g,1); g.pl.useT=0; bool v=g.ghostValid; { int gx=(int)std::floor(g.ghost.pos.x/3), gz=(int)std::floor(g.ghost.pos.z/3); float C=3; float hc[4]={g.world.height(gx*C,gz*C),g.world.height(gx*C+C,gz*C),g.world.height(gx*C,gz*C+C),g.world.height(gx*C+C,gz*C+C)};
          printf("  ghost.type=%d pos=%.1f %.1f %.1f hc=%.1f %.1f %.1f %.1f water=%.1f\n",(int)g.ghost.type,g.ghost.pos.x,g.ghost.pos.y,g.ghost.pos.z,hc[0],hc[1],hc[2],hc[3],g.world.waterLevel(g.ghost.pos.x,g.ghost.pos.z));
          std::vector<int> ids; g.world.propsNear(g.ghost.pos.x,g.ghost.pos.z,3,ids); for(int id:ids){ const Prop&pp=g.world.props[id]; if(pp.alive&&std::fabs(pp.x-g.ghost.pos.x)<1.9f&&std::fabs(pp.z-g.ghost.pos.z)<1.9f) printf("   prop typ %d im Weg\n",pp.type);} }
        g.placeGhost(); if(!g.parts.empty()) ys.push_back(g.parts.back().pos.y); printf("Fundament %d gültig=%d y=%.2f\n",k,v,g.parts.empty()?-1:g.parts.back().pos.y); }
      // Treppe auf erstes Fundament
      vec3 f0=g.parts[0].pos; g.buildType=BP_STAIRS; g.buildMat=M_WOOD; g.pl.pos=f0+vec3(0,0.05f,2.6f); g.pl.yaw=0; g.pl.pitch=-0.8f; run(g,1); g.pl.useT=0; g.placeGhost();
      printf("Teile: %d (letztes Typ %d)\n",(int)g.parts.size(),(int)g.parts.back().type);
      // Wände + Türrahmen
      vec3 f1=g.parts[1].pos; g.buildType=BP_DOORWAY; g.buildMat=M_WOOD; g.pl.pos=f1+vec3(0,0.05f,0.5f); g.pl.yaw=0; g.pl.pitch=-0.75f; run(g,1); g.pl.useT=0; g.placeGhost();
      g.buildType=BP_WINDOW; g.buildMat=M_STONE; g.pl.yaw=PI*0.5f; run(g,1); g.pl.useT=0; g.placeGhost();
      g.buildType=BP_WALL; g.buildMat=M_METAL; g.pl.yaw=-PI*0.5f; g.pl.pos=g.parts[2].pos+vec3(0,0.05f,0); run(g,1); g.pl.useT=0; g.placeGhost();
      // Tür mit Code
      int dw=-1; for(size_t i=0;i<g.parts.size();i++){ printf("   Teil %zu Typ %d bei %.1f %.1f %.1f\n",i,(int)g.parts[i].type,g.parts[i].pos.x,g.parts[i].pos.y,g.parts[i].pos.z); if(g.parts[i].type==BP_DOORWAY) dw=(int)i; }
      for(int i=0;i<36;i++) if(g.pl.inv.slot[i].id==I_DOOR){ std::swap(g.pl.inv.slot[i],g.pl.inv.slot[4]); } g.pl.active=4;
      if(dw>=0){ vec3 dp=g.parts[dw].pos; g.pl.pos=dp+vec3(0,0,-4.0f); g.pl.pos.y=g.groundAt(g.pl.pos.x,g.pl.pos.z,dp.y+2); vec3 to=dp+vec3(0,1.2f,0)-(g.pl.pos+vec3(0,1.62f,0)); g.pl.yaw=std::atan2(to.x,-to.z); g.pl.pitch=std::atan2(to.y,std::sqrt(to.x*to.x+to.z*to.z));
        run(g,1); { vec3 eye=g.pl.pos+vec3(0,1.62f,0); printf("   aktiv=%s eye=%.1f %.1f %.1f doorway=%.1f %.1f %.1f yaw=%.2f pitch=%.2f screen=%d\n",itemDef(g.pl.inv.slot[g.pl.active].id).name,eye.x,eye.y,eye.z,dp.x,dp.y,dp.z,g.pl.yaw,g.pl.pitch,(int)g.screen); }
        printf("   Tür-Ziel=%d gültig=%d\n",g.ghostDoorTarget,(int)g.ghostValid); g.pl.useT=0; g.placeGhost(); printf("Tür gesetzt, Bildschirm=%d (14=Tastenfeld)\n",(int)g.screen); g.keypadText="4711"; run(g,1); shot("keypad");
        // OK drücken
        Part&dpart=g.parts.back(); dpart.code=4711; dpart.auth={g.set.playerName}; g.screen=SC_PLAY; printf("Türcode=%d Zugelassen=%zu\n",dpart.code,dpart.auth.size()); }
      // Treppe hochlaufen
      int st=-1; for(size_t i=0;i<g.parts.size();i++) if(g.parts[i].type==BP_STAIRS) st=(int)i;
      if(st>=0){ Part sp=g.parts[st]; vec3 dir=mat4::rotY(sp.rot*PI*0.5f).transformDir(vec3(0,0,1)); vec3 start=sp.pos-dir*1.0f+vec3(dir.z,0,-dir.x)*0.0f; start=sp.pos-dir*1.45f; start.y=sp.pos.y;
        g.pl.pos=start; g.pl.vel=vec3(0,0,0); g.pl.yaw=std::atan2(dir.x,-dir.z); g.pl.pitch=0; g.pl.onGround=true; float y0=g.pl.pos.y;
        g.moveInput=vec2(0,0.8f); for(int i=0;i<60;i++){ g.update(1/30.0f); if(i%10==0) printf("   t=%d pos=%.2f %.2f %.2f onGround=%d\n",i,g.pl.pos.x,g.pl.pos.y,g.pl.pos.z,g.pl.onGround); } g.moveInput=vec2(0,0);
        printf("Treppe: Start-Höhe %.2f -> End-Höhe %.2f (Treppenbasis %.2f, oben %.2f)\n",y0,g.pl.pos.y,sp.pos.y,sp.pos.y+3); }
      g.pl.active=3; run(g,1); }
    // ---------------- Bildschirme
    g.pl.inv.add(I_ARMOR_IRON,1); g.screen=SC_INVENTORY; g.selSlot=-1; run(g,2); shot("inventory");
    g.screen=SC_SETTINGS; g.prevScreen=SC_PAUSE; g.settingsTab=0; run(g,2); shot("settings");
    g.openKeyboard(2,"wald42",20,false,SC_NEWGAME); run(g,2); shot("keyboard"); g.screen=SC_PLAY;
    // Zielfernrohr
    for(int i=0;i<36;i++) if(g.pl.inv.slot[i].id==I_SNIPER){ std::swap(g.pl.inv.slot[i],g.pl.inv.slot[1]); } g.pl.active=1;
    g.pl.pos=vec3(ts.x,0,ts.z); g.pl.pos.y=g.groundAt(ts.x,ts.z,200); g.pl.yaw=0.3f; g.pl.pitch=-0.02f; run(g,3); shot("sniper"); g.pl.aiming=true; run(g,3); shot("scope"); g.pl.aiming=false;
    // ---------------- Mehrspieler: Host = g, Client = c (gleicher Prozess, 127.0.0.1)
    printf("--- Mehrspieler-Test ---\n");
    bool hs=g.net.startHost(g.set.playerName,g.worldSeed,g.worldSize); printf("Host gestartet: %d (%s)\n",hs,Net::localIp().c_str());
    static Game c; c.screenFbo=fb; c.setScreenSize(W,H); c.init(); c.set.showFps=false; c.set.playerName="Testspieler2"; c.set.applyPreset(1); c.applySettings();
    // Spielsuche per Broadcast (Loopback)
    c.net.startDiscovery(); c.screen=SC_LOBBY; for(int i=0;i<40;i++){ run(g,1); run(c,1); if(!c.net.found.empty()) break; usleep(30000); }
    printf("Gefundene Spiele: %zu %s\n",c.net.found.size(),c.net.found.empty()?"":(c.net.found[0].name+" @ "+c.net.found[0].ip).c_str());
    shot("lobby");
    c.joining=true; c.helloSent=false; c.net.stopDiscovery(); c.net.connectTo("127.0.0.1");
    for(int i=0;i<200&&!c.inGame;i++){ run(g,1); run(c,1); usleep(5000); }
    printf("Client im Spiel: %d, Bildschirm=%d, Mitspieler beim Host=%zu, beim Client=%zu\n",c.inGame,(int)c.screen,g.remotes.size(),c.remotes.size());
    // Client neben den Host stellen
    c.pl.pos=g.pl.pos+vec3(4,0,-6); c.pl.pos.y=c.groundAt(c.pl.pos.x,c.pl.pos.z,200); vec3 to=g.pl.pos-c.pl.pos; c.pl.yaw=std::atan2(to.x,-to.z); c.pl.pitch=0.0f;
    g.pl.active=0; for(int i=0;i<30;i++){ run(g,1); run(c,1); usleep(3000); }
    printf("Host sieht Client bei %.1f %.1f, Client sieht Host bei %.1f %.1f\n",g.remotes.empty()?0:g.remotes[0].pos.x,g.remotes.empty()?0:g.remotes[0].pos.z,c.remotes.empty()?0:c.remotes[0].pos.x,c.remotes.empty()?0:c.remotes[0].pos.z);
    run(c,1); shot("client_view");
    // PvP: Client schießt mit Pistole auf Host
    c.pl.inv.clearAll(); c.pl.inv.add(I_PISTOL,1,12); c.pl.active=0; to=g.pl.pos+vec3(0,1.0f,0)-(c.pl.pos+vec3(0,1.62f,0)); c.pl.yaw=std::atan2(to.x,-to.z); c.pl.pitch=std::atan2(to.y,std::sqrt(to.x*to.x+to.z*to.z));
    float hp0=g.pl.hp; for(int k=0;k<3;k++){ c.pl.fireCd=0; c.doShoot(); for(int i=0;i<4;i++){ run(c,1); run(g,1); usleep(3000);} }
    printf("PvP: Host-HP %.0f -> %.0f (Rüstung: %s)\n",hp0,g.pl.hp,g.pl.inv.armor.empty()?"keine":itemDef(g.pl.inv.armor.id).name);
    // Host legt Gegenstand ab, Client hebt auf
    ItemStack st; st.id=I_MEDKIT; st.count=2; g.dropStack(st,c.pl.pos+vec3(0,0,-1.5f)); for(int i=0;i<10;i++){ run(g,1); run(c,1); usleep(3000); }
    printf("Client sieht %zu Bodengegenstände\n",c.ground.size());
    int gi=-1; for(size_t i=0;i<c.ground.size();i++) if(c.ground[i].st.id==I_MEDKIT) gi=(int)i;
    if(gi>=0){ c.promptKind=1; c.promptIndex=gi; c.interact(); for(int i=0;i<10;i++){ run(g,1); run(c,1); usleep(3000); } }
    printf("Client hat Medkits: %d, Host-Boden: %zu\n",c.pl.inv.count(I_MEDKIT),g.ground.size());
    // Bauteil vom Client -> Host
    size_t np=g.parts.size(); Part pp; pp.type=BP_FOUNDATION; pp.mat=M_WOOD; pp.pos=c.pl.pos+vec3(6,0,0); pp.owner=c.set.playerName; c.netPart(pp,true); for(int i=0;i<10;i++){ run(g,1); run(c,1); usleep(3000); }
    printf("Teile Host: %zu -> %zu, Client: %zu\n",np,g.parts.size(),c.parts.size());
    // C4 vom Client auf ein Host-Teil
    uint32_t pid=g.parts.back().id; NetWriter w; w.v(g.parts.back().pos); w.v(pid); c.net.send(0,30,w);
    for(int i=0;i<340;i++){ run(g,1); run(c,1); }
    printf("Nach C4: Teil beim Host vorhanden=%d, beim Client=%d\n",g.partById(pid)>=0,c.partById(pid)>=0);
    c.leaveGame(); for(int i=0;i<5;i++){ run(g,1); usleep(3000); } printf("Nach Verlassen: Mitspieler beim Host=%zu\n",g.remotes.size());
    g.net.close();
    return 0;
}
