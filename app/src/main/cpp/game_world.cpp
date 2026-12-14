// Raidpines - Tiere, Airboats, Loot, Öfen, Crafting, Bauen, Speichern
#include "game.h"
#include <cstdio>

extern std::vector<int> g_partBoxOwner;

// ------------------------------------------------------------------ Tierwerte
struct AnimalStats { float walk, run, aggro, attackRange, dmg, cd, hp; const char* name; };
static const AnimalStats AST[A_COUNT]={
    {1.7f,8.0f,30,1.9f,12,1.1f,100,"Wolf"},     // greift an, schneller als der Spieler
    {1.4f,7.2f,22,2.6f,25,1.7f,260,"Bär"},      // sehr stark, etwas langsamer
    {1.3f,6.6f,9,1.8f,10,1.3f,90,"Wildschwein"},// greift nur aus der Nähe oder gereizt an
    {0.9f,5.0f,0,0,0,0,20,"Huhn"},              // harmlos, flieht
};

void Game::spawnAnimals(float dt){
    spawnTimer-=dt; if(spawnTimer>0) return; spawnTimer=2.5f;
    if(!pl.alive) return;
    int cnt[A_COUNT]={0,0,0,0};
    for(auto&a:animals) if(!a.dead&&length(a.pos-pl.pos)<220) cnt[a.type]++;
    bool night=r.env.night>0.5f;
    int cap[A_COUNT]={night?5:3,2,4,5};
    for(int tries=0;tries<4;tries++){
        float ang=rng.range(0,6.28f), d=rng.range(85,160);
        float x=pl.pos.x+std::cos(ang)*d, z=pl.pos.z+std::sin(ang)*d;
        if(x<10||z<10||x>WORLD_SIZE-10||z>WORLD_SIZE-10) continue;
        float h=world.height(x,z); if(h<2||world.waterLevel(x,z)>h-0.3f||world.normal(x,z).y<0.8f) continue;
        if(world.distToRoad(x,z)<10) continue;
        float fm=world.forestMask(x,z);
        int type;
        float q=rng.f();
        if(fm>0.45f) type = q<0.45f?A_WOLF : q<0.65f?A_BEAR : q<0.9f?A_BOAR : A_CHICKEN;
        else if(h>35) type = q<0.4f?A_BEAR : q<0.7f?A_WOLF : A_BOAR;
        else type = q<0.45f?A_BOAR : q<0.85f?A_CHICKEN : A_WOLF;
        if(cnt[type]>=cap[type]) continue;
        int pack = type==A_WOLF? rng.irange(1,2) : (type==A_CHICKEN?rng.irange(1,3):1);
        for(int k=0;k<pack&&cnt[type]<cap[type];k++){
            Animal a; a.type=type; a.pos=vec3(x+rng.range(-3,3),0,z+rng.range(-3,3)); a.pos.y=world.height(a.pos.x,a.pos.z); a.home=a.pos;
            a.maxHp=a.hp=AST[type].hp; a.yaw=rng.range(0,6.28f); a.state=AS_WANDER; a.stateT=rng.range(1,5); a.target=a.pos; a.soundT=rng.range(5,20);
            animals.push_back(a); cnt[type]++;
        }
        break;
    }
}

