// Raidpines - Spielkern: Initialisierung, Spieler, Kampf, Abbau, Darstellung
#include "game.h"
#include <cstdio>
#include <cstdarg>

void setPointLights(const std::vector<vec4>&p,const std::vector<vec3>&c);

// ------------------------------------------------------------------ Einstellungen
void Settings::applyPreset(int p){
    preset=p;
    switch(p){
        case 0: renderScale=65; viewDist=220; grass=1; detail=1; water=0; clouds=0; lodScale=0.75f; shadows=0; break;
        case 1: renderScale=85; viewDist=320; grass=2; detail=2; water=1; clouds=1; lodScale=1.0f; shadows=1; break;
        case 2: renderScale=100; viewDist=450; grass=2; detail=2; water=1; clouds=1; lodScale=1.2f; shadows=2; break;
        case 3: renderScale=100; viewDist=600; grass=3; detail=2; water=1; clouds=2; lodScale=1.5f; shadows=2; break;
    }
}

void Game::applySettings(){
    scene.set.viewDist=set.viewDist; scene.set.lodScale=set.lodScale; scene.set.grass=set.grass;
    scene.set.propDist=std::min(set.viewDist,110.0f+60.0f*set.lodScale);
    r.detailLevel=set.detail; r.waterQuality=set.water; r.cloudQuality=set.clouds;
    r.shadowQuality=set.shadows; r.shadowRange= set.shadows>=2?80.0f:55.0f;
    if(glReady||r.detailTex) r.ensureShadowMap(set.shadows==0?0:(set.shadows==1?1024:2048));
    perf.targetMs= set.fpsLimit==0?33.3f : 16.7f;
    g_audio.master=set.vol[0]/100.0f; for(int i=0;i<CAT_COUNT;i++) g_audio.cat[i]=set.vol[i+1]/100.0f;
}

void Game::saveSettings(){
    FILE*f=fopen((savePath()+"/settings.txt").c_str(),"w"); if(!f) return;
    fprintf(f,"preset=%d\nrenderScale=%g\nviewDist=%g\ngrass=%d\ndetail=%d\nwater=%d\nclouds=%d\nlodScale=%g\nfpsLimit=%d\nfov=%g\nsens=%g\nuiScale=%g\ninvertY=%d\nshowFps=%d\nshowPerf=%d\n",
        set.preset,set.renderScale,set.viewDist,set.grass,set.detail,set.water,set.clouds,set.lodScale,set.fpsLimit,set.fov,set.sens,set.uiScale,(int)set.invertY,(int)set.showFps,(int)set.showPerf);
    for(int i=0;i<7;i++) fprintf(f,"vol%d=%g\n",i,set.vol[i]);
    fprintf(f,"shadows=%d\nname=%s\n",set.shadows,set.playerName.c_str());
    fclose(f);
}
void Game::loadSettings(){
    set.applyPreset(1);
    FILE*f=fopen((savePath()+"/settings.txt").c_str(),"r"); if(!f) return;
    char line[256];
    while(fgets(line,sizeof(line),f)){
        std::string ln(line); while(!ln.empty()&&(ln.back()=='\n'||ln.back()=='\r')) ln.pop_back();
        size_t eq=ln.find('='); if(eq==std::string::npos) continue;
        std::string s=ln.substr(0,eq), val=ln.substr(eq+1); float v=(float)atof(val.c_str());
        if(s=="name"){ if(!val.empty()) set.playerName=val; continue; }
        if(s=="shadows"){ set.shadows=(int)v; continue; }
        if(s=="preset") set.preset=(int)v; else if(s=="renderScale") set.renderScale=v; else if(s=="viewDist") set.viewDist=v;
        else if(s=="grass") set.grass=(int)v; else if(s=="detail") set.detail=(int)v; else if(s=="water") set.water=(int)v; else if(s=="clouds") set.clouds=(int)v;
        else if(s=="lodScale") set.lodScale=v; else if(s=="fpsLimit") set.fpsLimit=(int)v; else if(s=="fov") set.fov=v; else if(s=="sens") set.sens=v;
        else if(s=="uiScale") set.uiScale=v; else if(s=="invertY") set.invertY=v>0.5f; else if(s=="showFps") set.showFps=v>0.5f; else if(s=="showPerf") set.showPerf=v>0.5f;
        else if(s.size()==4&&s.compare(0,3,"vol")==0){ int i=s[3]-'0'; if(i>=0&&i<7) set.vol[i]=v; }
    }
    fclose(f);
}

// ------------------------------------------------------------------ Start
bool Game::init(){
    double t0=nowSeconds(); ghost.type=255;
    if(!r.init()) logMsg("Warnung: Shaderfehler");
    ui.init(); models.build();
    // Hintergrundwelt fürs Hauptmenü (klein, schnell)
    if(world.hm.empty()){ world.generate(20251224u,1024); worldSeed=20251224u; worldSize=1024; }
    world.buildMeshes(); worldReady=true;
    scene.world=&world; scene.models=&models; scene.r=&r;
    perf.init();
    if(!g_audio.ready) g_audio.init();
    loadSettings(); applySettings();
    buildIcons(); buildMapTexture(); uploadWaterDepth();
    r.ensureShadowMap(set.shadows==0?0:(set.shadows==1?1024:2048));
    if(set.playerName=="Überlebender"){ char nb[32]; snprintf(nb,32,"Spieler%03d",(int)(nowSeconds()*1000)%1000); set.playerName=nb; }
    FILE*f=fopen((savePath()+"/save.dat").c_str(),"rb"); hasSave=f!=nullptr; if(f) fclose(f);
    glReady=true;
    logMsg("Raidpines %s bereit (%.0f ms)",RAIDPINES_VERSION,(nowSeconds()-t0)*1000);
    return true;
}
void Game::onContextLost(){ glReady=false; }
void Game::onContextRestored(){
    // alle GL-Objekte neu anlegen (Welt-Daten bleiben erhalten)
    r=Renderer(); r.init(); ui=UI(); ui.init(); models=Models(); models.build();
    for(auto&c:world.chunks){ for(auto&m:c.terrain) m=Mesh(); c.water=Mesh(); c.statics=Mesh(); c.lod=-1; }
    world.ocean=Mesh(); world.buildMeshes(); glReady=true; applySettings(); buildIcons(); buildMapTexture(); uploadWaterDepth(); perf.init();
}

void Game::buildIcons(){
    // Symbolatlas 1024x512: links Gegenstände (8x8 Felder à 64 px), rechts die Karte
    GLuint tex; glGenTextures(1,&tex); glBindTexture(GL_TEXTURE_2D,tex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,1024,512,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    GLuint fb, depth; glGenFramebuffers(1,&fb); glBindFramebuffer(GL_FRAMEBUFFER,fb);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
    glGenRenderbuffers(1,&depth); glBindRenderbuffer(GL_RENDERBUFFER,depth); glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT16,1024,512);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
    glViewport(0,0,1024,512); glClearColor(0,0,0,0); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glEnable(GL_SCISSOR_TEST);
    LightEnv saved=r.env; int savedDetail=r.detailLevel;
    r.env.sunDir=normalize(vec3(0.3f,0.8f,0.6f)); r.env.sunCol=vec3(0.75f,0.72f,0.66f); r.env.skyAmb=vec3(0.55f,0.55f,0.58f); r.env.groundAmb=vec3(0.35f,0.33f,0.3f); r.env.fogDensity=0; r.detailLevel=0;
    setPointLights({},{});
    for(int i=1;i<ITEM_COUNT;i++){
        const Mesh&m=models.item[i]; if(!m.valid()) continue;
        int col=i%8, row=i/8;
        glViewport(col*64,row*64,64,64); glScissor(col*64,row*64,64,64); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        const ItemDef&d=itemDef(i);
        mat4 R;
        if(d.cat==C_GUN) R=mat4::rotX(0.25f)*mat4::rotY(-PI*0.5f+0.25f);
        else if(d.cat==C_TOOL||d.cat==C_MELEE||d.cat==C_BUILD) R=mat4::rotZ(-0.75f)*mat4::rotY(0.4f)*mat4::rotX(0.2f);
        else R=mat4::rotX(0.55f)*mat4::rotY(0.6f);
        vec3 mn(1e9f),mx(-1e9f);
        for(int k=0;k<8;k++){ vec3 p((k&1)?m.bmax.x:m.bmin.x,(k&2)?m.bmax.y:m.bmin.y,(k&4)?m.bmax.z:m.bmin.z); p=R.transformPoint(p);
            mn.x=std::min(mn.x,p.x);mn.y=std::min(mn.y,p.y);mn.z=std::min(mn.z,p.z);mx.x=std::max(mx.x,p.x);mx.y=std::max(mx.y,p.y);mx.z=std::max(mx.z,p.z); }
        vec3 c=(mn+mx)*0.5f; float h=std::max(mx.x-mn.x,mx.y-mn.y)*0.5f*1.12f;
        mat4 P=mat4::ortho(c.x-h,c.x+h,c.y-h,c.y+h,-10,10);
        mat4 V=mat4::translate(vec3(0,0,-(c.z)));
        r.beginScene(V,P,vec3(0,0,100)); r.beginMeshes(); r.drawMesh(m,R);
    }
    glDisable(GL_SCISSOR_TEST); glEnable(GL_CULL_FACE);
    r.env=saved; r.detailLevel=savedDetail;
    glBindFramebuffer(GL_FRAMEBUFFER,0); glDeleteFramebuffers(1,&fb); glDeleteRenderbuffers(1,&depth);
    ui.iconTex=tex; ui.iconAtlas=1024; ui.iconAtlasH=512; ui.iconCell=64; ui.iconCols=8;
}

