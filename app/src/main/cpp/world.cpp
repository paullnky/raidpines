// Raidpines - Weltgenerierung (feste Karte, deterministisch)
#include "world.h"
#include "models.h"
#include "platform.h"
#include <cstdio>

float WORLD_SIZE=1536; int HM_N=769; int CHUNKS=24;
static uint32_t SEED = 90210;
bool propIsNode(int t){ return t>=P_NODE_STONE && t<=P_NODE_WOOD; }

static float segDist(float px,float pz,const vec2&a,const vec2&b,float&t){
    float vx=b.x-a.x, vz=b.y-a.y, wx=px-a.x, wz=pz-a.y; float l2=vx*vx+vz*vz;
    t=l2>0?clampf((wx*vx+wz*vz)/l2,0,1):0; float dx=a.x+vx*t-px, dz=a.y+vz*t-pz; return std::sqrt(dx*dx+dz*dz);
}

// ---------------------------------------------------------------- Grundform der Landmasse (aus dem Seed)
float World::mountainMask(float x,float z) const {
    float m=0;
    for(auto&rg:ranges) for(size_t k=0;k+1<rg.size();k++){ float t; float d=segDist(x,z,rg[k],rg[k+1],t)/170.0f; m=std::max(m,std::exp(-d*d*2.0f)); }
    return m;
}
float World::baseHeight(float x,float z) const {
    float W=WORLD_SIZE;
    // verzerrte Koordinaten -> unregelmäßige Küste, Buchten, Halbinseln
    float wx=x+fbm(x/420.0f,z/420.0f,3,SEED+1)*150.0f, wz=z+fbm(x/420.0f,z/420.0f,3,SEED+2)*150.0f;
    float e=std::min(std::min(wx,W-wx),std::min(wz,W-wz))/W;   // Abstand zum Kartenrand (0..0.5)
    float land=smoothstepf(0.03f,0.15f,e+fbm(wx/330.0f,wz/330.0f,4,SEED+3)*0.085f);
    float h = 7.0f + fbm(wx/270.0f, wz/270.0f, 5, SEED+4)*15.0f + fbm(wx/70.0f, wz/70.0f, 3, SEED+5)*2.5f;
    float m=mountainMask(wx,wz);
    float r = ridged(wx/150.0f, wz/150.0f, 5, SEED+6);
    h += m*(r*100.0f+10.0f)*land;
    return lerpf(-16.0f, h, land);
}

float World::height(float x,float z) const {
    float fx=clampf(x/HM_CELL,0,HM_N-1.001f), fz=clampf(z/HM_CELL,0,HM_N-1.001f);
    int i=(int)fx, j=(int)fz; float tx=fx-i, tz=fz-j;
    float a=hm[j*HM_N+i], b=hm[j*HM_N+i+1], c=hm[(j+1)*HM_N+i], d=hm[(j+1)*HM_N+i+1];
    // Dreiecks-Interpolation passend zur Mesh-Triangulierung
    if(tx+tz<1) return a+(b-a)*tx+(c-a)*tz;
    return d+(c-d)*(1-tx)+(b-d)*(1-tz);
}
float World::waterLevel(float x,float z) const {
    if(x<0||z<0||x>WORLD_SIZE||z>WORLD_SIZE) return 0;
    float fx=clampf(x/HM_CELL,0,HM_N-1.001f), fz=clampf(z/HM_CELL,0,HM_N-1.001f);
    int i=(int)fx, j=(int)fz; float tx=fx-i, tz=fz-j;
    float a=wl[j*HM_N+i], b=wl[j*HM_N+i+1], c=wl[(j+1)*HM_N+i], d=wl[(j+1)*HM_N+i+1];
    return lerpf(lerpf(a,b,tx),lerpf(c,d,tx),tz);
}
vec3 World::normal(float x,float z) const {
    float e=HM_CELL; float hl=height(x-e,z), hr=height(x+e,z), hd=height(x,z-e), hu=height(x,z+e);
    return normalize(vec3(hl-hr, 2*e, hd-hu));
}
float World::forestMask(float x,float z) const {
    float f = fbm(x/190.0f, z/190.0f, 4, SEED+77)*1.6f + fbm(x/45.0f,z/45.0f,2,SEED+78)*0.25f;
    return smoothstepf(-0.05f, 0.25f, f);
}
int World::surface(float x,float z) const {
    int i=(int)clampf(x/HM_CELL+0.5f,0,HM_N-1), j=(int)clampf(z/HM_CELL+0.5f,0,HM_N-1);
    return surf[j*HM_N+i];
}
float World::distToRoad(float x,float z) const {
    int i=(int)clampf(x/HM_CELL+0.5f,0,HM_N-1), j=(int)clampf(z/HM_CELL+0.5f,0,HM_N-1);
    return (255-roadMask[j*HM_N+i])/255.0f*30.0f;
}

// ---------------------------------------------------------------- Seen und Flüsse
void World::carveLake(const Lake&l){
    float R=l.r;
    int i0=std::max(0,(int)((l.x-R*2.2f)/HM_CELL)), i1=std::min(HM_N-1,(int)((l.x+R*2.2f)/HM_CELL));
    int j0=std::max(0,(int)((l.z-R*2.2f)/HM_CELL)), j1=std::min(HM_N-1,(int)((l.z+R*2.2f)/HM_CELL));
    for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++){
        float x=i*HM_CELL, z=j*HM_CELL;
        float ang=std::atan2(z-l.z,x-l.x);
        float rr=R*(1.0f+0.18f*std::sin(ang*3+l.x)+0.1f*std::sin(ang*5+l.z));
        float d=dist2D(x,z,l.x,l.z)/rr;
        float&h=hm[j*HM_N+i];
        if(d<1){ float bed=l.level-0.4f-4.5f*(1-d*d); h=std::min(h,bed); wl[j*HM_N+i]=std::max(wl[j*HM_N+i],l.level); }
        else if(d<1.9f){ float t=smoothstepf(1.0f,1.9f,d); float shore=l.level+0.25f+(d-1)*1.5f; h=lerpf(std::min(h,shore),h,t);
            if(d<1.15f) wl[j*HM_N+i]=std::max(wl[j*HM_N+i],l.level); }
    }
}

void World::carveRiver(River&r){
    // Wasserstand fällt flussabwärts monoton
    int n=(int)r.pts.size(); r.level.resize(n);
    float lvl=1e9f;
    for(int k=0;k<n;k++){
        float h=hmAt((int)(r.pts[k].x/HM_CELL),(int)(r.pts[k].y/HM_CELL));
        lvl=std::min(lvl,h-1.2f);
        r.level[k]=std::max(lvl,0.0f);
    }
    // Ende im Meer: auslaufen lassen
    for(int k=0;k<n;k++) if(r.level[k]<=0.05f) r.level[k]=0;
    const float bank=14.0f;
    for(int k=0;k+1<n;k++){
        const vec2&a=r.pts[k]; const vec2&b=r.pts[k+1];
        float W=r.width*(0.55f+0.45f*(float)k/std::max(1,n-1));   // flussabwärts breiter
        float minx=std::min(a.x,b.x)-W*1.3f-bank, maxx=std::max(a.x,b.x)+W*1.3f+bank, minz=std::min(a.y,b.y)-W*1.3f-bank, maxz=std::max(a.y,b.y)+W*1.3f+bank;
        for(int j=std::max(0,(int)(minz/HM_CELL));j<=std::min(HM_N-1,(int)(maxz/HM_CELL));j++)
        for(int i=std::max(0,(int)(minx/HM_CELL));i<=std::min(HM_N-1,(int)(maxx/HM_CELL));i++){
            float x=i*HM_CELL, z=j*HM_CELL, t; float d=segDist(x,z,a,b,t);
            float lv=lerpf(r.level[k],r.level[k+1],t);
            float w=W*(1.0f+0.25f*vnoise(x*0.05f,z*0.05f,SEED+3));
            float&h=hm[j*HM_N+i];
            if(d<w){ float u=d/w; h=std::min(h,lv-0.5f-2.2f*(1-u*u)); wl[j*HM_N+i]=std::max(wl[j*HM_N+i],lv); }
            else if(d<w+bank){ float sm=smoothstepf(w,w+bank,d); h=std::min(h,lerpf(lv+0.35f,h,sm)); if(d<w+2.5f) wl[j*HM_N+i]=std::max(wl[j*HM_N+i],lv); }
        }
    }
}