void Game::updateAnimals(float dt){
    bool night=r.env.night>0.5f;
    for(size_t i=0;i<animals.size();i++){
        Animal&a=animals[i]; const AnimalStats&st=AST[a.type];
        if(a.dead){ a.corpseT-=dt; continue; }
        vec3 toP=pl.pos-a.pos; float dist=length(vec3(toP.x,0,toP.z));
        bool reachable = pl.alive && (pl.boat<0 || world.waterLevel(pl.pos.x,pl.pos.z)<world.height(pl.pos.x,pl.pos.z)+0.4f) && !pl.swimming;
        a.stateT-=dt; a.attackCd=std::max(0.0f,a.attackCd-dt); a.aggroT=std::max(0.0f,a.aggroT-dt);
        float aggro=st.aggro*(night&&a.type==A_WOLF?1.35f:1.0f);
        switch(a.state){
        case AS_IDLE: case AS_WANDER:
            if(a.type==A_CHICKEN){ if(dist<9&&pl.alive){ a.state=AS_FLEE; a.stateT=5; } }
            else if(reachable&&(dist<aggro||(a.aggroT>0&&dist<60))){ a.state=AS_CHASE; a.chaseT=0; if(dist<40) sound3D(a.type==A_WOLF?S_BOAR:(a.type==A_BEAR?S_BEAR:S_BOAR),a.pos,0.7f,a.type==A_WOLF?1.5f:1.0f); }
            if(a.stateT<=0){ a.stateT=rng.range(3,9); a.state=rng.f()<0.35f?AS_IDLE:AS_WANDER;
                for(int k=0;k<6;k++){ vec3 t=a.home+vec3(rng.range(-25,25),0,rng.range(-25,25)); if(world.waterLevel(t.x,t.z)<world.height(t.x,t.z)-0.2f){ a.target=t; break; } } }
            break;
        case AS_CHASE:
            a.chaseT+=dt; a.target=pl.pos;
            if(!reachable||dist>aggro*2.6f+20||a.chaseT>35){ a.state=AS_WANDER; a.home=a.pos; a.stateT=2; break; }
            if(dist<st.attackRange&&a.attackCd<=0&&std::fabs(toP.y)<2.2f){ a.attackCd=st.cd; damagePlayer(st.dmg,a.type!=A_CHICKEN);
                sound3D(a.type==A_BEAR?S_BEAR:S_BOAR,a.pos,0.8f,a.type==A_WOLF?1.6f:(a.type==A_BEAR?1.0f:1.2f)); }
            break;
        case AS_FLEE:
            a.target=a.pos-normalize(vec3(toP.x,0,toP.z))*10.0f;
            if(a.stateT<=0){ a.state=AS_WANDER; a.home=a.pos; }
            break;
        }
        // Bewegung
        vec3 d=a.target-a.pos; d.y=0; float dl=length(d);
        float want=0;
        if(a.state==AS_CHASE) want= dist<st.attackRange*0.8f?0:st.run;
        else if(a.state==AS_FLEE) want=st.run;
        else if(a.state==AS_WANDER&&dl>1.0f) want=st.walk;
        a.speed+=(want-a.speed)*std::min(1.0f,dt*4);
        if(dl>0.01f){ float ty=std::atan2(d.x,d.z); float dy=ty-a.yaw; while(dy>PI)dy-=2*PI; while(dy<-PI)dy+=2*PI; a.yaw+=clampf(dy,-dt*5,dt*5); }
        vec3 fw(std::sin(a.yaw),0,std::cos(a.yaw));
        vec3 np=a.pos+fw*a.speed*dt;
        if(world.waterLevel(np.x,np.z)>world.height(np.x,np.z)+0.5f){ np=a.pos; a.speed=0; if(a.state==AS_WANDER) a.stateT=0; }
        collideAll(np,models.animal[a.type].radius*0.6f,1.0f,false);
        np.y=groundAt(np.x,np.z,a.pos.y+0.5f);
        a.pos=np; a.anim+=a.speed*dt*(a.type==A_CHICKEN?9:(a.type==A_BEAR?2.6f:3.6f));
        // Laute
        a.soundT-=dt;
        if(a.soundT<=0&&dist<90){ a.soundT=rng.range(8,22);
            if(a.type==A_WOLF&&(night||a.state==AS_CHASE)) sound3D(S_WOLF,a.pos,0.8f,rng.range(0.9f,1.1f));
            else if(a.type==A_BEAR) sound3D(S_BEAR,a.pos,0.7f,rng.range(0.85f,1.05f));
            else if(a.type==A_BOAR) sound3D(S_BOAR,a.pos,0.6f,rng.range(0.9f,1.2f));
            else if(a.type==A_CHICKEN) sound3D(S_CHICKEN,a.pos,0.5f,rng.range(0.9f,1.2f)); }
    }
    // weit entfernte oder verweste Tiere entfernen
    animals.erase(std::remove_if(animals.begin(),animals.end(),[&](const Animal&a){ return (a.dead&&a.corpseT<=0) || length(a.pos-pl.pos)>240; }),animals.end());
}

