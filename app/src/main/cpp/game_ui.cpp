// Raidpines - Oberfläche im Survival-Stil: HUD, Inventar, Crafting, Menüs, Mehrspieler, Einstellungen, Handbuch, Karte, Leistung
#include "game.h"
#include <cstdio>
#include <algorithm>

static const Col TXT(0.94f,0.91f,0.84f), DIM(0.62f,0.6f,0.54f), ACC(1.0f,0.66f,0.26f), RED(0.95f,0.32f,0.25f), GRN(0.55f,0.9f,0.45f), EMBER(0.88f,0.5f,0.18f);

static std::string clockStr(float t){
    float h = t<0.8f ? 6+t/0.8f*14 : 20+(t-0.8f)/0.2f*10; h=std::fmod(h,24.0f);
    char b[16]; snprintf(b,16,"%02d:%02d",(int)h,(int)((h-(int)h)*60)); return b;
}
static uint32_t seedFromText(const std::string&s){
    if(s.empty()) return 0;
    bool num=true; for(char c:s) if(c<'0'||c>'9') num=false;
    if(num&&s.size()<10) return (uint32_t)strtoul(s.c_str(),nullptr,10);
    uint32_t h=2166136261u; for(unsigned char c:s){ h^=c; h*=16777619u; } return h;
}
static const char* sizeName(int m){ return m<=1024?"Klein":(m<=1536?"Mittel":"Groß"); }

void Game::drawSlot(float x,float y,float s,ItemStack&st,bool sel,bool hot){
    ui.chamfer(x,y,s,s,7,sel?Col(0.42f,0.24f,0.08f,0.92f):Col(0.07f,0.075f,0.07f,0.82f));
    ui.chamferFrame(x,y,s,s,7,sel?2.5f:1.5f,sel?Col(1,0.7f,0.32f,0.95f):(hot?Col(0.55f,0.48f,0.38f,0.7f):Col(0.35f,0.33f,0.28f,0.6f)));
    if(sel) ui.brackets(x-3,y-3,s+6,s+6,12,3,Col(1,0.72f,0.3f,1));
    if(st.empty()) return;
    ui.icon(x+4,y+4,s-8,st.id);
    const ItemDef&d=itemDef(st.id);
    char b[16];
    if(d.cat==C_GUN){ snprintf(b,16,"%d",st.ammo); ui.text(x+s-6,y+s-24,18,b,ACC,2); }
    else if(st.count>1){ snprintf(b,16,"%d",st.count); ui.text(x+s-6,y+s-24,18,b,TXT,2); }
}

// ------------------------------------------------------------------ HUD-Bausteine
static void statBar(UI&ui,float x,float y,float w,float h,float frac,const Col&c,const Col&bg){
    ui.chamfer(x,y,w,h,h*0.4f,bg);
    int seg=20; float sw=(w-6)/seg;
    for(int i=0;i<seg;i++){ float f=(i+1)/(float)seg; if(f-1.0f/seg>=frac) break; float a= f<=frac?1.0f:(frac-(f-1.0f/seg))*seg;
        ui.rect(x+3+i*sw,y+3,sw-2,h-6,c.alpha(0.35f+0.65f*a)); }
}

