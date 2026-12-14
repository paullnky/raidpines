// Raidpines - Oberfläche: HUD, Inventar, Crafting, Menüs, Einstellungen, Handbuch, Karte, Leistung
#include "game.h"
#include <cstdio>

static const Col TXT(0.94f,0.92f,0.86f), DIM(0.65f,0.63f,0.58f), ACC(1.0f,0.78f,0.38f), RED(0.95f,0.32f,0.25f), GRN(0.55f,0.9f,0.45f);

static std::string clockStr(float t){
    float h = t<0.8f ? 6+t/0.8f*14 : 20+(t-0.8f)/0.2f*10; h=std::fmod(h,24.0f);
    char b[16]; snprintf(b,16,"%02d:%02d",(int)h,(int)((h-(int)h)*60)); return b;
}

void Game::drawSlot(float x,float y,float s,ItemStack&st,bool sel,bool hot){
    ui.rect(x,y,s,s,sel?Col(0.45f,0.36f,0.18f,0.92f):Col(0.12f,0.12f,0.11f,0.8f));
    ui.frame(x,y,s,s,2,sel?Col(1,0.8f,0.4f,0.95f):(hot?Col(0.6f,0.55f,0.45f,0.6f):Col(0.4f,0.38f,0.33f,0.5f)));
    if(st.empty()) return;
    ui.icon(x+4,y+4,s-8,st.id);
    const ItemDef&d=itemDef(st.id);
    char b[16];
    if(d.cat==C_GUN){ snprintf(b,16,"%d",st.ammo); ui.text(x+s-6,y+s-24,18,b,ACC,2); }
    else if(st.count>1){ snprintf(b,16,"%d",st.count); ui.text(x+s-6,y+s-24,18,b,TXT,2); }
}