// ------------------------------------------------------------------ Airboat
void Game::updateBoats(float dt){
    for(size_t i=0;i<boats.size();i++){
        Boat&b=boats[i]; bool driven=(int)i==pl.boat;
        float wl=world.waterLevel(b.pos.x,b.pos.z), h=world.height(b.pos.x,b.pos.z);
        bool onWater=wl-h>0.35f;
        float thr=driven?clampf(moveInput.y,-0.5f,1):0, steer=driven?clampf(moveInput.x,-1,1):0;
        float maxS=onWater?17.0f:3.5f;
        b.speed+=thr*(onWater?7.5f:3.0f)*dt;
        b.speed-=b.speed*(onWater?0.35f:2.5f)*dt;
        b.speed=clampf(b.speed,-5,maxS);
        float turn=steer*1.5f*clampf(std::fabs(b.speed)/4+0.25f,0,1)*(b.speed>=-0.1f?1:-1);
        b.yaw+=turn*dt;
        vec3 fw(std::sin(b.yaw),0,std::cos(b.yaw));
        vec3 np=b.pos+fw*b.speed*dt;
        vec3 before=np; collideAll(np,1.4f,1.5f,false);
        if(length(np-before)>0.02f) b.speed*=0.6f;
        float nwl=world.waterLevel(np.x,np.z), nh=world.height(np.x,np.z);
        float ty= (nwl-nh>0.35f)? nwl-0.08f+std::sin(playTime*1.7f+i)*0.04f : nh+0.05f;
        np.y+= (ty-np.y)*std::min(1.0f,dt*6);
        b.pos=np;
        float fanSpeed=driven?(6+std::fabs(thr)*30):0;
        b.fan+=fanSpeed*dt;
        if(driven){
            if(b.voice<0) b.voice=g_audio.play(S_AIRBOAT,0.5f,0.8f,0,true);
            g_audio.setVoice(b.voice,0.35f+0.45f*std::fabs(thr),0.75f+0.5f*std::fabs(thr)+std::fabs(b.speed)*0.01f,0);
            pl.pos=b.pos+mat4::rotY(b.yaw).transformDir(vec3(0,1.5f,-0.7f)); pl.vel=vec3(0,0,0);
            if(onWater&&std::fabs(b.speed)>4&&rng.f()<dt*20) emit(b.pos-fw*2.4f+vec3(0,0.2f,0),vec3(0.85f,0.9f,0.92f),2,2,0.2f,0.8f,4,0.5f,1.5f);
        } else if(b.voice>=0){ g_audio.stop(b.voice); b.voice=-1; }
    }
}

// ------------------------------------------------------------------ Welt-Zustand (Respawns, Loot)
void Game::updateWorldState(float dt){
    for(auto&p:world.props) if(!p.alive){ p.respawnTimer-=dt;
        if(p.respawnTimer<=0 && dist2D(p.x,p.z,pl.pos.x,pl.pos.z)>40){ p.alive=true; p.hp=p.maxHp; } }
    // Loot am Boden nachfüllen, wenn der Spieler weit genug weg ist
    for(size_t s=0;s<world.lootSpawns.size();s++){
        if(lootItem[s]>=0) continue;
        lootTimer[s]-=dt; if(lootTimer[s]>0) continue;
        const LootSpawn&ls=world.lootSpawns[s];
        if(length(ls.pos-pl.pos)<45&&playTime>5){ lootTimer[s]=20; continue; }
        GroundItem g; g.st=rollLoot(ls.table,rng); g.pos=ls.pos+vec3(0,0.02f,0); g.rot=rng.range(0,6.28f); g.spawn=(int)s; g.life=1e9f;
        ground.push_back(g); lootItem[s]=(int)ground.size()-1;
    }
    // fallen gelassene Gegenstände verschwinden nach einiger Zeit
    for(size_t i=0;i<ground.size();){
        if(ground[i].spawn<0){ ground[i].life-=dt; if(ground[i].life<=0){ ground.erase(ground.begin()+i); for(auto&li:lootItem) if(li>(int)i) li--; continue; } }
        i++;
    }
}