void Game::drawHUD(){
    float W=ui.W, H=ui.H;
    ItemStack&held=pl.inv.slot[pl.active]; const ItemDef&d=itemDef(held.id);
    bool scoped = pl.aiming&&d.scope;
    if(scoped){ // Zielfernrohr: alles außer dem Kreis abdunkeln
        float cx=W*0.5f, cy=H*0.5f, r=H*0.44f, R=W*1.5f; int n=48;
        for(int i=0;i<n;i++){ float a0=i*2*PI/n, a1=(i+1)*2*PI/n;
            ui.tri(cx+std::cos(a0)*r,cy+std::sin(a0)*r,cx+std::cos(a0)*R,cy+std::sin(a0)*R,cx+std::cos(a1)*R,cy+std::sin(a1)*R,Col(0,0,0,1));
            ui.tri(cx+std::cos(a0)*r,cy+std::sin(a0)*r,cx+std::cos(a1)*R,cy+std::sin(a1)*R,cx+std::cos(a1)*r,cy+std::sin(a1)*r,Col(0,0,0,1)); }
        ui.ring(cx,cy,r+2,Col(0.05f,0.05f,0.05f,1));
        ui.rect(cx-r,cy-1,r*0.9f,2,Col(0,0,0,0.9f)); ui.rect(cx+r*0.1f,cy-1,r*0.9f,2,Col(0,0,0,0.9f));
        ui.rect(cx-1,cy+r*0.1f,2,r*0.9f,Col(0,0,0,0.9f)); ui.rect(cx-1,cy-r,2,r*0.9f,Col(0,0,0,0.9f));
        for(int k=1;k<5;k++) ui.rect(cx-6,cy+k*r*0.08f,12,2,Col(0,0,0,0.85f));
        ui.circle(cx,cy,2,Col(0.9f,0.1f,0.1f,1));
    }
    if(pl.hurtFlash>0) ui.rect(0,0,W,H,Col(0.6f,0,0,pl.hurtFlash*0.35f));
    if(pl.hp<25) ui.rect(0,0,W,H,Col(0.5f,0,0,(25-pl.hp)/25*0.25f*(0.7f+0.3f*std::sin(playTime*5))));
    // Status
    ui.panel(16,16,340,104,0.7f);
    ui.icon(26,24,40,I_MEDKIT); statBar(ui,72,30,270,26,pl.hp/100,Col(0.86f,0.2f,0.15f),Col(0.15f,0.05f,0.04f,0.9f));
    char b[128]; snprintf(b,128,"%d",(int)std::ceil(pl.hp)); ui.title(334,28,24,b,TXT,2);
    ui.icon(26,70,40,I_CAN_BEANS); statBar(ui,72,76,270,26,pl.hunger/100,Col(0.92f,0.6f,0.16f),Col(0.15f,0.1f,0.03f,0.9f));
    snprintf(b,128,"%d",(int)pl.hunger); ui.title(334,74,24,b,TXT,2);
    float sy=134;
    if(!pl.inv.armor.empty()){ ui.icon(22,sy-4,34,pl.inv.armor.id); snprintf(b,128,"%s  -%d %%",itemDef(pl.inv.armor.id).name,(int)(itemDef(pl.inv.armor.id).armor*100)); ui.text(60,sy,19,b,Col(0.7f,0.85f,1)); sy+=34; }
    if(pl.bleeding){ ui.title(24,sy,26,"Blutung - Verband benutzen!",RED.alpha(0.6f+0.4f*std::sin(playTime*8))); sy+=34; }
    if(pl.healPool>0){ ui.text(24,sy,20,"Heilung läuft ...",GRN); sy+=28; }
    if(!craftQueue.empty()){ const Recipe&rc=recipes()[craftQueue.front().recipe]; snprintf(b,128,"Herstellung: %s (%.0fs)%s",itemDef(rc.out).name,std::ceil(craftQueue.front().t),craftQueue.size()>1?" +":""); ui.text(24,sy,20,b,ACC); sy+=28; }
    // Uhrzeit + Mehrspieler-Info
    { float cw=150; ui.chamfer(W*0.5f-cw*0.5f,10,cw,40,10,Col(0.05f,0.05f,0.05f,0.55f)); ui.title(W*0.5f,14,30,clockStr(timeOfDay),TXT,1); }
    if(net.role!=Net::NONE){ snprintf(b,128,"%s  |  %d Spieler",isHost()?"Host":"Mehrspieler",(int)remotes.size()+1); ui.text(W*0.5f,56,17,b,DIM,1); }
    float ny=std::max(sy+10,250.0f); for(auto&n:notices){ ui.text(24,ny,21,n.text,n.c.alpha(std::min(1.0f,n.t))); ny+=28; }

    // Knöpfe oben rechts
    if(ui.button(W-96,16,80,62,"II",false,24)){ screen=SC_PAUSE; pl.aiming=false; g_audio.play(S_CLICK,0.6f); }
    if(ui.button(W-290,16,184,62,"Inventar",false,24)){ screen=SC_INVENTORY; selSlot=-1; pl.aiming=false; g_audio.play(S_CLICK,0.6f); }
    if(ui.button(W-424,16,124,62,"Karte",false,24)){ screen=SC_MAP; g_audio.play(S_CLICK,0.6f); }

    // Fadenkreuz
    if(!scoped){ float cx=W*0.5f, cy=H*0.5f, g=5+pl.recoil*3;
        Col cc(1,1,1,0.85f); ui.rect(cx-g-8,cy-1,8,2,cc); ui.rect(cx+g,cy-1,8,2,cc); ui.rect(cx-1,cy-g-8,2,8,cc); ui.rect(cx-1,cy+g,2,8,cc); ui.circle(cx,cy,1.6f,cc); }
    if(hitMarker>0){ float cx=W*0.5f, cy=H*0.5f; Col hc(1,0.3f,0.25f,hitMarker*4); ui.line(cx-12,cy-12,cx-5,cy-5,3,hc); ui.line(cx+12,cy-12,cx+5,cy-5,3,hc); ui.line(cx-12,cy+12,cx-5,cy+5,3,hc); ui.line(cx+12,cy+12,cx+5,cy+5,3,hc); }

    drawRemoteNames();

    // Schnellleiste
    float s=86, gap=8, hx=W*0.5f-(6*s+5*gap)*0.5f, hy=H-s-14;
    ui.chamfer(hx-10,hy-8,6*s+5*gap+20,s+16,12,Col(0.03f,0.03f,0.03f,0.45f));
    for(int i=0;i<6;i++){ float x=hx+i*(s+gap); drawSlot(x,hy,s,pl.inv.slot[i],i==pl.active,true);
        snprintf(b,16,"%d",i+1); ui.text(x+6,hy+3,15,b,DIM);
        if(ui.tapped(x,hy,s,s)&&pl.active!=i){ pl.active=i; pl.reloading=false; pl.aiming=false; pl.swingT=0; pl.swingHitDone=true; g_audio.play(S_CLICK,0.4f); } }
    if(!held.empty()) ui.title(W*0.5f,hy-42,26,d.name,TXT,1);

    // Joystick (achteckig, mit Skala)
    { float cx=moveTouch>=0?stickCenter.x:180, cy=moveTouch>=0?stickCenter.y:H-210; float a=moveTouch>=0?1.0f:0.45f;
      ui.poly(cx,cy,92,8,PI/8,Col(0.04f,0.04f,0.04f,0.35f*a)); ui.polyFrame(cx,cy,92,8,PI/8,3,Col(0.88f,0.5f,0.18f,0.65f*a));
      for(int k=0;k<8;k++){ float an=k*PI/4; ui.line(cx+std::cos(an)*78,cy+std::sin(an)*78,cx+std::cos(an)*90,cy+std::sin(an)*90,3,Col(1,0.8f,0.5f,0.5f*a)); }
      float kx=moveTouch>=0?stickPos.x:cx, ky=moveTouch>=0?stickPos.y:cy;
      ui.poly(kx,ky,40,6,0,Col(0.12f,0.12f,0.11f,0.75f*a)); ui.polyFrame(kx,ky,40,6,0,3,Col(0.95f,0.9f,0.8f,0.7f*a)); ui.polyFrame(kx,ky,26,6,0,2,Col(0.88f,0.5f,0.18f,0.7f*a)); }

    if(!pl.alive) return;
    // Aktionsknopf nur für Dinge, die nicht per Halten benutzt werden
    bool meleeLike = held.empty()||d.cat==C_TOOL||d.cat==C_MELEE||d.cat==C_RES||d.cat==C_AMMO;
    attackHeld=false;
    float ax=W-165, ay=H-235, ar=86;
    if(!meleeLike&&pl.boat<0){
        std::string act="Benutzen";
        switch(d.cat){ case C_GUN: act="Feuer"; break; case C_BUILD: act="Bauen"; break; case C_DEPLOY: act="Platzieren"; break; case C_FOOD: act="Essen"; break; case C_MED: act="Heilen"; break; case C_EQUIP: case C_ARMOR: act="Anlegen"; break; case C_EXPLOSIVE: act="Anheften"; break; default: break; }
        bool down=ui.held(ax-ar,ay-ar,2*ar,2*ar);
        if(down){ if((d.cat==C_GUN&&d.automatic)) attackHeld=true; else for(auto&t:ui.touches) if(t.pressed&&t.owner==3&&std::hypot(t.x-ax,t.y-ay)<ar) primaryAction(); }
        ui.poly(ax,ay,ar,8,PI/8,down?Col(0.75f,0.4f,0.12f,0.85f):Col(0.06f,0.06f,0.055f,0.62f));
        ui.polyFrame(ax,ay,ar,8,PI/8,4,Col(1,0.68f,0.3f,0.9f)); ui.polyFrame(ax,ay,ar-10,8,PI/8,1.5f,Col(1,0.8f,0.5f,0.35f));
        ui.icon(ax-36,ay-50,72,held.id); ui.title(ax,ay+24,24,act,TXT,1);
    } else if(pl.boat<0){
        // Hinweis: rechts halten zum Abbauen
        if(playTime<240) ui.text(W*0.5f,net.role!=Net::NONE?80:58,18,"Rechts gedrückt halten = abbauen / schlagen",DIM,1);
    }
    if(d.cat==C_GUN){ snprintf(b,128,"%d / %d",held.ammo,pl.inv.count(d.ammo)); ui.title(ax,ay+ar+6,30,b,held.ammo>0?TXT:RED,1);
        if(pl.reloading) ui.title(W*0.5f,H*0.5f+44,26,"Lädt nach ...",ACC,1); }
    // Springen (Sechseck mit Pfeil)
    float jx=W-340, jy=H-110, jr=58;
    bool jd=ui.held(jx-jr,jy-jr,2*jr,2*jr);
    if(jd) for(auto&t:ui.touches) if(t.pressed&&t.owner==3&&std::hypot(t.x-jx,t.y-jy)<jr) jumpReq=true;
    ui.poly(jx,jy,jr,6,0,jd?Col(0.75f,0.4f,0.12f,0.8f):Col(0.06f,0.06f,0.055f,0.55f)); ui.polyFrame(jx,jy,jr,6,0,3,Col(0.95f,0.9f,0.8f,0.7f));
    ui.line(jx-18,jy+6,jx,jy-12,5,TXT); ui.line(jx,jy-12,jx+18,jy+6,5,TXT); ui.line(jx-18,jy+20,jx,jy+2,4,TXT.alpha(0.6f)); ui.line(jx,jy+2,jx+18,jy+20,4,TXT.alpha(0.6f));
    // Nachladen / Zielen
    if(d.cat==C_GUN){ float rx=W-340, ry=H-268, rr=52; bool can=!pl.reloading&&held.ammo<d.magSize;
        ui.poly(rx,ry,rr,6,0,Col(0.06f,0.06f,0.055f,0.55f)); ui.polyFrame(rx,ry,rr,6,0,3,can?Col(1,0.68f,0.3f,0.85f):Col(0.5f,0.5f,0.5f,0.5f));
        ui.icon(rx-24,ry-30,48,d.ammo); ui.title(rx,ry+14,18,"Laden",can?TXT:DIM,1);
        if(ui.tapped(rx-rr,ry-rr,2*rr,2*rr)) reload();
        if(d.scope){ float zx=W-470, zy=H-205, zr=52;
            ui.poly(zx,zy,zr,6,0,pl.aiming?Col(0.75f,0.4f,0.12f,0.8f):Col(0.06f,0.06f,0.055f,0.55f)); ui.polyFrame(zx,zy,zr,6,0,3,Col(1,0.68f,0.3f,0.85f));
            ui.ring(zx,zy-6,18,TXT); ui.rect(zx-24,zy-7,48,2,TXT); ui.rect(zx-1,zy-30,2,48,TXT); ui.title(zx,zy+18,17,"Zielen",TXT,1);
            if(ui.tapped(zx-zr,zy-zr,2*zr,2*zr)){ pl.aiming=!pl.aiming&&!pl.reloading; g_audio.play(S_CLICK,0.5f,0.8f); } } }
    // Interaktion
    if(!prompt.empty()){ float bw=std::max(320.0f,ui.textWidth(UI::upper(prompt),26,1)+80); if(ui.button(W*0.5f-bw*0.5f,H*0.62f,bw,66,prompt,true,22)) interact(); }
    // Baumenü
    if(d.cat==C_BUILD){
        static const char* lab[]={"Fundament","Wand","Fenster","Türrahmen","Decke","Treppe"};
        float tx=380, avail=W-450-tx, bw=std::min(150.0f,(avail-30)/6), ty=90;
        for(int i=0;i<6;i++) if(ui.button(tx+i*(bw+6),ty,bw,52,lab[i],buildType==i,15)) { buildType=i; g_audio.play(S_CLICK,0.4f); }
        float mx=tx+(6*(bw+6)-3*156)*0.5f;
        for(int m=0;m<3;m++) if(ui.button(mx+m*156,ty+58,150,48,matName(m),buildMat==m,16)) { buildMat=m; g_audio.play(S_CLICK,0.4f); }
        std::vector<std::pair<ItemId,int>> cost; partCost(buildType,buildMat,cost);
        bool ok=true; for(auto&c:cost) if(pl.inv.count(c.first)<c.second) ok=false;
        ui.text(tx+3*(bw+6),ty+116,20,"Kosten: "+fmtCost(cost),ok?GRN:RED,1);
        if(ui.button(W-440,H-410,180,56,"Abreißen",false,18)) demolishAimed();
        if(ghost.type==255) ui.text(W*0.5f,H*0.5f+44,20,buildType==BP_FOUNDATION?"Auf den Boden zielen":(buildType==BP_FLOOR?"Auf Wandoberkante zielen":"Auf ein Fundament oder eine Decke zielen"),DIM,1);
    }
    if(d.cat==C_DEPLOY&&held.id!=I_DOOR){ if(ui.button(W-440,H-410,180,56,"Drehen",false,18)) placeRot=(placeRot+1)%4; }
    if(d.cat==C_DEPLOY&&held.id==I_DOOR&&ghost.type==255) ui.text(W*0.5f,H*0.5f+44,20,"Auf einen Türrahmen zielen",DIM,1);
    if(pl.boat>=0){ ui.text(W*0.5f,H-150,22,"Joystick hoch = Gas, seitlich = Lenken",DIM,1); }
}