// ------------------------------------------------------------------ HUD
void Game::drawHUD(){
    float W=ui.W, H=ui.H;
    if(pl.hurtFlash>0) ui.rect(0,0,W,H,Col(0.6f,0,0,pl.hurtFlash*0.35f));
    if(pl.hp<25) ui.rect(0,0,W,H,Col(0.5f,0,0,(25-pl.hp)/25*0.25f*(0.7f+0.3f*std::sin(playTime*5))));
    // Status
    ui.panel(14,14,330,98,0.6f);
    ui.text(26,24,20,"HP",TXT); ui.rect(80,26,250,20,Col(0.2f,0.08f,0.07f,0.9f)); ui.rect(80,26,250*pl.hp/100,20,Col(0.78f,0.17f,0.13f,0.95f));
    char b[96]; snprintf(b,96,"%d",(int)std::ceil(pl.hp)); ui.text(205,24,18,b,TXT,1);
    ui.text(26,58,20,"Essen",TXT); ui.rect(100,60,230,20,Col(0.2f,0.14f,0.05f,0.9f)); ui.rect(100,60,230*pl.hunger/100,20,Col(0.85f,0.55f,0.15f,0.95f));
    snprintf(b,96,"%d",(int)pl.hunger); ui.text(215,58,18,b,TXT,1);
    float sy=120;
    if(pl.bleeding){ ui.text(26,sy,22,"BLUTUNG - Verband benutzen!",RED.alpha(0.6f+0.4f*std::sin(playTime*8))); sy+=30; }
    if(pl.healPool>0){ ui.text(26,sy,20,"Heilung läuft ...",GRN); sy+=28; }
    if(!craftQueue.empty()){ const Recipe&rc=recipes()[craftQueue.front().recipe]; snprintf(b,96,"Herstellung: %s (%.0fs)%s",itemDef(rc.out).name,std::ceil(craftQueue.front().t),craftQueue.size()>1?" +":""); ui.text(26,sy,20,b,ACC); sy+=28; }
    // Uhrzeit
    ui.text(W*0.5f,16,22,clockStr(timeOfDay),TXT.alpha(0.85f),1);
    // Hinweise
    float ny=std::max(sy+10,250.0f); for(auto&n:notices){ ui.text(26,ny,21,n.text,n.c.alpha(std::min(1.0f,n.t))); ny+=28; }

    // Knöpfe oben rechts
    if(ui.button(W-92,14,78,64,"II",false,26)){ screen=SC_PAUSE; g_audio.play(S_CLICK,0.6f); }
    if(ui.button(W-282,14,180,64,"Inventar",false,24)){ screen=SC_INVENTORY; selSlot=-1; g_audio.play(S_CLICK,0.6f); }
    if(ui.button(W-412,14,120,64,"Karte",false,24)){ screen=SC_MAP; g_audio.play(S_CLICK,0.6f); }

    // Fadenkreuz
    ui.circle(W*0.5f,H*0.5f,3.5f,Col(1,1,1,0.85f));
    if(hitMarker>0) ui.ring(W*0.5f,H*0.5f,16,Col(1,0.3f,0.25f,hitMarker*4));

    // Schnellleiste
    float s=84, gap=8, hx=W*0.5f-(6*s+5*gap)*0.5f, hy=H-s-14;
    for(int i=0;i<6;i++){ float x=hx+i*(s+gap); drawSlot(x,hy,s,pl.inv.slot[i],i==pl.active,true);
        if(ui.tapped(x,hy,s,s)&&pl.active!=i){ pl.active=i; pl.reloading=false; pl.swingT=0; pl.swingHitDone=true; g_audio.play(S_CLICK,0.4f); } }
    ItemStack&held=pl.inv.slot[pl.active]; const ItemDef&d=itemDef(held.id);
    if(!held.empty()) ui.text(W*0.5f,hy-34,22,d.name,TXT.alpha(0.9f),1);

    // Joystick
    if(moveTouch>=0){ ui.ring(stickCenter.x,stickCenter.y,86,Col(1,1,1,0.35f)); ui.circle(stickPos.x,stickPos.y,38,Col(1,1,1,0.35f)); }
    else { ui.ring(170,H-200,86,Col(1,1,1,0.15f)); ui.circle(170,H-200,38,Col(1,1,1,0.12f)); }

    if(!pl.alive) return;
    // Hauptaktion
    std::string act="Schlagen";
    switch(d.cat){ case C_GUN: act="Schießen"; break; case C_TOOL: act="Abbauen"; break; case C_MELEE: act="Schlagen"; break; case C_BUILD: act="Bauen"; break;
        case C_DEPLOY: act="Platzieren"; break; case C_FOOD: act="Essen"; break; case C_MED: act="Heilen"; break; case C_EQUIP: act="Anlegen"; break; default: break; }
    if(held.empty()) act="Schlagen";
    float ax=W-160, ay=H-230, ar=84;
    bool down=ui.held(ax-ar,ay-ar,2*ar,2*ar);
    if(pl.boat>=0) down=false;
    attackHeld=false;
    if(down){ if(d.cat==C_GUN&&!d.automatic){ for(auto&t:ui.touches) if(t.pressed&&t.owner==3&&std::hypot(t.x-ax,t.y-ay)<ar) primaryAction(); }
              else if(d.cat==C_BUILD||d.cat==C_DEPLOY||d.cat==C_FOOD||d.cat==C_MED||d.cat==C_EQUIP){ for(auto&t:ui.touches) if(t.pressed&&t.owner==3&&std::hypot(t.x-ax,t.y-ay)<ar) primaryAction(); }
              else attackHeld=true; }
    if(pl.boat<0){ ui.circle(ax,ay,ar,down?Col(0.75f,0.45f,0.2f,0.75f):Col(0.15f,0.15f,0.14f,0.55f)); ui.ring(ax,ay,ar,Col(1,0.8f,0.45f,0.7f)); ui.text(ax,ay-14,24,act,TXT,1); }
    if(d.cat==C_GUN){ snprintf(b,96,"%d / %d",held.ammo,pl.inv.count(d.ammo)); ui.text(ax,ay+ar+8,26,b,held.ammo>0?TXT:RED,1);
        if(pl.reloading) ui.text(W*0.5f,H*0.5f+40,22,"Lädt nach ...",ACC,1); }
    // Springen
    float jx=W-330, jy=H-110, jr=56;
    if(ui.held(jx-jr,jy-jr,2*jr,2*jr)){ for(auto&t:ui.touches) if(t.pressed&&t.owner==3&&std::hypot(t.x-jx,t.y-jy)<jr) jumpReq=true; ui.circle(jx,jy,jr,Col(0.6f,0.45f,0.25f,0.7f)); }
    else ui.circle(jx,jy,jr,Col(0.15f,0.15f,0.14f,0.5f));
    ui.ring(jx,jy,jr,Col(1,1,1,0.5f)); ui.text(jx,jy-12,20,"Springen",TXT,1);
    // Nachladen
    if(d.cat==C_GUN){ float rx=W-330, ry=H-270, rr=52; bool can=!pl.reloading&&held.ammo<d.magSize;
        ui.circle(rx,ry,rr,Col(0.15f,0.15f,0.14f,0.55f)); ui.ring(rx,ry,rr,can?Col(1,0.8f,0.45f,0.7f):Col(0.5f,0.5f,0.5f,0.5f)); ui.text(rx,ry-12,20,"Laden",can?TXT:DIM,1);
        if(ui.tapped(rx-rr,ry-rr,2*rr,2*rr)) reload(); }
    // Interaktion
    if(!prompt.empty()){ float bw=std::max(300.0f,ui.textWidth(prompt,24)+60); if(ui.button(W*0.5f-bw*0.5f,H*0.62f,bw,64,prompt,true,24)) interact(); }
    // Baumenü
    if(d.cat==C_BUILD){
        static const char* lab[]={"Fundament","Wand","Fenster","Türrahmen","Decke","Treppe"};
        float tx=360, avail=W-430-tx, bw=std::min(150.0f,(avail-30)/6), ty=88;
        for(int i=0;i<6;i++) if(ui.button(tx+i*(bw+6),ty,bw,52,lab[i],buildType==i,18)) { buildType=i; g_audio.play(S_CLICK,0.4f); }
        float mx=tx+(6*(bw+6)-3*156)*0.5f;
        for(int m=0;m<3;m++) if(ui.button(mx+m*156,ty+58,150,48,matName(m),buildMat==m,19)) { buildMat=m; g_audio.play(S_CLICK,0.4f); }
        std::vector<std::pair<ItemId,int>> cost; partCost(buildType,buildMat,cost);
        if(held.id==I_HAMMER_STONE) for(auto&c:cost) c.second=(int)std::ceil(c.second*0.85f);
        bool ok=true; for(auto&c:cost) if(pl.inv.count(c.first)<c.second) ok=false;
        ui.text(tx+3*(bw+6),ty+114,20,"Kosten: "+fmtCost(cost),ok?GRN:RED,1);
        if(ui.button(W-420,H-400,170,56,"Abreißen",false,21)) demolishAimed();
        if(ghost.type==255) ui.text(W*0.5f,H*0.5f+40,20,buildType==BP_FOUNDATION?"Auf den Boden zielen":(buildType==BP_FLOOR?"Auf Wandoberkante zielen":"Auf ein Fundament oder eine Decke zielen"),DIM,1);
    }
    if(d.cat==C_DEPLOY&&held.id!=I_DOOR){ if(ui.button(W-420,H-400,170,56,"Drehen",false,21)) placeRot=(placeRot+1)%4; }
    if(d.cat==C_DEPLOY&&held.id==I_DOOR&&ghost.type==255) ui.text(W*0.5f,H*0.5f+40,20,"Auf einen Türrahmen zielen",DIM,1);
    if(pl.boat>=0){ ui.text(W*0.5f,H-150,22,"Joystick hoch = Gas, seitlich = Lenken",DIM,1); }
}