// ------------------------------------------------------------------ Öfen, Lagerfeuer, Beutel
void Game::updateDeployables(float dt){
    for(size_t i=0;i<deploys.size();i++){
        Deployable&d=deploys[i];
        if(d.type==D_LOOTBAG){ d.life-=dt; bool empty=true; for(auto&s:d.cont.slots) if(!s.empty()) empty=false;
            if(d.life<=0||(empty&&openDeploy!=(int)i)){ if(openDeploy==(int)i){ screen=SC_PLAY; openDeploy=-1; } deploys.erase(deploys.begin()+i); if(openDeploy>(int)i) openDeploy--; i--; } continue; }
        if(!d.on){ if(d.fireVoice>=0){ g_audio.stop(d.fireVoice); d.fireVoice=-1; } continue; }
        auto take=[&](int id)->bool{ for(auto&s:d.cont.slots) if(s.id==id&&s.count>0){ if(--s.count<=0) s.clear(); return true; } return false; };
        auto has=[&](int id)->bool{ for(auto&s:d.cont.slots) if(s.id==id&&s.count>0) return true; return false; };
        bool work = d.type==D_FURNACE? has(I_METAL_ORE) : has(I_RAW_MEAT);
        if(d.fuel<=0){
            if(d.type==D_FURNACE&&take(I_COAL)) d.fuel=5; else if(take(I_WOOD)) d.fuel= d.type==D_FURNACE?1.5f:4.0f;
            else { d.on=false; continue; }
        }
        d.fuel-=dt*(work?0.0f:0.04f); // brennt leer langsam weiter
        if(work){ d.prog+=dt;
            float need= d.type==D_FURNACE?2.0f:5.0f;
            if(d.prog>=need){ d.prog=0;
                if(d.type==D_FURNACE){ take(I_METAL_ORE); if(d.cont.add(I_METAL,1)>0) dropStack(ItemStack{I_METAL,1,0},d.pos+vec3(0,0.5f,0)); }
                else { take(I_RAW_MEAT); if(d.cont.add(I_COOKED_MEAT,1)>0) dropStack(ItemStack{I_COOKED_MEAT,1,0},d.pos+vec3(0,0.5f,0)); }
                d.fuel-=1;
            } }
        // Geräusch
        float dist=length(d.pos-pl.pos);
        if(dist<25){ float v=0.5f/(1+dist*0.25f); if(d.fireVoice<0) d.fireVoice=g_audio.play(S_FIRE,v,1,0,true); else g_audio.setVoice(d.fireVoice,v,1,0); }
        else if(d.fireVoice>=0){ g_audio.stop(d.fireVoice); d.fireVoice=-1; }
    }
}

void Game::updateCrafting(float dt){
    if(craftQueue.empty()) return;
    CraftJob&j=craftQueue.front(); j.t-=dt;
    if(j.t<=0){ const Recipe&r2=recipes()[j.recipe]; giveItem(r2.out,r2.outCount,itemDef(r2.out).cat==C_GUN?0:0); g_audio.play(S_CRAFT,0.6f); craftQueue.erase(craftQueue.begin()); }
}

// ------------------------------------------------------------------ Bauen
void Game::rebuildPartBoxes(){
    partBoxes.clear(); g_partBoxOwner.clear();
    std::vector<std::pair<vec3,vec3>> lb;
    for(size_t i=0;i<parts.size();i++){ const Part&p=parts[i];
        if(p.type==BP_DOOR&&p.open) continue;
        ::partBoxes((int)p.type,lb);
        mat4 xf=mat4::translate(p.pos)*mat4::rotY(p.rot*PI*0.5f);
        for(auto&b:lb){ vec3 a=xf.transformPoint(b.first), c=xf.transformPoint(b.second); AABB bb;
            bb.mn=vec3(std::min(a.x,c.x),std::min(a.y,c.y),std::min(a.z,c.z)); bb.mx=vec3(std::max(a.x,c.x),std::max(a.y,c.y),std::max(a.z,c.z));
            partBoxes.push_back(bb); g_partBoxOwner.push_back((int)i); }
    }
    // Kisten und Öfen blockieren ebenfalls
    for(auto&d:deploys){ if(d.type==D_BOX||d.type==D_FURNACE){ float hw=d.type==D_BOX?0.5f:0.55f, hh=d.type==D_BOX?0.67f:1.3f; AABB bb; bb.mn=d.pos+vec3(-hw,0,-hw); bb.mx=d.pos+vec3(hw,hh,hw); partBoxes.push_back(bb); g_partBoxOwner.push_back(-1); } }
}

bool Game::partAt(int type,const vec3&pos,float tol){
    for(auto&p:parts){ bool same = (type==BP_WALL||type==BP_WINDOW||type==BP_DOORWAY) ? (p.type==BP_WALL||p.type==BP_WINDOW||p.type==BP_DOORWAY) :
                                   (type==BP_FOUNDATION||type==BP_FLOOR) ? (p.type==BP_FOUNDATION||p.type==BP_FLOOR) : p.type==type;
        if(same&&length(p.pos-pos)<tol) return true; }
    return false;
}