void Game::drawRemoteNames(){
    for(auto&rp:remotes){ vec3 p=rp.pos+vec3(0,2.15f,0); float d=length(p-r.camPos); if(d>70) continue;
        vec4 c(p.x,p.y,p.z,1); const float*m=r.vp.m; float x=m[0]*c.x+m[4]*c.y+m[8]*c.z+m[12], y=m[1]*c.x+m[5]*c.y+m[9]*c.z+m[13], w=m[3]*c.x+m[7]*c.y+m[11]*c.z+m[15];
        if(w<0.1f) continue; float sx=(x/w*0.5f+0.5f)*ui.W, sy=(1-(y/w*0.5f+0.5f))*ui.H;
        if(sx<0||sx>ui.W||sy<0||sy>ui.H) continue;
        float a=clampf(1.2f-d/70,0.2f,1);
        ui.text(sx,sy-24,18,rp.name,TXT.alpha(a),1);
        ui.rect(sx-30,sy-2,60,5,Col(0.1f,0.1f,0.1f,0.7f*a)); ui.rect(sx-30,sy-2,60*clampf(rp.hp/100,0,1),5,Col(0.85f,0.2f,0.15f,a)); }
}

// ------------------------------------------------------------------ Inventar
void Game::drawInventory(){
    float W=ui.W, H=ui.H;
    ui.rect(0,0,W,H,Col(0,0,0,0.6f));
    float lw=W*0.56f; ui.panel(16,16,lw,H-32,0.92f);
    ui.title(36,22,40,"Inventar",ACC);
    float s=std::min(78.0f,(lw-60)/6.8f), gap=6, gx=36, gy=80;
    auto slotUI=[&](int i,float x,float y){
        ItemStack&st=pl.inv.slot[i]; drawSlot(x,y,s,st,selSlot==i,i<6);
        if(ui.tapped(x,y,s,s)){
            g_audio.play(S_CLICK,0.4f);
            if(selSlot<0){ if(!st.empty()) selSlot=i; }
            else if(selSlot==i) selSlot=-1;
            else if(selSlot==100||selSlot==101){ // Ausrüstung ablegen
                if(st.empty()){
                    if(selSlot==100){ bool packEmpty=true; for(int k=24;k<36;k++) if(!pl.inv.slot[k].empty()) packEmpty=false;
                        if(i>=24) notify("Nicht in den Rucksack selbst!"); else if(!packEmpty) notify("Rucksack zuerst leeren!",RED); else { st=pl.inv.backpack; pl.inv.backpack.clear(); } }
                    else { st=pl.inv.armor; pl.inv.armor.clear(); } }
                selSlot=-1; }
            else { ItemStack&a=pl.inv.slot[selSlot];
                if(a.id==st.id&&!st.empty()&&itemDef(a.id).maxStack>1){ int k=std::min((int)a.count,itemDef(st.id).maxStack-st.count); st.count+=k; a.count-=k; if(a.count<=0) a.clear(); }
                else std::swap(a,st);
                selSlot=-1; }
        }
    };
    for(int i=0;i<18;i++) slotUI(6+i,gx+(i%6)*(s+gap),gy+(i/6)*(s+gap));
    float py=gy+3*(s+gap)+10;
    if(pl.inv.hasPack()){ ui.title(gx,py,20,"Rucksack",DIM); py+=28; for(int i=0;i<12;i++) slotUI(24+i,gx+(i%6)*(s+gap),py+(i/6)*(s+gap)); py+=2*(s+gap); }
    else { ui.text(gx,py,19,"Kein Rucksack ausgerüstet (+12 Plätze möglich)",DIM); py+=30; }
    py+=8; ui.title(gx,py,20,"Schnellleiste",DIM); py+=28;
    for(int i=0;i<6;i++) slotUI(i,gx+i*(s+gap),py);
    // Ausrüstungsplätze
    float ex=gx+6*(s+gap)+18;
    for(int e=0;e<2;e++){ float ey=gy+e*(s+36); ItemStack&eq= e==0?pl.inv.backpack:pl.inv.armor; int code= e==0?100:101;
        ui.title(ex,ey-24,16,e==0?"Rucksack":"Rüstung",DIM);
        drawSlot(ex,ey,s,eq,selSlot==code);
        if(ui.tapped(ex,ey,s,s)){
            if(selSlot>=0&&selSlot<100){ ItemStack&src=pl.inv.slot[selSlot]; const ItemDef&sd=itemDef(src.id);
                if(e==0&&src.id==I_BACKPACK&&!pl.inv.hasPack()){ pl.inv.backpack=src; src.clear(); notify("Rucksack ausgerüstet (+12 Plätze)"); }
                else if(e==1&&sd.cat==C_ARMOR){ std::swap(pl.inv.armor,src); notify(std::string(itemDef(pl.inv.armor.id).name)+" angelegt"); }
                selSlot=-1; }
            else if(selSlot<0&&!eq.empty()) selSlot=code; else selSlot=-1; } }
    // Details zum gewählten Gegenstand
    float iy=py+s+16;
    if(selSlot>=0&&selSlot<100&&!pl.inv.slot[selSlot].empty()){
        ItemStack&st=pl.inv.slot[selSlot]; const ItemDef&d=itemDef(st.id);
        ui.title(gx,iy,28,d.name,ACC); ui.textWrap(gx,iy+34,lw-60,19,d.desc,TXT);
        float bx=gx, by=H-100;
        if((d.cat==C_FOOD||d.cat==C_MED||d.cat==C_EQUIP||d.cat==C_ARMOR)&&ui.button(bx,by,180,58,d.cat==C_FOOD?"Essen":(d.cat==C_MED?"Benutzen":"Anlegen"),false,18)){ useItem(selSlot); if(st.empty()) selSlot=-1; }
        bx+=190;
        if(ui.button(bx,by,190,58,"Wegwerfen",false,18)){ dropStack(st,pl.pos+vec3(std::sin(pl.yaw),0.5f,-std::cos(pl.yaw))); st.clear(); selSlot=-1; }
        bx+=200;
        if(st.count>1&&ui.button(bx,by,150,58,"Teilen",false,18)){ int half=st.count/2; for(int k=6;k<pl.inv.usable();k++) if(pl.inv.slot[k].empty()){ pl.inv.slot[k]=st; pl.inv.slot[k].count=(int16_t)half; st.count-=half; break; } selSlot=-1; }
    } else if(selSlot>=100) ui.text(gx,iy,19,"Auf einen freien Platz tippen, um es abzulegen.",DIM);
    else ui.text(gx,iy,19,"Tippe einen Gegenstand an, dann einen anderen Platz zum Verschieben.",DIM);
    drawCrafting(lw+30,16,W-lw-46,H-32);
    if(ui.button(W-96,16,80,58,"X",false,24)){ screen=SC_PLAY; selSlot=-1; }
}