// Fluss von einer Quelle im Gebirge bis zum Meer (oder bis zu einem anderen Fluss) verfolgen
void World::traceRiver(vec2 src,Rng&rng){
    // Grundrichtung folgt Gefälle + Zug zum Kartenrand; Mäander als seitliche Auslenkung (keine Schleifen)
    std::vector<vec2> pts;
    float W=WORLD_SIZE, c=W*0.5f;
    vec2 base=src;
    vec2 dir(src.x-c,src.y-c); { float l=std::sqrt(dir.x*dir.x+dir.y*dir.y); dir=l>0?vec2(dir.x/l,dir.y/l):vec2(1,0); }
    float phase=rng.range(0,6.28f), amp=rng.range(14,26), freq=rng.range(0.16f,0.26f);
    bool joined=false;
    for(int step=0;step<900;step++){
        float e=16; float gx=height(base.x-e,base.y)-height(base.x+e,base.y), gz=height(base.x,base.y-e)-height(base.x,base.y+e);
        float gl=std::sqrt(gx*gx+gz*gz)+1e-4f; gx/=gl; gz/=gl;
        float dl=base.x, dr=W-base.x, dt=base.y, db=W-base.y; vec2 edge;
        float m=std::min(std::min(dl,dr),std::min(dt,db));
        edge = m==dl?vec2(-1,0): m==dr?vec2(1,0): m==dt?vec2(0,-1):vec2(0,1);
        float edgeW=0.35f+0.6f*clampf(step/250.0f,0,1);
        vec2 want(gx*0.8f+edge.x*edgeW+dir.x*2.0f, gz*0.8f+edge.y*edgeW+dir.y*2.0f);
        float wl2=std::sqrt(want.x*want.x+want.y*want.y)+1e-5f; want=vec2(want.x/wl2,want.y/wl2);
        dir=vec2(lerpf(dir.x,want.x,0.15f),lerpf(dir.y,want.y,0.15f)); float d2=std::sqrt(dir.x*dir.x+dir.y*dir.y); dir=vec2(dir.x/d2,dir.y/d2);
        base=vec2(base.x+dir.x*8,base.y+dir.y*8);
        phase+=freq*(0.8f+0.4f*vnoise(base.x*0.004f,base.y*0.004f,SEED+77));
        float off=std::sin(phase)*amp*clampf(step/12.0f,0,1);
        vec2 pos(base.x-dir.y*off, base.y+dir.x*off);
        if(pos.x<4||pos.y<4||pos.x>W-4||pos.y>W-4) break;
        pts.push_back(pos);
        if(height(pos.x,pos.y)<-3.0f) break;               // im Meer angekommen
        for(auto&o:rivers){ for(size_t k=0;k+1<o.pts.size();k+=2){ float t; if(segDist(pos.x,pos.y,o.pts[k],o.pts[k+1],t)<10){ pts.push_back(vec2(lerpf(o.pts[k].x,o.pts[k+1].x,t),lerpf(o.pts[k].y,o.pts[k+1].y,t))); joined=true; break; } } if(joined) break; }
        if(joined) break;
    }
    if(pts.size()<12) return;
    River r; r.width=rng.range(5.0f,8.5f);
    std::vector<vec2> sm=pts;
    for(int pass=0;pass<2;pass++) for(size_t k=1;k+1<sm.size();k++) sm[k]=vec2((sm[k-1].x+sm[k].x*2+sm[k+1].x)*0.25f,(sm[k-1].y+sm[k].y*2+sm[k+1].y)*0.25f);
    r.pts=sm;
    carveRiver(r);
    rivers.push_back(r);
}

// ---------------------------------------------------------------- Straßen
static std::vector<vec2> smoothPath(const std::vector<vec2>&p,float step){
    std::vector<vec2> out;
    for(size_t k=0;k+1<p.size();k++){
        vec2 p0=p[k>0?k-1:k], p1=p[k], p2=p[k+1], p3=p[k+2<p.size()?k+2:k+1];
        float len=dist2D(p1.x,p1.y,p2.x,p2.y); int n=std::max(1,(int)(len/step));
        for(int i=0;i<n;i++){ float t=(float)i/n, t2=t*t, t3=t2*t;
            auto cr=[&](float a,float b,float c,float d){return 0.5f*((2*b)+(-a+c)*t+(2*a-5*b+4*c-d)*t2+(-a+3*b-3*c+d)*t3);};
            out.push_back(vec2(cr(p0.x,p1.x,p2.x,p3.x),cr(p0.y,p1.y,p2.y,p3.y))); }
    }
    out.push_back(p.back());
    return out;
}

void World::buildRoad(Road&r){
    std::vector<vec2> pts=smoothPath(r.pts,2.0f);
    int n=(int)pts.size();
    std::vector<float> raw(n), prof(n); std::vector<bool> br(n); std::vector<float> wy(n);
    for(int k=0;k<n;k++){
        raw[k]=height(pts[k].x,pts[k].y); float w=waterLevel(pts[k].x,pts[k].y);
        // Brücke, wenn hier Fluss/See-Wasser über dem Grund steht
        br[k]= (w>0.05f && w>raw[k]-0.2f); wy[k]=w;
    }
    // Brückenbereiche etwas verlängern
    std::vector<bool> br2=br; for(int k=0;k<n;k++) if(br[k]) for(int o=-4;o<=4;o++){int q=k+o; if(q>=0&&q<n) br2[q]=true;}
    for(int k=0;k<n;k++){ float s=0,wsum=0; for(int o=-12;o<=12;o++){int q=std::max(0,std::min(n-1,k+o)); float w=1.0f-std::abs(o)/13.0f; s+=raw[q]*w; wsum+=w;} prof[k]=s/wsum; }
    float bridgeY=-1e9f; for(int k=0;k<n;k++) if(br2[k]) bridgeY=std::max(bridgeY,wy[k]+2.4f);
    for(int k=0;k<n;k++) if(br2[k]) prof[k]=std::max(prof[k],bridgeY>-1e8f?bridgeY:prof[k]);
    for(int pass=0;pass<2;pass++){ std::vector<float> p2=prof; for(int k=0;k<n;k++){ float s=0,wsum=0; for(int o=-8;o<=8;o++){int q=std::max(0,std::min(n-1,k+o)); float w=1.0f-std::abs(o)/9.0f; s+=prof[q]*w; wsum+=w;} p2[k]=s/wsum; if(br2[k]) p2[k]=std::max(p2[k],bridgeY);} prof=p2; }
    r.s.resize(n);
    for(int k=0;k<n;k++){
        vec2 a=pts[std::max(0,k-1)], b=pts[std::min(n-1,k+1)];
        vec3 t=normalize(vec3(b.x-a.x,0,b.y-a.y)); vec3 nn(-t.z,0,t.x);
        r.s[k].c=vec3(pts[k].x,prof[k],pts[k].y); r.s[k].n=nn; r.s[k].bridge=br2[k]&&bridgeY>-1e8f; r.s[k].waterY=wy[k];
    }
    // Gelände an die Straße anpassen
    const float HW=4.5f, SH=9.0f;
    for(int k=0;k<n;k++){
        if(r.s[k].bridge) continue;
        vec3 c=r.s[k].c;
        for(int j=(int)((c.z-HW-SH)/HM_CELL);j<=(int)((c.z+HW+SH)/HM_CELL)+1;j++)
        for(int i=(int)((c.x-HW-SH)/HM_CELL);i<=(int)((c.x+HW+SH)/HM_CELL)+1;i++){
            if(i<0||j<0||i>=HM_N||j>=HM_N) continue;
            float d=dist2D(i*HM_CELL,j*HM_CELL,c.x,c.z);
            float t=smoothstepf(HW,HW+SH,d);
            float&h=hm[j*HM_N+i];
            float target=lerpf(c.y-0.05f,h,t);
            if(d<HW+SH) h=target;
            uint8_t m=(uint8_t)(255*(1-clampf(d/30.0f,0,1))); if(m>roadMask[j*HM_N+i]) roadMask[j*HM_N+i]=m;
        }
    }
}

// ---------------------------------------------------------------- Gebäude
void World::addBuilding(int type,float x,float z,int rot){
    Building b; b.type=type; b.x=x; b.z=z; b.rot=rot&3;
    switch(type){
        case B_HOUSE: case B_HOUSE_RUIN: b.w=8; b.d=7; break;
        case B_SHACK: b.w=6; b.d=5; break;
        case B_WAREHOUSE: b.w=18; b.d=12; break;
        case B_GASSTATION: b.w=14; b.d=14; break;
        case B_CONTAINER: b.w=2.5f; b.d=6.2f; break;
        default: b.w=6; b.d=6; break;
    }
    float hw=(b.rot&1)?b.d*0.5f:b.w*0.5f, hd=(b.rot&1)?b.w*0.5f:b.d*0.5f;
    // Untergrund mitteln und einebnen
    float s=0; int c=0;
    for(float zz=z-hd;zz<=z+hd;zz+=2) for(float xx=x-hw;xx<=x+hw;xx+=2){ s+=height(xx,zz); c++; }
    b.groundY=s/c+0.1f;
    float M=5.0f;
    for(int j=(int)((z-hd-M)/HM_CELL);j<=(int)((z+hd+M)/HM_CELL)+1;j++) for(int i=(int)((x-hw-M)/HM_CELL);i<=(int)((x+hw+M)/HM_CELL)+1;i++){
        if(i<0||j<0||i>=HM_N||j>=HM_N) continue;
        float px=i*HM_CELL, pz=j*HM_CELL;
        float dx=std::max(0.0f,std::fabs(px-x)-hw), dz=std::max(0.0f,std::fabs(pz-z)-hd);
        float d=std::sqrt(dx*dx+dz*dz); float t=smoothstepf(0.5f,M,d);
        float&h=hm[j*HM_N+i]; h=lerpf(b.groundY-0.15f,h,t);
        surf[j*HM_N+i]= d<2.0f ? 7 : surf[j*HM_N+i];
    }
    buildings.push_back(b);
}

// Wand entlang X mit Öffnungen {Mitte, Breite, Unterkante, Oberkante}
struct Opening { float c,w,b,t; };
static void wallX(std::vector<std::pair<AABB,vec3>>&out,float x0,float x1,float z,float th,float y0,float h,std::vector<Opening> ops,const vec3&col){
    std::sort(ops.begin(),ops.end(),[](const Opening&a,const Opening&b){return a.c<b.c;});
    float cur=x0;
    auto add=[&](float a,float b,float ya,float yb){ if(b-a<0.01f||yb-ya<0.01f) return; AABB bx; bx.mn=vec3(a,y0+ya,z-th*0.5f); bx.mx=vec3(b,y0+yb,z+th*0.5f); out.push_back({bx,col}); };
    for(auto&o:ops){ float a=o.c-o.w*0.5f, b=o.c+o.w*0.5f; add(cur,a,0,h); if(o.b>0) add(a,b,0,o.b); if(o.t<h) add(a,b,o.t,h); cur=b; }
    add(cur,x1,0,h);
}
static void wallZ(std::vector<std::pair<AABB,vec3>>&out,float z0,float z1,float x,float th,float y0,float h,std::vector<Opening> ops,const vec3&col){
    std::vector<std::pair<AABB,vec3>> tmp; wallX(tmp,z0,z1,0,th,y0,h,ops,col);
    for(auto&p:tmp){ AABB b; b.mn=vec3(x+p.first.mn.z,p.first.mn.y,p.first.mn.x); b.mx=vec3(x+p.first.mx.z,p.first.mx.y,p.first.mx.x); out.push_back({b,p.second}); }
}