// ------------------------------------------------------------------ Inventar + Crafting
bool Game::slotTap(ItemStack*arr,int idx,float x,float y,float s,int base){
    (void)arr; (void)base;
    return ui.tapped(x,y,s,s) && idx>=0;
}

void Game::drawInventory(){
    float W=ui.W, H=ui.H;
    ui.rect(0,0,W,H,Col(0,0,0,0.55f));
    float lw=W*0.56f; ui.panel(14,14,lw,H-28,0.9f);
    ui.text(34,26,30,"Inventar",ACC);
    float s=std::min(78.0f,(lw-60)/6.6f), gap=6, gx=34, gy=78;
    auto slotUI=[&](int i,float x,float y){
        ItemStack&st=pl.inv.slot[i]; drawSlot(x,y,s,st,selSlot==i,i<6);
        if(ui.tapped(x,y,s,s)){
            g_audio.play(S_CLICK,0.4f);
            if(selSlot<0){ if(!st.empty()) selSlot=i; }
            else if(selSlot==i) selSlot=-1;
            else if(selSlot==100){ // Rucksack aus dem Ausrüstungsplatz
                if(st.empty()){ bool packEmpty=true; for(int k=24;k<36;k++) if(!pl.inv.slot[k].empty()) packEmpty=false;
                    if(i>=24) notify("Nicht in den Rucksack selbst!"); else if(!packEmpty) notify("Rucksack zuerst leeren!",RED); else { st=pl.inv.backpack; pl.inv.backpack.clear(); } }
                selSlot=-1; }
            else { ItemStack&a=pl.inv.slot[selSlot];
                if(a.id==st.id&&!st.empty()&&itemDef(a.id).maxStack>1){ int k=std::min((int)a.count,itemDef(st.id).maxStack-st.count); st.count+=k; a.count-=k; if(a.count<=0) a.clear(); }
                else std::swap(a,st);
                selSlot=-1; }
        }
    };
    for(int i=0;i<18;i++) slotUI(6+i,gx+(i%6)*(s+gap),gy+(i/6)*(s+gap));
    float py=gy+3*(s+gap)+10;
    if(pl.inv.hasPack()){ ui.text(gx,py,20,"Rucksack",DIM); py+=26; for(int i=0;i<12;i++) slotUI(24+i,gx+(i%6)*(s+gap),py+(i/6)*(s+gap)); py+=2*(s+gap); }
    else { ui.text(gx,py,20,"Kein Rucksack ausgerüstet (+12 Plätze möglich)",DIM); py+=30; }
    py+=8; ui.text(gx,py,20,"Schnellleiste",DIM); py+=26;
    for(int i=0;i<6;i++) slotUI(i,gx+i*(s+gap),py);
    // Ausrüstungsplatz
    float ex=gx+6*(s+gap)+14, ey=gy; ui.text(ex,ey-22,18,"Rucksack",DIM);
    drawSlot(ex,ey,s,pl.inv.backpack,selSlot==100);
    if(ui.tapped(ex,ey,s,s)){
        if(selSlot>=0&&selSlot<100&&pl.inv.slot[selSlot].id==I_BACKPACK&&!pl.inv.hasPack()){ pl.inv.backpack=pl.inv.slot[selSlot]; pl.inv.slot[selSlot].clear(); selSlot=-1; notify("Rucksack ausgerüstet (+12 Plätze)"); }
        else if(selSlot<0&&pl.inv.hasPack()) selSlot=100; else selSlot=-1; }
    // Details zum gewählten Gegenstand
    float iy=py+s+16;
    if(selSlot>=0&&selSlot<100&&!pl.inv.slot[selSlot].empty()){
        ItemStack&st=pl.inv.slot[selSlot]; const ItemDef&d=itemDef(st.id);
        ui.text(gx,iy,24,d.name,ACC); ui.textWrap(gx,iy+30,lw-60,19,d.desc,TXT);
        float bx=gx, by=H-100;
        if((d.cat==C_FOOD||d.cat==C_MED||d.cat==C_EQUIP)&&ui.button(bx,by,170,58,d.cat==C_FOOD?"Essen":(d.cat==C_MED?"Benutzen":"Ausrüsten"),false,21)){ useItem(selSlot); if(st.empty()) selSlot=-1; }
        bx+=180;
        if(ui.button(bx,by,170,58,"Wegwerfen",false,21)){ dropStack(st,pl.pos+vec3(std::sin(pl.yaw),0.5f,-std::cos(pl.yaw))); st.clear(); selSlot=-1; }
        bx+=180;
        if(st.count>1&&ui.button(bx,by,150,58,"Teilen",false,21)){ int half=st.count/2; for(int k=6;k<pl.inv.usable();k++) if(pl.inv.slot[k].empty()){ pl.inv.slot[k]=st; pl.inv.slot[k].count=(int16_t)half; st.count-=half; break; } selSlot=-1; }
    } else if(selSlot==100) ui.text(gx,iy,20,"Auf einen freien Platz tippen, um den Rucksack abzulegen.",DIM);
    else ui.text(gx,iy,20,"Tippe einen Gegenstand an, dann einen anderen Platz zum Verschieben.",DIM);
    drawCrafting(lw+28,14,W-lw-42,H-28);
    if(ui.button(W-92,14,78,58,"X",false,28)){ screen=SC_PLAY; selSlot=-1; }
}