// ------------------------------------------------------------------ Container (Kiste, Ofen, Feuer, Beutel)
void Game::drawContainer(){
    float W=ui.W, H=ui.H;
    if(openDeploy<0||openDeploy>=(int)deploys.size()||length(deploys[openDeploy].pos-pl.pos)>4.5f){ screen=SC_PLAY; openDeploy=-1; return; }
    Deployable&dp=deploys[openDeploy];
    ui.rect(0,0,W,H,Col(0,0,0,0.6f));
    float lw=W*0.5f-22; ui.panel(16,16,lw,H-32,0.92f); ui.panel(W*0.5f+6,16,W*0.5f-22,H-32,0.92f);
    ui.title(36,22,34,"Dein Inventar",ACC);
    static const char* names[]={"Lagerfeuer","Brennofen","Holzkiste","Schlafsack","Beutel"};
    ui.title(W*0.5f+28,22,34,names[dp.type],ACC);
    ui.text(36,66,18,"Antippen = in den Behälter legen",DIM); ui.text(W*0.5f+28,66,18,"Antippen = ins Inventar nehmen",DIM);
    float s=std::min(74.0f,(lw-50)/6.5f), gap=6; bool changed=false;
    int U=pl.inv.usable(); std::vector<int> order; for(int i=6;i<U;i++) order.push_back(i); for(int i=0;i<6;i++) order.push_back(i);
    for(size_t i=0;i<order.size();i++){ int idx=order[i];
        float x=36+(i%6)*(s+gap), y=98+(i/6)*(s+gap)+(idx<6?12:0); ItemStack&st=pl.inv.slot[idx]; drawSlot(x,y,s,st,false,idx<6);
        if(ui.tapped(x,y,s,s)&&!st.empty()){ int rest=dp.cont.add(st.id,st.count,st.ammo); if(rest==st.count) notify("Behälter voll!",RED); st.count=(int16_t)rest; if(rest<=0) st.clear(); changed=true; g_audio.play(S_CLICK,0.4f); } }
    float cx=W*0.5f+28;
    for(size_t i=0;i<dp.cont.slots.size();i++){ float x=cx+(i%6)*(s+gap), y=98+(i/6)*(s+gap); ItemStack&st=dp.cont.slots[i]; drawSlot(x,y,s,st,false);
        if(ui.tapped(x,y,s,s)&&!st.empty()){ int rest=pl.inv.add(st.id,st.count,st.ammo); if(rest==st.count) notify("Inventar voll!",RED); st.count=(int16_t)rest; if(rest<=0) st.clear(); changed=true; g_audio.play(S_CLICK,0.4f); } }
    if(dp.type==D_FURNACE||dp.type==D_CAMPFIRE){
        float by=98+((dp.cont.slots.size()+5)/6)*(s+gap)+20;
        ui.title(cx,by,24,dp.on?"Brennt":"Aus",dp.on?ACC:DIM);
        ui.textWrap(cx,by+34,W*0.5f-60,18,dp.type==D_FURNACE?"Eisenerz und Brennstoff (Holz oder Kohle) hineinlegen, dann anzünden. Kohle brennt länger.":"Rohes Fleisch und Holz hineinlegen, dann anzünden. Spendet nachts Licht.",TXT);
        if(ui.button(cx,by+110,230,62,dp.on?"Löschen":"Anzünden",dp.on,20)){
            if(!dp.on){ bool fuel=false; for(auto&s2:dp.cont.slots) if(s2.id==I_WOOD||(dp.type==D_FURNACE&&s2.id==I_COAL)) fuel=true; if(fuel||dp.fuel>0) dp.on=true; else notify("Kein Brennstoff!",RED); }
            else dp.on=false; changed=true; g_audio.play(S_CLICK,0.5f); }
    }
    if(dp.type==D_LOOTBAG){ char b[64]; snprintf(b,64,"Verschwindet in %d:%02d min",(int)dp.life/60,(int)dp.life%60); ui.text(cx,H-70,20,b,RED); }
    if(changed) netContainer(dp);
    if(ui.button(W-96,16,80,58,"X",false,24)){ screen=SC_PLAY; openDeploy=-1; }
}

// ------------------------------------------------------------------ Hauptmenü
void Game::drawMainMenu(){
    float W=ui.W, H=ui.H;
    // Abdunklung links, Vignette
    float pw=std::min(560.0f,W*0.42f);
    for(int i=0;i<12;i++){ float a=0.78f*(1-i/12.0f); ui.rect(i*pw/12,0,pw/12+1,H,Col(0.02f,0.025f,0.02f,a)); }
    ui.rect(pw,0,W-pw,H,Col(0,0,0,0.12f));
    ui.title(56,46,104,"Raidpines",Col(0.97f,0.72f,0.3f));
    ui.stripes(60,168,pw-140,12,Col(0.88f,0.5f,0.18f,0.8f));
    ui.title(60,190,26,"Überleben. Sammeln. Bauen. Raiden.",DIM);
    float bx=56, by=250, bw=pw-112, bh=66, g=12;
    if(ui.button(bx,by,bw,bh,"Einzelspieler",true,26)){ newGameMulti=false; seedInput.clear(); screen=SC_NEWGAME; g_audio.play(S_CLICK,0.6f); } by+=bh+g;
    if(ui.button(bx,by,bw,bh,"Mehrspieler (WLAN)",false,26)){ net.close(); net.startDiscovery(); screen=SC_LOBBY; g_audio.play(S_CLICK,0.6f); } by+=bh+g;
    if(ui.button(bx,by,bw,bh,"Einstellungen",false,26)){ prevScreen=SC_MAIN; screen=SC_SETTINGS; settingsScroll=0; g_audio.play(S_CLICK,0.6f); } by+=bh+g;
    if(ui.button(bx,by,bw,bh,"Handbuch",false,26)){ prevScreen=SC_MAIN; screen=SC_MANUAL; manualScroll=0; g_audio.play(S_CLICK,0.6f); } by+=bh+g;
    if(ui.button(bx,by,bw,bh,"Beenden",false,26)){ saveSettings(); requestQuit(); }
    ui.text(58,H-40,18,"Version " RAIDPINES_VERSION "   |   Spieler: "+set.playerName,DIM);
}