void World::genBuildingGeometry(const Building&b,MeshBuilder*mb,std::vector<AABB>*cols,std::vector<vec3>*loot) const {
    std::vector<std::pair<AABB,vec3>> bx;       // Kollision + Optik
    std::vector<std::pair<AABB,vec3>> deco;     // nur Optik
    std::vector<vec3> lp;
    Rng rng((uint32_t)(b.x*13+b.z*7+b.type));
    float w=b.w, d=b.d, hw=w*0.5f, hd=d*0.5f;
    auto box=[&](float x0,float y0,float z0,float x1,float y1,float z1,const vec3&c,bool col=true){ AABB a; a.mn=vec3(x0,y0,z0); a.mx=vec3(x1,y1,z1); (col?bx:deco).push_back({a,c}); };
    switch(b.type){
    case B_HOUSE: case B_HOUSE_RUIN: {
        bool ruin=b.type==B_HOUSE_RUIN;
        vec3 wc = ruin? vec3(0.52f,0.5f,0.46f) : vec3(0.66f,0.62f,0.55f);
        float H=3.2f, T=0.25f;
        box(-hw,0,-hd,hw,0.2f,hd,vec3(0.42f,0.4f,0.37f));
        wallX(bx,-hw,hw,-hd+T*0.5f,T,0.2f,H,{{0,1.3f,0,2.3f},{-2.4f,1.2f,1.0f,2.0f},{2.4f,1.2f,1.0f,2.0f}},wc);
        wallX(bx,-hw,hw, hd-T*0.5f,T,0.2f,ruin?H*0.6f:H,{{-1.8f,1.4f,1.0f,2.1f},{1.8f,1.4f,1.0f,2.1f}},wc);
        wallZ(bx,-hd+T,hd-T,-hw+T*0.5f,T,0.2f,H,{{0,1.4f,1.0f,2.1f}},wc);
        wallZ(bx,-hd+T,hd-T, hw-T*0.5f,T,0.2f,ruin?1.6f:H,{{0.5f,1.4f,1.0f,2.1f}},wc);
        // Innenwand mit Durchgang
        wallZ(bx,-hd+T,hd-T,0.8f,0.15f,0.2f,ruin?2.0f:H,{{-1.2f,1.1f,0,2.2f}},wc*0.95f);
        if(!ruin){ box(-hw-0.2f,H+0.2f,-hd-0.2f,hw+0.2f,H+0.45f,hd+0.2f,vec3(0.4f,0.39f,0.37f));
                   box(-hw-0.2f,H+0.45f,-hd-0.2f,hw+0.2f,H+0.75f,-hd+0.05f,wc*0.9f); }
        else { box(-hw,0.2f,-hd,-hw+2.5f,0.6f,-hd+1.5f,vec3(0.5f,0.49f,0.46f)); }
        box(-3.4f,0.2f,1.0f,-1.6f,0.95f,2.8f,vec3(0.42f,0.3f,0.2f)); // Tisch
        lp={{-2.5f,0.25f,-1.0f},{2.5f,0.25f,1.6f},{-2.5f,1.0f,1.9f},{2.6f,0.25f,-1.8f}};
        break; }
    case B_SHACK: case B_CABIN: {
        vec3 wc(0.47f,0.36f,0.24f); float H=2.7f, T=0.15f;
        box(-hw,0,-hd,hw,0.25f,hd,vec3(0.38f,0.29f,0.2f));
        wallX(bx,-hw,hw,-hd+T*0.5f,T,0.25f,H,{{-0.8f,1.0f,0,2.1f},{1.5f,0.9f,1.0f,1.8f}},wc);
        wallX(bx,-hw,hw, hd-T*0.5f,T,0.25f,H,{},wc*0.92f);
        wallZ(bx,-hd+T,hd-T,-hw+T*0.5f,T,0.25f,H,{{0,0.9f,1.0f,1.8f}},wc*0.96f);
        wallZ(bx,-hd+T,hd-T, hw-T*0.5f,T,0.25f,H,{},wc);
        // Schrägdach (nur Optik)
        if(mb){ MeshBuilder rb; rb.color(0.36f,0.33f,0.31f,1.0f); rb.mat(1);
            mat4 m1=mat4::translate(vec3(0,H+0.25f+0.55f,-hd*0.5f))*mat4::rotX(0.38f); rb.box(vec3(0,0,0),vec3(hw+0.35f,0.06f,hd*0.56f+0.2f),&m1);
            mat4 m2=mat4::translate(vec3(0,H+0.25f+0.55f,hd*0.5f))*mat4::rotX(-0.38f); rb.box(vec3(0,0,0),vec3(hw+0.35f,0.06f,hd*0.56f+0.2f),&m2);
            rb.color(wc.x*0.9f,wc.y*0.9f,wc.z*0.9f,1); rb.mat(2);
            rb.triFlat(vec3(-hw+0.05f,H+0.25f,-hd),vec3(-hw+0.05f,H+0.25f,hd),vec3(-hw+0.05f,H+1.35f,0));
            rb.triFlat(vec3(hw-0.05f,H+0.25f,hd),vec3(hw-0.05f,H+0.25f,-hd),vec3(hw-0.05f,H+1.35f,0));
            mat4 xf=mat4::translate(vec3(b.x,b.groundY,b.z))*mat4::rotY(b.rot*PI*0.5f); mb->append(rb,xf); }
        box(1.2f,0.25f,0.8f,2.7f,0.9f,2.2f,vec3(0.4f,0.3f,0.2f));
        lp={{-1.6f,0.3f,0.8f},{1.9f,0.95f,1.5f},{0.8f,0.3f,-1.2f}};
        break; }
    case B_WAREHOUSE: {
        vec3 wc(0.58f,0.38f,0.24f); float H=6.0f, T=0.3f;
        box(-hw,0,-hd,hw,0.2f,hd,vec3(0.45f,0.44f,0.42f));
        wallX(bx,-hw,hw,-hd+T*0.5f,T,0.2f,H,{{-3.0f,5.0f,0,4.6f},{5.0f,1.2f,0,2.3f}},wc);
        wallX(bx,-hw,hw, hd-T*0.5f,T,0.2f,H,{{4.0f,1.2f,0,2.3f}},wc*0.92f);
        wallZ(bx,-hd+T,hd-T,-hw+T*0.5f,T,0.2f,H,{{0,3.0f,3.6f,4.6f}},wc*0.96f);
        wallZ(bx,-hd+T,hd-T, hw-T*0.5f,T,0.2f,H,{{0,3.0f,3.6f,4.6f}},wc);
        box(-hw-0.3f,H+0.2f,-hd-0.3f,hw+0.3f,H+0.5f,hd+0.3f,vec3(0.4f,0.38f,0.36f));
        // Regale
        for(int s=0;s<3;s++){ float zz=-2.0f+s*3.2f; box(2.0f,0.2f,zz,7.5f,2.4f,zz+1.0f,vec3(0.35f,0.36f,0.38f)); }
        box(-8.0f,0.2f,3.0f,-5.5f,1.5f,5.4f,vec3(0.3f,0.42f,0.3f)); // Kiste
        lp={{-4.0f,0.25f,0},{3.0f,2.45f,-1.5f},{5.0f,2.45f,1.7f},{6.0f,0.25f,4.5f},{-7.0f,1.55f,4.2f},{0,0.25f,4.5f}};
        break; }
    case B_GASSTATION: {
        vec3 wc(0.7f,0.68f,0.62f); float H=3.2f, T=0.25f;
        // Laden im hinteren Teil
        float z0=1.0f, z1=hd;
        box(-hw,0,-hd,hw,0.15f,hd,vec3(0.36f,0.36f,0.36f));
        wallX(bx,-5,5,z0+T*0.5f,T,0.15f,H,{{0,1.4f,0,2.3f},{-3,2.0f,0.9f,2.2f},{3,2.0f,0.9f,2.2f}},wc);
        wallX(bx,-5,5,z1-T*0.5f,T,0.15f,H,{},wc*0.9f);
        wallZ(bx,z0+T,z1-T,-5+T*0.5f,T,0.15f,H,{},wc);
        wallZ(bx,z0+T,z1-T, 5-T*0.5f,T,0.15f,H,{{3.5f,1.2f,1.0f,2.0f}},wc);
        box(-5.2f,H+0.15f,z0-0.2f,5.2f,H+0.45f,z1+0.2f,vec3(0.6f,0.2f,0.15f));
        box(-4.5f,0.15f,4.0f,-1.5f,1.1f,4.8f,vec3(0.5f,0.5f,0.52f)); // Theke
        // Tankdach mit Säulen
        for(int sx=-1;sx<=1;sx+=2) for(int sz=0;sz<2;sz++){ float px=sx*4.5f, pz=-hd+1.5f+sz*5.0f; box(px-0.2f,0.15f,pz-0.2f,px+0.2f,4.4f,pz+0.2f,vec3(0.65f,0.65f,0.65f)); }
        box(-6,4.4f,-hd+0.5f,6,4.8f,-hd+7.5f,vec3(0.75f,0.22f,0.16f));
        box(-0.6f,0.15f,-hd+3.2f,0.6f,1.6f,-hd+3.8f,vec3(0.7f,0.7f,0.2f));
        lp={{-3.0f,1.15f,4.4f},{2.5f,0.2f,3.5f},{-2.0f,0.2f,2.5f},{1.5f,0.2f,-3.0f}};
        break; }
    case B_CONTAINER: {
        vec3 cols[4]={{0.6f,0.2f,0.13f},{0.16f,0.33f,0.5f},{0.25f,0.43f,0.22f},{0.68f,0.47f,0.14f}};
        vec3 c=cols[rng.irange(0,3)];
        float H=2.6f, T=0.1f;
        box(-hw,0,-hd,hw,0.15f,hd,c*0.8f);
        box(-hw,0.15f,-hd,-hw+T,H,hd,c); box(hw-T,0.15f,-hd,hw,H,hd,c);
        box(-hw,0.15f,hd-T,hw,H,hd,c*0.9f);
        box(-hw,H,-hd,hw,H+0.12f,hd,c*0.85f);
        lp={{0,0.2f,1.5f},{0,0.2f,-0.5f}};
        break; }
    }
    // Transformieren (90°-Schritte => Boxen bleiben achsparallel)
    mat4 xf=mat4::translate(vec3(b.x,b.groundY,b.z))*mat4::rotY(b.rot*PI*0.5f);
    auto tf=[&](const AABB&a){ vec3 p0=xf.transformPoint(a.mn), p1=xf.transformPoint(a.mx); AABB r; r.mn=vec3(std::min(p0.x,p1.x),std::min(p0.y,p1.y),std::min(p0.z,p1.z)); r.mx=vec3(std::max(p0.x,p1.x),std::max(p0.y,p1.y),std::max(p0.z,p1.z)); return r; };
    int defMat = (b.type==B_SHACK||b.type==B_CABIN)?2 : (b.type==B_WAREHOUSE||b.type==B_CONTAINER)?1 : 0;
    for(auto&p:bx){ AABB r=tf(p.first); if(cols) cols->push_back(r); if(mb){ mb->color(p.second,0.9f);
        bool thinFloor=(r.mx.y-r.mn.y)<0.35f; mb->mat(thinFloor&&defMat!=2?0:defMat); mb->boxMinMax(r.mn,r.mx,false);} }
    for(auto&p:deco){ AABB r=tf(p.first); if(mb){ mb->color(p.second,0.9f); mb->mat(defMat==1?1:2); mb->boxMinMax(r.mn,r.mx,false);} }
    if(loot) for(auto&q:lp) loot->push_back(xf.transformPoint(q));
}