void Game::drawCrafting(float x,float y,float w,float h){
    ui.panel(x,y,w,h,0.9f);
    ui.text(x+18,y+12,28,"Herstellen",ACC); if(w<0) return;
    const auto&rc=recipes();
    float listY=y+56, listH=h-56-200, rowH=62;
    craftScroll+=ui.scrollDrag(x,listY,w,listH);
    float maxScroll=std::max(0.0f,rc.size()*rowH-listH); craftScroll=clampf(craftScroll,-maxScroll,0);
    for(size_t i=0;i<rc.size();i++){
        float ry=listY+i*rowH+craftScroll; if(ry<listY-rowH*0.5f||ry>listY+listH-rowH*0.5f) continue;
        bool sel=(int)i==selRecipe; bool ok=pl.inv.canAfford(rc[i]);
        ui.rect(x+10,ry,w-20,rowH-4,sel?Col(0.4f,0.32f,0.16f,0.9f):Col(0.13f,0.13f,0.12f,0.8f));
        ui.icon(x+14,ry+3,rowH-10,rc[i].out);
        char b[64]; snprintf(b,64,rc[i].outCount>1?"%s x%d":"%s",itemDef(rc[i].out).name,rc[i].outCount);
        ui.text(x+rowH+14,ry+8,21,b,ok?TXT:DIM);
        ui.text(x+rowH+14,ry+33,16,fmtCost(rc[i].cost),ok?GRN:RED.alpha(0.8f));
        if(ui.tapped(x+10,std::max(ry,listY),w-20,rowH-4)){ selRecipe=(int)i; g_audio.play(S_CLICK,0.4f); }
    }
    float by=y+h-190;
    ui.rect(x+10,by-6,w-20,2,Col(0.5f,0.45f,0.38f,0.5f));
    const Recipe&r2=rc[selRecipe]; bool ok=pl.inv.canAfford(r2);
    ui.text(x+18,by+2,22,itemDef(r2.out).name,ACC);
    char b[64]; snprintf(b,64,"Dauer: %.1f s",r2.time); ui.text(x+w-18,by+4,18,b,DIM,2);
    ui.textWrap(x+18,by+32,w-36,17,itemDef(r2.out).desc,TXT);
    auto craft=[&](int times){ for(int k=0;k<times;k++){ if(!pl.inv.canAfford(r2)) break; for(auto&c:r2.cost) pl.inv.remove(c.first,c.second); craftQueue.push_back({selRecipe,r2.time}); } g_audio.play(S_CLICK,0.5f); };
    if(ui.button(x+18,y+h-80,(w-50)*0.55f,64,"Herstellen",ok,22,ok)) craft(1);
    if(ui.button(x+28+(w-50)*0.55f,y+h-80,(w-50)*0.45f,64,"x5",false,22,ok)) craft(5);
    if(!craftQueue.empty()){ snprintf(b,64,"Warteschlange: %d",(int)craftQueue.size()); ui.text(x+18,y+h-108,18,b,ACC); }
}

// ------------------------------------------------------------------ Container (Kiste, Ofen, Feuer, Beutel)
void Game::drawContainer(){
    float W=ui.W, H=ui.H;
    if(openDeploy<0||openDeploy>=(int)deploys.size()||length(deploys[openDeploy].pos-pl.pos)>4.5f){ screen=SC_PLAY; openDeploy=-1; return; }
    Deployable&dp=deploys[openDeploy];
    ui.rect(0,0,W,H,Col(0,0,0,0.55f));
    float lw=W*0.5f-20; ui.panel(14,14,lw,H-28,0.9f); ui.panel(W*0.5f+6,14,W*0.5f-20,H-28,0.9f);
    if(ui.button(W-92,14,78,64,"X",false,28)){ screen=SC_PLAY; openDeploy=-1; return; }
    ui.text(34,26,28,"Dein Inventar",ACC);
    static const char* names[]={"Lagerfeuer","Brennofen","Holzkiste","Schlafsack","Beutel"};
    ui.text(W*0.5f+26,26,28,names[dp.type],ACC);
    ui.text(34,64,18,"Antippen = in den Behälter legen",DIM); ui.text(W*0.5f+26,64,18,"Antippen = ins Inventar nehmen",DIM);
    float s=std::min(74.0f,(lw-50)/6.5f), gap=6;
    int U=pl.inv.usable(); std::vector<int> order; for(int i=6;i<U;i++) order.push_back(i); for(int i=0;i<6;i++) order.push_back(i);
    for(size_t i=0;i<order.size();i++){ int idx=order[i];
        float x=34+(i%6)*(s+gap), y=96+(i/6)*(s+gap)+(idx<6?12:0); ItemStack&st=pl.inv.slot[idx]; drawSlot(x,y,s,st,false,idx<6);
        if(ui.tapped(x,y,s,s)&&!st.empty()){ int rest=dp.cont.add(st.id,st.count,st.ammo); if(rest==st.count) notify("Behälter voll!",RED); st.count=(int16_t)rest; if(rest<=0) st.clear(); g_audio.play(S_CLICK,0.4f); } }
    float cx=W*0.5f+26;
    for(size_t i=0;i<dp.cont.slots.size();i++){ float x=cx+(i%6)*(s+gap), y=96+(i/6)*(s+gap); ItemStack&st=dp.cont.slots[i]; drawSlot(x,y,s,st,false);
        if(ui.tapped(x,y,s,s)&&!st.empty()){ int rest=pl.inv.add(st.id,st.count,st.ammo); if(rest==st.count) notify("Inventar voll!",RED); st.count=(int16_t)rest; if(rest<=0) st.clear(); g_audio.play(S_CLICK,0.4f); } }
    if(dp.type==D_FURNACE||dp.type==D_CAMPFIRE){
        float by=96+((dp.cont.slots.size()+5)/6)*(s+gap)+20;
        ui.text(cx,by,22,dp.on?"Status: brennt":"Status: aus",dp.on?ACC:DIM);
        ui.textWrap(cx,by+32,W*0.5f-60,18,dp.type==D_FURNACE?"Eisenerz und Brennstoff (Holz oder Kohle) hineinlegen, dann anzünden. Kohle brennt länger.":"Rohes Fleisch und Holz hineinlegen, dann anzünden. Spendet nachts Licht.",TXT);
        if(ui.button(cx,by+110,220,62,dp.on?"Löschen":"Anzünden",dp.on,22)){
            if(!dp.on){ bool fuel=false; for(auto&s2:dp.cont.slots) if(s2.id==I_WOOD||(dp.type==D_FURNACE&&s2.id==I_COAL)) fuel=true; if(fuel||dp.fuel>0) dp.on=true; else notify("Kein Brennstoff!",RED); }
            else dp.on=false; g_audio.play(S_CLICK,0.5f); }
    }
    if(dp.type==D_LOOTBAG){ char b[64]; snprintf(b,64,"Verschwindet in %d:%02d min",(int)dp.life/60,(int)dp.life%60); ui.text(cx,H-70,20,b,RED); }
}