// ------------------------------------------------------------------ Neues Spiel (Einzelspieler oder Host)
void Game::drawNewGame(){
    float W=ui.W, H=ui.H; ui.rect(0,0,W,H,Col(0,0,0,0.55f));
    float pw=std::min(980.0f,W-60), px=(W-pw)*0.5f; ui.panel(px,20,pw,H-40,0.94f);
    ui.title(px+30,26,44,newGameMulti?"Spiel hosten":"Einzelspieler",ACC);
    if(ui.button(px+pw-200,30,170,58,"Zurück",false,20)){ screen=newGameMulti?SC_LOBBY:SC_MAIN; if(newGameMulti) net.startDiscovery(); return; }
    float x=px+30, y=110, w=pw-60;
    if(!newGameMulti&&hasSave){
        ui.chamfer(x,y,w,86,12,Col(0.1f,0.1f,0.09f,0.8f));
        ui.title(x+20,y+12,26,"Gespeicherte Welt",TXT); ui.text(x+20,y+50,18,"Dein letzter Spielstand mit allen Bauten",DIM);
        if(ui.button(x+w-290,y+14,270,58,"Weiterspielen",true,20)){ load(); g_audio.play(S_CLICK,0.6f); return; }
        y+=106;
    }
    ui.title(x,y,26,"Neue Welt",TXT); y+=40;
    ui.text(x+6,y+18,22,"Seed",TXT);
    std::string shown= seedInput.empty()? "(zufällig)" : seedInput;
    if(ui.button(x+180,y+6,w-180-200,54,shown,false,20)) openKeyboard(2,seedInput,20,false,SC_NEWGAME);
    if(ui.button(x+w-190,y+6,190,54,"Würfeln",false,18)){ char b[16]; snprintf(b,16,"%u",(uint32_t)(rng.next()%900000000u+100000000u)); seedInput=b; }
    y+=74;
    newGameSize=ui.choice(x,y,w,"Weltgröße",{"Klein 1 km","Mittel 1,5 km","Groß 2 km"},newGameSize); y+=74;
    ui.textWrap(x+6,y,w-12,17,"Gleicher Seed + gleiche Größe = exakt gleiche Karte. Seeds können Zahlen oder Wörter sein.",DIM); y+=56;
    if(!newGameMulti&&hasSave) ui.text(x+6,y,17,"Achtung: Eine neue Welt überschreibt den gespeicherten Spielstand.",RED.alpha(0.85f));
    std::string lbl= newGameMulti? "Spiel starten" : "Welt erstellen";
    if(ui.button(px+pw*0.5f-180,H-120,360,72,lbl,true,26)){
        uint32_t sd=seedFromText(seedInput); if(sd==0){ sd=(uint32_t)(rng.next()%900000000u+100000000u); char b[16]; snprintf(b,16,"%u",sd); seedText=b; } else seedText=seedInput;
        int sz= newGameSize==0?1024:(newGameSize==1?1536:2048);
        if(newGameMulti){ if(!net.startHost(set.playerName,sd,sz)){ notify("Host konnte nicht starten: "+net.error,RED); return; } }
        else net.close();
        std::remove((savePath()+"/save.dat").c_str()); hasSave=false;
        beginWorld(sd,sz,false); g_audio.play(S_CLICK,0.7f);
    }
}

// ------------------------------------------------------------------ Mehrspieler-Lobby
void Game::drawLobby(){
    float W=ui.W, H=ui.H; ui.rect(0,0,W,H,Col(0,0,0,0.55f));
    float pw=std::min(1100.0f,W-60), px=(W-pw)*0.5f; ui.panel(px,20,pw,H-40,0.94f);
    ui.title(px+30,26,44,"Mehrspieler im WLAN",ACC);
    if(ui.button(px+pw-200,30,170,58,"Zurück",false,20)){ net.stopDiscovery(); net.close(); screen=SC_MAIN; return; }
    float x=px+30, y=104, w=pw-60;
    if(joining){ ui.title(x,y+10,28,"Verbinde ...",TXT); ui.text(x,y+52,19,joinIp,DIM);
        if(ui.button(x,y+100,240,58,"Abbrechen",false,18)){ joining=false; net.close(); net.startDiscovery(); } return; }
    ui.text(x,y,19,"Offene Spiele werden automatisch gefunden. Dein Name: "+set.playerName,DIM); y+=36;
    float listH=H-y-150;
    ui.chamfer(x,y,w,listH,12,Col(0.06f,0.06f,0.055f,0.8f));
    if(net.found.empty()){ float t=(float)std::fmod(nowSeconds(),1.5); std::string dots(1+(int)(t*2),'.'); ui.title(x+w*0.5f,y+listH*0.5f-30,26,"Suche nach Spielen"+dots,DIM,1);
        ui.text(x+w*0.5f,y+listH*0.5f+10,17,"Alle Geräte müssen im selben WLAN sein.",DIM,1); }
    float ry=y+10;
    for(auto&g:net.found){ if(ry>y+listH-70) break;
        char b[160]; snprintf(b,160,"%s   |   %d Spieler   |   Welt %s   |   Seed %u",g.name.c_str(),g.players,sizeName(g.size),g.seed);
        bool sameVer= g.version==RAIDPINES_VERSION;
        if(ui.button(x+10,ry,w-20,64,b,false,16,sameVer)){ joinIp=g.ip; joining=true; helloSent=false; net.stopDiscovery(); if(!net.connectTo(g.ip,g.port)){ joining=false; notify(net.error,RED); } }
        if(!sameVer) ui.text(x+w-30,ry+40,14,"andere Version "+g.version,RED,2);
        ry+=72; }
    float by=H-120;
    if(ui.button(x,by,w*0.32f,66,"Spiel hosten",true,20)){ net.stopDiscovery(); newGameMulti=true; seedInput.clear(); screen=SC_NEWGAME; }
    if(ui.button(x+w*0.34f,by,w*0.32f,66,"Per IP beitreten",false,18)) openKeyboard(3,joinIp.empty()?"192.168.":joinIp,15,true,SC_LOBBY);
    if(ui.button(x+w*0.68f,by,w*0.32f,66,"Name ändern",false,18)) openKeyboard(1,set.playerName,16,false,SC_LOBBY);
}

void Game::drawLoading(){
    float W=ui.W, H=ui.H; ui.rect(0,0,W,H,Col(0.03f,0.035f,0.03f,0.97f));
    ui.title(W*0.5f,H*0.3f,80,"Raidpines",Col(0.97f,0.72f,0.3f),1);
    ui.title(W*0.5f,H*0.5f,30,joining?"Verbinde mit Host ...":"Welt wird erzeugt ...",TXT,1);
    char b[96]; snprintf(b,96,"Seed %u   |   %s",worldSeed,sizeName(worldSize)); ui.text(W*0.5f,H*0.5f+50,20,b,DIM,1);
    float t=(float)std::fmod(nowSeconds()*0.8,1.0); ui.chamfer(W*0.5f-220,H*0.66f,440,16,5,Col(0.15f,0.15f,0.14f,1)); ui.chamfer(W*0.5f-220+t*360,H*0.66f,80,16,5,EMBER);
}