// ---------------------------------------------------------------- Vegetation und Rohstoffe
void World::placeProps(){
    props.clear();
    auto blocked=[&](float x,float z,float margin)->bool{
        if(x<4||z<4||x>WORLD_SIZE-4||z>WORLD_SIZE-4) return true;
        if(distToRoad(x,z)<6.5f+margin) return true;
        for(auto&b:buildings){ float hw=((b.rot&1)?b.d:b.w)*0.5f+margin+3, hd=((b.rot&1)?b.w:b.d)*0.5f+margin+3; if(std::fabs(x-b.x)<hw&&std::fabs(z-b.z)<hd) return true; }
        return false;
    };
    auto add=[&](int type,float x,float z,float scale,uint32_t h){
        Prop p; p.type=(uint8_t)type; p.x=x; p.z=z; p.y=height(x,z); p.rot=(h&1023)/1023.0f*2*PI; p.scale=scale; p.variant=(uint8_t)((h>>10)&3);
        p.maxHp=p.hp = type==P_PINE||type==P_LEAFTREE||type==P_DEADTREE ? 100 : (propIsNode(type)? 100 : 1);
        p.chunk=chunkIndex(x,z); props.push_back(p);
    };
    // Bäume: Raster mit Zufallsversatz
    const float TS=5.0f;
    for(int j=0;j<(int)(WORLD_SIZE/TS);j++) for(int i=0;i<(int)(WORLD_SIZE/TS);i++){
        uint32_t h=hash2i(i,j,SEED+100);
        float x=(i+0.15f+0.7f*hashf(i,j,SEED+101))*TS, z=(j+0.15f+0.7f*hashf(i,j,SEED+102))*TS;
        float y=height(x,z); if(y<1.8f||waterLevel(x,z)>y-0.5f) continue;
        vec3 n=normal(x,z); if(n.y<0.8f) continue;
        float fm=forestMask(x,z);
        float hiland=smoothstepf(25,60,y);
        float dens = fm*0.62f + 0.035f + hiland*0.15f;
        if(y>82) dens*=0.15f;
        if(hashf(i,j,SEED+103)>dens) continue;
        if(blocked(x,z,1)) continue;
        int type = (hashf(i,j,SEED+104) < lerpf(0.35f,0.9f,hiland)+fm*0.15f) ? P_PINE : P_LEAFTREE;
        if(hashf(i,j,SEED+105)<0.04f) type=P_DEADTREE;
        add(type,x,z,0.75f+0.6f*hashf(i,j,SEED+106),h);
    }
    // Büsche, Fasern, Rohstoffe, Felsen
    const float SS=9.0f;
    for(int j=0;j<(int)(WORLD_SIZE/SS);j++) for(int i=0;i<(int)(WORLD_SIZE/SS);i++){
        float x=(i+hashf(i,j,SEED+200))*SS, z=(j+hashf(i,j,SEED+201))*SS;
        float y=height(x,z); if(y<1.2f||waterLevel(x,z)>y-0.3f) continue;
        if(blocked(x,z,0.5f)) continue;
        vec3 n=normal(x,z); float fm=forestMask(x,z); float r=hashf(i,j,SEED+202); uint32_t h=hash2i(i,j,SEED+203);
        float mount=smoothstepf(22,55,y);
        if(n.y<0.72f){ if(r<0.25f) add(P_BOULDER,x,z,1.0f+1.6f*hashf(i,j,SEED+204),h); continue; }
        float pNode=0.045f+mount*0.09f;
        if(r<pNode){
            float q=hashf(i,j,SEED+205); int t;
            if(mount>0.4f) t = q<0.4f?P_NODE_STONE : q<0.72f?P_NODE_IRON : P_NODE_COAL;
            else t = q<0.55f?P_NODE_STONE : q<0.7f?P_NODE_IRON : q<0.8f?P_NODE_COAL : P_NODE_WOOD;
            if(fm>0.5f && q>0.8f) t=P_NODE_WOOD;
            add(t,x,z,0.9f+0.3f*hashf(i,j,SEED+206),h); continue;
        }
        if(y>80) continue;
        if(r<pNode+0.06f+(1-fm)*0.05f){ add(P_PLANT_FIBER,x,z,0.9f+0.3f*hashf(i,j,SEED+207),h); continue; }
        if(r<pNode+0.16f+fm*0.25f){ add(P_BUSH,x,z,0.7f+0.7f*hashf(i,j,SEED+208),h); continue; }
        if(r<pNode+0.2f+fm*0.25f && mount>0.2f) add(P_BOULDER,x,z,0.8f+1.2f*hashf(i,j,SEED+209),h);
    }
    for(auto&c:chunks) c.props.clear();
    for(size_t k=0;k<props.size();k++) chunks[props[k].chunk].props.push_back((int)k);
}

// ---------------------------------------------------------------- Farbe des Geländes
vec3 World::terrainColor(float x,float z,float h,const vec3&n,int s) const {
    float v=fbm(x/23.0f,z/23.0f,2,SEED+400)*0.5f+0.5f;
    float v2=vnoise(x/6.0f,z/6.0f,SEED+401)*0.5f+0.5f;
    vec3 grass=lerp3(vec3(0.27f,0.35f,0.15f),vec3(0.40f,0.40f,0.21f),v*0.85f);
    float fm=forestMask(x,z);
    grass=lerp3(grass,vec3(0.24f,0.27f,0.14f),fm*0.65f);
    vec3 dirt(0.42f,0.35f,0.25f), rock(0.46f,0.45f,0.43f), sand(0.68f,0.62f,0.47f), snow(0.9f,0.92f,0.95f), gravel(0.47f,0.45f,0.41f), mud(0.33f,0.31f,0.24f);
    vec3 c=grass;
    c=lerp3(c,dirt,smoothstepf(0.6f,0.85f,v2)*0.45f);
    float slope=1-n.y;
    c=lerp3(c,rock,smoothstepf(0.18f,0.32f,slope));
    float w=waterLevel(x,z);
    c=lerp3(c,sand,smoothstepf(w+2.2f,w+0.6f,h)*(1-smoothstepf(0.25f,0.4f,slope)));
    if(h<w-0.3f) c=lerp3(sand,mud,smoothstepf(w-0.3f,w-3.0f,h));
    c=lerp3(c,rock*0.95f,smoothstepf(45,65,h)*0.55f);
    c=lerp3(c,snow,smoothstepf(76,86,h+v*6)*(1-smoothstepf(0.35f,0.55f,slope)));
    if(s==7) c=lerp3(c,gravel,0.7f);
    float rd=distToRoad(x,z); c=lerp3(c,gravel*0.95f,(1-smoothstepf(4.5f,8.0f,rd))*0.8f);
    return c;
}

// ---------------------------------------------------------------- Wegsuche für Straßen (A* auf 16-m-Raster)
bool World::findPath(vec2 a,vec2 b,std::vector<vec2>&out){
    const float G=16; int N=(int)(WORLD_SIZE/G);
    auto idx=[&](int i,int j){ return j*N+i; };
    int si=(int)(a.x/G), sj=(int)(a.y/G), ti=(int)(b.x/G), tj=(int)(b.y/G);
    std::vector<float> cost(N*N,1e30f); std::vector<int> from(N*N,-1); std::vector<uint8_t> closed(N*N,0);
    auto cellCost=[&](int i,int j)->float{
        float x=(i+0.5f)*G, z=(j+0.5f)*G; float h=height(x,z);
        if(h<0.5f) return -1;                                   // Meer
        float w=waterLevel(x,z); bool wet=w>h-0.2f && w>0.05f;
        float sl=std::fabs(height(x+G,z)-height(x-G,z))+std::fabs(height(x,z+G)-height(x,z-G));
        return 1.0f+sl*0.9f+(wet?14.0f:0.0f)+(h>45?6.0f:0.0f);
    };
    struct Q{ float f; int id; bool operator<(const Q&o)const{return f>o.f;} };
    std::vector<Q> heap; auto push=[&](float f,int id){ heap.push_back({f,id}); std::push_heap(heap.begin(),heap.end()); };
    cost[idx(si,sj)]=0; push(0,idx(si,sj));
    int target=idx(ti,tj); int it=0;
    while(!heap.empty()&&it<200000){ it++;
        std::pop_heap(heap.begin(),heap.end()); Q q=heap.back(); heap.pop_back();
        if(closed[q.id]) continue; closed[q.id]=1; if(q.id==target) break;
        int ci=q.id%N, cj=q.id/N;
        for(int dj=-1;dj<=1;dj++) for(int di=-1;di<=1;di++){ if(!di&&!dj) continue; int ni=ci+di, nj=cj+dj; if(ni<1||nj<1||ni>=N-1||nj>=N-1) continue;
            int nid=idx(ni,nj); if(closed[nid]) continue; float c=cellCost(ni,nj); if(c<0) continue;
            float nc=cost[q.id]+c*((di&&dj)?1.414f:1.0f);
            if(nc<cost[nid]){ cost[nid]=nc; from[nid]=q.id; float hdist=std::sqrt((float)((ni-ti)*(ni-ti)+(nj-tj)*(nj-tj))); push(nc+hdist,nid); } }
    }
    if(from[target]<0) return false;
    std::vector<vec2> rev; for(int c=target;c>=0;c=from[c]){ rev.push_back(vec2((c%N+0.5f)*G,(c/N+0.5f)*G)); if(c==idx(si,sj)) break; }
    out.clear(); out.push_back(a);
    for(int k=(int)rev.size()-2;k>=1;k-=3) out.push_back(rev[k]);
    out.push_back(b);
    return true;
}

