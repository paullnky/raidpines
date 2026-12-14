// Raidpines - Mehrspieler-Logik (Host maßgeblich für Welt, Tiere, Loot, Bauteile)
#include "game.h"
#include <cstdio>

enum MsgType : uint8_t {
    M_HELLO=1, M_WELCOME, M_PROPS_FULL, M_PLAYER, M_JOIN, M_LEAVE, M_TIME,
    M_PROP=10, M_GROUND_ADD, M_PICKUP, M_GROUND_DEL, M_PART_DEL, M_PART, M_DEP_ADD, M_DEP_DEL, M_CONT, M_GIVE,
    M_ANIMALS=20, M_ANIMAL_DMG, M_DROP, M_BOAT, M_CORPSE,
    M_C4=30, M_EXPLOSION,
    M_HURT=40, M_SHOT
};

static std::vector<std::pair<int,NetMsg>> g_pending;
static const Col RED_COL(0.95f,0.32f,0.25f);   // Nachrichten, die während des Weltaufbaus ankommen

static void wStack(NetWriter&w,const ItemStack&s){ w.v(s.id); w.v(s.count); w.v(s.ammo); }
static ItemStack rStack(NetMsg&m){ ItemStack s; s.id=m.v<uint16_t>(); s.count=m.v<int16_t>(); s.ammo=m.v<int16_t>(); if(s.id>=ITEM_COUNT) s.clear(); return s; }
static void wPart(NetWriter&w,const Part&p){ w.v(p.id); w.v(p.type); w.v(p.mat); w.v(p.rot); w.v(p.pos); w.v((uint8_t)p.open); w.v(p.gx); w.v(p.gz); w.v(p.code); w.str(p.owner); w.v((uint16_t)p.auth.size()); for(auto&a:p.auth) w.str(a); }
static Part rPart(NetMsg&m){ Part p; p.id=m.v<uint32_t>(); p.type=m.v<uint8_t>(); p.mat=m.v<uint8_t>(); p.rot=m.v<uint8_t>(); p.pos=m.v<vec3>(); p.open=m.v<uint8_t>()!=0; p.gx=m.v<int>(); p.gz=m.v<int>(); p.code=m.v<int>(); p.owner=m.str(); int n=m.v<uint16_t>(); for(int i=0;i<n&&i<64&&m.ok;i++) p.auth.push_back(m.str()); return p; }
static void wDep(NetWriter&w,const Deployable&d){ w.v(d.id); w.v(d.type); w.v(d.pos); w.v(d.rot); w.v((uint8_t)d.on); w.v(d.life); w.v((uint16_t)d.cont.slots.size()); for(auto&s:d.cont.slots) wStack(w,s); }
static Deployable rDep(NetMsg&m){ Deployable d; d.id=m.v<uint32_t>(); d.type=m.v<int>(); d.pos=m.v<vec3>(); d.rot=m.v<float>(); d.on=m.v<uint8_t>()!=0; d.life=m.v<float>(); int n=m.v<uint16_t>(); for(int i=0;i<n&&i<64&&m.ok;i++) d.cont.slots.push_back(rStack(m)); return d; }