// ------------------------------------------------------------------ Bildschirmtastatur
void Game::openKeyboard(int target,const std::string&init,int maxLen,bool numeric,Screen ret){ kbTarget=target; kbText=init; kbMaxLen=maxLen; kbNumeric=numeric; kbReturn=ret; screen=SC_KEYBOARD; }
void Game::drawKeyboard(){
    float W=ui.W, H=ui.H; ui.rect(0,0,W,H,Col(0,0,0,0.75f));
    static const char* titles[]={"","Spielername","Seed eingeben","IP-Adresse des Hosts"};
    ui.title(W*0.5f,30,36,titles[kbTarget],ACC,1);
    ui.chamfer(W*0.5f-360,90,720,70,12,Col(0.08f,0.08f,0.075f,0.95f)); ui.chamferFrame(W*0.5f-360,90,720,70,12,2,EMBER);
    bool blink=std::fmod(nowSeconds(),1.0)<0.5; ui.text(W*0.5f,108,30,kbText+(blink?"|":" "),TXT,1);
    std::vector<std::string> rows= kbNumeric? std::vector<std::string>{"123","456","789",".0"} : std::vector<std::string>{"1234567890","QWERTZUIOP","ASDFGHJKL","YXCVBNM-_"};
    float kw=kbNumeric?120:std::min(118.0f,(W-80)/10.5f), kh=kbNumeric?78:72, y=190;
    for(auto&row:rows){ float rw=row.size()*(kw+8); float x=W*0.5f-rw*0.5f;
        for(char c:row){ std::string k(1,c); if(ui.button(x,y,kw,kh,k,false,26)&&(int)kbText.size()<kbMaxLen){ char ch=c; if(!kbNumeric&&kbTarget!=2&&ch>='A'&&ch<='Z'&&!kbText.empty()) ch=(char)(ch+32); kbText+=ch; g_audio.play(S_CLICK,0.3f); } x+=kw+8; }
        y+=kh+8; }
    float bw=220; float x=W*0.5f-(bw*3+24)*0.5f;
    if(!kbNumeric&&ui.button(x,y+6,bw,66,"Leerzeichen",false,18)&&(int)kbText.size()<kbMaxLen) kbText+=' ';
    if(ui.button(x+bw+12,y+6,bw,66,"Löschen",false,18)&&!kbText.empty()){ size_t i=kbText.size()-1; while(i>0&&((unsigned char)kbText[i]&0xC0)==0x80) i--; kbText.erase(i); }
    if(ui.button(x+2*(bw+12),y+6,bw,66,"OK",true,22)){
        if(kbTarget==1){ if(!kbText.empty()) set.playerName=kbText; saveSettings(); }
        else if(kbTarget==2) seedInput=kbText;
        else if(kbTarget==3){ joinIp=kbText; screen=SC_LOBBY; joining=true; helloSent=false; net.stopDiscovery(); if(!net.connectTo(joinIp)){ joining=false; notify(net.error.empty()?"Verbindung fehlgeschlagen":net.error,RED); } return; }
        screen=kbReturn; return; }
    if(ui.button(W-200,20,180,58,"Abbrechen",false,18)) screen=kbReturn;
}

// ------------------------------------------------------------------ Türcode-Tastenfeld
void Game::drawKeypad(){
    float W=ui.W, H=ui.H; ui.rect(0,0,W,H,Col(0,0,0,0.6f));
    if(keypadPart<0||keypadPart>=(int)parts.size()){ screen=SC_PLAY; return; }
    float pw=420, ph=H-60, px=W*0.5f-pw*0.5f, py=30; ui.panel(px,py,pw,ph,0.95f);
    ui.title(W*0.5f,py+16,30,keypadSetMode?"Türcode festlegen":"Türcode eingeben",ACC,1);
    std::string shown; for(size_t i=0;i<4;i++) shown+= i<keypadText.size()? (keypadSetMode?keypadText.substr(i,1):"*") : "_";
    ui.chamfer(px+60,py+66,pw-120,64,10,Col(0.04f,0.06f,0.04f,1)); ui.title(W*0.5f,py+74,44,shown,Col(0.5f,1,0.5f),1);
    const char* keys="123456789C0K"; float kw=100, kh=std::min(80.0f,(ph-250)/4), gx=W*0.5f-(3*kw+20)*0.5f, gy=py+150;
    for(int i=0;i<12;i++){ char c=keys[i]; std::string lbl= c=='C'?"Löschen": c=='K'?"OK": std::string(1,c);
        float x=gx+(i%3)*(kw+10), y=gy+(i/3)*(kh+10);
        if(ui.button(x,y,kw,kh,lbl,c=='K',c=='C'||c=='K'?16:30)){
            g_audio.play(S_CLICK,0.4f,1.3f);
            if(c=='C') { if(!keypadText.empty()) keypadText.pop_back(); }
            else if(c=='K'){ if(keypadText.size()==4){ Part&p=parts[keypadPart]; int code=atoi(keypadText.c_str());
                if(keypadSetMode){ p.code=code; p.auth.clear(); p.auth.push_back(set.playerName);
                    if(isClient()){ Part cp=p; parts.erase(parts.begin()+keypadPart); netPart(cp,true); } else netPart(p,true);
                    notify("Türcode gespeichert",GRN); rebuildPartBoxes(); screen=keypadReturn; }
                else if(code==p.code){ p.auth.push_back(set.playerName); p.open=true; rebuildPartBoxes(); sound3D(S_DOOR,p.pos,0.8f); netPart(p,true); notify("Code richtig - Tür entsperrt",GRN); screen=keypadReturn; }
                else { notify("Falscher Code!",RED); keypadText.clear(); g_audio.play(S_EMPTY,0.8f,0.6f); } } }
            else if(keypadText.size()<4) keypadText+=c; } }
    if(!keypadSetMode&&ui.button(px+pw-150,py+ph-70,130,54,"Zurück",false,16)) screen=keypadReturn;
}