// ---------------------------------------------------------------- Gebäude ohne Überlappung (auch nicht vor Türen)
bool World::buildingFits(int type,float x,float z,int rot) const {
    float w,d; switch(type){ case B_HOUSE: case B_HOUSE_RUIN: w=8; d=7; break; case B_SHACK: w=6; d=5; break; case B_WAREHOUSE: w=18; d=12; break; case B_GASSTATION: w=14; d=14; break; case B_CONTAINER: w=2.5f; d=6.2f; break; default: w=6; d=6; }
    auto rect=[&](float bx,float bz,int r,float ww,float dd,float m,float front,vec2&mn,vec2&mx){
        // lokale Front ist -z; Freiraum vor der Tür einbeziehen
        float z0=-dd*0.5f-front-m, z1=dd*0.5f+m, x0=-ww*0.5f-m, x1=ww*0.5f+m;
        vec2 c[4]={vec2(x0,z0),vec2(x1,z0),vec2(x0,z1),vec2(x1,z1)}; mn=vec2(1e9f,1e9f); mx=vec2(-1e9f,-1e9f);
        float a=r*PI*0.5f, cs=std::cos(a), sn=std::sin(a);
        for(auto&p:c){ float px=cs*p.x+sn*p.y, pz=-sn*p.x+cs*p.y; mn.x=std::min(mn.x,bx+px); mn.y=std::min(mn.y,bz+pz); mx.x=std::max(mx.x,bx+px); mx.y=std::max(mx.y,bz+pz); }
    };
    vec2 amn,amx; rect(x,z,rot,w,d,1.5f,4.0f,amn,amx);
    if(amn.x<20||amn.y<20||amx.x>WORLD_SIZE-20||amx.y>WORLD_SIZE-20) return false;
    for(auto&b:buildings){ vec2 bmn,bmx; rect(b.x,b.z,b.rot,b.w,b.d,1.5f,4.0f,bmn,bmx);
        if(amn.x<bmx.x&&amx.x>bmn.x&&amn.y<bmx.y&&amx.y>bmn.y) return false; }
    // nicht auf Straßen, nicht im Wasser, nicht zu steil
    for(float zz=amn.y;zz<=amx.y;zz+=2) for(float xx=amn.x;xx<=amx.x;xx+=2){
        if(distToRoad(xx,zz)<5.0f) return false;
        float h=height(xx,zz); if(h<1.5f||waterLevel(xx,zz)>h-0.6f) return false; }
    float h0=height(amn.x,amn.y), h1=height(amx.x,amx.y), h2=height(amn.x,amx.y), h3=height(amx.x,amn.y);
    if(std::max(std::max(h0,h1),std::max(h2,h3))-std::min(std::min(h0,h1),std::min(h2,h3))>3.5f) return false;
    return true;
}

void World::placeTowns(Rng&rng){
    // Straßen in Orten verlaufen achsparallel -> Gebäude stehen sauber an der Straße
    for(auto&t:towns){
        if(t.type==0){ // Siedlung: Häuser beidseitig einer Ortsstraße
            bool alongX = t.alongX;
            for(int k=-4;k<=4;k++) for(int side=-1;side<=1;side+=2){
                if(rng.f()<0.2f) continue;
                float along=k*21.0f+rng.range(-2,2), off=side*16.0f;
                float x= alongX? t.x+along : t.x+off, z= alongX? t.z+off : t.z+along;
                int rot = alongX? (side<0?2:0) : (side<0?3:1);  // Tür zur Straße
                float q=rng.f(); int type= q<0.55f?B_HOUSE : q<0.8f?B_HOUSE_RUIN : B_SHACK;
                if(buildingFits(type,x,z,rot)) addBuilding(type,x,z,rot);
            }
        } else if(t.type==1){ // Industrie: Lagerhallen + Containerreihen
            for(int k=0;k<4;k++){ float x=t.x+rng.range(-55,55), z=t.z+rng.range(-55,55); int rot=rng.irange(0,3); if(buildingFits(B_WAREHOUSE,x,z,rot)) addBuilding(B_WAREHOUSE,x,z,rot); }
            for(int row=0;row<3;row++){ float bx=t.x+rng.range(-50,50), bz=t.z+rng.range(-50,50); int rot=rng.irange(0,1)*2;
                for(int k=0;k<4;k++){ float x=bx+k*5.5f, z=bz; if(buildingFits(B_CONTAINER,x,z,rot)) addBuilding(B_CONTAINER,x,z,rot); } }
        } else { // Hütten verstreut
            for(int k=0;k<4;k++){ float x=t.x+rng.range(-70,70), z=t.z+rng.range(-70,70); int rot=rng.irange(0,3); int type=rng.f()<0.6f?B_CABIN:B_SHACK; if(buildingFits(type,x,z,rot)) addBuilding(type,x,z,rot); }
        }
    }
}

// ---------------------------------------------------------------- Holzbrücken über Flüsse
void World::addFootBridges(Rng&rng){
    footBridges.clear();
    for(auto&r:rivers){
        int n=(int)r.pts.size(); int next=rng.irange(18,30);
        for(int k=next;k<n-10;k++){
            if(k<next) continue;
            vec2 a=r.pts[k-1], b=r.pts[k+1]; float dx=b.x-a.x, dz=b.y-a.y, l=std::sqrt(dx*dx+dz*dz); if(l<1e-3f) continue; dx/=l; dz/=l;
            if(std::fabs(dx)<0.85f&&std::fabs(dz)<0.85f) continue;      // nur annähernd achsparallele Stellen
            if(r.level[k]<=0.05f) break;                                   // nicht im Mündungsbereich
            vec2 c=r.pts[k]; if(distToRoad(c.x,c.y)<25) { continue; }
            bool spanX = std::fabs(dz)>std::fabs(dx);                   // Fluss läuft in z -> Brücke in x
            float lv=r.level[k], deck=lv+1.4f;
            // Enden suchen, bis das Ufer hoch genug ist
            float e0=0,e1=0; bool ok0=false, ok1=false;
            for(float t=3;t<40;t+=1){ float x=spanX?c.x-t:c.x, z=spanX?c.y:c.y-t; if(!ok0&&height(x,z)>=deck-0.45f){ e0=t; ok0=true; }
                                      x=spanX?c.x+t:c.x; z=spanX?c.y:c.y+t; if(!ok1&&height(x,z)>=deck-0.45f){ e1=t; ok1=true; } }
            if(!ok0||!ok1) continue;
            FootBridge fb; fb.width=2.4f; fb.a=spanX?vec3(c.x-e0-1,deck,c.y):vec3(c.x,deck,c.y-e0-1); fb.b=spanX?vec3(c.x+e1+1,deck,c.y):vec3(c.x,deck,c.y+e1+1);
            footBridges.push_back(fb);
            next=k+rng.irange(28,45);   // etwa alle 250-350 m
        }
    }
}