void Game::computeGhost(const vec3&eye,const vec3&fwd){
    ghostValid=false; ghostIsDeploy=false; ghost.type=255; ghostDoorTarget=-1;
    const ItemDef&d=itemDef(pl.inv.slot[pl.active].id);
    if(d.cat==C_DEPLOY){
        ghostIsDeploy=true; ghost.type=0;
        int it=pl.inv.slot[pl.active].id;
        if(it==I_DOOR){ // in einen Türrahmen setzen
            float best=4.0f;
            for(size_t i=0;i<parts.size();i++) if(parts[i].type==BP_DOORWAY){ vec3 c=parts[i].pos+vec3(0,1.2f,0); vec3 oc=c-eye; float t=dot(oc,fwd); if(t<0||t>5) continue; float dd=length(eye+fwd*t-c); if(dd<1.2f&&t<best){ best=t; ghostDoorTarget=(int)i; } }
            if(ghostDoorTarget>=0){ ghost.pos=parts[ghostDoorTarget].pos; ghost.rot=parts[ghostDoorTarget].rot; ghostValid=!partAt(BP_DOOR,ghost.pos,0.3f); }
            else { ghost.type=255; ghostIsDeploy=false; }
            return;
        }
        RayHit h; int an,pa,de,gi,bo;
        if(rayAll(eye,fwd,5.0f,h,an,pa,de,gi,bo)&&an<0&&de<0&&bo<0){
            vec3 p=h.point; ghostDeployPos=p;
            float gy=groundAt(p.x,p.z,p.y+0.3f); ghostDeployPos.y=gy;
            ghostValid = std::fabs(gy-p.y)<0.4f && world.waterLevel(p.x,p.z)<gy-0.1f && (pa>=0||world.normal(p.x,p.z).y>0.8f);
        }
        return;
    }
    if(d.cat!=C_BUILD) return;
    ghost.mat=(uint8_t)buildMat; ghost.type=(uint8_t)buildType; ghost.rot=0; ghost.open=false;
    const float C=3.0f;
    if(buildType==BP_FOUNDATION){
        RayHit h; if(!world.raycast(eye,fwd,9.0f,h,false)||h.kind!=RayHit::TERRAIN){ ghost.type=255; return; }
        int gx=(int)std::floor(h.point.x/C), gz=(int)std::floor(h.point.z/C);
        float cx=gx*C+1.5f, cz=gz*C+1.5f;
        float hc[4]={world.height(gx*C,gz*C),world.height(gx*C+C,gz*C),world.height(gx*C,gz*C+C),world.height(gx*C+C,gz*C+C)};
        float mx=std::max(std::max(hc[0],hc[1]),std::max(hc[2],hc[3])), mn=std::min(std::min(hc[0],hc[1]),std::min(hc[2],hc[3]));
        float y=mx+0.15f;
        for(auto&p:parts) if(p.type==BP_FOUNDATION){ int dx=std::abs(p.gx-gx), dz=std::abs(p.gz-gz); if(dx+dz==1&&std::fabs(p.pos.y-y)<1.3f&&p.pos.y-mn<1.55f&&p.pos.y>=mx-0.3f){ y=p.pos.y; break; } }
        ghost.pos=vec3(cx,y,cz); ghost.gx=gx; ghost.gz=gz;
        bool ok = y-mn<1.55f && !partAt(BP_FOUNDATION,ghost.pos,1.0f) && world.waterLevel(cx,cz)<mn;
        if(ok){ for(auto&b:world.boxes) if(b.mx.x>gx*C&&b.mn.x<gx*C+C&&b.mx.z>gz*C&&b.mn.z<gz*C+C&&b.mx.y>y-1.5f&&b.mn.y<y+3) { ok=false; break; } }
        if(ok){ std::vector<int> ids; world.propsNear(cx,cz,3,ids); for(int id:ids){ const Prop&p=world.props[id]; if(!p.alive) continue; if((p.type<=P_DEADTREE||propIsNode(p.type)||p.type==P_BOULDER)&&std::fabs(p.x-cx)<1.9f&&std::fabs(p.z-cz)<1.9f){ ok=false; break; } } }
        ghostValid=ok; return;
    }
    if(buildType==BP_WALL||buildType==BP_WINDOW||buildType==BP_DOORWAY||buildType==BP_STAIRS){
        // Zielpunkt auf der Ebene jedes nahen Untergrunds (Fundament/Decke) bestimmen, nächste passende Kante wählen
        float best=1e9f; bool found=false;
        for(auto&s:parts){ if(s.type!=BP_FOUNDATION&&s.type!=BP_FLOOR) continue; if(length(s.pos-eye)>14) continue;
            if(std::fabs(fwd.y)<1e-4f) continue; float t=(s.pos.y-eye.y)/fwd.y; if(t<0.2f||t>10) continue;
            vec3 q=eye+fwd*t;
            if(buildType==BP_STAIRS){ float d=std::max(std::fabs(q.x-s.pos.x),std::fabs(q.z-s.pos.z)); if(d>2.0f) continue;
                if(d<best){ best=d; found=true; ghost.pos=s.pos; int rr=(int)std::round((PI-pl.yaw)/(PI*0.5f)); ghost.rot=(uint8_t)(((rr%4)+4)%4); } continue; }
            vec3 e[4]={vec3(s.pos.x,s.pos.y,s.pos.z-1.5f),vec3(s.pos.x,s.pos.y,s.pos.z+1.5f),vec3(s.pos.x-1.5f,s.pos.y,s.pos.z),vec3(s.pos.x+1.5f,s.pos.y,s.pos.z)};
            for(int k=0;k<4;k++){ float d=dist2D(q.x,q.z,e[k].x,e[k].z); if(d>2.2f) continue;
                if(d<best&&!partAt(buildType,e[k],0.3f)){ best=d; found=true; ghost.pos=e[k]; ghost.rot=(uint8_t)(k<2?0:1); } }
        }
        if(!found){ ghost.type=255; return; }
        ghostValid = buildType==BP_STAIRS ? true : !partAt(buildType,ghost.pos,0.3f);
        if(buildType==BP_STAIRS) for(auto&p:parts) if(p.type==BP_STAIRS&&length(p.pos-ghost.pos)<0.5f) ghostValid=false;
        return;
    }
    if(buildType==BP_FLOOR){
        float bestT=1e9f; bool found=false;
        for(auto&w:parts){ if(w.type!=BP_WALL&&w.type!=BP_WINDOW&&w.type!=BP_DOORWAY) continue; if(length(w.pos-eye)>14) continue;
            float top=w.pos.y+3; if(std::fabs(fwd.y)<1e-4f) continue; float t=(top-eye.y)/fwd.y; if(t<0.3f||t>10) continue;
            vec3 q=eye+fwd*t;
            // die beiden Zellen links/rechts der Wand prüfen
            vec3 nrm = w.rot==0? vec3(0,0,1):vec3(1,0,0);
            for(int sd=-1;sd<=1;sd+=2){ vec3 c=vec3(w.pos.x,top,w.pos.z)+nrm*(1.5f*sd); float d=std::max(std::fabs(q.x-c.x),std::fabs(q.z-c.z)); if(d>2.2f) continue;
                if(d<bestT&&!partAt(BP_FLOOR,c,0.3f)){ bestT=d; found=true; ghost.pos=c; ghost.gx=(int)std::floor(c.x/C); ghost.gz=(int)std::floor(c.z/C); } } }
        if(!found){ ghost.type=255; return; }
        ghostValid=!partAt(BP_FLOOR,ghost.pos,0.3f);
        return;
    }
}