// ------------------------------------------------------------------ Hauptmenü
void Game::drawMainMenu(){
    float W=ui.W, H=ui.H;
    ui.rect(0,0,W*0.42f,H,Col(0.04f,0.045f,0.04f,0.72f));
    ui.text(60,70,76,"RAIDPINES",Col(0.95f,0.82f,0.55f));
    ui.text(64,160,22,"Überleben. Sammeln. Bauen.",DIM);
    float bx=60, by=230, bw=std::min(420.0f,W*0.42f-120), bh=70, g=14;
    static bool confirmNew=false;
    if(hasSave&&ui.button(bx,by,bw,bh,"Weiterspielen",true,26)){ if(!inGame) load(); else screen=SC_PLAY; g_audio.play(S_CLICK,0.6f); }
    if(hasSave) by+=bh+g;
    if(ui.button(bx,by,bw,bh,confirmNew&&hasSave?"Wirklich neu? (Stand weg)":"Neues Spiel",confirmNew,confirmNew?20:26)){
        if(hasSave&&!confirmNew) confirmNew=true; else { confirmNew=false; std::remove((savePath()+"/save.dat").c_str()); hasSave=false; startNewGame(); save(); } g_audio.play(S_CLICK,0.6f); }
    by+=bh+g;
    if(ui.button(bx,by,bw,bh,"Einstellungen",false,26)){ prevScreen=SC_MAIN; screen=SC_SETTINGS; settingsScroll=0; g_audio.play(S_CLICK,0.6f); }
    by+=bh+g;
    if(ui.button(bx,by,bw,bh,"Handbuch",false,26)){ prevScreen=SC_MAIN; screen=SC_MANUAL; manualScroll=0; g_audio.play(S_CLICK,0.6f); }
    by+=bh+g;
    if(ui.button(bx,by,bw,bh,"Beenden",false,26)){ saveSettings(); requestQuit(); }
    ui.text(60,H-44,20,"Version " RAIDPINES_VERSION,DIM);
}

// ------------------------------------------------------------------ Einstellungen
void Game::drawSettings(){
    float W=ui.W, H=ui.H;
    ui.rect(0,0,W,H,Col(0,0,0,0.6f));
    float pw=std::min(1100.0f,W-40), px=(W-pw)*0.5f;
    ui.panel(px,14,pw,H-28,0.93f);
    ui.text(px+24,26,32,"Einstellungen",ACC);
    if(ui.button(px+pw-200,20,180,60,"Zurück",false,24)){ saveSettings(); screen=prevScreen; g_audio.play(S_CLICK,0.6f); return; }
    static const char* tabs[]={"Grafik","Sound","Steuerung","Anzeige"};
    for(int i=0;i<4;i++) if(ui.button(px+24+i*190,90,180,56,tabs[i],settingsTab==i,22)){ settingsTab=i; settingsScroll=0; g_audio.play(S_CLICK,0.5f); }
    float top=160, bottom=H-28; float rowH=68; float x=px+24, w=pw-48;
    settingsScroll+=ui.scrollDrag(px,top,pw,bottom-top);
    int rows=0; float y0=top+settingsScroll;
    auto Y=[&](){ return y0+(rows++)*rowH; };
    auto vis=[&](float y){ return y>top-rowH*0.3f && y<bottom-rowH*0.7f; };
    bool changed=false;
    if(settingsTab==0){
        float y=Y(); if(vis(y)){ int p=ui.choice(x,y,w,"Qualitätsstufe",{"Niedrig","Mittel","Hoch","Ultra"},set.preset); if(p!=set.preset&&p<4){ set.applyPreset(p); changed=true; } }
        y=Y(); if(vis(y)&&ui.slider(x,y,w,"Renderqualität",set.renderScale,50,100,5,"%.0f %%")){ set.preset=4; changed=true; }
        y=Y(); if(vis(y)&&ui.slider(x,y,w,"Sichtweite",set.viewDist,150,600,10,"%.0f m")){ set.preset=4; changed=true; }
        y=Y(); if(vis(y)){ int v=ui.choice(x,y,w,"Gras",{"Aus","Wenig","Mittel","Viel"},set.grass); if(v!=set.grass){ set.grass=v; set.preset=4; changed=true; } }
        y=Y(); if(vis(y)){ int v=ui.choice(x,y,w,"Texturdetails",{"Aus","Einfach","Voll"},set.detail); if(v!=set.detail){ set.detail=v; set.preset=4; changed=true; } }
        y=Y(); if(vis(y)){ int v=ui.choice(x,y,w,"Wasser",{"Einfach","Animiert"},set.water); if(v!=set.water){ set.water=v; set.preset=4; changed=true; } }
        y=Y(); if(vis(y)){ int v=ui.choice(x,y,w,"Wolken",{"Aus","Einfach","Detailliert"},set.clouds); if(v!=set.clouds){ set.clouds=v; set.preset=4; changed=true; } }
        y=Y(); if(vis(y)&&ui.slider(x,y,w,"Detailstufen-Distanz (LOD)",set.lodScale,0.7f,1.5f,0.05f,"x%.2f")){ set.preset=4; changed=true; }
        y=Y(); if(vis(y)){ int v=ui.choice(x,y,w,"Bildrate",{"30 FPS","60 FPS","Max."},set.fpsLimit); if(v!=set.fpsLimit){ set.fpsLimit=v; changed=true; } }
        y=Y(); if(vis(y)) ui.text(x+8,y+20,18,set.preset==4?"Stufe: Benutzerdefiniert":"Tipp: Leistungsanzeige (Tab Anzeige) zeigt, was bremst.",DIM);
    } else if(settingsTab==1){
        static const char* nm[]={"Gesamtlautstärke","Waffen","Effekte","Tiere","Umgebung","Fahrzeuge","Menü"};
        for(int i=0;i<7;i++){ float y=Y(); if(vis(y)&&ui.slider(x,y,w,nm[i],set.vol[i],0,100,5,"%.0f %%")){ changed=true; } }
        float y=Y(); if(vis(y)&&ui.button(x+8,y+6,280,56,"Testton abspielen",false,20)){ applySettings(); g_audio.play(S_SHOT_PISTOL,0.7f); }
    } else if(settingsTab==2){
        float y=Y(); if(vis(y)) ui.slider(x,y,w,"Empfindlichkeit",set.sens,0.3f,2.5f,0.05f,"%.2f");
        y=Y(); if(vis(y)) ui.slider(x,y,w,"Sichtfeld (FOV)",set.fov,60,95,1,"%.0f°");
        y=Y(); if(vis(y)) ui.toggle(x,y,w,"Blick vertikal umkehren",set.invertY);
        y=Y(); if(vis(y)) ui.slider(x,y,w,"Größe der Bedienelemente",set.uiScale,0.8f,1.3f,0.05f,"x%.2f");
    } else {
        float y=Y(); if(vis(y)) ui.toggle(x,y,w,"FPS-Anzeige",set.showFps);
        y=Y(); if(vis(y)) ui.toggle(x,y,w,"Leistungsanzeige (CPU / GPU / RAM)",set.showPerf);
        y=Y(); if(vis(y)) ui.textWrap(x+8,y+8,w-16,18,"Die Leistungsanzeige misst Bildzeit, Prozessorzeit, Grafikchip-Zeit und freien Arbeitsspeicher und zeigt an, welches Bauteil das Spiel gerade ausbremst.",DIM);
    }
    if(changed) applySettings();
    float maxS=std::max(0.0f,rows*rowH-(bottom-top)); settingsScroll=clampf(settingsScroll,-maxS,0);
}