// ---------------------------------------------------------------- Welt erzeugen
void World::generate(uint32_t seedIn,int sizeMeters){
    double t0=nowSeconds();
    seed=seedIn; sizeM=sizeMeters; SEED=seedIn*2654435761u+12345u;
    WORLD_SIZE=(float)sizeMeters; HM_N=sizeMeters/2+1; CHUNKS=sizeMeters/64;
    chunks.clear(); chunks.resize(CHUNKS*CHUNKS);
    Rng rng(SEED^0x9e3779b9u);
    hm.assign(HM_N*HM_N,0); wl.assign(HM_N*HM_N,0); surf.assign(HM_N*HM_N,0); roadMask.assign(HM_N*HM_N,0);
    rivers.clear(); lakes.clear(); roads.clear(); buildings.clear(); towns.clear();
    float W=WORLD_SIZE;
    // Gebirgszüge
    ranges.clear(); int nr=1+sizeMeters/700;
    for(int k=0;k<nr;k++){ std::vector<vec2> rg; vec2 p(rng.range(W*0.2f,W*0.8f),rng.range(W*0.2f,W*0.8f)); float a=rng.range(0,6.28f);
        rg.push_back(p); int segs=rng.irange(2,4); for(int s=0;s<segs;s++){ a+=rng.range(-0.7f,0.7f); float L=rng.range(120,220); p=vec2(clampf(p.x+std::cos(a)*L,W*0.12f,W*0.88f),clampf(p.y+std::sin(a)*L,W*0.12f,W*0.88f)); rg.push_back(p); }
        ranges.push_back(rg); }
    for(int j=0;j<HM_N;j++) for(int i=0;i<HM_N;i++) hm[j*HM_N+i]=baseHeight(i*HM_CELL,j*HM_CELL);

    // Flüsse: Quellen an Berghängen
    int nRiv=2+sizeMeters/512; std::vector<vec2> sources;
    for(int tries=0;tries<4000&&(int)sources.size()<nRiv;tries++){
        vec2 p(rng.range(W*0.15f,W*0.85f),rng.range(W*0.15f,W*0.85f)); float h=height(p.x,p.y);
        if(h<26||h>75) continue; bool far=true; for(auto&q:sources) if(dist2D(p.x,p.y,q.x,q.y)<W*0.22f) far=false; if(!far) continue;
        sources.push_back(p); }
    if(sources.size()<2){ sources.push_back(vec2(W*0.4f,W*0.45f)); sources.push_back(vec2(W*0.6f,W*0.55f)); }
    for(auto&s2:sources) traceRiver(s2,rng);

    // Seen im Flachland, nicht direkt auf Flüssen
    int nLake=2+sizeMeters/512;
    for(int tries=0;tries<3000&&(int)lakes.size()<nLake;tries++){
        float x=rng.range(W*0.15f,W*0.85f), z=rng.range(W*0.15f,W*0.85f); float h=height(x,z);
        if(h<5||h>28||waterLevel(x,z)>0.05f) continue; bool ok=true;
        for(auto&l:lakes) if(dist2D(x,z,l.x,l.z)<200) ok=false;
        for(auto&r:rivers) for(size_t k=0;k<r.pts.size()&&ok;k+=3) if(dist2D(x,z,r.pts[k].x,r.pts[k].y)<70) ok=false;
        if(!ok) continue;
        Lake l; l.x=x; l.z=z; l.r=rng.range(18,40);
        float sMin=1e9f; for(int a=0;a<12;a++){ float an=a*PI/6; sMin=std::min(sMin,height(x+std::cos(an)*l.r*1.3f,z+std::sin(an)*l.r*1.3f)); }
        l.level=std::max(0.6f,sMin-1.0f); carveLake(l); lakes.push_back(l);
    }

    // Ortschaften auf flachem, trockenem Land
    int nTown=3+sizeMeters/512;
    for(int tries=0;tries<6000&&(int)towns.size()<nTown;tries++){
        float x=rng.range(W*0.15f,W*0.85f), z=rng.range(W*0.15f,W*0.85f); float h=height(x,z);
        if(h<3||h>30) continue; bool ok=true;
        for(auto&t:towns) if(dist2D(x,z,t.x,t.z)<W*0.2f) ok=false;
        for(int a=0;a<8&&ok;a++){ float an=a*PI/4; float xx=x+std::cos(an)*45, zz=z+std::sin(an)*45; float hh=height(xx,zz); if(hh<2||waterLevel(xx,zz)>hh-0.5f||std::fabs(hh-h)>6) ok=false; }
        if(!ok) continue;
        TownSite t; t.x=x; t.z=z; t.alongX=rng.f()<0.5f; t.type= towns.size()==0?0 : towns.size()==1?1 : towns.size()==2?0 : (rng.f()<0.5f?2:0);
        towns.push_back(t);
    }
    // Straßennetz: minimaler Spannbaum + eine Querverbindung
    std::vector<std::pair<int,int>> edges;
    if(towns.size()>1){ std::vector<bool> in(towns.size(),false); in[0]=true;
        for(size_t k=1;k<towns.size();k++){ float best=1e9f; int bi=-1,bj=-1;
            for(size_t i=0;i<towns.size();i++) if(in[i]) for(size_t j=0;j<towns.size();j++) if(!in[j]){ float d=dist2D(towns[i].x,towns[i].z,towns[j].x,towns[j].z); if(d<best){best=d;bi=(int)i;bj=(int)j;} }
            if(bj<0) break; in[bj]=true; edges.push_back({bi,bj}); }
        if(towns.size()>3) edges.push_back({0,(int)towns.size()-1}); }
    for(auto&e:edges){ std::vector<vec2> path; if(findPath(vec2(towns[e.first].x,towns[e.first].z),vec2(towns[e.second].x,towns[e.second].z),path)&&path.size()>=2){ Road r; r.pts=path; roads.push_back(r); } }
    // Ortsstraßen (achsparallel) in Siedlungen
    for(auto&t:towns) if(t.type==0){ Road r; bool alongX=t.alongX; r.pts= alongX? std::vector<vec2>{vec2(t.x-95,t.z),vec2(t.x,t.z),vec2(t.x+95,t.z)} : std::vector<vec2>{vec2(t.x,t.z-95),vec2(t.x,t.z),vec2(t.x,t.z+95)}; roads.push_back(r); }
    for(auto&r:roads) buildRoad(r);

    // Gebäude
    { Rng brng(SEED+55); placeTowns(brng);
      // Ortsstraßen-Ausrichtung in placeTowns muss zur Straße passen: Siedlungen nutzen dieselbe Achse
      // Tankstellen an der längsten Straße
      for(auto&r:roads){ if(r.s.size()<120) continue; size_t k=r.s.size()/2; vec3 c=r.s[k].c, n=r.s[k].n;
          int rot = std::fabs(n.x)>std::fabs(n.z) ? (n.x>0?3:1) : (n.z>0?2:0);
          vec3 p=c+n*15.0f; if(buildingFits(B_GASSTATION,p.x,p.z,rot)){ addBuilding(B_GASSTATION,p.x,p.z,rot); break; } }
      // einzelne Hütten im Wald
      for(int k=0;k<sizeMeters/200;k++){ for(int tr=0;tr<40;tr++){ float x=brng.range(W*0.12f,W*0.88f), z=brng.range(W*0.12f,W*0.88f); if(forestMask(x,z)<0.5f) continue; int rot=brng.irange(0,3); if(buildingFits(B_CABIN,x,z,rot)){ addBuilding(B_CABIN,x,z,rot); break; } } }
    }

    // Oberflächen
    for(int j=0;j<HM_N;j++) for(int i=0;i<HM_N;i++){
        float x=i*HM_CELL, z=j*HM_CELL; float h=hm[j*HM_N+i];
        uint8_t&s=surf[j*HM_N+i];
        if(s==7) continue;
        vec3 n=normal(x,z); float w=wl[j*HM_N+i];
        if(roadMask[j*HM_N+i]>255-(int)(4.5f/30*255)) s=5;
        else if(h<w+1.5f) s=3; else if(h>78&&n.y>0.6f) s=4; else if(n.y<0.75f) s=2; else if(forestMask(x,z)>0.55f) s=6; else s=0;
    }

    addFootBridges(rng);

    // Kollisionsboxen + Lootpunkte
    boxes.clear(); lootSpawns.clear();
    for(size_t bi=0;bi<buildings.size();bi++){
        std::vector<AABB> cols; std::vector<vec3> lp;
        genBuildingGeometry(buildings[bi],nullptr,&cols,&lp);
        for(auto&c:cols) boxes.push_back(c);
        int table = buildings[bi].type==B_WAREHOUSE||buildings[bi].type==B_CONTAINER ? 1 : (buildings[bi].type==B_GASSTATION?2:0);
        for(auto&p:lp){ LootSpawn ls; ls.pos=p; ls.table=table; ls.building=(int)bi; lootSpawns.push_back(ls); }
    }
    Rng lrng(SEED+7);
    for(auto&r:roads) for(size_t k=20;k<r.s.size();k+=55){ if(r.s[k].bridge) continue; float side=lrng.f()<0.5f?-1.0f:1.0f; vec3 p=r.s[k].c+r.s[k].n*(side*6.0f); p.y=height(p.x,p.z)+0.05f; if(waterLevel(p.x,p.z)>p.y-0.3f) continue; LootSpawn ls; ls.pos=p; ls.table=3; ls.building=-1; lootSpawns.push_back(ls); }
    for(auto&r:roads) for(size_t k=0;k+1<r.s.size();k++){
        if(!r.s[k].bridge||!r.s[k+1].bridge) continue;
        vec3 a=r.s[k].c, b=r.s[k+1].c; AABB bb; float hw=4.2f; vec3 n=r.s[k].n;
        vec3 c0=a+n*hw, c1=a-n*hw, c2=b+n*hw, c3=b-n*hw;
        bb.mn=vec3(std::min(std::min(c0.x,c1.x),std::min(c2.x,c3.x)), std::min(a.y,b.y)-0.6f, std::min(std::min(c0.z,c1.z),std::min(c2.z,c3.z)));
        bb.mx=vec3(std::max(std::max(c0.x,c1.x),std::max(c2.x,c3.x)), std::max(a.y,b.y)+0.02f, std::max(std::max(c0.z,c1.z),std::max(c2.z,c3.z)));
        bb.kind=1; boxes.push_back(bb);
    }
    for(auto&f:footBridges){ AABB bb; bb.mn=vec3(std::min(f.a.x,f.b.x),f.a.y-0.3f,std::min(f.a.z,f.b.z)); bb.mx=vec3(std::max(f.a.x,f.b.x),f.a.y,std::max(f.a.z,f.b.z));
        if(std::fabs(f.a.x-f.b.x)>std::fabs(f.a.z-f.b.z)){ bb.mn.z-=f.width*0.5f; bb.mx.z+=f.width*0.5f; } else { bb.mn.x-=f.width*0.5f; bb.mx.x+=f.width*0.5f; }
        bb.kind=1; boxes.push_back(bb); }
    for(int cz=0;cz<CHUNKS;cz++) for(int cx=0;cx<CHUNKS;cx++){ Chunk&c=chunks[cz*CHUNKS+cx]; c.cx=cx; c.cz=cz; c.colliders.clear(); c.loot.clear(); }
    for(size_t k=0;k<boxes.size();k++){
        int x0=(int)clampf(boxes[k].mn.x/CHUNK_SIZE,0,CHUNKS-1), x1=(int)clampf(boxes[k].mx.x/CHUNK_SIZE,0,CHUNKS-1);
        int z0=(int)clampf(boxes[k].mn.z/CHUNK_SIZE,0,CHUNKS-1), z1=(int)clampf(boxes[k].mx.z/CHUNK_SIZE,0,CHUNKS-1);
        for(int z=z0;z<=z1;z++) for(int x=x0;x<=x1;x++) chunks[z*CHUNKS+x].colliders.push_back((int)k);
    }
    for(size_t k=0;k<lootSpawns.size();k++) chunks[chunkIndex(lootSpawns[k].pos.x,lootSpawns[k].pos.z)].loot.push_back((int)k);

    placeProps();

    // Spawnpunkte am Meeresstrand
    spawnPoints.clear();
    for(int tries=0;tries<20000&&spawnPoints.size()<48;tries++){
        float x=rng.range(30,W-30), z=rng.range(30,W-30); float h=height(x,z);
        if(h<1.3f||h>4.0f||normal(x,z).y<0.9f||waterLevel(x,z)>0.05f) continue;
        bool sea=false; for(int a=0;a<8&&!sea;a++){ float an=a*PI/4; if(height(x+std::cos(an)*30,z+std::sin(an)*30)<-1) sea=true; }
        if(sea) spawnPoints.push_back(vec3(x,h,z));
    }
    if(spawnPoints.empty()) spawnPoints.push_back(vec3(W*0.5f,height(W*0.5f,W*0.5f),W*0.5f));
    // Airboat-Plätze: Seen, Flüsse, Küste
    boatSpawns.clear();
    for(auto&l:lakes) boatSpawns.push_back(vec3(l.x,l.level,l.z));
    for(auto&r:rivers){ int k=(int)r.pts.size()/2; if(k>0&&r.level[k]>0.3f) boatSpawns.push_back(vec3(r.pts[k].x,r.level[k],r.pts[k].y)); }
    for(size_t k=0;k<spawnPoints.size()&&k<12;k+=4){ vec3 p=spawnPoints[k]; for(int a=0;a<16;a++){ float an=a*PI/8; float x=p.x+std::cos(an)*35, z=p.z+std::sin(an)*35; if(height(x,z)<-1.2f){ boatSpawns.push_back(vec3(x,0,z)); break; } } }
    logMsg("Welt (Seed %u, %d m) erzeugt in %.0f ms: %d Objekte, %d Gebäude, %d Flüsse, %d Seen, %d Brücken, %d Orte",seed,sizeMeters,(nowSeconds()-t0)*1000,(int)props.size(),(int)buildings.size(),(int)rivers.size(),(int)lakes.size(),(int)footBridges.size(),(int)towns.size());
}