// ------------------------------------------------------------------ Senden (wird aus der Spiellogik aufgerufen)
void Game::netProp(int idx){
    if(net.role==Net::NONE||idx<0) return; const Prop&p=world.props[idx];
    NetWriter w; w.v((uint32_t)idx); w.v((uint8_t)p.alive); w.v(p.hp);
    if(isHost()) net.broadcast(M_PROP,w); else net.send(0,M_PROP,w);
}
void Game::netGround(const GroundItem&g,bool add){
    if(!isHost()) return;
    NetWriter w; w.v(g.id); if(add){ wStack(w,g.st); w.v(g.pos); w.v(g.rot); net.broadcast(M_GROUND_ADD,w); } else net.broadcast(M_GROUND_DEL,w);
}
void Game::netPart(const Part&p,bool add){
    if(net.role==Net::NONE) return; (void)add;
    NetWriter w; wPart(w,p); if(isHost()) net.broadcast(M_PART,w); else net.send(0,M_PART,w);
}
void Game::netDeploy(const Deployable&d,bool add){
    if(net.role==Net::NONE) return;
    NetWriter w; if(add) wDep(w,d); else w.v(d.id);
    uint8_t t=add?M_DEP_ADD:M_DEP_DEL; if(isHost()) net.broadcast(t,w); else net.send(0,t,w);
}
void Game::netContainer(const Deployable&d){
    if(net.role==Net::NONE) return;
    NetWriter w; w.v(d.id); w.v((uint8_t)d.on); w.v((uint16_t)d.cont.slots.size()); for(auto&s:d.cont.slots) wStack(w,s);
    if(isHost()) net.broadcast(M_CONT,w); else net.send(0,M_CONT,w);
}
void Game::netGive(int peer,int item,int count,int ammo){ NetWriter w; w.v((uint16_t)item); w.v((int16_t)count); w.v((int16_t)ammo); net.send(peer,M_GIVE,w); }

void Game::netSendPlayer(){
    NetWriter w; int myId= isHost()?0:-1;
    w.v((int32_t)myId); w.v(pl.pos); w.v(pl.yaw); w.v(pl.pitch);
    w.v((uint16_t)pl.inv.slot[pl.active].id); w.v((uint16_t)pl.inv.armor.id); w.v(pl.hp); w.v((uint8_t)pl.alive); w.v((uint8_t)(pl.boat>=0));
    float sw= pl.swingT>0? 1-pl.swingT/std::max(0.3f,itemDef(pl.inv.slot[pl.active].id).swingTime):0; w.v(sw);
    w.str(set.playerName);
    if(isHost()) net.broadcast(M_PLAYER,w); else net.send(0,M_PLAYER,w);
}
void Game::netSendAnimals(){
    NetWriter w; uint16_t n=0; for(auto&a:animals) if(a.netId) n++; w.v(n);
    for(auto&a:animals){ if(!a.netId) continue; w.v(a.netId); w.v((uint8_t)a.type); w.v(a.pos); w.v(a.yaw); w.v(a.hp); w.v((uint8_t)a.dead); w.v(a.speed); w.v((uint8_t)(a.meat+a.leather+a.fat>0)); w.v(a.hitT); }
    net.broadcast(M_ANIMALS,w);
}

void Game::sendFullState(int peer){
    NetWriter w; w.v((int32_t)peer); w.v(worldSeed); w.v((int32_t)worldSize); w.v(timeOfDay); net.send(peer,M_WELCOME,w);
    NetWriter pw; uint32_t n=0; for(auto&p:world.props) if(!p.alive||p.hp<p.maxHp) n++; pw.v(n);
    for(size_t i=0;i<world.props.size();i++){ const Prop&p=world.props[i]; if(!p.alive||p.hp<p.maxHp){ pw.v((uint32_t)i); pw.v((uint8_t)p.alive); pw.v(p.hp); } }
    net.send(peer,M_PROPS_FULL,pw);
    for(auto&g:ground){ NetWriter x; x.v(g.id); wStack(x,g.st); x.v(g.pos); x.v(g.rot); net.send(peer,M_GROUND_ADD,x); }
    for(auto&p:parts){ NetWriter x; wPart(x,p); net.send(peer,M_PART,x); }
    for(auto&d:deploys){ NetWriter x; wDep(x,d); net.send(peer,M_DEP_ADD,x); }
    for(auto&rp:remotes){ if(rp.id==peer) continue; NetWriter x; x.v((int32_t)rp.id); x.str(rp.name); net.send(peer,M_JOIN,x); }
    NetWriter me; me.v((int32_t)0); me.str(set.playerName); net.send(peer,M_JOIN,me);
}

void Game::leaveGame(){
    net.close(); remotes.clear(); g_pending.clear(); joining=false;
    inGame=false; screen=SC_MAIN;
}