std::string Game::fmtCost(const std::vector<std::pair<ItemId,int>>&c){
    std::string s; for(size_t i=0;i<c.size();i++){ char b[64]; snprintf(b,64,"%s%d %s",i?", ":"",c[i].second,itemDef(c[i].first).name); s+=b; } return s;
}

void Game::placeGhost(){
    if(!ghostValid||ghost.type==255){ if(pl.useT<=0){ notify("Hier kann nicht gebaut werden.",Col(1,0.5f,0.35f)); pl.useT=0.5f; } return; }
    pl.useT=0.35f;
    if(ghostIsDeploy){
        ItemStack&s=pl.inv.slot[pl.active]; int it=s.id;
        if(it==I_DOOR){ Part p; p.type=BP_DOOR; p.mat=M_WOOD; p.rot=ghost.rot; p.pos=ghost.pos; parts.push_back(p); }
        else { Deployable d; d.type= it==I_CAMPFIRE?D_CAMPFIRE: it==I_FURNACE?D_FURNACE: it==I_WOODBOX?D_BOX: D_SLEEPBAG; d.pos=ghostDeployPos; d.rot=placeRot*PI*0.5f+pl.yaw;
            d.cont.slots.resize(d.type==D_BOX?18:(d.type==D_FURNACE?6:(d.type==D_CAMPFIRE?4:0))); deploys.push_back(d); }
        if(--s.count<=0) s.clear();
        g_audio.play(S_BUILD,0.8f); rebuildPartBoxes(); return;
    }
    std::vector<std::pair<ItemId,int>> cost; partCost(ghost.type,ghost.mat,cost);
    if(pl.inv.slot[pl.active].id==I_HAMMER_STONE) for(auto&c:cost) c.second=(int)std::ceil(c.second*0.85f);
    for(auto&c:cost) if(pl.inv.count(c.first)<c.second){ notify(std::string("Benötigt: ")+fmtCost(cost),Col(1,0.5f,0.35f)); return; }
    for(auto&c:cost) pl.inv.remove(c.first,c.second);
    Part p=ghost; parts.push_back(p); rebuildPartBoxes();
    g_audio.play(S_BUILD,0.9f,rng.range(0.9f,1.1f)); emit(ghost.pos+vec3(0,0.5f,0),vec3(0.5f,0.45f,0.38f),10,2,0.12f,0.8f,2,0.6f,1);
}