// ---------------------------------------------------------------- Meshes pro Chunk
void World::buildChunkMeshes(Chunk&c){
    float x0=c.cx*CHUNK_SIZE, z0=c.cz*CHUNK_SIZE;
    float ymin=1e9f, ymax=-1e9f;
    for(int lod=0;lod<3;lod++){
        int step=1<<lod; // in Höhenkarten-Zellen (2,4,8 m)
        int n=(int)(CHUNK_SIZE/HM_CELL)/step;
        MeshBuilder mb;
        std::vector<uint32_t> id((n+1)*(n+1));
        for(int j=0;j<=n;j++) for(int i=0;i<=n;i++){
            int gi=c.cx*32+i*step, gj=c.cz*32+j*step;
            float x=gi*HM_CELL, z=gj*HM_CELL, h=hmAt(gi,gj);
            ymin=std::min(ymin,h); ymax=std::max(ymax,h);
            vec3 nn=normalize(vec3(hmAt(gi-1,gj)-hmAt(gi+1,gj),2*HM_CELL,hmAt(gi,gj-1)-hmAt(gi,gj+1)));
            mb.color(terrainColor(x,z,h,nn,surf[std::min(gj,HM_N-1)*HM_N+std::min(gi,HM_N-1)]),1.0f);
            id[j*(n+1)+i]=mb.vert(vec3(x,h,z),nn);
        }
        for(int j=0;j<n;j++) for(int i=0;i<n;i++){
            uint32_t a=id[j*(n+1)+i], b=id[j*(n+1)+i+1], cc=id[(j+1)*(n+1)+i], d=id[(j+1)*(n+1)+i+1];
            mb.tri(a,cc,b); mb.tri(b,cc,d);
        }
        // Schürzen gegen Lücken zwischen LOD-Stufen
        float drop=1.5f*step;
        auto skirt=[&](int i0,int j0,int i1,int j1){
            uint32_t a=id[j0*(n+1)+i0], b=id[j1*(n+1)+i1];
            Vtx va=mb.v[a], vb=mb.v[b]; va.py-=drop; vb.py-=drop;
            mb.v.push_back(va); uint32_t a2=(uint32_t)mb.v.size()-1; mb.v.push_back(vb); uint32_t b2=(uint32_t)mb.v.size()-1;
            mb.tri(a,b,b2); mb.tri(a,b2,a2); mb.tri(a,b2,b); mb.tri(a,a2,b2);
        };
        for(int i=0;i<n;i++){ skirt(i,0,i+1,0); skirt(i,n,i+1,n); skirt(0,i,0,i+1); skirt(n,i,n,i+1); }
        c.terrain[lod].upload(mb);
    }
    // Wasser
    {
        MeshBuilder mb; int n=16; float st=CHUNK_SIZE/n;
        for(int j=0;j<n;j++) for(int i=0;i<n;i++){
            float xa=x0+i*st, za=z0+j*st, xb=xa+st, zb=za+st;
            float w[4]={waterLevel(xa,za),waterLevel(xb,za),waterLevel(xb,zb),waterLevel(xa,zb)};
            float h[4]={height(xa,za),height(xb,za),height(xb,zb),height(xa,zb)};
            bool any=false; for(int k=0;k<4;k++) if(w[k]>h[k]-0.1f) any=true;
            // feinere Prüfung in der Zellmitte
            if(!any && waterLevel(xa+st/2,za+st/2)>height(xa+st/2,za+st/2)-0.1f) any=true;
            if(!any) continue;
            mb.quad(vec3(xa,w[0],za),vec3(xa,w[3],zb),vec3(xb,w[2],zb),vec3(xb,w[1],za));
        }
        c.hasWater=!mb.idx.empty(); if(c.hasWater) c.water.upload(mb);
    }
    // Statische Objekte: Gebäude, Straßen, Brücken
    {
        MeshBuilder mb;
        for(auto&b:buildings) if(chunkIndex(b.x,b.z)==c.cz*CHUNKS+c.cx) genBuildingGeometry(b,&mb,nullptr,nullptr);
        for(auto&r:roads){
            for(size_t k=0;k+1<r.s.size();k++){
                const RoadSample&a=r.s[k]; const RoadSample&b=r.s[k+1];
                vec3 mid=(a.c+b.c)*0.5f; if(chunkIndex(mid.x,mid.z)!=c.cz*CHUNKS+c.cx) continue;
                const float HW=4.0f;
                auto edgeY=[&](const RoadSample&s,float side){ vec3 p=s.c+s.n*side; return s.bridge? s.c.y : std::max(height(p.x,p.z),s.c.y-0.3f)+0.07f; };
                vec3 al=a.c+a.n*(-HW), ar=a.c+a.n*HW, bl=b.c+b.n*(-HW), br=b.c+b.n*HW;
                al.y=edgeY(a,-HW); ar.y=edgeY(a,HW); bl.y=edgeY(b,-HW); br.y=edgeY(b,HW);
                float shade=0.9f+0.1f*hashf((int)k,7,SEED);
                mb.color(0.30f*shade,0.30f*shade,0.29f*shade,1.0f);
                mb.quad(al,bl,br,ar);
                if((k/2)%2==0){ // Mittelmarkierung
                    mb.color(0.78f,0.74f,0.55f,0.6f);
                    vec3 o(0,0.02f,0); vec3 ma=a.c, mbp=b.c; ma.y=(al.y+ar.y)*0.5f; mbp.y=(bl.y+br.y)*0.5f;
                    mb.quad(ma+a.n*-0.12f+o,mbp+b.n*-0.12f+o,mbp+b.n*0.12f+o,ma+a.n*0.12f+o);
                }
                if(a.bridge&&b.bridge){
                    mb.color(0.5f,0.49f,0.46f,0.8f); mb.mat(0);
                    // Unterseite + Geländer
                    vec3 dn(0,-0.6f,0);
                    mb.quad(al+dn,ar+dn,br+dn,bl+dn);
                    mb.quad(al,al+dn,bl+dn,bl); mb.quad(ar,br,br+dn,ar+dn);
                    mb.color(0.42f,0.4f,0.38f,0.8f);
                    for(int side=-1;side<=1;side+=2){ vec3 pa=a.c+a.n*(side*4.0f), pb=b.c+b.n*(side*4.0f); pa.y=a.c.y; pb.y=b.c.y;
                        mb.boxMinMax(vec3(std::min(pa.x,pb.x)-0.1f,pa.y,std::min(pa.z,pb.z)-0.1f),vec3(std::max(pa.x,pb.x)+0.1f,pa.y+1.0f,std::max(pa.z,pb.z)+0.1f)); }
                    if(k%8==0){ float gy=height(a.c.x,a.c.z); mb.color(0.45f,0.44f,0.41f,0.9f); mb.boxMinMax(vec3(a.c.x-0.7f,gy-1,a.c.z-0.7f),vec3(a.c.x+0.7f,a.c.y-0.6f,a.c.z+0.7f)); }
                }
            }
        }
        for(auto&f:footBridges){ vec3 mid=(f.a+f.b)*0.5f; if(chunkIndex(mid.x,mid.z)!=c.cz*CHUNKS+c.cx) continue;
            bool alongX=std::fabs(f.a.x-f.b.x)>std::fabs(f.a.z-f.b.z); float L=alongX?std::fabs(f.b.x-f.a.x):std::fabs(f.b.z-f.a.z); float hw=f.width*0.5f;
            vec3 s0=alongX?vec3(std::min(f.a.x,f.b.x),f.a.y,f.a.z):vec3(f.a.x,f.a.y,std::min(f.a.z,f.b.z));
            int planks=(int)(L/0.45f);
            for(int k=0;k<planks;k++){ float o=k*0.45f; float sh=0.85f+0.15f*hashf(k,3,SEED); mb.color(0.47f*sh,0.34f*sh,0.21f*sh,1.0f); mb.mat(2);
                vec3 mn=alongX?vec3(s0.x+o+0.02f,s0.y-0.12f,s0.z-hw):vec3(s0.x-hw,s0.y-0.12f,s0.z+o+0.02f);
                vec3 mx=alongX?vec3(s0.x+o+0.43f,s0.y,s0.z+hw):vec3(s0.x+hw,s0.y,s0.z+o+0.43f); mb.boxMinMax(mn,mx); }
            mb.color(0.36f,0.26f,0.16f,1.0f);
            for(int side=-1;side<=1;side+=2){ // Geländer
                vec3 r0=alongX?vec3(s0.x,s0.y+0.9f,s0.z+side*hw):vec3(s0.x+side*hw,s0.y+0.9f,s0.z);
                vec3 mn=alongX?vec3(r0.x,r0.y,r0.z-0.05f):vec3(r0.x-0.05f,r0.y,r0.z), mx=alongX?vec3(r0.x+L,r0.y+0.1f,r0.z+0.05f):vec3(r0.x+0.05f,r0.y+0.1f,r0.z+L); mb.boxMinMax(mn,mx);
                for(float o=0;o<=L;o+=2.0f){ vec3 p0=alongX?vec3(s0.x+o,0,s0.z+side*hw):vec3(s0.x+side*hw,0,s0.z+o); float gy=std::min(height(p0.x,p0.z),s0.y-0.1f);
                    mb.boxMinMax(vec3(p0.x-0.07f,gy-0.5f,p0.z-0.07f),vec3(p0.x+0.07f,s0.y+1.0f,p0.z+0.07f)); } }
        }
        if(!mb.idx.empty()){ for(auto&v:mb.v){ ymin=std::min(ymin,v.py); ymax=std::max(ymax,v.py);} c.statics.upload(mb); }
    }
    c.bmin=vec3(x0,ymin-2,z0); c.bmax=vec3(x0+CHUNK_SIZE,ymax+25,z0+CHUNK_SIZE);
}