// ------------------------------------------------------------------ Empfang
void Game::netHandle(int peer,const NetMsg&mm){
    NetMsg m=mm;
    auto relay=[&](uint8_t t){ if(isHost()){ NetWriter w; w.b=m.data; net.broadcast(t,w,peer); } };
    switch(m.type){
    case M_HELLO: if(isHost()){
        std::string name=m.str(); std::string ver=m.str();
        RemotePlayer rp; rp.id=peer; rp.name=name; rp.pos=rp.tpos=pl.pos; remotes.push_back(rp);
        sendFullState(peer);
        NetWriter j; j.v((int32_t)peer); j.str(name); net.broadcast(M_JOIN,j,peer);
        notify(name+" ist beigetreten",Col(0.6f,1,0.6f)); } break;
    case M_WELCOME: if(isClient()){
        int myId=m.v<int32_t>(); uint32_t sd=m.v<uint32_t>(); int sz=m.v<int32_t>(); float tod=m.v<float>(); (void)myId;
        joining=false; timeOfDay=tod; beginWorld(sd,sz,false); } break;
    case M_PROPS_FULL: { uint32_t n=m.v<uint32_t>(); for(uint32_t i=0;i<n&&m.ok;i++){ uint32_t idx=m.v<uint32_t>(); uint8_t al=m.v<uint8_t>(); float hp=m.v<float>(); if(idx<world.props.size()){ world.props[idx].alive=al; world.props[idx].hp=hp; world.props[idx].respawnTimer=600; } } } break;
    case M_JOIN: { int id=m.v<int32_t>(); std::string nm=m.str(); bool have=false; for(auto&rp:remotes) if(rp.id==id){ rp.name=nm; have=true; }
        if(!have){ RemotePlayer rp; rp.id=id; rp.name=nm; rp.pos=rp.tpos=vec3(0,-100,0); remotes.push_back(rp); notify(nm+" ist im Spiel",Col(0.6f,1,0.6f)); } } break;
    case M_LEAVE: { int id=m.v<int32_t>(); for(size_t i=0;i<remotes.size();i++) if(remotes[i].id==id){ notify(remotes[i].name+" hat das Spiel verlassen"); remotes.erase(remotes.begin()+i); break; } } break;
    case M_TIME: if(isClient()) timeOfDay=m.v<float>(); break;
    case M_PLAYER: {
        int id=m.v<int32_t>(); if(isHost()) id=peer;          // Host vertraut nur der Verbindung
        vec3 pos=m.v<vec3>(); float yaw=m.v<float>(), pitch=m.v<float>(); int held=m.v<uint16_t>(), armor=m.v<uint16_t>(); float hp=m.v<float>(); bool alive=m.v<uint8_t>()!=0, boat=m.v<uint8_t>()!=0; float sw=m.v<float>(); std::string nm=m.str();
        if(!m.ok) break;
        RemotePlayer*rp=nullptr; for(auto&r2:remotes) if(r2.id==id) rp=&r2;
        if(!rp){ RemotePlayer n; n.id=id; n.name=nm; n.pos=pos; remotes.push_back(n); rp=&remotes.back(); }
        if(length(rp->tpos-pos)>30) rp->pos=pos;
        rp->tpos=pos; rp->tyaw=yaw; rp->pitch=pitch; rp->held=held; rp->armor=armor; rp->hp=hp; rp->alive=alive; rp->inBoat=boat; rp->swing=sw; if(!nm.empty()) rp->name=nm;
        if(isHost()){ NetWriter w; w.v((int32_t)id); w.v(pos); w.v(yaw); w.v(pitch); w.v((uint16_t)held); w.v((uint16_t)armor); w.v(hp); w.v((uint8_t)alive); w.v((uint8_t)boat); w.v(sw); w.str(rp->name); net.broadcast(M_PLAYER,w,peer); }
        break; }
    case M_PROP: { uint32_t idx=m.v<uint32_t>(); uint8_t al=m.v<uint8_t>(); float hp=m.v<float>(); if(!m.ok||idx>=world.props.size()) break;
        Prop&p=world.props[idx]; bool wasAlive=p.alive; p.alive=al; p.hp=std::min(p.hp,hp); if(al&&!wasAlive) p.hp=hp; if(!al) { p.alive=false; if(p.respawnTimer<=0) p.respawnTimer=propIsNode(p.type)?720:600; }
        relay(M_PROP); break; }
    case M_GROUND_ADD: if(isClient()){ GroundItem g; g.id=m.v<uint32_t>(); g.st=rStack(m); g.pos=m.v<vec3>(); g.rot=m.v<float>(); g.life=1e9f; int i=groundById(g.id); if(i>=0) ground[i]=g; else ground.push_back(g); } break;
    case M_GROUND_DEL: if(isClient()){ int i=groundById(m.v<uint32_t>()); if(i>=0) ground.erase(ground.begin()+i); } break;
    case M_PICKUP: if(isHost()){ uint32_t id=m.v<uint32_t>(); int i=groundById(id); if(i<0) break;
        GroundItem g=ground[i]; netGive(peer,g.st.id,g.st.count,g.st.ammo);
        if(g.spawn>=0){ lootItem[g.spawn]=-1; lootTimer[g.spawn]=rng.range(300,540); }
        netGround(g,false); ground.erase(ground.begin()+i); for(auto&li:lootItem) if(li>i) li--; } break;
    case M_GIVE: if(isClient()){ int id=m.v<uint16_t>(); int c=m.v<int16_t>(); int a=m.v<int16_t>(); if(m.ok&&id>0&&id<ITEM_COUNT) giveItem(id,c,a); } break;
    case M_DROP: if(isHost()){ ItemStack s=rStack(m); vec3 p=m.v<vec3>(); if(!s.empty()){ GroundItem g; g.st=s; g.pos=vec3(p.x,groundAt(p.x,p.z,p.y+0.5f)+0.02f,p.z); g.rot=rng.range(0,6.28f); g.life=900; g.id=newId(); ground.push_back(g); netGround(g,true); } } break;
    case M_PART: { Part p=rPart(m); if(!m.ok||p.type>=BP_COUNT) break;
        if(isHost()&&p.id==0){ p.id=newId(); parts.push_back(p); rebuildPartBoxes(); NetWriter w; wPart(w,p); net.broadcast(M_PART,w); break; }
        int i=partById(p.id); if(i>=0) parts[i]=p; else parts.push_back(p); rebuildPartBoxes();
        if(isHost()){ NetWriter w; wPart(w,p); net.broadcast(M_PART,w,peer); }
        break; }
    case M_PART_DEL: { uint32_t id=m.v<uint32_t>(); int i=partById(id); if(i>=0){ parts.erase(parts.begin()+i); rebuildPartBoxes(); } relay(M_PART_DEL); break; }
    case M_DEP_ADD: { Deployable d=rDep(m); if(!m.ok) break;
        if(isHost()&&d.id==0){ d.id=newId(); if(d.type==D_LOOTBAG&&d.life<=0) d.life=1800; deploys.push_back(d); rebuildPartBoxes(); NetWriter w; wDep(w,d); net.broadcast(M_DEP_ADD,w); break; }
        int i=depById(d.id); if(i>=0){ d.fireVoice=deploys[i].fireVoice; deploys[i]=d; } else deploys.push_back(d); rebuildPartBoxes(); break; }
    case M_DEP_DEL: { uint32_t id=m.v<uint32_t>(); int i=depById(id); if(i>=0){ if(deploys[i].fireVoice>=0) g_audio.stop(deploys[i].fireVoice); if(openDeploy==i){ openDeploy=-1; if(screen==SC_CONTAINER) screen=SC_PLAY; } deploys.erase(deploys.begin()+i); rebuildPartBoxes(); } relay(M_DEP_DEL); break; }
    case M_CONT: { uint32_t id=m.v<uint32_t>(); bool on=m.v<uint8_t>()!=0; int n=m.v<uint16_t>(); std::vector<ItemStack> sl; for(int k=0;k<n&&k<64&&m.ok;k++) sl.push_back(rStack(m)); if(!m.ok) break;
        int i=depById(id); if(i>=0){ deploys[i].on=on; deploys[i].cont.slots=sl; } relay(M_CONT); break; }
    case M_ANIMALS: if(isClient()){
        int n=m.v<uint16_t>(); std::vector<Animal> na;
        for(int k=0;k<n&&m.ok;k++){ Animal a; a.netId=m.v<uint16_t>(); a.type=m.v<uint8_t>(); vec3 p=m.v<vec3>(); float yaw=m.v<float>(); a.hp=m.v<float>(); a.dead=m.v<uint8_t>()!=0; a.speed=m.v<float>(); bool loot=m.v<uint8_t>()!=0; a.hitT=m.v<float>();
            if(a.type>=A_COUNT) continue;
            a.meat=loot?1:0; a.state=a.dead?AS_DEAD:AS_WANDER; a.corpseT=100;
            Animal*old=nullptr; for(auto&o:animals) if(o.netId==a.netId) old=&o;
            if(old){ a.pos=old->pos; a.anim=old->anim; a.yaw=old->yaw; a.target=p; a.home=vec3(yaw,0,0); } else { a.pos=p; a.yaw=yaw; a.target=p; a.home=vec3(yaw,0,0); }
            na.push_back(a); }
        if(m.ok) animals=na; } break;
    case M_ANIMAL_DMG: if(isHost()){ uint16_t id=m.v<uint16_t>(); float dmg=m.v<float>(); for(size_t i=0;i<animals.size();i++) if(animals[i].netId==id&&!animals[i].dead){ damageAnimal((int)i,dmg,pl.pos); break; } } break;
    case M_CORPSE: if(isHost()){ uint16_t id=m.v<uint16_t>(); for(auto&a:animals) if(a.netId==id&&a.dead){ if(a.meat) netGive(peer,I_RAW_MEAT,a.meat,0); if(a.leather) netGive(peer,I_LEATHER,a.leather,0); if(a.fat) netGive(peer,I_FAT,a.fat,0); a.meat=a.leather=a.fat=0; a.corpseT=std::min(a.corpseT,20.0f); } } break;
    case M_BOAT: { uint16_t idx=m.v<uint16_t>(); vec3 p=m.v<vec3>(); float yaw=m.v<float>(), sp=m.v<float>(); if(!m.ok||idx>=boats.size()||(int)idx==pl.boat) break; boats[idx].pos=p; boats[idx].yaw=yaw; boats[idx].speed=sp; relay(M_BOAT); break; }
    case M_C4: { vec3 p=m.v<vec3>(); uint32_t pid=m.v<uint32_t>(); if(!m.ok) break; C4Charge c; c.pos=p; c.partId=pid; c.t=10; charges.push_back(c); relay(M_C4); break; }
    case M_EXPLOSION: if(isClient()){ vec3 p=m.v<vec3>(); uint32_t pid=m.v<uint32_t>(); for(size_t i=0;i<charges.size();i++) if(charges[i].partId==pid){ charges.erase(charges.begin()+i); break; } explode(p,pid); } break;
    case M_HURT: { int target=m.v<int32_t>(); float dmg=m.v<float>(); bool bleed=m.v<uint8_t>()!=0; std::string who=m.str(); if(!m.ok) break;
        if(isHost()&&target!=0){ NetWriter w; w.b=m.data; net.send(target,M_HURT,w); break; }   // weiterleiten
        if(pl.alive){ bool wasAlive=pl.alive; damagePlayer(dmg,bleed); if(wasAlive&&!pl.alive) notify("Getötet von "+who,RED_COL); }
        break; }
    case M_SHOT: { uint8_t item=m.v<uint8_t>(); vec3 p=m.v<vec3>(); if(!m.ok) break; if(item==I_BOW){ vec3 v=m.v<vec3>(); if(m.ok){ Arrow a; a.pos=p; a.vel=v; a.local=false; arrows.push_back(a); sound3D(S_BOW,p,0.8f); } relay(M_SHOT); break; } sound3D(item==I_PISTOL?S_SHOT_PISTOL:S_SHOT_RIFLE,p,0.9f,item==I_SNIPER?0.7f:1.0f); relay(M_SHOT); break; }
    }
}