void Game::demolishAimed(){
    vec3 eye=pl.pos+vec3(0,1.62f,0), fwd(std::sin(pl.yaw)*std::cos(pl.pitch),std::sin(pl.pitch),-std::cos(pl.yaw)*std::cos(pl.pitch));
    RayHit h; int an,pa,de,gi,bo;
    if(!rayAll(eye,fwd,5.0f,h,an,pa,de,gi,bo)) return;
    if(pa>=0){ Part p=parts[pa]; std::vector<std::pair<ItemId,int>> cost; if(p.type==BP_DOOR) giveItem(I_DOOR,1); else { partCost(p.type,p.mat,cost); for(auto&c:cost) giveItem(c.first,c.second/2); }
        parts.erase(parts.begin()+pa); rebuildPartBoxes(); sound3D(S_ROCK_BREAK,p.pos,0.8f); emit(p.pos+vec3(0,1,0),vec3(0.5f,0.45f,0.38f),14,3,0.15f,1,4,0.7f,1); return; }
    if(de>=0){ Deployable&d=deploys[de]; if(d.type==D_LOOTBAG) return; for(auto&s:d.cont.slots) if(!s.empty()){ notify("Erst leeren!",Col(1,0.5f,0.35f)); return; }
        static const int items[]={I_CAMPFIRE,I_FURNACE,I_WOODBOX,I_SLEEPBAG}; giveItem(items[d.type],1); if(d.fireVoice>=0) g_audio.stop(d.fireVoice); deploys.erase(deploys.begin()+de); rebuildPartBoxes(); }
}