void World::buildMeshes(){
    double t0=nowSeconds();
    for(auto&c:chunks) buildChunkMeshes(c);
    // Ozean um die Insel
    MeshBuilder mb; float E=3000; int n=24; float st=(WORLD_SIZE+2*E)/n;
    for(int j=0;j<n;j++) for(int i=0;i<n;i++){
        float xa=-E+i*st, za=-E+j*st, xb=xa+st, zb=za+st;
        if(xa>=-1&&xb<=WORLD_SIZE+1&&za>=-1&&zb<=WORLD_SIZE+1) continue;
        mb.quad(vec3(xa,0,za),vec3(xa,0,zb),vec3(xb,0,zb),vec3(xb,0,za));
    }
    ocean.upload(mb);
    logMsg("Welt-Meshes erstellt in %.0f ms",(nowSeconds()-t0)*1000);
}
void World::destroyMeshes(){ for(auto&c:chunks){ for(auto&m:c.terrain) m.destroy(); c.water.destroy(); c.statics.destroy(); c.lod=-1; } ocean.destroy(); }

// ---------------------------------------------------------------- Physik-Abfragen
void World::propsNear(float x,float z,float r,std::vector<int>&out) const {
    out.clear();
    int x0=(int)clampf((x-r)/CHUNK_SIZE,0,CHUNKS-1), x1=(int)clampf((x+r)/CHUNK_SIZE,0,CHUNKS-1);
    int z0=(int)clampf((z-r)/CHUNK_SIZE,0,CHUNKS-1), z1=(int)clampf((z+r)/CHUNK_SIZE,0,CHUNKS-1);
    for(int cz=z0;cz<=z1;cz++) for(int cx=x0;cx<=x1;cx++) for(int id:chunks[cz*CHUNKS+cx].props){
        const Prop&p=props[id]; if(std::fabs(p.x-x)<r&&std::fabs(p.z-z)<r) out.push_back(id);
    }
}

static float propRadius(const Prop&p){
    switch(p.type){ case P_PINE: case P_LEAFTREE: case P_DEADTREE: return 0.32f*p.scale;
        case P_BOULDER: return 1.1f*p.scale; case P_NODE_STONE: case P_NODE_IRON: case P_NODE_COAL: return 0.85f*p.scale; case P_NODE_WOOD: return 0.9f*p.scale;
        default: return 0; }
}
static float propHeight(const Prop&p){
    switch(p.type){ case P_PINE: return 11*p.scale; case P_LEAFTREE: return 8*p.scale; case P_DEADTREE: return 7*p.scale; case P_BOULDER: return 1.6f*p.scale; case P_BUSH: return 1.2f*p.scale; case P_PLANT_FIBER: return 1.1f*p.scale; default: return 1.2f*p.scale; }
}

float World::groundHeight(float x,float z,float footY,float stepUp) const {
    float g=height(x,z);
    const Chunk&c=chunks[chunkIndex(x,z)];
    for(int id:c.colliders){ const AABB&b=boxes[id];
        if(x>=b.mn.x&&x<=b.mx.x&&z>=b.mn.z&&z<=b.mx.z&&b.mx.y<=footY+stepUp&&b.mx.y>g) g=b.mx.y; }
    return g;
}

void World::collideCircle(vec3&pos,float radius,float height_) const {
    std::vector<int> ids; propsNear(pos.x,pos.z,4.0f,ids);
    for(int id:ids){ const Prop&p=props[id]; if(!p.alive) continue; float r=propRadius(p); if(r<=0) continue;
        if(pos.y>p.y+propHeight(p)) continue;
        float dx=pos.x-p.x, dz=pos.z-p.z, d=std::sqrt(dx*dx+dz*dz), m=r+radius;
        if(d<m&&d>1e-4f){ pos.x=p.x+dx/d*m; pos.z=p.z+dz/d*m; } }
    const Chunk&c=chunks[chunkIndex(pos.x,pos.z)];
    for(int id:c.colliders){ const AABB&b=boxes[id];
        if(pos.y+height_<=b.mn.y||pos.y>=b.mx.y-0.55f) continue; // Stufen überschreitbar
        float cx=clampf(pos.x,b.mn.x,b.mx.x), cz=clampf(pos.z,b.mn.z,b.mx.z);
        float dx=pos.x-cx, dz=pos.z-cz, d2=dx*dx+dz*dz;
        if(d2<radius*radius){
            if(d2>1e-8f){ float d=std::sqrt(d2); pos.x=cx+dx/d*radius; pos.z=cz+dz/d*radius; }
            else { // Mittelpunkt in der Box: kürzesten Weg hinaus
                float l=pos.x-b.mn.x, r=b.mx.x-pos.x, f=pos.z-b.mn.z, k=b.mx.z-pos.z; float m=std::min(std::min(l,r),std::min(f,k));
                if(m==l) pos.x=b.mn.x-radius; else if(m==r) pos.x=b.mx.x+radius; else if(m==f) pos.z=b.mn.z-radius; else pos.z=b.mx.z+radius; }
        }
    }
}

static bool rayBox(const vec3&o,const vec3&d,const vec3&mn,const vec3&mx,float&t,vec3&n){
    float t0=0,t1=1e9f; int axis=-1; float sgn=0;
    for(int a=0;a<3;a++){
        float oo=(&o.x)[a], dd=(&d.x)[a], lo=(&mn.x)[a], hi=(&mx.x)[a];
        if(std::fabs(dd)<1e-8f){ if(oo<lo||oo>hi) return false; continue; }
        float ta=(lo-oo)/dd, tb=(hi-oo)/dd; float s=-1; if(ta>tb){std::swap(ta,tb); s=1;}
        if(ta>t0){t0=ta; axis=a; sgn=s;} t1=std::min(t1,tb); if(t0>t1) return false;
    }
    if(axis<0) return false;
    t=t0; n=vec3(0,0,0); (&n.x)[axis]=sgn; return true;
}

bool World::raycast(const vec3&o,const vec3&d,float maxDist,RayHit&hit,bool includeProps) const {
    hit.kind=RayHit::NONE; hit.dist=maxDist;
    // Gelände: Schrittweise abtasten, dann verfeinern
    float st=0.5f, prev=0; float t=0;
    while(t<hit.dist){
        vec3 p=o+d*t;
        if(p.y<height(p.x,p.z)){
            float a=prev,b=t; for(int k=0;k<10;k++){ float m=(a+b)*0.5f; vec3 q=o+d*m; if(q.y<height(q.x,q.z)) b=m; else a=m; }
            hit.kind=RayHit::TERRAIN; hit.dist=b; hit.point=o+d*b; hit.normal=normal(hit.point.x,hit.point.z); break;
        }
        prev=t; t+=st;
    }
    // Boxen in betroffenen Chunks
    vec3 e=o+d*hit.dist;
    int x0=(int)clampf(std::min(o.x,e.x)/CHUNK_SIZE,0,CHUNKS-1), x1=(int)clampf(std::max(o.x,e.x)/CHUNK_SIZE,0,CHUNKS-1);
    int z0=(int)clampf(std::min(o.z,e.z)/CHUNK_SIZE,0,CHUNKS-1), z1=(int)clampf(std::max(o.z,e.z)/CHUNK_SIZE,0,CHUNKS-1);
    for(int cz=z0;cz<=z1;cz++) for(int cx=x0;cx<=x1;cx++){
        const Chunk&c=chunks[cz*CHUNKS+cx];
        for(int id:c.colliders){ float tt; vec3 n; if(rayBox(o,d,boxes[id].mn,boxes[id].mx,tt,n)&&tt<hit.dist){ hit.kind=RayHit::STATIC; hit.dist=tt; hit.point=o+d*tt; hit.normal=n; hit.index=id; } }
        if(includeProps) for(int id:c.props){ const Prop&p=props[id]; if(!p.alive) continue;
            float r=propRadius(p); if(p.type==P_PLANT_FIBER||p.type==P_BUSH) r=0.5f*p.scale; if(r<=0) continue;
            float ph=propHeight(p); if(propIsNode(p.type)||p.type==P_BOULDER) ph=std::min(ph,1.6f*p.scale);
            float tt; vec3 n; vec3 mn(p.x-r,p.y-0.5f,p.z-r), mx(p.x+r,p.y+ph,p.z+r);
            if(p.type==P_PINE||p.type==P_LEAFTREE||p.type==P_DEADTREE){ mn.y=p.y-0.5f; mx.y=p.y+3.5f*p.scale; }
            if(rayBox(o,d,mn,mx,tt,n)&&tt<hit.dist){ hit.kind=RayHit::PROP; hit.dist=tt; hit.point=o+d*tt; hit.normal=n; hit.index=id; } }
    }
    return hit.kind!=RayHit::NONE;
}