// ------------------------------------------------------------------ Handbuch
void Game::drawManual(){
    float W=ui.W, H=ui.H;
    ui.rect(0,0,W,H,Col(0,0,0,0.65f));
    ui.panel(14,14,W-28,H-28,0.94f);
    ui.text(36,26,32,"Handbuch",ACC);
    if(ui.button(W-214,20,180,60,"Zurück",false,24)){ screen=prevScreen; return; }
    static const char* pages[]={"Steuerung","Überleben","Abbau","Waffen","Herstellung","Bauen","Tiere","Airboat"};
    for(int i=0;i<8;i++) if(ui.button(36,96+i*70,230,60,pages[i],manualPage==i,21)){ manualPage=i; manualScroll=0; }
    std::string t;
    switch(manualPage){
    case 0: t="Linke Bildschirmhälfte: virtueller Joystick zum Laufen. Ganz nach vorne schieben = Sprinten.\nRechte Bildschirmhälfte: Wischen zum Umsehen.\nGroßer Knopf rechts: Hauptaktion (Schlagen, Abbauen, Schießen, Bauen, Essen ...). Bei Waffen gedrückt halten für Dauerfeuer.\nLaden: Waffe mit Munition aus dem Inventar nachladen.\nSchnellleiste unten: Gegenstand antippen, um ihn in die rechte Hand zu nehmen.\nBenutzen-Knopf in der Mitte erscheint, wenn du etwas aufheben, öffnen oder benutzen kannst.\nInventar, Karte und Pause oben rechts."; break;
    case 1: t="Du hast 100 HP. Hunger sinkt mit der Zeit; bei leerem Magen verlierst du HP. Ist der Magen gut gefüllt, regenerierst du langsam.\nEssen: Äpfel, Dosenbohnen, Thunfisch, Schokoriegel und gebratenes Fleisch. Rohes Fleisch schadet etwas - am Lagerfeuer braten!\nBlutung entsteht durch Tierbisse und kostet laufend HP. Ein Verband oder Medkit stoppt sie.\nVerband: heilt 15 HP. Medkit: heilt 60 HP.\nBeim Tod fällt alles in einen Beutel. Er bleibt 30 Minuten liegen - hol dir deine Sachen zurück!\nEin Schlafsack ist ein eigener Startpunkt nach dem Tod.\nWerkzeuge und Waffen verschleißen nicht."; break;
    case 2: t="Bäume und Holzstapel geben Holz, Steinbrocken geben Stein, rostige Brocken Eisenerz und schwarze Brocken Kohle.\nMit der Hand oder dem Stein-Werkzeug geht es langsam. Äxte fällen Bäume und Holzstapel deutlich schneller (Holz < Stein < Eisen). Spitzhacken bauen Stein, Eisenerz und Kohle schneller ab.\nPflanzen mit langen Blättern geben Pflanzenfasern: einfach den Benutzen-Knopf drücken.\nAbgebaute Rohstoffe wachsen nach einigen Minuten nach.\nEisenerz wird im Brennofen zu Eisen geschmolzen (Brennstoff: Holz oder Kohle).\nLoot liegt in Häusern, Lagerhallen, Containern, an der Tankstelle und am Straßenrand und wird nachgefüllt."; break;
    case 3: t="Pistole: 30 Schaden, 12 Schuss, halbautomatisch, Pistolenmunition.\nSturmgewehr: 34 Schaden, 30 Schuss, vollautomatisch, Gewehrmunition, stärkerer Rückstoß.\nWaffen findest du vor allem in Lagerhallen und Containern. Munition kann auch aus Eisen und Kohle hergestellt werden.\nSchwerter: Holz 22, Stein 33, Eisen 48 Schaden pro Schlag.\nIn Bewegung oder in der Luft streuen Waffen stärker."; break;
    case 4: { t="Im Inventar rechts findest du alle Rezepte. Antippen, dann Herstellen. Die Herstellung läuft im Hintergrund weiter.\n\n";
        for(auto&rc:recipes()){ char b[160]; snprintf(b,160,"%s%s: %s\n",itemDef(rc.out).name,rc.outCount>1?(" x"+std::to_string(rc.outCount)).c_str():"",fmtCost(rc.cost).c_str()); t+=b; } break; }
    case 5: t="Hammer in die Hand nehmen: Oben erscheint das Baumenü mit Fundament, Wand, Fenster, Türrahmen, Decke und Treppe sowie den Materialien Holz, Stein und Eisen.\nGrüne Vorschau = baubar, rot = nicht möglich. Bauen-Knopf platziert das Teil.\nFundamente kommen auf den Boden (Raster 3 x 3 m). Wände, Fenster und Türrahmen rasten an den Kanten von Fundamenten oder Decken ein. Decken auf die Oberkante von Wänden zielen. Treppen auf ein Fundament oder eine Decke setzen.\nEine Holztür setzt du in einen Türrahmen (Tür in die Hand nehmen und auf den Rahmen zielen).\nAbreißen gibt die Hälfte der Kosten zurück. Der Steinhammer spart 15 % Material.\nLagerfeuer, Brennofen, Holzkiste und Schlafsack platzierst du direkt aus der Hand."; break;
    case 6: t="Wolf: 100 HP, 12 Schaden pro Biss, erkennt dich auf ca. 30 m (nachts mehr), schneller als du. Meist im Wald, oft zu zweit.\nBär: 260 HP, 25 Schaden, erkennt dich auf ca. 22 m. Wald und Berge.\nWildschwein: 90 HP, 10 Schaden, greift nur aus der Nähe (ca. 9 m) oder gereizt an.\nHuhn: 20 HP, harmlos, läuft weg.\nAlle Tiere lassen Fleisch und Leder fallen: erlegtes Tier anschauen und Ausnehmen drücken.\nTiere schwimmen nicht - Wasser und das Airboat sind eine gute Flucht."; break;
    case 7: t="An Seen, am Fluss und an der Küste liegen Airboats. Anschauen und Benutzen drücken zum Einsteigen.\nJoystick nach vorne = Gas, zur Seite = Lenken, nach hinten = langsam rückwärts.\nAuf Wasser bis ca. 60 km/h schnell, an Land rutscht es nur langsam.\nMit dem Knopf Aussteigen verlässt du das Boot."; break;
    }
    float tx=290, tw=W-28-tx-30, ty=100;
    manualScroll+=ui.scrollDrag(tx,ty,tw,H-ty-40);
    float th=0; ui.textWrap(tx,ty+manualScroll,tw,21,t,TXT,1.4f,&th);
    manualScroll=clampf(manualScroll,-std::max(0.0f,th-(H-ty-60)),0);
}