// ------------------------------------------------------------------ Speichern / Laden
namespace {
struct W { FILE*f; template<class T> void v(const T&x){ fwrite(&x,sizeof(T),1,f); } void st(const ItemStack&s){ v(s.id); v(s.count); v(s.ammo); } };
struct R { FILE*f; bool ok=true; template<class T> void v(T&x){ if(fread(&x,sizeof(T),1,f)!=1) ok=false; } void st(ItemStack&s){ v(s.id); v(s.count); v(s.ammo); if(s.id>=ITEM_COUNT) s.clear(); } };
const uint32_t SAVE_MAGIC=0x52504E31, SAVE_VER=2;
}
void Game::save(){
    std::string fn=savePath()+"/save.dat", tmp=fn+".tmp";
    FILE*f=fopen(tmp.c_str(),"wb"); if(!f){ logMsg("Speichern fehlgeschlagen"); return; }
    W w{f}; w.v(SAVE_MAGIC); w.v(SAVE_VER);
    w.v(pl.pos); w.v(pl.yaw); w.v(pl.pitch); w.v(pl.hp); w.v(pl.hunger); w.v(pl.bleeding); w.v(pl.active); w.v(timeOfDay); w.v(playTime);
    for(int i=0;i<Inventory::TOTAL;i++) w.st(pl.inv.slot[i]); w.st(pl.inv.backpack);
    uint32_t n=(uint32_t)world.props.size(); w.v(n); for(auto&p:world.props){ w.v(p.alive); w.v(p.hp); w.v(p.respawnTimer); }
    n=(uint32_t)deploys.size(); w.v(n); for(auto&d:deploys){ w.v(d.type); w.v(d.pos); w.v(d.rot); w.v(d.on); w.v(d.fuel); w.v(d.life); uint32_t c=(uint32_t)d.cont.slots.size(); w.v(c); for(auto&s:d.cont.slots) w.st(s); }
    n=(uint32_t)parts.size(); w.v(n); for(auto&p:parts){ w.v(p.type); w.v(p.mat); w.v(p.rot); w.v(p.pos); w.v(p.open); w.v(p.gx); w.v(p.gz); }
    n=(uint32_t)boats.size(); w.v(n); for(auto&b:boats){ w.v(b.pos); w.v(b.yaw); }
    n=(uint32_t)ground.size(); w.v(n); for(auto&g:ground){ w.st(g.st); w.v(g.pos); w.v(g.rot); w.v(g.spawn); w.v(g.life); }
    n=(uint32_t)lootTimer.size(); w.v(n); for(size_t i=0;i<lootTimer.size();i++){ w.v(lootTimer[i]); w.v(lootItem[i]); }
    fclose(f); std::rename(tmp.c_str(),fn.c_str()); hasSave=true;
}
bool Game::load(){
    FILE*f=fopen((savePath()+"/save.dat").c_str(),"rb"); if(!f) return false;
    R rd{f}; uint32_t mg=0, ver=0; rd.v(mg); rd.v(ver); if(mg!=SAVE_MAGIC||ver!=SAVE_VER){ fclose(f); return false; }
    startNewGame(); notices.clear();
    rd.v(pl.pos); rd.v(pl.yaw); rd.v(pl.pitch); rd.v(pl.hp); rd.v(pl.hunger); rd.v(pl.bleeding); rd.v(pl.active); rd.v(timeOfDay); rd.v(playTime);
    for(int i=0;i<Inventory::TOTAL;i++) rd.st(pl.inv.slot[i]); rd.st(pl.inv.backpack);
    uint32_t n=0; rd.v(n); if(n==world.props.size()) for(auto&p:world.props){ rd.v(p.alive); rd.v(p.hp); rd.v(p.respawnTimer); } else { rd.ok=false; }
    if(rd.ok){ rd.v(n); deploys.clear(); for(uint32_t i=0;i<n&&rd.ok&&n<100000;i++){ Deployable d; rd.v(d.type); rd.v(d.pos); rd.v(d.rot); rd.v(d.on); rd.v(d.fuel); rd.v(d.life); uint32_t c=0; rd.v(c); if(c>64){rd.ok=false;break;} d.cont.slots.resize(c); for(auto&s:d.cont.slots) rd.st(s); deploys.push_back(d); } }
    if(rd.ok){ rd.v(n); parts.clear(); for(uint32_t i=0;i<n&&rd.ok&&n<200000;i++){ Part p; rd.v(p.type); rd.v(p.mat); rd.v(p.rot); rd.v(p.pos); rd.v(p.open); rd.v(p.gx); rd.v(p.gz); if(p.type<BP_COUNT&&p.mat<M_COUNT) parts.push_back(p); } }
    if(rd.ok){ rd.v(n); for(uint32_t i=0;i<n&&rd.ok;i++){ vec3 p; float y; rd.v(p); rd.v(y); if(i<boats.size()){ boats[i].pos=p; boats[i].yaw=y; } } }
    if(rd.ok){ rd.v(n); ground.clear(); for(uint32_t i=0;i<n&&rd.ok&&n<100000;i++){ GroundItem g; rd.st(g.st); rd.v(g.pos); rd.v(g.rot); rd.v(g.spawn); rd.v(g.life); if(!g.st.empty()) ground.push_back(g); } }
    if(rd.ok){ rd.v(n); if(n==lootTimer.size()) for(size_t i=0;i<n;i++){ rd.v(lootTimer[i]); rd.v(lootItem[i]); if(lootItem[i]>=(int)ground.size()) lootItem[i]=-1; } }
    fclose(f);
    rebuildPartBoxes(); pl.alive=pl.hp>0; pl.boat=-1; inGame=true; screen=pl.alive?SC_PLAY:SC_DEAD;
    notify("Spielstand geladen.");
    return rd.ok;
}