void Game::buildMapTexture(){
    const int N=512; std::vector<uint8_t> px(N*N*4);
    for(int j=0;j<N;j++) for(int i=0;i<N;i++){
        float x=(i+0.5f)*WORLD_SIZE/N, z=(j+0.5f)*WORLD_SIZE/N;
        float h=world.height(x,z), w=world.waterLevel(x,z); vec3 n=world.normal(x,z); int s=world.surface(x,z);
        vec3 c;
        if(w>h){ float d=clampf((w-h)/8,0,1); c=lerp3(vec3(0.33f,0.47f,0.5f),vec3(0.12f,0.24f,0.32f),d); }
        else {
            c = s==4?vec3(0.9f,0.9f,0.92f) : s==2?vec3(0.5f,0.48f,0.45f) : s==3?vec3(0.7f,0.64f,0.48f) : s==5?vec3(0.25f,0.24f,0.23f) : s==7?vec3(0.45f,0.43f,0.4f) : s==6?vec3(0.24f,0.32f,0.17f) : vec3(0.36f,0.44f,0.22f);
            float shade=clampf(0.75f+dot(n,normalize(vec3(-0.5f,0.7f,-0.4f)))*0.4f,0.5f,1.2f); c=c*shade;
            if(h>40) c=lerp3(c,vec3(0.55f,0.53f,0.5f),0.25f);
        }
        uint8_t*p=&px[(j*N+i)*4]; p[0]=(uint8_t)(clampf(c.x,0,1)*255); p[1]=(uint8_t)(clampf(c.y,0,1)*255); p[2]=(uint8_t)(clampf(c.z,0,1)*255); p[3]=255;
    }
    for(auto&b:world.buildings){ int bi=(int)(b.x/WORLD_SIZE*N), bj=(int)(b.z/WORLD_SIZE*N); int rw=(int)(((b.rot&1)?b.d:b.w)/WORLD_SIZE*N*0.5f)+1, rd=(int)(((b.rot&1)?b.w:b.d)/WORLD_SIZE*N*0.5f)+1;
        for(int j=bj-rd;j<=bj+rd;j++) for(int i=bi-rw;i<=bi+rw;i++) if(i>=0&&j>=0&&i<N&&j<N){ uint8_t*p=&px[(j*N+i)*4]; p[0]=150;p[1]=70;p[2]=50; } }
    glBindTexture(GL_TEXTURE_2D,ui.iconTex); glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexSubImage2D(GL_TEXTURE_2D,0,512,0,N,N,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
}

void Game::uploadWaterDepth(){
    int n=std::min(HM_N,1025); std::vector<uint8_t> d(n*n);
    for(int j=0;j<n;j++) for(int i=0;i<n;i++){ float x=(i+0.5f)*WORLD_SIZE/n, z=(j+0.5f)*WORLD_SIZE/n; float dep=world.waterLevel(x,z)-world.height(x,z); d[j*n+i]=(uint8_t)(clampf(dep/12.0f,0,1)*255); }
    r.uploadWaterDepth(d,n); r.worldSize=WORLD_SIZE;
}

// ------------------------------------------------------------------ Welt laden (Ladebildschirm, dann erzeugen)
void Game::beginWorld(uint32_t seed,int size,bool fromSave){
    worldSeed=seed; worldSize=size; loadFromSave=fromSave; loadingStep=0; screen=SC_LOADING; inGame=false;
}
void Game::finishWorldLoad(){
    if(world.seed!=worldSeed||world.sizeM!=worldSize||!worldReady){
        world.destroyMeshes(); world.generate(worldSeed,worldSize); world.buildMeshes();
        buildMapTexture(); uploadWaterDepth(); worldReady=true;
    }
    if(isClient()){ startNewGame(); return; }      // Zustand kommt vom Host
    if(loadFromSave){ if(!load()) startNewGame(); }
    else { startNewGame(); if(!isClient()) save(); }
}

// ------------------------------------------------------------------ Neues Spiel / Tod / Wiedereinstieg
void Game::startNewGame(){
    for(auto&p:world.props){ p.alive=true; p.hp=p.maxHp; p.respawnTimer=0; }
    animals.clear(); ground.clear(); deploys.clear(); parts.clear(); partBoxes.clear(); particles.clear(); craftQueue.clear(); notices.clear();
    lootTimer.assign(world.lootSpawns.size(),0); lootItem.assign(world.lootSpawns.size(),-1);
    boats.clear();
    for(auto s:world.boatSpawns){ bool ok=false;
        for(int k=0;k<60&&!ok;k++){ float a=k*0.7f, rr=k*1.5f; float x=s.x+std::cos(a)*rr, z=s.z+std::sin(a)*rr; if(world.waterLevel(x,z)-world.height(x,z)>1.0f){ s.x=x; s.z=z; ok=true; } }
        if(!ok) continue; Boat b; b.pos=vec3(s.x,world.waterLevel(s.x,s.z),s.z); b.yaw=rng.range(0,6.28f); boats.push_back(b); }
    charges.clear(); arrows.clear(); remotes.clear(); nextId=1;
    pl=Player(); pl.inv.clearAll(); timeOfDay=0.3f; playTime=0;
    respawn(false);
    inGame=true; screen=SC_PLAY;
    notify("Willkommen in Raidpines! Sammle Holz und Steine.",Col(1,0.85f,0.5f));
}

void Game::respawn(bool bag){
    vec3 p;
    int bagIdx=-1; if(bag) for(size_t i=0;i<deploys.size();i++) if(deploys[i].type==D_SLEEPBAG){ bagIdx=(int)i; }
    if(bagIdx>=0) p=deploys[bagIdx].pos+vec3(0,0.2f,0);
    else p=world.spawnPoints[rng.irange(0,(int)world.spawnPoints.size()-1)];
    pl.pos=p; pl.vel=vec3(0,0,0); pl.yaw=std::atan2(512-p.x,-(512-p.z)); pl.pitch=0;
    pl.hp=100; pl.hunger=100; pl.bleeding=false; pl.hurtFlash=0; pl.aiming=false; pl.healPool=0; pl.alive=true; pl.boat=-1; pl.reloading=false;
    pl.inv.add(I_ROCK,1); pl.inv.add(I_BANDAGE,1); pl.active=0;
    screen=SC_PLAY;
}

void Game::die(){
    if(!pl.alive) return;
    pl.alive=false; pl.boat=-1;
    Deployable bag; bag.type=D_LOOTBAG; bag.pos=vec3(pl.pos.x,groundAt(pl.pos.x,pl.pos.z,pl.pos.y+0.5f),pl.pos.z); bag.life=1800; // 30 Minuten
    for(int i=0;i<Inventory::TOTAL;i++) if(!pl.inv.slot[i].empty()) bag.cont.slots.push_back(pl.inv.slot[i]);
    if(pl.inv.hasPack()) bag.cont.slots.push_back(pl.inv.backpack);
    if(!pl.inv.armor.empty()) bag.cont.slots.push_back(pl.inv.armor);
    if(!bag.cont.slots.empty()){ bag.id=newId(); if(isClient()) netDeploy(bag,true); else { deploys.push_back(bag); if(isHost()) netDeploy(bag,true); } }
    pl.inv.clearAll(); craftQueue.clear();
    g_audio.play(S_DEATH,0.9f); screen=SC_DEAD; pl.aiming=false;
    if(net.role!=Net::NONE) netSendPlayer();
}

// ------------------------------------------------------------------ Hilfen
void Game::notify(const std::string&s,Col c){ notices.push_back({s,4.0f,c}); if(notices.size()>6) notices.erase(notices.begin()); }
void Game::sound3D(int id,const vec3&p,float vol,float pitch){
    vec3 eye=pl.pos+vec3(0,1.6f,0); vec3 d=p-eye; float dist=length(d); if(dist>120) return;
    float att=vol/(1+dist*dist*0.004f); vec3 right(std::cos(pl.yaw),0,std::sin(pl.yaw));
    float pan=dist>0.5f?clampf(dot(d/dist,right),-0.8f,0.8f):0;
    g_audio.play(id,att,pitch,pan);
}
void Game::emit(const vec3&p,const vec3&col,int n,float speed,float size,float life,float grav,float alpha,float grow){
    if(set.detail==0) n=(n+1)/2;
    for(int i=0;i<n;i++){ Particle q; q.p=p; q.v=vec3(rng.range(-1,1),rng.range(-0.2f,1),rng.range(-1,1))*speed; q.col=col*rng.range(0.85f,1.1f);
        q.life=q.maxLife=life*rng.range(0.7f,1.2f); q.size=size*rng.range(0.7f,1.3f); q.grow=grow; q.alpha=alpha; q.gravity=grav; particles.push_back(q); }
    if(particles.size()>600) particles.erase(particles.begin(),particles.begin()+(particles.size()-600));
}
void Game::giveItem(int id,int n,int ammo,bool show){
    int rest=pl.inv.add(id,n,ammo);
    if(rest>0){ ItemStack s; s.id=(uint16_t)id; s.count=(int16_t)rest; s.ammo=(int16_t)ammo; dropStack(s,pl.pos+vec3(0,0.5f,0)); notify("Inventar voll!",Col(1,0.4f,0.3f)); }
    if(show&&n-rest>0){ char b[96]; snprintf(b,96,"+%d %s",n-rest,itemDef(id).name); notify(b); }
}
void Game::dropStack(const ItemStack&s,const vec3&at){
    if(isClient()){ NetWriter w; w.v(s.id); w.v(s.count); w.v(s.ammo); w.v(at); net.send(0,22,w); return; } GroundItem g; g.st=s; g.pos=vec3(at.x,groundAt(at.x,at.z,at.y+0.5f)+0.02f,at.z); g.rot=rng.range(0,6.28f); g.life=900; g.id=newId(); ground.push_back(g); netGround(g,true); }

float Game::groundAt(float x,float z,float footY){
    float g=world.groundHeight(x,z,footY);
    for(size_t i=0;i<partBoxes.size();i++){ const AABB&b=partBoxes[i]; if(!(x>=b.mn.x&&x<=b.mx.x&&z>=b.mn.z&&z<=b.mx.z)) continue;
        if(b.kind==3){ // Treppe: gleichmäßige Rampe, damit man ohne Springen hochläuft
            int o=partBoxOwner[i]; if(o<0||o>=(int)parts.size()) continue; const Part&p=parts[o];
            vec3 l=mat4::rotY(-p.rot*PI*0.5f).transformDir(vec3(x-p.pos.x,0,z-p.pos.z));
            float hgt=p.pos.y+clampf((l.z+1.5f)/3.0f,0,1)*3.0f;
            if(hgt<=footY+0.7f&&hgt>g) g=hgt; continue; }
        if(b.mx.y<=footY+0.75f&&b.mx.y>g) g=b.mx.y; }
    return g;
}
void Game::collideAll(vec3&pos,float radius,float height,bool){
    world.collideCircle(pos,radius,height);
    for(auto&b:partBoxes){
        if(b.kind==3) continue;                    // Treppen sind begehbar (Rampe)
        if(pos.y+height<=b.mn.y||pos.y>=b.mx.y-0.7f) continue;
        float cx=clampf(pos.x,b.mn.x,b.mx.x), cz=clampf(pos.z,b.mn.z,b.mx.z); float dx=pos.x-cx, dz=pos.z-cz, d2=dx*dx+dz*dz;
        if(d2<radius*radius){ if(d2>1e-8f){ float d=std::sqrt(d2); pos.x=cx+dx/d*radius; pos.z=cz+dz/d*radius; }
            else { float l=pos.x-b.mn.x, rr=b.mx.x-pos.x, f=pos.z-b.mn.z, k=b.mx.z-pos.z; float m=std::min(std::min(l,rr),std::min(f,k));
                if(m==l) pos.x=b.mn.x-radius; else if(m==rr) pos.x=b.mx.x+radius; else if(m==f) pos.z=b.mn.z-radius; else pos.z=b.mx.z+radius; } }
    }
    pos.x=clampf(pos.x,2,WORLD_SIZE-2); pos.z=clampf(pos.z,2,WORLD_SIZE-2);
}

// ------------------------------------------------------------------ Strahltest gegen alles
static bool raySphere(const vec3&o,const vec3&d,const vec3&c,float r,float&t){
    vec3 oc=o-c; float b=dot(oc,d), cc=dot(oc,oc)-r*r, h=b*b-cc; if(h<0) return false; h=std::sqrt(h); t=-b-h; if(t<0) t=-b+h; return t>=0;
}
static bool rayAABB(const vec3&o,const vec3&d,const vec3&mn,const vec3&mx,float&t){
    float t0=0,t1=1e9f;
    for(int a=0;a<3;a++){ float oo=(&o.x)[a], dd=(&d.x)[a], lo=(&mn.x)[a], hi=(&mx.x)[a];
        if(std::fabs(dd)<1e-8f){ if(oo<lo||oo>hi) return false; continue; }
        float ta=(lo-oo)/dd, tb=(hi-oo)/dd; if(ta>tb) std::swap(ta,tb); t0=std::max(t0,ta); t1=std::min(t1,tb); if(t0>t1) return false; }
    t=t0; return true;
}
bool Game::rayAll(const vec3&o,const vec3&d,float maxDist,RayHit&h,int&animal,int&part,int&dep,int&gitem,int&boat){
    animal=part=dep=gitem=boat=-1;
    world.raycast(o,d,maxDist,h,true);
    float best=h.kind!=RayHit::NONE?h.dist:maxDist;
    auto take=[&](float t){ if(t<best){ best=t; h.dist=t; h.point=o+d*t; return true; } return false; };
    for(size_t i=0;i<animals.size();i++){ const Animal&a=animals[i]; const AnimalModel&am=models.animal[a.type]; float t;
        vec3 fw(std::sin(a.yaw),0,std::cos(a.yaw));
        float rr=am.radius*0.75f; vec3 c=a.pos+vec3(0,am.height*0.55f,0); if(a.dead) c=a.pos+vec3(0,rr*0.6f,0);
        bool hit=raySphere(o,d,c,rr,t)||(!a.dead&&raySphere(o,d,c+fw*rr*1.1f,rr*0.8f,t))||(!a.dead&&raySphere(o,d,c-fw*rr*0.9f,rr*0.8f,t));
        if(hit&&take(t)){ animal=(int)i; part=dep=gitem=boat=-1; h.kind=RayHit::NONE; } }
    for(size_t i=0;i<partBoxes.size();i++){ if(partBoxOwner[i]<0) continue; float t; if(rayAABB(o,d,partBoxes[i].mn,partBoxes[i].mx,t)&&take(t)){ part=partBoxOwner[i]; animal=dep=gitem=boat=-1; h.kind=RayHit::NONE; } }
    for(size_t i=0;i<parts.size();i++) if(parts[i].type==BP_DOOR&&parts[i].open){ float t; vec3 c=parts[i].pos+vec3(0,1.1f,0); if(raySphere(o,d,c,0.6f,t)&&take(t)){ part=(int)i; animal=dep=gitem=boat=-1; h.kind=RayHit::NONE; } }
    for(size_t i=0;i<deploys.size();i++){ float t; float rr= deploys[i].type==D_FURNACE?0.75f : deploys[i].type==D_SLEEPBAG?0.7f:0.6f;
        if(raySphere(o,d,deploys[i].pos+vec3(0,0.4f,0),rr,t)&&take(t)){ dep=(int)i; animal=part=gitem=boat=-1; h.kind=RayHit::NONE; } }
    for(size_t i=0;i<ground.size();i++){ float t; if(raySphere(o,d,ground[i].pos+vec3(0,0.12f,0),0.35f,t)&&take(t)){ gitem=(int)i; animal=part=dep=boat=-1; h.kind=RayHit::NONE; } }
    for(size_t i=0;i<boats.size();i++){ if((int)i==pl.boat) continue; float t; if(raySphere(o,d,boats[i].pos+vec3(0,0.8f,0),1.6f,t)&&take(t)){ boat=(int)i; animal=part=dep=gitem=-1; h.kind=RayHit::NONE; } }
    return h.kind!=RayHit::NONE||animal>=0||part>=0||dep>=0||gitem>=0||boat>=0;
}

// ------------------------------------------------------------------ Spieler
float Game::armorFactor()const{ return pl.inv.armor.empty()?1.0f:1.0f-itemDef(pl.inv.armor.id).armor; }
void Game::damagePlayer(float dmg,bool canBleed){
    if(!pl.alive) return;
    dmg*=armorFactor(); if(!pl.inv.armor.empty()&&canBleed&&rng.f()<itemDef(pl.inv.armor.id).armor) canBleed=false;
    pl.hp-=dmg; pl.hurtFlash=1; g_audio.play(S_HURT,0.8f,rng.range(0.9f,1.1f));
    if(canBleed&&rng.f()<0.35f&&!pl.bleeding){ pl.bleeding=true; notify("Du blutest! Verband benutzen.",Col(1,0.3f,0.25f)); }
    if(pl.hp<=0){ pl.hp=0; die(); }
}

void Game::updatePlayer(float dt){
    if(!pl.alive) return;
    // Überleben
    pl.hunger=std::max(0.0f,pl.hunger-dt*0.055f);
    if(pl.hunger<=0){ pl.starveT+=dt; if(pl.starveT>4){ pl.starveT=0; damagePlayer(1,false); } }
    if(pl.bleeding){ pl.bleedT+=dt; if(pl.bleedT>2){ pl.bleedT=0; pl.hp-=1; emit(pl.pos+vec3(0,1,0),vec3(0.5f,0.05f,0.05f),2,1,0.05f,0.6f,9); if(pl.hp<=0){pl.hp=0;die();return;} } }
    if(pl.healPool>0){ float k=std::min(pl.healPool,dt*12.0f); pl.healPool-=k; pl.hp=std::min(100.0f,pl.hp+k); }
    if(pl.hunger>70&&pl.hp<100){ pl.regenT+=dt; if(pl.regenT>6){ pl.regenT=0; pl.hp=std::min(100.0f,pl.hp+1); } }
    pl.hurtFlash=std::max(0.0f,pl.hurtFlash-dt*2);
    pl.swingT=std::max(0.0f,pl.swingT-dt); pl.fireCd=std::max(0.0f,pl.fireCd-dt); pl.useT=std::max(0.0f,pl.useT-dt);
    pl.recoil=std::max(0.0f,pl.recoil-dt*6);
    ItemStack&held=pl.inv.slot[pl.active];
    const ItemDef&hd=itemDef(held.id);
    if(!pl.swingHitDone && pl.swingT<=std::max(0.0f,hd.swingTime-0.32f)){ pl.swingHitDone=true; doMelee(); }
    if(pl.reloading){ pl.reloadT-=dt;
        if(held.empty()||hd.cat!=C_GUN){ pl.reloading=false; }
        else if(pl.reloadT<=0){ pl.reloading=false; int need=hd.magSize-held.ammo; int have=pl.inv.count(hd.ammo); int k=std::min(need,have); if(k>0){ pl.inv.remove(hd.ammo,k); held.ammo+=k; } } }

    if(pl.boat>=0) return; // Steuerung im Boot übernimmt updateBoats

    // Bewegung
    vec3 fwd(std::sin(pl.yaw),0,-std::cos(pl.yaw)), right(std::cos(pl.yaw),0,std::sin(pl.yaw));
    float mag=std::min(1.0f,std::sqrt(moveInput.x*moveInput.x+moveInput.y*moveInput.y));
    float wl=world.waterLevel(pl.pos.x,pl.pos.z);
    float g=groundAt(pl.pos.x,pl.pos.z,pl.pos.y);
    pl.swimming = wl-g>1.25f && pl.pos.y<wl-1.0f;
    float speed = pl.swimming?2.4f : (mag>0.92f?6.3f:4.3f);
    if(wl>g&&!pl.swimming) speed*=0.8f;
    vec3 wish=(fwd*moveInput.y+right*moveInput.x)*speed;
    float acc=pl.onGround||pl.swimming?12.0f:3.0f; float k=1-std::exp(-dt*acc);
    pl.vel.x+= (wish.x-pl.vel.x)*k; pl.vel.z+=(wish.z-pl.vel.z)*k;
    if(pl.swimming){ pl.vel.y=0; if(jumpReq) pl.vel.y=3; }
    else { pl.vel.y-=19.0f*dt; if(jumpReq&&pl.onGround){ pl.vel.y=6.3f; pl.onGround=false; } }
    jumpReq=false;
    float prevVy=pl.vel.y;
    vec3 np=pl.pos+pl.vel*dt;
    collideAll(np,0.35f,1.8f,true);
    float ng=groundAt(np.x,np.z,np.y);
    if(np.y<=ng || (pl.onGround && np.y-ng<0.35f && pl.vel.y<=0)){
        if(!pl.onGround && prevVy<-13){ damagePlayer((-prevVy-13)*5,false); }
        np.y=ng; pl.vel.y=0; pl.onGround=true;
    } else pl.onGround=false;
    if(pl.swimming){ np.y=std::max(np.y,wl-1.35f); pl.onGround=false; }
    // Schritte
    float moved=dist2D(np.x,np.z,pl.pos.x,pl.pos.z);
    if(pl.onGround||pl.swimming){ pl.stepAcc+=moved; pl.bob+=moved*2.4f; }
    if(pl.stepAcc>(speed>5?2.1f:1.7f)){ pl.stepAcc=0;
        int s=world.surface(np.x,np.z); bool hard=s==5||s==7||s==2||groundAt(np.x,np.z,np.y)>world.height(np.x,np.z)+0.1f;
        g_audio.play(pl.swimming||wl>ng?S_SPLASH:(hard?S_STEP_HARD:S_STEP_GRASS),pl.swimming?0.35f:0.4f,rng.range(0.85f,1.15f)); }
    pl.pos=np;
    if(pl.pos.y<-30) { pl.pos=world.spawnPoints[0]; }
}

// ------------------------------------------------------------------ Aktionen
void Game::primaryAction(){
    if(!pl.alive||pl.useT>0) return;
    ItemStack&held=pl.inv.slot[pl.active];
    const ItemDef&d=itemDef(held.id);
    if(held.empty()||d.cat==C_RES||d.cat==C_AMMO){ if(pl.swingT<=0){ pl.swingT=0.55f; pl.swingHitDone=false; g_audio.play(S_SWING,0.4f,1.2f);} return; }
    switch(d.cat){
    case C_GUN: doShoot(); break;
    case C_TOOL: case C_MELEE: if(pl.swingT<=0){ pl.swingT=d.swingTime; pl.swingHitDone=false; g_audio.play(S_SWING,0.5f,rng.range(0.9f,1.1f)); } break;
    case C_BUILD: placeGhost(); break;
    case C_DEPLOY: placeGhost(); break;
    case C_FOOD: case C_MED: useItem(pl.active); break;
    case C_EQUIP: case C_ARMOR: useItem(pl.active); break;
    case C_EXPLOSIVE: {
        vec3 eye=pl.pos+vec3(0,1.62f,0), dir(std::sin(pl.yaw)*std::cos(pl.pitch),std::sin(pl.pitch),-std::cos(pl.yaw)*std::cos(pl.pitch));
        RayHit h; int an,pa,de,gi,bo;
        if(rayAll(eye,dir,3.5f,h,an,pa,de,gi,bo)&&pa>=0){
            C4Charge c; c.pos=h.point; c.partId=parts[pa].id; c.t=10.0f;
            ItemStack&st=pl.inv.slot[pl.active]; if(--st.count<=0) st.clear();
            if(isClient()){ NetWriter w; w.v(c.pos); w.v(c.partId); net.send(0,30,w); } else { charges.push_back(c); if(isHost()){ NetWriter w; w.v(c.pos); w.v(c.partId); net.broadcast(30,w); } }
            notify("C4 platziert! Abstand halten (10 s)",Col(1,0.5f,0.3f)); g_audio.play(S_CLICK,0.8f,0.6f); pl.useT=0.6f;
        } else { notify("C4 an ein Bauteil (Wand, Tür, Treppe ...) heften",Col(1,0.6f,0.4f)); pl.useT=0.6f; }
        break; }
    default: break;
    }
}

void Game::useItem(int slot){
    ItemStack&s=pl.inv.slot[slot]; if(s.empty()) return; const ItemDef&d=itemDef(s.id);
    if(d.cat==C_FOOD){
        if(pl.hunger>=99&&d.heal<=0){ notify("Du bist satt."); return; }
        pl.hunger=std::min(100.0f,pl.hunger+d.food); if(d.heal>0) pl.healPool+=d.heal; else pl.hp=std::max(1.0f,pl.hp+d.heal);
        g_audio.play(S_EAT,0.7f); pl.useT=0.8f; if(--s.count<=0) s.clear();
    } else if(d.cat==C_MED){
        if(pl.hp>=100&&!pl.bleeding){ notify("Du bist unverletzt."); return; }
        pl.bleeding=false; pl.healPool+=d.heal; g_audio.play(S_BANDAGE,0.7f); pl.useT=1.2f; if(--s.count<=0) s.clear();
        notify(s.empty()?"Behandelt.":"Behandelt.",Col(0.6f,1,0.6f));
    } else if(d.cat==C_EQUIP){
        std::swap(pl.inv.backpack,s); notify(pl.inv.hasPack()?"Rucksack ausgerüstet (+12 Plätze)":"Rucksack abgelegt");
        g_audio.play(S_CLICK,0.6f);
    } else if(d.cat==C_ARMOR){
        std::swap(pl.inv.armor,s); char b[96]; snprintf(b,96,"%s angelegt",itemDef(pl.inv.armor.id).name); notify(b,Col(0.7f,0.9f,1));
        g_audio.play(S_BUILD,0.5f,1.4f);
    }
}

void Game::doShoot(){
    ItemStack&held=pl.inv.slot[pl.active]; const ItemDef&d=itemDef(held.id);
    if(pl.reloading||pl.fireCd>0) return;
    if(held.ammo<=0){ g_audio.play(S_EMPTY,0.7f); pl.fireCd=0.3f; if(pl.inv.count(d.ammo)>0) reload(); else notify("Keine Munition!",Col(1,0.5f,0.3f)); return; }
    held.ammo--; pl.fireCd=d.fireDelay;
    vec3 eye=pl.boat>=0? boats[pl.boat].pos+vec3(0,2.4f,0) : pl.pos+vec3(0,1.62f,0);
    float sp=(d.spread+pl.recoil*0.8f+(pl.onGround?0:2.0f)+(length(vec3(pl.vel.x,0,pl.vel.z))>1?0.8f:0))*PI/180;
    if(d.scope&&pl.aiming) sp=(0.04f+(length(vec3(pl.vel.x,0,pl.vel.z))>1?0.6f:0))*PI/180;
    float yaw=pl.yaw+rng.range(-sp,sp), pitch=pl.pitch+rng.range(-sp,sp);
    vec3 dir(std::sin(yaw)*std::cos(pitch),std::sin(pitch),-std::cos(yaw)*std::cos(pitch));
    pl.pitch=std::min(1.45f,pl.pitch+d.recoil*0.012f); pl.yaw+=rng.range(-0.004f,0.004f)*d.recoil; pl.recoil=std::min(3.0f,pl.recoil+d.recoil*0.5f);
    if(held.id==I_BOW){ // echter Pfeil mit Flugbahn
        Arrow a; a.pos=eye+dir*0.4f; a.vel=dir*(pl.aiming?68.0f:60.0f); a.dmg=d.gunDmg; a.local=true; arrows.push_back(a);
        g_audio.play(S_BOW,0.85f,rng.range(0.95f,1.05f));
        if(net.role!=Net::NONE){ NetWriter w; w.v((uint8_t)held.id); w.v(a.pos); w.v(a.vel); net.role==Net::HOST?net.broadcast(41,w):net.send(0,41,w); }
        for(auto&an2:animals){ if(an2.dead) continue; if(length(an2.pos-pl.pos)<12&&(an2.type==A_CHICKEN||an2.type==A_BOAR)){ an2.state=AS_FLEE; an2.stateT=5; } }
        return;
    }
    g_audio.play(held.id==I_PISTOL?S_SHOT_PISTOL:S_SHOT_RIFLE,0.9f,held.id==I_SNIPER?rng.range(0.68f,0.74f):rng.range(0.95f,1.05f));
    if(net.role!=Net::NONE){ NetWriter w; w.v((uint8_t)held.id); w.v(eye); net.role==Net::HOST?net.broadcast(41,w):net.send(0,41,w); }
    RayHit h; int an,pa,de,gi,bo;
    // andere Spieler treffen (PvP)
    int hitPl=-1; float plT=d.range;
    for(size_t i=0;i<remotes.size();i++){ const RemotePlayer&rp=remotes[i]; if(!rp.alive||rp.inBoat) continue;
        for(int part=0;part<2;part++){ vec3 c=rp.pos+vec3(0,part?1.7f:1.0f,0); float rr=part?0.2f:0.38f; vec3 oc=eye-c; float b=dot(oc,dir), cc=dot(oc,oc)-rr*rr, hh=b*b-cc;
            if(hh>=0){ float t=-b-std::sqrt(hh); if(t>0&&t<plT){ plT=t; hitPl=(int)i; if(part) plT-=0.0001f; } } } }
    bool worldHit=rayAll(eye,dir,d.range,h,an,pa,de,gi,bo);
    if(hitPl>=0&&(!worldHit||plT<h.dist)){
        bool head = (eye+dir*plT).y > remotes[hitPl].pos.y+1.55f;
        float dmg=d.gunDmg*(1-0.4f*clampf(plT/d.range,0,1))*(head?1.6f:1.0f);
        hitRemote(hitPl,dmg,eye+dir*plT,head);
        worldHit=false;
    }
    if(worldHit){
        if(an>=0){ float dmg=d.gunDmg*(1-0.4f*clampf(h.dist/d.range,0,1)); damageAnimal(an,dmg,eye); hitMarker=0.25f; }
        else if(h.kind==RayHit::PROP){ const Prop&p=world.props[h.index]; bool wood=p.type==P_PINE||p.type==P_LEAFTREE||p.type==P_DEADTREE||p.type==P_NODE_WOOD;
            emit(h.point,wood?vec3(0.45f,0.33f,0.2f):vec3(0.6f,0.58f,0.55f),5,2.5f,0.06f,0.5f,9); sound3D(wood?S_HIT_WOOD:S_HIT_STONE,h.point,0.5f); }
        else emit(h.point,vec3(0.5f,0.45f,0.38f),5,2.0f,0.08f,0.6f,6,0.8f);
    }
    // Lärm schreckt Tiere auf
    for(auto&a:animals){ if(a.dead) continue; float dd=length(a.pos-pl.pos); if(dd<70){ if(a.type==A_CHICKEN||a.type==A_BOAR){ a.state=AS_FLEE; a.stateT=6; } else if(dd<50){ a.state=AS_CHASE; a.chaseT=0; } } }
    if(held.ammo==0&&pl.inv.count(d.ammo)>0) { /* Spieler lädt manuell nach */ }
}

void Game::hitRemote(int idx,float dmg,const vec3&at,bool head){
    (void)head; NetWriter w; w.v((int32_t)remotes[idx].id); w.v(dmg); w.v((uint8_t)1); w.str(set.playerName);
    if(isHost()) net.send(remotes[idx].id,40,w); else net.send(0,40,w);
    hitMarker=0.3f; emit(at,vec3(0.55f,0.04f,0.04f),8,2.5f,0.07f,0.6f,9);
}

void Game::updateArrows(float dt){
    const vec3 G(0,-9.81f,0);
    for(size_t i=0;i<arrows.size();){
        Arrow&a=arrows[i]; a.life+=dt; bool kill=false;
        if(a.stuck){
            // eigene steckende Pfeile beim Vorbeilaufen aufsammeln
            if(a.local&&pl.alive&&length(a.pos-(pl.pos+vec3(0,0.9f,0)))<1.6f){ giveItem(I_ARROW,1); g_audio.play(S_PICKUP,0.5f); kill=true; }
            if(a.life>90) kill=true;
        } else {
            vec3 v0=a.vel; a.vel=a.vel+G*dt; vec3 step=(v0+a.vel)*(0.5f*dt); float L=length(step);
            if(L>1e-4f){ vec3 dir=step/L; RayHit h; int an,pa,de,gi,bo; float best=L; int hitPl=-1; bool head=false;
                if(a.local) for(size_t k=0;k<remotes.size();k++){ const RemotePlayer&rp=remotes[k]; if(!rp.alive||rp.inBoat) continue;
                    for(int part=0;part<2;part++){ vec3 c=rp.pos+vec3(0,part?1.7f:1.0f,0); float rr=part?0.2f:0.38f; vec3 oc=a.pos-c; float b=dot(oc,dir), cc=dot(oc,oc)-rr*rr, hh=b*b-cc;
                        if(hh>=0){ float t=-b-std::sqrt(hh); if(t>0&&t<best){ best=t; hitPl=(int)k; head=part==1; } } } }
                bool wh=rayAll(a.pos,dir,L,h,an,pa,de,gi,bo);
                float spd=length(a.vel), dmg=a.dmg*clampf(spd/55.0f,0.55f,1.1f);
                if(hitPl>=0&&(!wh||best<h.dist)){ if(a.local) hitRemote(hitPl,dmg*(head?1.6f:1.0f),a.pos+dir*best,head); sound3D(S_HIT_FLESH,a.pos,0.6f); kill=true; }
                else if(wh&&an>=0){ if(a.local&&!animals[an].dead){ damageAnimal(an,dmg,a.pos); hitMarker=0.25f; } kill=true; }
                else if(wh&&h.kind==RayHit::WATER){ emit(h.point,vec3(0.7f,0.8f,0.85f),5,1.5f,0.05f,0.5f,6); sound3D(S_SPLASH,h.point,0.25f,1.6f); kill=true; }
                else if(wh){ a.pos=a.pos+dir*std::max(0.0f,h.dist-0.12f); a.stuck=true; a.life=0; a.intact=rng.f()<0.7f; a.vel=dir;
                    sound3D(S_ARROW_HIT,a.pos,0.55f,rng.range(0.9f,1.1f)); emit(h.point,vec3(0.5f,0.42f,0.3f),3,1.2f,0.04f,0.4f,5);
                    if(!a.intact) kill=true; }
                else a.pos=a.pos+step;
            }
            if(a.life>8||a.pos.y<-50) kill=true;
        }
        if(kill){ arrows[i]=arrows.back(); arrows.pop_back(); } else i++;
    }
}

void Game::renderArrows(){
    for(const Arrow&a:arrows){ vec3 d=normalize(a.vel); float yaw=std::atan2(d.x,-d.z), pitch=std::asin(clampf(d.y,-1,1));
        r.drawMesh(models.item[I_ARROW],mat4::translate(a.pos)*mat4::rotY(-yaw)*mat4::rotX(pitch)); }
}

void Game::reload(){
    ItemStack&held=pl.inv.slot[pl.active]; const ItemDef&d=itemDef(held.id);
    if(d.cat!=C_GUN||pl.reloading) return;
    if(held.ammo>=d.magSize){ notify("Magazin ist voll."); return; }
    if(pl.inv.count(d.ammo)<=0){ notify(std::string("Keine ")+itemDef(d.ammo).name+"!",Col(1,0.5f,0.3f)); return; }
    pl.reloading=true; pl.aiming=false; pl.reloadT= held.id==I_BOW?0.55f:held.id==I_SNIPER?3.0f:(held.id==I_RIFLE?2.3f:1.5f); if(held.id==I_BOW) g_audio.play(S_SWING,0.35f,1.4f); else g_audio.play(S_RELOAD,0.8f, held.id==I_PISTOL?1.1f:0.9f);
}

void Game::damageAnimal(int i,float dmg,const vec3&from){
    Animal&a=animals[i];
    if(a.dead){ // Kadaver mit Werkzeug bearbeiten
        if(a.meat>0||a.leather>0||a.fat>0){ int m=std::min(a.meat,2), l=std::min(a.leather,2), f=std::min(a.fat,2); a.meat-=m; a.leather-=l; a.fat-=f; if(m) giveItem(I_RAW_MEAT,m); if(l) giveItem(I_LEATHER,l); if(f) giveItem(I_FAT,f);
            emit(a.pos+vec3(0,0.4f,0),vec3(0.5f,0.05f,0.05f),6,2,0.07f,0.6f,9); sound3D(S_HIT_FLESH,a.pos,0.7f); }
        return;
    }
    a.hp-=dmg; a.aggroT=20; a.hitT=0.15f;
    if(isClient()){ NetWriter w; w.v(a.netId); w.v(dmg); net.send(0,21,w); }
    emit(a.pos+vec3(0,models.animal[a.type].height*0.5f,0),vec3(0.55f,0.04f,0.04f),8,2.5f,0.07f,0.7f,9);
    sound3D(S_HIT_FLESH,a.pos,0.8f);
    if(a.type==A_CHICKEN){ a.state=AS_FLEE; a.stateT=8; }
    else if(a.type==A_WOLF && a.hp<a.maxHp*0.25f){ a.state=AS_FLEE; a.stateT=7; }
    else { a.state=AS_CHASE; a.chaseT=0; }
    (void)from;
    if(a.hp<=0){
        a.dead=true; a.state=AS_DEAD; a.corpseT=300;
        static const int meat[]={4,10,6,2}, leather[]={5,12,4,1}, fat[]={3,8,5,1};
        a.meat=meat[a.type]; a.leather=leather[a.type]; a.fat=fat[a.type];
        sound3D(a.type==A_BEAR?S_BEAR:(a.type==A_WOLF?S_WOLF:(a.type==A_BOAR?S_BOAR:S_CHICKEN)),a.pos,0.6f,a.type==A_WOLF?1.6f:0.8f);
        static const char* nm[]={"Wolf","Bär","Wildschwein","Huhn"}; notify(std::string(nm[a.type])+" erlegt - ausnehmen für Fleisch & Leder");
    }
}

void Game::gather(int idx,const ItemDef&tool,const vec3&at){
    Prop&p=world.props[idx]; if(!p.alive) return;
    bool tree=p.type==P_PINE||p.type==P_LEAFTREE||p.type==P_DEADTREE;
    float pw = (tree||p.type==P_NODE_WOOD)? std::max(0.35f,tool.gatherWood) : std::max(0.35f,tool.gatherOre);
    float rnd=rng.range(0.85f,1.15f)*(1.0f+0.16f*pw);   // bessere Werkzeuge = mehr Ertrag insgesamt
    if(tree||p.type==P_NODE_WOOD){
        int n=(int)std::round((p.type==P_NODE_WOOD?5:4)*pw*rnd); giveItem(I_WOOD,std::max(1,n));
        p.hp-=4.2f*pw+1.5f; sound3D(S_HIT_WOOD,at,0.9f,rng.range(0.9f,1.1f)); emit(at,vec3(0.5f,0.38f,0.24f),6,2.2f,0.05f,0.6f,9);
        if(p.type==P_LEAFTREE&&rng.f()<0.08f) giveItem(I_APPLE,1);
        if(p.hp<=0){ p.alive=false; p.respawnTimer=600; giveItem(I_WOOD,10); sound3D(S_TREE_FALL,at,1.0f);
            emit(vec3(p.x,p.y+5*p.scale,p.z),vec3(0.2f,0.3f,0.15f),22,3,0.2f,1.6f,2,0.9f,1.0f); }
    } else if(propIsNode(p.type)){
        if(p.type==P_NODE_STONE) giveItem(I_STONE,std::max(1,(int)std::round(6*pw*rnd)));
        else if(p.type==P_NODE_IRON){ giveItem(I_METAL_ORE,std::max(1,(int)std::round(4*pw*rnd))); giveItem(I_STONE,std::max(1,(int)std::round(2*pw)),0,false); }
        else if(p.type==P_NODE_COAL){ giveItem(I_COAL,std::max(1,(int)std::round(4*pw*rnd))); giveItem(I_STONE,std::max(1,(int)std::round(1.5f*pw)),0,false); }
        p.hp-=5.0f*pw+1.5f; sound3D(S_HIT_STONE,at,0.9f,rng.range(0.9f,1.1f));
        emit(at,p.type==P_NODE_COAL?vec3(0.12f,0.12f,0.12f):(p.type==P_NODE_IRON?vec3(0.6f,0.4f,0.3f):vec3(0.6f,0.58f,0.55f)),7,2.6f,0.05f,0.5f,9);
        if(p.hp<=0){ p.alive=false; p.respawnTimer=720; sound3D(S_ROCK_BREAK,at,1.0f); emit(vec3(p.x,p.y+0.5f,p.z),vec3(0.5f,0.48f,0.45f),16,3,0.15f,1.2f,3,0.8f,1.2f); }
    } else if(p.type==P_PLANT_FIBER||p.type==P_BUSH){
        if(p.type==P_PLANT_FIBER){ giveItem(I_FIBER,rng.irange(3,6)); p.alive=false; p.respawnTimer=300; }
        sound3D(S_HIT_WOOD,at,0.3f,1.6f); emit(at,vec3(0.3f,0.45f,0.2f),5,1.5f,0.06f,0.5f,4);
    } else sound3D(S_HIT_STONE,at,0.6f,0.8f);
    netProp(idx);
}

void Game::doMelee(){
    ItemStack&held=pl.inv.slot[pl.active]; const ItemDef&d=held.empty()?itemDef(0):itemDef(held.id);
    float range=held.empty()?1.8f:std::max(2.0f,d.range); float dmg=held.empty()||d.cat==C_RES||d.cat==C_AMMO?5:d.meleeDmg;
    ItemDef fists=itemDef(0); fists.gatherWood=0.4f; fists.gatherOre=0.3f;
    const ItemDef&tool=(held.empty()||d.cat==C_RES||d.cat==C_AMMO)?fists:d;
    vec3 eye=pl.pos+vec3(0,1.62f,0); vec3 dir(std::sin(pl.yaw)*std::cos(pl.pitch),std::sin(pl.pitch),-std::cos(pl.yaw)*std::cos(pl.pitch));
    RayHit h; int an,pa,de,gi,bo;
    if(!rayAll(eye,dir,range,h,an,pa,de,gi,bo)) return;
    if(an>=0){ damageAnimal(an,dmg,eye); hitMarker=0.2f; return; }
    if(h.kind==RayHit::PROP){ gather(h.index,tool,h.point); return; }
    if(pa>=0||de>=0||h.kind==RayHit::STATIC){ sound3D(S_BUILD,h.point,0.5f,1.3f); emit(h.point,vec3(0.5f,0.48f,0.44f),3,1.5f,0.04f,0.4f,9); return; }
    if(h.kind==RayHit::TERRAIN){ sound3D(S_STEP_HARD,h.point,0.6f,0.7f); emit(h.point,vec3(0.4f,0.33f,0.24f),4,1.5f,0.06f,0.5f,7); }
}

void Game::findPrompt(const vec3&eye,const vec3&fwd){
    prompt.clear(); promptKind=0; promptIndex=-1;
    if(!pl.alive) return;
    if(pl.boat>=0){ prompt="Aussteigen"; promptKind=7; return; }
    RayHit h; int an,pa,de,gi,bo;
    if(!rayAll(eye,fwd,3.0f,h,an,pa,de,gi,bo)) return;
    if(gi>=0){ const ItemStack&s=ground[gi].st; char b[96]; if(s.count>1) snprintf(b,96,"Aufheben: %s x%d",itemDef(s.id).name,s.count); else snprintf(b,96,"Aufheben: %s",itemDef(s.id).name); prompt=b; promptKind=1; promptIndex=gi; return; }
    if(an>=0&&animals[an].dead&&(animals[an].meat>0||animals[an].leather>0||animals[an].fat>0)){ prompt="Ausnehmen"; promptKind=2; promptIndex=an; return; }
    if(de>=0){ static const char* n[]={"Lagerfeuer öffnen","Brennofen öffnen","Kiste öffnen","Schlafsack","Beutel öffnen"}; prompt=n[deploys[de].type]; promptKind=3; promptIndex=de; if(deploys[de].type==D_SLEEPBAG) promptKind=0; return; }
    if(pa>=0&&parts[pa].type==BP_DOOR){ prompt=parts[pa].open?"Tür schließen":"Tür öffnen"; promptKind=4; promptIndex=pa; return; }
    if(h.kind==RayHit::PROP&&world.props[h.index].type==P_PLANT_FIBER){ prompt="Pflanzenfaser pflücken"; promptKind=5; promptIndex=h.index; return; }
    if(bo>=0){ prompt="Airboat fahren"; promptKind=6; promptIndex=bo; return; }
}

void Game::interact(){
    switch(promptKind){
    case 1: { if(promptIndex>=(int)ground.size()) return;
        if(isClient()){ NetWriter w; w.v(ground[promptIndex].id); net.send(0,12,w); g_audio.play(S_PICKUP,0.5f); break; }
        GroundItem&g=ground[promptIndex]; int rest=pl.inv.add(g.st.id,g.st.count,g.st.ammo);
        int got=g.st.count-rest; if(got>0){ char b[96]; snprintf(b,96,"+%d %s",got,itemDef(g.st.id).name); notify(b); g_audio.play(S_PICKUP,0.6f); }
        if(rest>0){ g.st.count=(int16_t)rest; notify("Inventar voll!",Col(1,0.4f,0.3f)); }
        else { if(g.spawn>=0){ lootItem[g.spawn]=-1; lootTimer[g.spawn]=rng.range(300,540); }
               // Indizes der Lootpunkte nachführen
               if(isHost()) netGround(ground[promptIndex],false);
               ground.erase(ground.begin()+promptIndex);
               for(size_t s=0;s<lootItem.size();s++) if(lootItem[s]>promptIndex) lootItem[s]--; }
        break; }
    case 2: { Animal&a=animals[promptIndex]; if(isClient()){ NetWriter w; w.v(a.netId); net.send(0,24,w); a.meat=a.leather=a.fat=0; g_audio.play(S_HIT_FLESH,0.6f); break; } if(a.meat) giveItem(I_RAW_MEAT,a.meat); if(a.leather) giveItem(I_LEATHER,a.leather); if(a.fat) giveItem(I_FAT,a.fat); a.meat=a.leather=a.fat=0; a.corpseT=std::min(a.corpseT,20.0f); g_audio.play(S_HIT_FLESH,0.6f); break; }
    case 3: openDeploy=promptIndex; selSlot=-1; selContSlot=-1; screen=SC_CONTAINER; g_audio.play(S_CLICK,0.5f); break;
    case 4: { Part&p=parts[promptIndex];
        bool authed = p.code<0 || std::find(p.auth.begin(),p.auth.end(),set.playerName)!=p.auth.end();
        if(!authed){ keypadPart=promptIndex; keypadSetMode=false; keypadText.clear(); keypadReturn=SC_PLAY; screen=SC_KEYPAD; break; }
        p.open=!p.open; rebuildPartBoxes(); sound3D(S_DOOR,p.pos,0.8f); netPart(p,true); break; }
    case 5: { Prop&p=world.props[promptIndex]; if(p.alive){ giveItem(I_FIBER,rng.irange(4,7)); p.alive=false; p.respawnTimer=300; g_audio.play(S_PICKUP,0.4f,0.8f); netProp(promptIndex);} break; }
    case 6: for(auto&rp:remotes) if(rp.inBoat&&length(rp.pos-boats[promptIndex].pos)<3){ notify("Das Boot ist besetzt."); return; }
            pl.boat=promptIndex; pl.reloading=false; notify("Joystick: Gas & Lenken. Aussteigen über den Knopf."); break;
    case 7: { Boat&b=boats[pl.boat]; vec3 side(std::cos(b.yaw)*2.2f,0,-std::sin(b.yaw)*2.2f); vec3 p=b.pos+side; p.y=std::max(groundAt(p.x,p.z,p.y+3),world.waterLevel(p.x,p.z)-1.3f);
        pl.pos=p; pl.vel=vec3(0,0,0); pl.boat=-1; break; }
    }
}

// ------------------------------------------------------------------ Hauptschleife
void Game::frame(float dt){
    if(!glReady) return;
    dt=clampf(dt,0.0f,0.1f); frameDt=dt;
    perf.beginFrame();
    ui.begin(pxW,pxH,set.uiScale);
    // Berührungen in logische Einheiten
    handleControls(dt);
    bool playing = screen==SC_PLAY;
    // Ladebildschirm: erst ein Bild zeigen, dann im nächsten Bild die Welt erzeugen
    if(screen==SC_LOADING&&!joining){ loadingStep++; if(loadingStep==3){ finishWorldLoad(); } }
    switch(screen){
        case SC_MAIN: drawMainMenu(); break;
        case SC_SETTINGS: drawSettings(); break;
        case SC_MANUAL: drawManual(); break;
        case SC_PLAY: drawHUD(); break;
        case SC_INVENTORY: drawInventory(); break;
        case SC_CONTAINER: drawContainer(); break;
        case SC_PAUSE: drawPause(); break;
        case SC_DEAD: drawDead(); break;
        case SC_MAP: drawMap(); break;
        case SC_NEWGAME: drawNewGame(); break;
        case SC_LOBBY: drawLobby(); break;
        case SC_LOADING: drawLoading(); break;
        case SC_KEYPAD: drawKeypad(); break;
        case SC_KEYBOARD: drawKeyboard(); break;
    }
    if(set.showFps||set.showPerf) drawPerf();
    netUpdate(dt);
    if(inGame && screen!=SC_MAIN && screen!=SC_LOADING && !(screen==SC_SETTINGS&&prevScreen==SC_MAIN)) update(dt);
    if(!playing){ moveInput=vec2(0,0); }
    render();
    for(auto&t:ui.touches){ t.pressed=false; t.px=t.x; t.py=t.y; }
    for(size_t i=0;i<ui.touches.size();){ if(ui.touches[i].released) ui.touches.erase(ui.touches.begin()+i); else i++; }
}

void Game::handleControls(float){
    float ls=lookInput.x, lt=lookInput.y; lookInput=vec2(0,0);
    if(screen!=SC_PLAY){ moveTouch=lookTouch=-1; return; }
    vec2 mv=moveInput; bool any=false;
    for(auto&t:ui.touches){
        if(t.owner==1){ any=true; float dx=t.x-t.sx, dy=t.y-t.sy; float l=std::sqrt(dx*dx+dy*dy), R=80; if(l>R){dx*=R/l;dy*=R/l;} mv=vec2(dx/R,-dy/R); stickCenter=vec2(t.sx,t.sy); stickPos=vec2(t.sx+dx,t.sy+dy); }
        if(t.owner==2){ ls+=(t.x-t.px); lt+=(t.y-t.py); if(t.down&&(float)nowSeconds()-t.t0>0.22f) holdT=1; }
    }
    if(any) moveInput=mv; else if(moveTouch>=0||ui.touches.empty()) { /* Tastatur/Test-Eingabe behalten */ }
    if(!any && moveTouch>=0) moveInput=vec2(0,0);
    moveTouch= any?1:-1;
    float s=0.0042f*set.sens*(pl.aiming?0.25f:1.0f);
    pl.yaw+=ls*s; pl.pitch-=lt*s*(set.invertY?-1:1); pl.pitch=clampf(pl.pitch,-1.45f,1.45f);
}

void Game::touchDown(int id,float x,float y){
    Touch t; t.id=id; t.x=t.sx=t.px=x/ui.scale; t.y=t.sy=t.py=y/ui.scale; t.down=true; t.pressed=true; t.t0=(float)nowSeconds();
    if(ui.inZone(t.x,t.y)||screen!=SC_PLAY) t.owner=3;
    else if(t.x<ui.W*0.42f){ bool taken=false; for(auto&o:ui.touches) if(o.owner==1&&o.down) taken=true; t.owner=taken?2:1; }
    else t.owner=2;
    ui.touches.push_back(t);
}
void Game::touchMove(int id,float x,float y){ for(auto&t:ui.touches) if(t.id==id&&t.down){ t.x=x/ui.scale; t.y=y/ui.scale; } }
void Game::touchUp(int id,float x,float y){ for(auto&t:ui.touches) if(t.id==id&&t.down){ t.x=x/ui.scale; t.y=y/ui.scale; t.down=false; t.released=true; } }

void Game::update(float dt){
    playTime+=dt;
    timeOfDay+=dt/2400.0f; if(timeOfDay>=1) timeOfDay-=1;
    // Halten auf der rechten Bildschirmhälfte = abbauen / schlagen (ohne Knopf)
    { const ItemDef&hd=itemDef(pl.inv.slot[pl.active].id); bool meleeLike=pl.inv.slot[pl.active].empty()||hd.cat==C_TOOL||hd.cat==C_MELEE||hd.cat==C_RES||hd.cat==C_AMMO;
      if(screen==SC_PLAY&&holdT>0&&meleeLike&&pl.boat<0) primaryAction(); }
    holdT=0;
    if(screen==SC_PLAY && attackHeld) primaryAction();
    updateC4(dt); updateArrows(dt);
    { ItemStack&hb=pl.inv.slot[pl.active]; if(screen==SC_PLAY&&pl.alive&&hb.id==I_BOW&&hb.ammo<=0&&!pl.reloading&&pl.fireCd<=0&&pl.inv.count(I_ARROW)>0) reload(); }
    if(screen==SC_PLAY && attackReq){ attackReq=false; }
    updatePlayer(dt);
    updateBoats(dt);
    if(!isClient()){ spawnAnimals(dt); updateAnimals(dt); }
    updateWorldState(dt);
    updateDeployables(dt);
    updateCrafting(dt);
    updateParticles(dt);
    updateAmbient(dt);
    hitMarker=std::max(0.0f,hitMarker-dt);
    for(auto&n:notices) n.t-=dt; while(!notices.empty()&&notices.front().t<=0) notices.erase(notices.begin());
    autosaveT+=dt; if(autosaveT>60&&pl.alive&&!isClient()){ autosaveT=0; save(); }
}

void Game::updateParticles(float dt){
    for(auto&p:particles){ p.v.y-=p.gravity*dt; p.v=p.v*(1-dt*1.5f); p.p+=p.v*dt; p.life-=dt; }
    particles.erase(std::remove_if(particles.begin(),particles.end(),[](const Particle&p){return p.life<=0;}),particles.end());
}

void Game::updateAmbient(float){
    float night=r.env.night;
    float wind=0.07f+0.08f*clampf((pl.pos.y-20)/60,0,1);   // deutlich leiser
    float birds=(1-night)*0.5f*world.forestMask(pl.pos.x,pl.pos.z)+0.1f*(1-night);
    float crick=night*0.45f;
    float wl=world.waterLevel(pl.pos.x,pl.pos.z); float water=0;
    if(wl>0.05f||pl.pos.y<6){ water=clampf(1.0f-(pl.pos.y-wl)/15.0f,0,1)*0.5f; }
    float target[4]={wind,birds,crick,water}; int ids[4]={S_WIND,S_BIRDS,S_CRICKETS,S_WATER};
    for(int i=0;i<4;i++){ if(ambient[i]<0) ambient[i]=g_audio.play(ids[i],target[i],1,0,true); else g_audio.setVoice(ambient[i],target[i],1,0); }
}

// ------------------------------------------------------------------ Licht & Tag/Nacht
void Game::setupEnvironment(){
    float t=timeOfDay; float a= t<0.8f ? t/0.8f*PI : PI+(t-0.8f)/0.2f*PI;
    float elev=std::sin(a);
    vec3 sun=normalize(vec3(std::cos(a),std::max(elev,-0.2f)*0.95f+0.05f,0.35f));
    float day=smoothstepf(-0.08f,0.18f,elev);
    float low=1-smoothstepf(0.05f,0.45f,elev);
    LightEnv&e=r.env;
    vec3 sunDay=lerp3(vec3(1.0f,0.92f,0.8f),vec3(1.0f,0.62f,0.38f),low*day);
    if(day>0.02f){ e.sunDir=sun; e.sunCol=sunDay*day*1.0f; }
    else { e.sunDir=normalize(vec3(-std::cos(a),0.6f,-0.3f)); e.sunCol=vec3(0.16f,0.19f,0.28f); }
    e.skyAmb=lerp3(vec3(0.1f,0.12f,0.2f),vec3(0.36f,0.4f,0.47f),day);
    e.groundAmb=lerp3(vec3(0.06f,0.07f,0.1f),vec3(0.22f,0.2f,0.17f),day);
    vec3 horDay=lerp3(vec3(0.66f,0.72f,0.78f),vec3(0.88f,0.62f,0.45f),low*day);
    e.skyTop=lerp3(vec3(0.03f,0.04f,0.09f),vec3(0.32f,0.48f,0.72f),day);
    e.skyHorizon=lerp3(vec3(0.07f,0.09f,0.14f),horDay,day);
    e.fogCol=lerp3(vec3(0.06f,0.08f,0.12f),lerp3(vec3(0.62f,0.68f,0.74f),vec3(0.78f,0.6f,0.5f),low*day),day);
    e.fogDensity=1.0f/(set.viewDist*0.62f);
    e.night=1-day; e.time=playTime+100;
}

// ------------------------------------------------------------------ Darstellung
void Game::updateCamera(vec3&eye,vec3&fwd){
    if(screen==SC_MAIN||(screen==SC_SETTINGS&&prevScreen==SC_MAIN)||(screen==SC_MANUAL&&!inGame)){
        menuCam+=frameDt*0.03f;
        vec3 c(318,0,560); eye=c+vec3(std::cos(menuCam)*70,0,std::sin(menuCam)*70); eye.y=world.height(eye.x,eye.z)+14;
        vec3 tgt=c+vec3(0,world.height(c.x,c.z)+4,0); fwd=normalize(tgt-eye); return;
    }
    if(pl.boat>=0){ const Boat&b=boats[pl.boat]; vec3 seat=b.pos+mat4::rotY(b.yaw).transformDir(vec3(0,1.5f,-0.7f)); eye=seat+vec3(0,0.85f,0); }
    else eye=pl.pos+vec3(0,1.62f,0);
    if(!pl.alive) eye=pl.pos+vec3(0,0.4f,0);
    fwd=vec3(std::sin(pl.yaw)*std::cos(pl.pitch),std::sin(pl.pitch),-std::cos(pl.yaw)*std::cos(pl.pitch));
}

void Game::render(){
    setupEnvironment();
    vec3 eye,fwd; updateCamera(eye,fwd);
    if(screen==SC_PLAY) findPrompt(eye,fwd);
    if(screen==SC_PLAY){ ItemStack&h=pl.inv.slot[pl.active]; const ItemDef&d=itemDef(h.id); if(!h.empty()&&(d.cat==C_BUILD||d.cat==C_DEPLOY)) computeGhost(eye,fwd); else ghostValid=false, ghost.type=255; }
    scene.update(frameDt,eye);
    // Schattenkarte rund um die Kamera
    if(set.shadows>0&&r.shadowFbo&&worldReady){ r.beginShadowPass(eye+vec3(fwd.x,0,fwd.z)*r.shadowRange*0.35f); scene.drawOpaque(eye); renderEntities(); renderPlayers(); r.endShadowPass(); }
    else r.shadowsReady=false;
    int sw=std::max(1,(int)(pxW*set.renderScale/100)), sh=std::max(1,(int)(pxH*set.renderScale/100));
    bool offscreen=set.renderScale<99;
    if(offscreen){ r.ensureTarget(sw,sh); glBindFramebuffer(GL_FRAMEBUFFER,r.fbo); glViewport(0,0,sw,sh); }
    else { glBindFramebuffer(GL_FRAMEBUFFER,screenFbo); glViewport(0,0,pxW,pxH); }
    perf.beginGpu();
    glClearColor(r.env.fogCol.x,r.env.fogCol.y,r.env.fogCol.z,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glEnable(GL_CULL_FACE); glCullFace(GL_BACK);
    r.stats.reset();
    renderWorld(eye,fwd);
    if(screen==SC_PLAY||screen==SC_INVENTORY||screen==SC_CONTAINER||screen==SC_PAUSE||screen==SC_MAP) if(pl.alive) renderViewmodel(eye,fwd);
    if(offscreen) r.blitToScreen(screenFbo,pxW,pxH);
    glViewport(0,0,pxW,pxH);
    ui.end(r);
    perf.endGpu();
    perf.markCpuDone();
    if(perf.wantFinishSample()){ double a=nowSeconds(); glFinish(); perf.setFinishSample((float)((nowSeconds()-a)*1000)); }
    perf.endFrame(frameDt);
}

void Game::renderWorld(const vec3&eye,const vec3&fwd){
    float aspect=(float)pxW/pxH;
    float fov=set.fov*PI/180/(aspect>1.6f?1.15f:1.0f); if(pl.aiming&&itemDef(pl.inv.slot[pl.active].id).scope&&screen==SC_PLAY) fov=14*PI/180;
    mat4 V=mat4::lookDir(eye,fwd,vec3(0,1,0)), P=mat4::perspective(fov,aspect,0.08f,set.viewDist+600);
    r.beginScene(V,P,eye);
    // Punktlichter (Feuer)
    std::vector<vec4> pls; std::vector<vec3> plc;
    for(auto&d:deploys) if(d.on&&(d.type==D_CAMPFIRE||d.type==D_FURNACE)&&length(d.pos-eye)<60&&pls.size()<3){ float fl=0.85f+0.15f*std::sin(playTime*13+d.pos.x); pls.push_back(vec4(d.pos+vec3(0,0.8f,0),9.0f)); plc.push_back(vec3(1.0f,0.55f,0.22f)*1.4f*fl); }
    if(pl.fireCd>0&&itemDef(pl.inv.slot[pl.active].id).cat==C_GUN&&pl.inv.slot[pl.active].id!=I_BOW&&pl.fireCd>itemDef(pl.inv.slot[pl.active].id).fireDelay-0.05f){ pls.push_back(vec4(eye+fwd*1.0f,7.0f)); plc.push_back(vec3(1.0f,0.75f,0.4f)*1.5f); }
    setPointLights(pls,plc);
    r.drawSky();
    scene.drawOpaque(eye);
    renderEntities();
    renderPlayers(); renderArrows();
    scene.drawWater(eye);
    r.drawParticles(particles);
    // Bauvorschau zuletzt (sonst überdeckt Wasser/Partikel die halbtransparente Vorschau)
    if(ghost.type!=255 && screen==SC_PLAY){
        r.beginMeshes();
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
        vec4 tint=ghostValid?vec4(0.5f,1.3f,0.5f,0.5f):vec4(1.4f,0.4f,0.35f,0.5f);
        if(ghostIsDeploy){ int it=pl.inv.slot[pl.active].id;
            if(it==I_DOOR) r.drawMesh(models.part[BP_DOOR][M_WOOD],mat4::translate(ghost.pos)*mat4::rotY(ghost.rot*PI*0.5f),tint);
            else { int dt= it==I_CAMPFIRE?D_CAMPFIRE: it==I_FURNACE?D_FURNACE: it==I_WOODBOX?D_BOX: D_SLEEPBAG; r.drawMesh(models.deploy[dt],mat4::translate(ghostDeployPos)*mat4::rotY(placeRot*PI*0.5f+pl.yaw),tint); } }
        else r.drawMesh(models.part[ghost.type][ghost.mat],mat4::translate(ghost.pos)*mat4::rotY(ghost.rot*PI*0.5f),tint);
        glDisable(GL_BLEND); glDepthMask(GL_TRUE);
    }
}

// ------------------------------------------------------------------ Andere Spieler (Mehrspieler)
void Game::renderPlayers(){
    if(remotes.empty()) return;
    r.beginMeshes();
    for(auto&rp:remotes){ if(length(rp.pos-r.camPos)>set.viewDist*0.8f) continue;
        vec4 cloth(0.42f,0.46f,0.35f,1), pants(1,1,1,1);
        if(rp.armor==I_ARMOR_LEATHER) cloth=vec4(0.62f,0.42f,0.26f,1); else if(rp.armor==I_ARMOR_WOOD) cloth=vec4(0.75f,0.58f,0.38f,1); else if(rp.armor==I_ARMOR_IRON) cloth=vec4(0.7f,0.73f,0.78f,1);
        mat4 base=mat4::translate(rp.pos)*mat4::rotY(rp.yaw);
        if(!rp.alive) base=base*mat4::translate(vec3(0,0.25f,0))*mat4::rotX(-PI*0.5f);
        float mv=clampf(rp.speed/4,0,1), sw=std::sin(rp.anim)*0.7f*mv;
        r.drawMesh(models.pLeg,base*mat4::translate(vec3(-0.11f,0.92f,0))*mat4::rotX(sw),pants);
        r.drawMesh(models.pLeg,base*mat4::translate(vec3(0.11f,0.92f,0))*mat4::rotX(-sw),pants);
        r.drawMesh(models.pTorso,base*mat4::translate(vec3(0,0.95f,0)),cloth);
        r.drawMesh(models.pHead,base*mat4::translate(vec3(0,1.6f,0))*mat4::rotX(-rp.pitch*0.5f));
        r.drawMesh(models.pArm,base*mat4::translate(vec3(-0.3f,1.52f,0))*mat4::rotX(-sw*0.8f),cloth);
        float armUp = rp.held? -1.25f+rp.pitch*0.6f : sw*0.8f; float swingA = rp.swing>0? -std::sin(rp.swing*PI)*1.2f : 0;
        mat4 rarm=base*mat4::translate(vec3(0.3f,1.52f,0))*mat4::rotX(armUp+swingA);
        r.drawMesh(models.pArm,rarm,cloth);
        if(rp.held>0&&rp.held<ITEM_COUNT){ const ItemDef&d=itemDef(rp.held); mat4 hand=rarm*mat4::translate(vec3(0,-0.66f,0.02f));
            if(d.cat==C_GUN) r.drawMesh(models.item[rp.held],hand*mat4::rotX(PI*0.5f)*mat4::rotY(PI));
            else r.drawMesh(models.item[rp.held],hand*mat4::rotX(PI*0.5f)*mat4::scale(vec3(d.cat==C_DEPLOY?0.6f:1.0f))); }
    }
}

void Game::renderEntities(){
    r.beginMeshes();
    vec3 cam=r.camPos;
    // Tiere
    for(auto&a:animals){ if(length(a.pos-cam)>set.viewDist*0.7f) continue; const AnimalModel&am=models.animal[a.type];
        if(!r.viewCone.sphereVisible(a.pos+vec3(0,am.height*0.5f,0),am.radius*2+1)) continue;
        mat4 base=mat4::translate(a.pos)*mat4::rotY(a.yaw);
        if(a.dead) base=base*mat4::translate(vec3(0,am.radius*0.35f,0))*mat4::rotZ(PI*0.5f)*mat4::translate(vec3(0,-am.height*0.45f,0));
        r.drawMesh(am.body,base,a.hitT>0?vec4(1.6f,0.7f,0.7f,1):vec4(1,1,1,1));
        float mv=a.dead?0:clampf(a.speed/3,0,1);
        for(int l=0;l<am.legCount;l++){ float ph=a.anim+(l==0||l==3?0:PI); float sw=std::sin(ph)*0.65f*mv;
            r.drawMesh(am.leg,base*mat4::translate(am.legPos[l])*mat4::rotX(sw)); }
    }
    // Gegenstände am Boden
    for(auto&g:ground){ if(length(g.pos-cam)>70) continue; if(!r.viewCone.sphereVisible(g.pos,0.5f)) continue;
        r.drawMesh(models.item[g.st.id],mat4::translate(g.pos)*mat4::rotY(g.rot)*mat4::scale(vec3(1.5f))); }
    // Platzierte Objekte
    for(auto&d:deploys){ if(length(d.pos-cam)>set.viewDist*0.6f) continue; if(!r.viewCone.sphereVisible(d.pos,1.5f)) continue;
        vec4 tint(1,1,1,1); if(d.type==D_FURNACE&&d.on) tint=vec4(1.25f,1.05f,0.9f,1);
        r.drawMesh(models.deploy[d.type],mat4::translate(d.pos)*mat4::rotY(d.rot),tint);
        if(!r.shadowPass&&d.on&&(d.type==D_CAMPFIRE||d.type==D_FURNACE)&&rng.f()<frameDt*30){ vec3 p=d.pos+(d.type==D_FURNACE?vec3(0,1.9f,0):vec3(0,0.15f,0));
            if(d.type==D_CAMPFIRE) emit(p,vec3(1.0f,0.55f,0.15f),1,0.4f,0.14f,0.7f,-1.5f,0.9f,-0.4f);
            emit(p+vec3(0,0.5f,0),vec3(0.35f,0.35f,0.35f),1,0.3f,0.2f,2.2f,-0.6f,0.35f,1.5f); }
    }
    // Airboats
    for(size_t i=0;i<boats.size();i++){ const Boat&b=boats[i]; if(length(b.pos-cam)>set.viewDist*0.8f) continue;
        mat4 m=mat4::translate(b.pos)*mat4::rotY(b.yaw)*mat4::rotX(-clampf(b.speed*0.004f,-0.05f,0.06f));
        r.drawMesh(models.airboat,m);
        r.drawMesh(models.airboatFan,m*mat4::translate(vec3(0,1.55f,-2.0f))*mat4::rotZ(b.fan)); }
    // Bauteile (instanziert)
    static std::vector<InstData> inst[BP_COUNT][M_COUNT];
    for(auto&a:inst) for(auto&v:a) v.clear();
    for(auto&p:parts){ if(dist2D(p.pos.x,p.pos.z,cam.x,cam.z)>set.viewDist) continue;
        InstData d; d.scale=1; d.sx=d.sy=1; d.r=d.g=d.b=d.a=255; d.rot=p.rot*PI*0.5f; d.x=p.pos.x; d.y=p.pos.y; d.z=p.pos.z;
        if(p.type==BP_DOOR&&p.open){ float ro=d.rot, rn=ro-PI*0.5f; vec3 h(-0.58f,0,0); vec3 a=mat4::rotY(ro).transformDir(h), b=mat4::rotY(rn).transformDir(h); d.x=p.pos.x+a.x-b.x; d.z=p.pos.z+a.z-b.z; d.rot=rn; }
        inst[p.type][p.mat].push_back(d); }
    r.beginInstanced(0);
    for(int t=0;t<BP_COUNT;t++) for(int m=0;m<M_COUNT;m++) if(!inst[t][m].empty()) r.drawInstanced(models.part[t][m],inst[t][m],0,(int)inst[t][m].size());
    // C4-Ladungen
    for(auto&c:charges){ float blink=std::fmod(c.t,1.0f)<0.15f?2.5f:1.0f; r.beginMeshes(); r.drawMesh(models.item[I_C4],mat4::translate(c.pos)*mat4::scale(vec3(1.4f)),vec4(blink,blink*0.8f,blink*0.8f,1)); }
}

void Game::renderViewmodel(const vec3&eye,const vec3&fwd){
    ItemStack&held=pl.inv.slot[pl.active];
    if(pl.boat>=0) return;
    if(pl.aiming&&itemDef(held.id).scope) return;   // durchs Zielfernrohr: keine Waffe im Bild
    glClear(GL_DEPTH_BUFFER_BIT);
    float aspect=(float)pxW/pxH;
    mat4 P=mat4::perspective(58*PI/180,aspect,0.02f,10);
    mat4 V=mat4::lookDir(eye,fwd,vec3(0,1,0));
    r.beginScene(V,P,eye); r.beginMeshes();
    vec3 right=normalize(cross(fwd,vec3(0,1,0))), up=cross(right,fwd);
    mat4 cam; cam.m[0]=right.x;cam.m[1]=right.y;cam.m[2]=right.z; cam.m[4]=up.x;cam.m[5]=up.y;cam.m[6]=up.z; cam.m[8]=-fwd.x;cam.m[9]=-fwd.y;cam.m[10]=-fwd.z; cam.m[12]=eye.x;cam.m[13]=eye.y;cam.m[14]=eye.z;
    float bx=std::sin(pl.bob)*0.012f, by=-std::fabs(std::cos(pl.bob))*0.014f;
    const ItemDef&d=itemDef(held.id);
    mat4 hand;
    float sw= d.swingTime>0&&pl.swingT>0 ? 1-pl.swingT/(held.empty()?0.55f:d.swingTime) : 0;
    if(held.empty()||d.cat==C_RES||d.cat==C_AMMO){
        // Faust / kleiner Rohstoff in der Hand
        float a=sw>0?std::sin(sw*PI):0;
        hand=mat4::translate(vec3(0.27f+bx,-0.27f+by,-0.42f-a*0.25f))*mat4::rotX(-0.2f);
        r.drawMesh(models.arm,cam*hand*mat4::rotY(-0.15f));
        if(!held.empty()) r.drawMesh(models.item[held.id],cam*hand*mat4::translate(vec3(0,0.03f,-0.05f))*mat4::scale(vec3(0.6f)));
        return;
    }
    if(held.id==I_BOW){
        float rl=pl.reloading? clampf(1-pl.reloadT/0.55f,0,1):1.0f, shot=pl.fireCd>0? clampf(pl.fireCd/d.fireDelay,0,1):0;
        float aimK=pl.aiming?1.0f:0.0f;
        vec3 pos(0.13f+bx-aimK*0.11f,-0.1f+by+aimK*0.03f,-0.6f-shot*0.04f);
        hand=mat4::translate(pos)*mat4::rotZ(0.42f-aimK*0.22f)*mat4::rotY(0.05f)*mat4::scale(vec3(0.6f));
        r.drawMesh(models.item[I_BOW],cam*hand);
        r.drawMesh(models.arm,cam*hand*mat4::translate(vec3(0.02f,-0.03f,0.05f))*mat4::rotY(-0.2f));
        if(held.ammo>0||pl.reloading){ float pull=rl*0.16f; // eingelegter Pfeil, Sehne gespannt
            r.drawMesh(models.item[I_ARROW],cam*hand*mat4::translate(vec3(-0.02f,0.0f,0.12f+pull-0.45f*(1-rl)))); }
        return;
    }
    if(d.cat==C_GUN){
        float rec=pl.recoil*0.25f;
        float rl=pl.reloading? std::sin(clampf(1-pl.reloadT/(held.id==I_RIFLE?2.3f:1.5f),0,1)*PI):0;
        float rlT= held.id==I_SNIPER?3.0f:(held.id==I_RIFLE?2.3f:1.5f); rl=pl.reloading? std::sin(clampf(1-pl.reloadT/rlT,0,1)*PI):0;
        vec3 pos = held.id!=I_PISTOL? vec3(0.19f+bx,-0.2f+by-rl*0.22f,-0.36f+rec*0.12f) : vec3(0.2f+bx,-0.19f+by-rl*0.2f,-0.38f+rec*0.1f);
        hand=mat4::translate(pos)*mat4::rotX(rec*0.12f-rl*0.7f)*mat4::rotZ(rl*0.4f)*mat4::rotY(0.03f);
        r.drawMesh(models.item[held.id],cam*hand);
        r.drawMesh(models.arm,cam*hand*mat4::translate(vec3(0,-0.04f,0.02f))*mat4::rotY(-0.25f));
        if(held.id!=I_PISTOL) r.drawMesh(models.arm,cam*hand*mat4::translate(vec3(-0.02f,0.0f,-0.42f))*mat4::rotY(0.9f)*mat4::rotX(0.2f));
        if(pl.fireCd>d.fireDelay-0.05f&&pl.fireCd>0){ glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE); r.drawMesh(models.muzzleFlash,cam*hand*mat4::translate(models.muzzle[held.id])*mat4::rotZ(rng.range(0,3.14f)),vec4(3,2.6f,1.8f,0.9f)); glDisable(GL_BLEND); }
        return;
    }
    if(d.cat==C_TOOL||d.cat==C_MELEE||d.cat==C_BUILD){
        // Werkzeug zeigt nach vorne (Klinge/Kopf voraus) und schlägt von oben nach vorne zu
        float a=-0.45f, push=0;
        if(sw>0){ if(sw<0.28f) a=lerpf(-0.45f,0.45f,sw/0.28f);
                  else if(sw<0.52f){ float t=(sw-0.28f)/0.24f; a=lerpf(0.45f,-1.55f,t*t); push=t; }
                  else { float t=(sw-0.52f)/0.48f; a=lerpf(-1.55f,-0.45f,t); push=1-t; } }
        hand=mat4::translate(vec3(0.3f+bx,-0.4f+by,-0.5f-push*0.18f));
        mat4 rot=mat4::rotX(a)*mat4::rotZ(0.12f)*mat4::rotY(PI*0.5f);
        r.drawMesh(models.item[held.id],cam*hand*rot*mat4::scale(vec3(0.85f)));
        r.drawMesh(models.arm,cam*hand*mat4::rotX(a*0.35f+0.25f)*mat4::translate(vec3(0,-0.02f,0.03f)));
        return;
    }
    // Nahrung, Medizin, Platzierbares
    float u=pl.useT>0?std::sin(clampf(pl.useT/1.0f,0,1)*PI):0;
    hand=mat4::translate(vec3(0.26f+bx-u*0.15f,-0.26f+by+u*0.12f,-0.45f+u*0.15f))*mat4::rotY(0.4f)*mat4::rotX(0.25f);
    float sc= d.cat==C_DEPLOY?0.55f:1.0f;
    r.drawMesh(models.item[held.id],cam*hand*mat4::scale(vec3(sc)));
    r.drawMesh(models.arm,cam*hand*mat4::translate(vec3(0,-0.02f,0.05f))*mat4::rotY(-0.3f));
}

void Game::onBack(){
    switch(screen){
        case SC_PLAY: screen=SC_PAUSE; break;
        case SC_PAUSE: case SC_INVENTORY: case SC_MAP: screen=SC_PLAY; break;
        case SC_CONTAINER: screen=SC_PLAY; openDeploy=-1; break;
        case SC_SETTINGS: saveSettings(); screen=prevScreen; break;
        case SC_MANUAL: screen=prevScreen; break;
        case SC_MAIN: saveSettings(); requestQuit(); break;
        case SC_NEWGAME: screen=newGameMulti?SC_LOBBY:SC_MAIN; if(newGameMulti) net.startDiscovery(); break;
        case SC_LOBBY: if(joining){ joining=false; net.close(); net.startDiscovery(); } else { net.stopDiscovery(); net.close(); screen=SC_MAIN; } break;
        case SC_KEYBOARD: screen=kbReturn; break;
        case SC_KEYPAD: if(!keypadSetMode) screen=keypadReturn; break;
        case SC_DEAD: case SC_LOADING: break;
        default: break;
    }
}
int Game::swapInterval()const{ return set.fpsLimit==0?2:(set.fpsLimit==1?1:0); }