// ------------------------------------------------------------------ Pause / Tod / Karte
void Game::drawPause(){
    float W=ui.W, H=ui.H; ui.rect(0,0,W,H,Col(0,0,0,0.55f));
    float bw=420, bx=W*0.5f-bw*0.5f, by=H*0.5f-230;
    ui.text(W*0.5f,by-70,40,"Pause",ACC,1);
    if(ui.button(bx,by,bw,68,"Weiter",true,26)) screen=SC_PLAY; by+=82;
    if(ui.button(bx,by,bw,68,"Einstellungen",false,26)){ prevScreen=SC_PAUSE; screen=SC_SETTINGS; } by+=82;
    if(ui.button(bx,by,bw,68,"Handbuch",false,26)){ prevScreen=SC_PAUSE; screen=SC_MANUAL; } by+=82;
    if(ui.button(bx,by,bw,68,"Karte",false,26)) screen=SC_MAP; by+=82;
    if(ui.button(bx,by,bw,68,"Speichern & Hauptmenü",false,24)){ if(pl.alive) save(); saveSettings(); screen=SC_MAIN; }
}
void Game::drawDead(){
    float W=ui.W, H=ui.H; ui.rect(0,0,W,H,Col(0.25f,0,0,0.6f));
    ui.text(W*0.5f,H*0.25f,52,"Du bist gestorben",Col(1,0.45f,0.4f),1);
    ui.text(W*0.5f,H*0.25f+80,22,"Deine Sachen liegen 30 Minuten lang in einem Beutel an deinem Todesort.",TXT,1);
    float bw=420, bx=W*0.5f-bw*0.5f, by=H*0.5f;
    if(ui.button(bx,by,bw,70,"Am Strand aufwachen",true,24)) respawn(false);
    bool bag=false; for(auto&d:deploys) if(d.type==D_SLEEPBAG) bag=true;
    if(bag&&ui.button(bx,by+86,bw,70,"Im Schlafsack aufwachen",false,24)) respawn(true);
}
void Game::drawMap(){
    float W=ui.W, H=ui.H; ui.rect(0,0,W,H,Col(0,0,0,0.7f));
    float s=H-60, x=(W-s)*0.5f, y=30;
    ui.quad(x,y,s,s,0.5f,0,1,1,Col(),1);
    ui.frame(x-2,y-2,s+4,s+4,2,Col(0.6f,0.55f,0.45f,0.8f));
    auto P=[&](const vec3&p){ return vec2(x+p.x/WORLD_SIZE*s, y+p.z/WORLD_SIZE*s); };
    for(auto&b:boats){ vec2 q=P(b.pos); ui.circle(q.x,q.y,6,Col(0.3f,0.6f,1,1)); }
    for(auto&d:deploys){ vec2 q=P(d.pos); if(d.type==D_SLEEPBAG) ui.circle(q.x,q.y,7,Col(0.3f,1,0.4f,1)); else if(d.type==D_LOOTBAG) ui.circle(q.x,q.y,8,Col(1,0.3f,0.2f,1)); }
    vec2 q=P(pl.pos); ui.circle(q.x,q.y,9,Col(1,0.85f,0.3f,1));
    for(int k=1;k<=4;k++){ ui.circle(q.x+std::sin(pl.yaw)*k*6,q.y-std::cos(pl.yaw)*k*6,3,Col(1,0.85f,0.3f,1)); }
    float lx=24; ui.text(lx,40,30,"Karte",ACC);
    ui.circle(lx+10,104,8,Col(1,0.85f,0.3f,1)); ui.text(lx+28,92,20,"Du",TXT);
    ui.circle(lx+10,136,6,Col(0.3f,0.6f,1,1)); ui.text(lx+28,124,20,"Airboat",TXT);
    ui.circle(lx+10,168,7,Col(0.3f,1,0.4f,1)); ui.text(lx+28,156,20,"Schlafsack",TXT);
    ui.circle(lx+10,200,8,Col(1,0.3f,0.2f,1)); ui.text(lx+28,188,20,"Todesbeutel",TXT);
    ui.rect(lx+2,226,16,12,Col(0.59f,0.27f,0.2f,1)); ui.text(lx+28,220,20,"Gebäude",TXT);
    if(ui.button(W-200,20,180,60,"Zurück",false,24)) screen=SC_PLAY;
}