// ------------------------------------------------------------------ Pro Bild
void Game::netUpdate(float dt){
    if(net.role==Net::NONE&&screen!=SC_LOBBY) return;
    std::vector<std::pair<int,NetMsg>> in;
    net.poll(in);
    if(isClient()&&net.connected&&joining&&!helloSent){ NetWriter w; w.str(set.playerName); w.str(RAIDPINES_VERSION); net.send(0,M_HELLO,w); helloSent=true; }
    if(isClient()&&!net.connected&&!net.connecting&&inGame){ leaveGame(); notify("Verbindung zum Host verloren",RED_COL); return; }
    if(isClient()&&!net.error.empty()&&!net.connected){ std::string e=net.error; leaveGame(); notify(e,RED_COL); return; }
    for(auto&pm:in){
        // Während die Welt aufgebaut wird: Nachrichten puffern (außer WELCOME)
        if(isClient()&&(screen==SC_LOADING||!worldReady||!inGame)&&pm.second.type!=M_WELCOME){ g_pending.push_back(pm); continue; }
        netHandle(pm.first,pm.second);
    }
    if(isClient()&&inGame&&!g_pending.empty()){ auto q=g_pending; g_pending.clear(); for(auto&pm:q) netHandle(pm.first,pm.second); }
    if(isHost()){
        for(int id:net.joined) logMsg("Neue Verbindung %d",id);
        for(int id:net.left){ for(size_t i=0;i<remotes.size();i++) if(remotes[i].id==id){ notify(remotes[i].name+" hat das Spiel verlassen"); remotes.erase(remotes.begin()+i); break; }
            NetWriter w; w.v((int32_t)id); net.broadcast(M_LEAVE,w); }
        net.joined.clear(); net.left.clear();
    }
    if(!inGame) return;
    // Mitspieler weich bewegen
    for(auto&rp:remotes){ vec3 d=rp.tpos-rp.pos; float l=length(vec3(d.x,0,d.z)); rp.speed=lerpf(rp.speed,l/std::max(dt,0.001f)*0.25f,0.2f); rp.pos=rp.pos+d*std::min(1.0f,dt*12);
        float dy=rp.tyaw-rp.yaw; while(dy>PI)dy-=2*PI; while(dy<-PI)dy+=2*PI; rp.yaw+=dy*std::min(1.0f,dt*12); rp.anim+=rp.speed*dt*2.2f; }
    // Tiere beim Client interpolieren
    if(isClient()) for(auto&a:animals){ vec3 d=a.target-a.pos; a.pos=a.pos+d*std::min(1.0f,dt*8); float ty=a.home.x; float dy=ty-a.yaw; while(dy>PI)dy-=2*PI; while(dy<-PI)dy+=2*PI; a.yaw+=dy*std::min(1.0f,dt*8);
        a.anim+=a.speed*dt*(a.type==A_CHICKEN?9:(a.type==A_BEAR?2.6f:3.6f)); a.hitT=std::max(0.0f,a.hitT-dt); }
    netSendT+=dt; if(netSendT>=0.066f){ netSendT=0; netSendPlayer();
        if(pl.boat>=0){ const Boat&b=boats[pl.boat]; NetWriter w; w.v((uint16_t)pl.boat); w.v(b.pos); w.v(b.yaw); w.v(b.speed); isHost()?net.broadcast(M_BOAT,w):net.send(0,M_BOAT,w); } }
    if(isHost()){
        animalSyncT+=dt; if(animalSyncT>=0.1f){ animalSyncT=0; netSendAnimals(); }
        timeSyncT+=dt; if(timeSyncT>=5){ timeSyncT=0; NetWriter w; w.v(timeOfDay); net.broadcast(M_TIME,w); }
    }
}