void Game::drawCrafting(float x,float y,float w,float h){
    ui.panel(x,y,w,h,0.9f);
    ui.title(x+18,y+10,34,"Herstellen",ACC);
    const auto&rc=recipes();
    float listY=y+56, listH=h-56-200, rowH=62;
    craftScroll+=ui.scrollDrag(x,listY,w,listH);
    float maxScroll=std::max(0.0f,rc.size()*rowH-listH); craftScroll=clampf(craftScroll,-maxScroll,0);
    for(size_t i=0;i<rc.size();i++){
        float ry=listY+i*rowH+craftScroll; if(ry<listY-rowH*0.5f||ry>listY+listH-rowH*0.5f) continue;
        bool sel=(int)i==selRecipe; bool ok=pl.inv.canAfford(rc[i]);
        ui.chamfer(x+10,ry,w-20,rowH-4,8,sel?Col(0.5f,0.29f,0.1f,0.9f):Col(0.1f,0.105f,0.1f,0.85f)); if(sel) ui.chamferFrame(x+10,ry,w-20,rowH-4,8,2,Col(1,0.7f,0.35f,0.9f));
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

void Game::drawSettings(){
    float W=ui.W, H=ui.H;
    ui.rect(0,0,W,H,Col(0,0,0,0.6f));
    float pw=std::min(1100.0f,W-40), px=(W-pw)*0.5f;
    ui.panel(px,14,pw,H-28,0.93f);
    ui.title(px+28,24,40,"Einstellungen",ACC);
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
        y=Y(); if(vis(y)){ int v=ui.choice(x,y,w,"Schatten",{"Aus","Mittel","Hoch"},set.shadows); if(v!=set.shadows){ set.shadows=v; set.preset=4; changed=true; } }
        y=Y(); if(vis(y)&&ui.slider(x,y,w,"Detailstufen-Distanz (LOD)",set.lodScale,0.7f,1.5f,0.05f,"x%.2f")){ set.preset=4; changed=true; }
        y=Y(); if(vis(y)){ int v=ui.choice(x,y,w,"Bildrate",{"30 FPS","60 FPS","Max."},set.fpsLimit); if(v!=set.fpsLimit){ set.fpsLimit=v; changed=true; } }
        y=Y(); if(vis(y)) ui.text(x+8,y+20,18,set.preset==4?"Stufe: Benutzerdefiniert":"Tipp: Leistungsanzeige (Tab Anzeige) zeigt, was bremst.",DIM);
    } else if(settingsTab==1){
        static const char* nm[]={"Gesamtlautstärke","Waffen","Effekte","Tiere","Umgebung","Fahrzeuge","Menü"};
        for(int i=0;i<7;i++){ float y=Y(); if(vis(y)&&ui.slider(x,y,w,nm[i],set.vol[i],0,100,5,"%.0f %%")){ changed=true; } }
        float y=Y(); if(vis(y)&&ui.button(x+8,y+6,280,56,"Testton abspielen",false,20)){ applySettings(); g_audio.play(S_SHOT_PISTOL,0.7f); }
    } else if(settingsTab==2){
        { float y=Y(); if(vis(y)){ ui.text(x+8,y+18,24,"Spielername",Col(0.9f,0.88f,0.82f)); if(ui.button(x+w*0.42f,y+8,w*0.58f-6,50,set.playerName,false,20)) openKeyboard(1,set.playerName,16,false,SC_SETTINGS); } }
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

void Game::drawManual(){
    float W=ui.W, H=ui.H;
    ui.rect(0,0,W,H,Col(0,0,0,0.65f));
    ui.panel(14,14,W-28,H-28,0.94f);
    ui.title(36,24,40,"Handbuch",ACC);
    if(ui.button(W-214,20,180,60,"Zurück",false,24)){ screen=prevScreen; return; }
    static const char* pages[]={"Steuerung","Überleben","Abbau","Waffen","Herstellung","Bauen","Tiere","Airboat","Mehrspieler"};
    for(int i=0;i<9;i++) if(ui.button(36,90+i*64,230,56,pages[i],manualPage==i,19)){ manualPage=i; manualScroll=0; }
    std::string t;
    switch(manualPage){
    case 0: t="Linke Bildschirmhälfte: virtueller Joystick zum Laufen. Ganz nach vorne schieben = Sprinten.\nRechte Bildschirmhälfte: Wischen zum Umsehen. Finger rechts gedrückt halten = abbauen bzw. zuschlagen (Werkzeuge, Äxte, Schwerter, Faust).\nAktionsknopf rechts (nur bei Schusswaffen, Hammer, Essen, Medizin, Platzierbarem, C4): bei Waffen gedrückt halten für Dauerfeuer.\nZielen: beim Scharfschützengewehr schaltet der Knopf das Zielfernrohr ein.\nLaden: Waffe mit Munition aus dem Inventar nachladen.\nSchnellleiste unten: Gegenstand antippen, um ihn in die rechte Hand zu nehmen.\nBenutzen-Knopf in der Mitte erscheint, wenn du etwas aufheben, öffnen oder benutzen kannst.\nInventar, Karte und Pause oben rechts."; break;
    case 1: t="Du hast 100 HP. Hunger sinkt mit der Zeit; bei leerem Magen verlierst du HP. Ist der Magen gut gefüllt, regenerierst du langsam.\nEssen: Äpfel, Dosenbohnen, Thunfisch, Schokoriegel und gebratenes Fleisch. Rohes Fleisch schadet etwas - am Lagerfeuer braten!\nBlutung entsteht durch Tierbisse und kostet laufend HP. Ein Verband oder Medkit stoppt sie.\nVerband: heilt 15 HP. Medkit: heilt 60 HP.\nBeim Tod fällt alles in einen Beutel. Er bleibt 30 Minuten liegen - hol dir deine Sachen zurück!\nEin Schlafsack ist ein eigener Startpunkt nach dem Tod.\nWerkzeuge und Waffen verschleißen nicht.\nRüstung (im Inventar anlegen): Leder -20 %, Holz -35 %, Eisen -55 % Schaden."; break;
    case 2: t="Bäume und Holzstapel geben Holz, Steinbrocken geben Stein, rostige Brocken Eisenerz und schwarze Brocken Kohle.\nMit der Hand oder dem Stein-Werkzeug geht es langsam. Äxte fällen Bäume und Holzstapel deutlich schneller (Holz < Stein < Eisen). Spitzhacken bauen Stein, Eisenerz und Kohle schneller ab.\nPflanzen mit langen Blättern geben Pflanzenfasern: einfach den Benutzen-Knopf drücken.\nBessere Werkzeuge bauen nicht nur schneller ab, sondern bringen insgesamt auch mehr Ertrag.\nAbgebaute Rohstoffe wachsen nach einigen Minuten nach.\nEisenerz wird im Brennofen zu Eisen geschmolzen (Brennstoff: Holz oder Kohle).\nLoot liegt in Häusern, Lagerhallen, Containern, an der Tankstelle und am Straßenrand und wird nachgefüllt."; break;
    case 3: t="Pistole: 30 Schaden, 12 Schuss, halbautomatisch, Pistolenmunition.\nSturmgewehr: 34 Schaden, 30 Schuss, vollautomatisch, Gewehrmunition, stärkerer Rückstoß.\nWaffen findest du vor allem in Lagerhallen und Containern. Munition kann auch aus Eisen und Kohle hergestellt werden.\nScharfschützengewehr: 95 Schaden (Kopftreffer x1,6), 5 Schuss, Repetierer. Mit Zielen das Zielfernrohr nutzen.\nBogen: 48 Schaden, leise, Pfeile fliegen im Bogen (weiter weg höher zielen). Der nächste Pfeil wird automatisch eingelegt. Steckende Pfeile sammelst du im Vorbeigehen wieder ein.\nSchwerter: Holz 22, Stein 33, Eisen 48 Schaden pro Schlag.\nC4: an ein Bauteil heften, nach 10 Sekunden ist genau dieses Teil zerstört. Sehr teuer (Tierfett, Eisen, Kohle, Stoff, Leder).\nIn Bewegung oder in der Luft streuen Waffen stärker."; break;
    case 4: { t="Im Inventar rechts findest du alle Rezepte. Antippen, dann Herstellen. Die Herstellung läuft im Hintergrund weiter.\n\n";
        for(auto&rc:recipes()){ char b[160]; snprintf(b,160,"%s%s: %s\n",itemDef(rc.out).name,rc.outCount>1?(" x"+std::to_string(rc.outCount)).c_str():"",fmtCost(rc.cost).c_str()); t+=b; } break; }
    case 5: t="Hammer in die Hand nehmen: Oben erscheint das Baumenü mit Fundament, Wand, Fenster, Türrahmen, Decke und Treppe sowie den Materialien Holz, Stein und Eisen.\nGrüne Vorschau = baubar, rot = nicht möglich. Bauen-Knopf platziert das Teil.\nFundamente kommen auf den Boden (Raster 3 x 3 m). Wände, Fenster und Türrahmen rasten an den Kanten von Fundamenten oder Decken ein. Decken auf die Oberkante von Wänden zielen. Treppen auf ein Fundament oder eine Decke setzen.\nEine Holztür setzt du in einen Türrahmen (Tür in die Hand nehmen und auf den Rahmen zielen).\nFundamente übernehmen automatisch die Höhe benachbarter Fundamente - so wird die Basis eben, auch am Hang.\nTüren bekommen beim Einsetzen einen 4-stelligen Zahlencode. Wer den Code einmal richtig eingegeben hat, kann die Tür danach immer öffnen.\nAbreißen kann nur der Erbauer und gibt die Hälfte der Kosten zurück. Fremde Basen lassen sich nur mit C4 knacken.\nLagerfeuer, Brennofen, Holzkiste und Schlafsack platzierst du direkt aus der Hand."; break;
    case 6: t="Wolf: 100 HP, 12 Schaden pro Biss, erkennt dich auf ca. 30 m (nachts mehr), schneller als du. Meist im Wald, oft zu zweit.\nBär: 260 HP, 25 Schaden, erkennt dich auf ca. 22 m. Wald und Berge.\nWildschwein: 90 HP, 10 Schaden, greift nur aus der Nähe (ca. 9 m) oder gereizt an.\nHuhn: 20 HP, harmlos, läuft weg.\nAlle Tiere lassen Fleisch und Leder fallen: erlegtes Tier anschauen und Ausnehmen drücken.\nTiere schwimmen nicht - Wasser und das Airboat sind eine gute Flucht."; break;
    case 7: t="An Seen, am Fluss und an der Küste liegen Airboats. Anschauen und Benutzen drücken zum Einsteigen.\nJoystick nach vorne = Gas, zur Seite = Lenken, nach hinten = langsam rückwärts.\nAuf Wasser bis ca. 60 km/h schnell, an Land rutscht es nur langsam.\nMit dem Knopf Aussteigen verlässt du das Boot.";
        break;
    case 8: t="Mehrspieler im selben WLAN: Ein Spieler wählt Mehrspieler > Spiel hosten, legt Seed und Weltgröße fest und startet. Alle anderen öffnen Mehrspieler - offene Spiele im WLAN erscheinen automatisch in der Liste. Antippen zum Beitreten.\nFalls kein Spiel erscheint (manche Router blockieren die Suche): Per IP beitreten und die IP-Adresse eingeben, die beim Host angezeigt wird.\nAndere Spieler können dich angreifen und deine Basis mit C4 sprengen. Türcodes schützen deine Basis.\nDer Host speichert die Welt. Verlässt der Host das Spiel, endet die Runde für alle."; break;
    }
    float tx=290, tw=W-28-tx-30, ty=100;
    manualScroll+=ui.scrollDrag(tx,ty,tw,H-ty-40);
    float th=0; ui.textWrap(tx,ty+manualScroll,tw,21,t,TXT,1.4f,&th);
    manualScroll=clampf(manualScroll,-std::max(0.0f,th-(H-ty-60)),0);
}


// ------------------------------------------------------------------ Pause / Tod / Karte
void Game::drawPause(){
    float W=ui.W, H=ui.H; ui.rect(0,0,W,H,Col(0,0,0,0.6f));
    float bw=440, bx=W*0.5f-bw*0.5f, by=H*0.5f-250;
    ui.title(W*0.5f,by-86,52,"Pause",ACC,1);
    char b[96]; snprintf(b,96,"Seed %s   |   %s",seedText.empty()?std::to_string(worldSeed).c_str():seedText.c_str(),sizeName(worldSize)); ui.text(W*0.5f,by-26,18,b,DIM,1);
    if(ui.button(bx,by,bw,66,"Weiter",true,24)) screen=SC_PLAY; by+=78;
    if(ui.button(bx,by,bw,66,"Einstellungen",false,24)){ prevScreen=SC_PAUSE; screen=SC_SETTINGS; } by+=78;
    if(ui.button(bx,by,bw,66,"Handbuch",false,24)){ prevScreen=SC_PAUSE; screen=SC_MANUAL; } by+=78;
    if(ui.button(bx,by,bw,66,"Karte",false,24)) screen=SC_MAP; by+=78;
    if(isHost()){ std::string ip=Net::localIp(); ui.text(W*0.5f,by+6,18,"Host-IP: "+ip+"  (für \"Per IP beitreten\")",DIM,1); by+=34; }
    if(ui.button(bx,by,bw,66,isClient()?"Spiel verlassen":"Speichern & Hauptmenü",false,20)){ if(pl.alive&&!isClient()) save(); saveSettings(); leaveGame(); }
}
void Game::drawDead(){
    float W=ui.W, H=ui.H; ui.rect(0,0,W,H,Col(0.25f,0,0,0.6f));
    ui.title(W*0.5f,H*0.22f,72,"Du bist gestorben",Col(1,0.45f,0.4f),1);
    ui.text(W*0.5f,H*0.22f+96,22,"Deine Sachen liegen 30 Minuten lang in einem Beutel an deinem Todesort.",TXT,1);
    float bw=440, bx=W*0.5f-bw*0.5f, by=H*0.5f;
    if(ui.button(bx,by,bw,70,"Am Strand aufwachen",true,22)) respawn(false);
    bool bag=false; for(auto&d:deploys) if(d.type==D_SLEEPBAG) bag=true;
    if(bag&&ui.button(bx,by+86,bw,70,"Im Schlafsack aufwachen",false,22)) respawn(true);
}
void Game::drawMap(){
    float W=ui.W, H=ui.H; ui.rect(0,0,W,H,Col(0,0,0,0.75f));
    float s=H-60, x=(W-s)*0.5f, y=30;
    ui.quad(x,y,s,s,0.5f,0,1,1,Col(),1);
    ui.chamferFrame(x-4,y-4,s+8,s+8,14,3,EMBER);
    auto P=[&](const vec3&p){ return vec2(x+p.x/WORLD_SIZE*s, y+p.z/WORLD_SIZE*s); };
    for(auto&b:boats){ vec2 q=P(b.pos); ui.circle(q.x,q.y,6,Col(0.3f,0.6f,1,1)); }
    for(auto&d:deploys){ vec2 q=P(d.pos); if(d.type==D_SLEEPBAG) ui.circle(q.x,q.y,7,Col(0.3f,1,0.4f,1)); else if(d.type==D_LOOTBAG) ui.circle(q.x,q.y,8,Col(1,0.3f,0.2f,1)); }
    for(auto&rp:remotes){ vec2 q=P(rp.pos); ui.poly(q.x,q.y,8,4,0,Col(0.4f,0.8f,1,1)); ui.text(q.x,q.y-26,15,rp.name,TXT,1); }
    vec2 q=P(pl.pos); ui.circle(q.x,q.y,9,Col(1,0.85f,0.3f,1));
    for(int k=1;k<=4;k++){ ui.circle(q.x+std::sin(pl.yaw)*k*6,q.y-std::cos(pl.yaw)*k*6,3,Col(1,0.85f,0.3f,1)); }
    float lx=24; ui.title(lx,30,40,"Karte",ACC);
    ui.circle(lx+10,104,8,Col(1,0.85f,0.3f,1)); ui.text(lx+28,92,20,"Du",TXT);
    ui.circle(lx+10,136,6,Col(0.3f,0.6f,1,1)); ui.text(lx+28,124,20,"Airboat",TXT);
    ui.circle(lx+10,168,7,Col(0.3f,1,0.4f,1)); ui.text(lx+28,156,20,"Schlafsack",TXT);
    ui.circle(lx+10,200,8,Col(1,0.3f,0.2f,1)); ui.text(lx+28,188,20,"Todesbeutel",TXT);
    ui.poly(lx+10,232,8,4,0,Col(0.4f,0.8f,1,1)); ui.text(lx+28,220,20,"Mitspieler",TXT);
    ui.rect(lx+2,258,16,12,Col(0.59f,0.27f,0.2f,1)); ui.text(lx+28,252,20,"Gebäude",TXT);
    if(ui.button(W-210,20,180,60,"Zurück",false,20)) screen=SC_PLAY;
}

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