// ------------------------------------------------------------------ Leistungsanzeige
void Game::drawPerf(){
    float W=ui.W, H=ui.H; char b[160];
    bool compact = screen!=SC_PLAY && screen!=SC_PAUSE;
    if(set.showFps&&(!set.showPerf||compact)){ snprintf(b,160,"%.0f FPS",perf.fps);
        if(screen==SC_PLAY) ui.text(W*0.5f+70,16,22,b,perf.fps>=50?GRN:(perf.fps>=28?ACC:RED));
        else if(!set.showPerf) ui.text(W*0.5f,H-30,18,b,perf.fps>=50?GRN:(perf.fps>=28?ACC:RED),1); }
    if(!set.showPerf) return;
    if(compact){ snprintf(b,160,"%.0f FPS  |  CPU %.1f ms  |  GPU %.1f ms  |  RAM frei %ld MB  |  Bremst: %s",perf.fps,perf.cpuMs,perf.gpuMs,perf.mem.availMB,perf.bottleneck.c_str());
        float tw=ui.textWidth(b,18)+30; ui.rect(W*0.5f-tw*0.5f,H-38,tw,30,Col(0,0,0,0.6f)); ui.text(W*0.5f,H-34,18,b,TXT,1); return; }
    float pw=540, px=W-pw-14, py=90, lh=27;
    ui.panel(px,py,pw,lh*13+28,0.75f);
    float y=py+10, x=px+14;
    auto line=[&](const char*s2,Col c=TXT){ ui.text(x,y,19,s2,c); y+=lh; };
    auto bar=[&](float v,float max,Col c){ ui.rect(x+360,y-lh+8,150,12,Col(0.2f,0.2f,0.2f,0.9f)); ui.rect(x+360,y-lh+8,150*clampf(v/max,0,1),12,c); };
    snprintf(b,160,"%.0f FPS  (%.1f ms pro Bild)",perf.fps,perf.frameMs); line(b,perf.fps>=50?GRN:(perf.fps>=28?ACC:RED)); bar(perf.frameMs,33,ACC);
    snprintf(b,160,"Prozessor-Zeit: %.1f ms",perf.cpuMs); line(b); bar(perf.cpuMs,33,Col(0.4f,0.7f,1));
    snprintf(b,160,"Grafikchip-Zeit: %.1f ms%s",perf.gpuMs,perf.gpuTimerAvailable?"":" (gesch.)"); line(b); bar(perf.gpuMs,33,Col(1,0.5f,0.4f));
    snprintf(b,160,"CPU-Last: %.0f %% (%d Kerne)",perf.cpuLoad,perf.cores); line(b); bar(perf.cpuLoad,100.0f*perf.cores,Col(0.4f,0.7f,1));
    snprintf(b,160,"RAM frei: %ld von %ld MB",perf.mem.availMB,perf.mem.totalMB); line(b);
    if(perf.mem.totalMB>0) bar((float)(perf.mem.totalMB-perf.mem.availMB),(float)perf.mem.totalMB,Col(0.8f,0.6f,1));
    snprintf(b,160,"RAM vom Spiel: %ld MB",perf.mem.procMB); line(b);
    snprintf(b,160,"Auflösung: %dx%d (%.0f %%)",(int)(pxW*set.renderScale/100),(int)(pxH*set.renderScale/100),set.renderScale); line(b);
    snprintf(b,160,"Draw Calls: %d   Chunks: %d",r.stats.drawCalls,r.stats.chunksDrawn); line(b);
    snprintf(b,160,"Dreiecke: %.0fk   Instanzen: %d",r.stats.tris/1000.0f,r.stats.instances); line(b);
    snprintf(b,160,"Tiere: %d   Partikel: %d",(int)animals.size(),(int)particles.size()); line(b);
    y+=4; line("Bremst gerade:",DIM);
    line(perf.bottleneck.c_str(),perf.bottleneck=="Kein Engpass"?GRN:RED);
    ui.textWrap(x,y,pw-28,16,perf.hint,DIM);
}
