// Raidpines - prozedurale Modelle (Bäume, Felsen, Tiere, Gegenstände, Bauteile, Airboat)
#include "models.h"

const char* partName(int t){ static const char* n[]={"Fundament","Wand","Fensterwand","Türrahmen","Decke","Treppe","Tür"}; return t>=0&&t<BP_COUNT?n[t]:"?"; }
const char* matName(int m){ static const char* n[]={"Holz","Stein","Eisen"}; return m>=0&&m<M_COUNT?n[m]:"?"; }

void partCost(int type,int mat,std::vector<std::pair<ItemId,int>>&out){
    out.clear();
    static const int base[BP_COUNT]={60,40,35,35,40,50,0};
    int b=base[type];
    ItemId res = mat==M_WOOD?I_WOOD : mat==M_STONE?I_STONE : I_METAL;
    float mul = mat==M_WOOD?1.0f : mat==M_STONE?1.25f : 0.5f;
    out.push_back({res,(int)(b*mul)});
    if(mat==M_METAL) out.push_back({I_WOOD,b/4});
}

void partBoxes(int t,std::vector<std::pair<vec3,vec3>>&o){
    o.clear();
    switch(t){
    case BP_FOUNDATION: o.push_back({vec3(-1.5f,-3.2f,-1.5f),vec3(1.5f,0,1.5f)}); break;
    case BP_WALL: o.push_back({vec3(-1.5f,0,-0.1f),vec3(1.5f,3,0.1f)}); break;
    case BP_WINDOW:
        o.push_back({vec3(-1.5f,0,-0.1f),vec3(-0.5f,3,0.1f)}); o.push_back({vec3(0.5f,0,-0.1f),vec3(1.5f,3,0.1f)});
        o.push_back({vec3(-0.5f,0,-0.1f),vec3(0.5f,1.1f,0.1f)}); o.push_back({vec3(-0.5f,2.1f,-0.1f),vec3(0.5f,3,0.1f)}); break;
    case BP_DOORWAY:
        o.push_back({vec3(-1.5f,0,-0.1f),vec3(-0.6f,3,0.1f)}); o.push_back({vec3(0.6f,0,-0.1f),vec3(1.5f,3,0.1f)});
        o.push_back({vec3(-0.6f,2.35f,-0.1f),vec3(0.6f,3,0.1f)}); break;
    case BP_FLOOR: o.push_back({vec3(-1.5f,-0.2f,-1.5f),vec3(1.5f,0,1.5f)}); break;
    case BP_STAIRS: for(int k=0;k<10;k++){ float z0=-1.5f+k*0.3f; o.push_back({vec3(-1.3f,0,z0),vec3(1.3f,(k+1)*0.3f,z0+0.3f)}); } break;
    case BP_DOOR: o.push_back({vec3(-0.58f,0,-0.04f),vec3(0.58f,2.3f,0.04f)}); break;
    }
}

static vec3 matColor(int m){ return m==M_WOOD?vec3(0.55f,0.37f,0.2f) : m==M_STONE?vec3(0.55f,0.53f,0.48f) : vec3(0.45f,0.47f,0.5f); }

static void partMesh(int t,int m,MeshBuilder&mb){
    vec3 c=matColor(m); std::vector<std::pair<vec3,vec3>> bx; partBoxes(t,bx);
    if(t==BP_DOOR){ c=vec3(0.45f,0.31f,0.18f); }
    int mm = m==M_WOOD?2 : m==M_STONE?3 : 1; if(t==BP_DOOR) mm=2;
    for(auto&b:bx){ mb.color(c,0.9f); mb.mat(mm); mb.boxMinMax(b.first,b.second,t!=BP_FOUNDATION); }
    // Oberflächenstruktur
    vec3 dk=c*0.78f;
    if(t==BP_WALL||t==BP_WINDOW||t==BP_DOORWAY){
        // Struktur nur auf festen Wandstücken (nicht durch Tür- oder Fensteröffnungen)
        for(auto&b:bx){ float x0=b.first.x, x1=b.second.x, y0=b.first.y, y1=b.second.y;
            for(int sd=-1;sd<=1;sd+=2){ float zf=sd*0.1f, zo=sd>0?0.012f:-0.012f; float za=std::min(zf,zf+zo), zb=std::max(zf,zf+zo);
                if(m==M_WOOD){ for(float y=0.5f;y<3;y+=0.5f) if(y>y0+0.03f&&y<y1-0.03f){ mb.color(dk,0.6f); mb.boxMinMax(vec3(x0,y-0.025f,za),vec3(x1,y+0.025f,zb)); } }
                if(m==M_STONE){ for(float y=0.6f;y<3;y+=0.6f) if(y>y0+0.03f&&y<y1-0.03f){ mb.color(dk,0.6f); mb.boxMinMax(vec3(x0,y-0.03f,za),vec3(x1,y+0.03f,zb)); } }
                if(m==M_METAL){ for(float x=-1.2f;x<1.5f;x+=0.6f) if(x-0.04f>x0&&x+0.04f<x1){ mb.color(dk,0.5f); mb.boxMinMax(vec3(x-0.04f,y0,za-0.008f*sd),vec3(x+0.04f,y1,zb+0.008f*sd)); } }
            } }
        // Rahmen außen
        mb.color(c*0.65f,0.7f);
        mb.boxMinMax(vec3(-1.5f,0,-0.12f),vec3(-1.42f,3,0.12f)); mb.boxMinMax(vec3(1.42f,0,-0.12f),vec3(1.5f,3,0.12f));
        // Laibung um die Öffnung
        if(t==BP_DOORWAY){ mb.boxMinMax(vec3(-0.66f,0,-0.13f),vec3(-0.6f,2.35f,0.13f)); mb.boxMinMax(vec3(0.6f,0,-0.13f),vec3(0.66f,2.35f,0.13f)); mb.boxMinMax(vec3(-0.66f,2.35f,-0.13f),vec3(0.66f,2.41f,0.13f)); }
        if(t==BP_WINDOW){ mb.boxMinMax(vec3(-0.56f,1.05f,-0.13f),vec3(0.56f,1.1f,0.13f)); mb.boxMinMax(vec3(-0.56f,2.1f,-0.13f),vec3(0.56f,2.15f,0.13f)); }
    }
    if(t==BP_FOUNDATION){ mb.color(c*0.85f,0.8f); mb.boxMinMax(vec3(-1.5f,-0.12f,-1.5f),vec3(1.5f,0.02f,1.5f)); }
    if(t==BP_DOOR){ mb.color(c*0.7f,0.6f); for(float y=0.3f;y<2.3f;y+=0.45f) mb.boxMinMax(vec3(-0.55f,y,-0.05f),vec3(0.55f,y+0.06f,0.05f));
        mb.color(0.2f,0.2f,0.2f,0.3f); mb.boxMinMax(vec3(0.38f,1.0f,-0.09f),vec3(0.46f,1.1f,0.09f)); }
}

// ------------------------------------------------------------------ Bäume & Co.
// weiche Laubkugel: Normalen zeigen von der Mitte nach außen -> rundliche, weiche Beleuchtung
static void blob(MeshBuilder&mb,const vec3&c,const vec3&sz,uint32_t seed,int rings,int segs,const vec3&col){
    std::vector<uint32_t> id;
    for(int r=0;r<=rings;r++){ float v=(float)r/rings, phi=v*PI;
        for(int i=0;i<=segs;i++){ float th=2*PI*i/segs;
            vec3 d(std::sin(phi)*std::cos(th),std::cos(phi),std::sin(phi)*std::sin(th));
            float n=0.8f+0.32f*hashf(r*31+(i%segs),(int)seed,seed); if(r==0||r==rings) n=0.9f;
            vec3 p=c+d*sz*n; float ao=0.62f+0.38f*(d.y*0.5f+0.5f);
            mb.color(col*ao*(0.92f+0.16f*hashf(i,r,seed+5)),0.9f);
            id.push_back(mb.vert(p,normalize(d+vec3(0,0.25f,0)))); } }
    for(int r=0;r<rings;r++) for(int i=0;i<segs;i++){ uint32_t a=id[r*(segs+1)+i], b=id[r*(segs+1)+i+1], cc=id[(r+1)*(segs+1)+i+1], d=id[(r+1)*(segs+1)+i]; mb.tri(a,b,cc); mb.tri(a,cc,d); }
}

static void pineMesh(MeshBuilder&mb,int lod){
    mb.flag=0; mb.color(0.31f,0.23f,0.17f,1); mb.cylinder(vec3(0,-0.4f,0),0.36f,0.08f,10.8f,lod?4:7,nullptr,false);
    if(!lod){ for(int k=0;k<4;k++){ mat4 m=mat4::rotY(k*PI*0.5f+0.4f)*mat4::translate(vec3(0.25f,0.05f,0))*mat4::rotZ(-1.2f); mb.cylinder(vec3(0,0,0),0.12f,0.03f,0.6f,4,&m,false); } } // Wurzeln
    mb.flag=127;
    if(lod){ // Fernansicht: gestufte Kegel mit weichen Normalen
        int layers=4;
        for(int i=0;i<layers;i++){ float t=(float)i/(layers-1); float y=2.2f+t*7.2f, r=2.8f*(1-t*0.7f), h=3.4f;
            int seg=7; vec3 top(0,y+h,0); uint32_t tip; mb.color(0.17f,0.27f,0.15f,0.8f); tip=mb.vert(top,vec3(0,1,0));
            std::vector<uint32_t> ring; for(int k=0;k<seg;k++){ float a=2*PI*k/seg; vec3 d(std::cos(a),0,std::sin(a)); mb.color(0.1f,0.17f,0.1f,0.8f); ring.push_back(mb.vert(vec3(d.x*r,y,d.z*r),normalize(d*0.8f+vec3(0,0.7f,0)))); }
            for(int k=0;k<seg;k++) mb.tri(tip,ring[(k+1)%seg],ring[k]); }
        mb.flag=0; return;
    }
    // Nahansicht: Etagen aus hängenden Ästen
    const int layers=6, br=8;
    for(int L=0;L<layers;L++){
        float t=(float)L/(layers-1); float y=2.0f+t*7.6f; float R=2.9f*(1-t*0.72f)+0.35f; float droop=0.75f*(1-t*0.5f);
        // dunkler Kern gegen Durchsicht
        mb.color(0.07f,0.12f,0.07f,0.6f); mb.cylinder(vec3(0,y-droop,0),R*0.45f,0.05f,droop+1.0f,6,nullptr,false);
        for(int k=0;k<br;k++){
            float a=2*PI*(k+0.5f*(L%2))/br + 0.17f*hashf(L,k,7); float da=PI/br*1.05f; float Rk=R*(0.85f+0.3f*hashf(k,L,9));
            vec3 dir(std::cos(a),0,std::sin(a)), l(std::cos(a-da),0,std::sin(a-da)), rr(std::cos(a+da),0,std::sin(a+da));
            vec3 root(dir.x*0.15f,y+0.15f,dir.z*0.15f), tip(dir.x*Rk,y-droop,dir.z*Rk), mid(dir.x*Rk*0.55f,y-droop*0.25f+0.12f,dir.z*Rk*0.55f);
            vec3 pl(l.x*Rk*0.75f,y-droop*0.65f,l.z*Rk*0.75f), pr(rr.x*Rk*0.75f,y-droop*0.65f,rr.z*Rk*0.75f);
            vec3 nUp=normalize(dir*0.55f+vec3(0,0.85f,0));
            float g=0.88f+0.2f*hashf(k*3+L,5,11);
            mb.color(vec3(0.08f,0.14f,0.08f)*g,0.8f); uint32_t iR=mb.vert(root,nUp);
            mb.color(vec3(0.13f,0.22f,0.12f)*g,0.8f); uint32_t iM=mb.vert(mid,nUp), iL=mb.vert(pl,normalize(l*0.6f+vec3(0,0.8f,0))), iRr=mb.vert(pr,normalize(rr*0.6f+vec3(0,0.8f,0)));
            mb.color(vec3(0.2f,0.31f,0.16f)*g,0.8f); uint32_t iT=mb.vert(tip,normalize(dir*0.8f+vec3(0,0.6f,0)));
            mb.tri(iR,iM,iL); mb.tri(iR,iRr,iM); mb.tri(iL,iM,iT); mb.tri(iM,iRr,iT);
            // Unterseite
            vec3 nDn=normalize(dir*0.5f+vec3(0,-0.6f,0)); mb.color(vec3(0.06f,0.1f,0.06f)*g,0.6f);
            uint32_t uR=mb.vert(root,nDn), uL=mb.vert(pl,nDn), uRr=mb.vert(pr,nDn), uT=mb.vert(tip,nDn);
            mb.tri(uR,uL,uT); mb.tri(uR,uT,uRr);
        }
    }
    mb.color(0.18f,0.28f,0.15f,0.8f); mb.cone(vec3(0,9.5f,0),0.55f,1.6f,6);
    mb.flag=0;
}
static void leafTreeMesh(MeshBuilder&mb,int lod){
    mb.flag=0; mb.color(0.35f,0.28f,0.2f,1); mb.cylinder(vec3(0,-0.4f,0),0.32f,0.14f,5.4f,lod?4:7,nullptr,false);
    if(!lod){ for(int k=0;k<3;k++){ mat4 m=mat4::translate(vec3(0,2.6f+k*0.6f,0))*mat4::rotY(k*2.2f)*mat4::rotZ(0.75f); mb.cylinder(vec3(0,0,0),0.12f,0.05f,1.9f,5,&m,false); } }
    mb.flag=127;
    struct B{vec3 c; vec3 s;}; B bl[]={{{0,5.8f,0},{2.5f,2.0f,2.5f}},{{1.5f,4.8f,0.5f},{1.7f,1.45f,1.7f}},{{-1.3f,5.0f,-0.9f},{1.8f,1.5f,1.7f}},{{0.3f,6.9f,-0.6f},{1.6f,1.35f,1.5f}},{{-0.5f,4.5f,1.4f},{1.5f,1.25f,1.4f}},{{1.0f,6.2f,1.1f},{1.3f,1.1f,1.3f}},{{-1.4f,6.3f,0.7f},{1.2f,1.0f,1.2f}}};
    int n=lod?3:7;
    for(int i=0;i<n;i++){ B b=bl[i]; if(lod) b.s=b.s*1.2f; float g=0.9f+0.1f*(i%3); blob(mb,b.c,b.s,77+i,lod?3:5,lod?6:9,vec3(0.24f,0.33f,0.14f)*g); }
    mb.flag=0;
}
static void deadTreeMesh(MeshBuilder&mb,int lod){
    mb.color(0.4f,0.36f,0.32f,1); mb.cylinder(vec3(0,-0.3f,0),0.3f,0.08f,7.5f,lod?4:6,nullptr,false);
    if(lod) return;
    for(int i=0;i<4;i++){ mat4 m=mat4::translate(vec3(0,2.5f+i*1.1f,0))*mat4::rotY(i*2.1f)*mat4::rotZ(0.9f); mb.cylinder(vec3(0,0,0),0.08f,0.03f,1.6f-i*0.2f,4,&m,false); }
}
static void bushMesh(MeshBuilder&mb,int lod){
    mb.flag=127;
    vec3 c[]={{0,0.55f,0},{0.5f,0.4f,0.2f},{-0.4f,0.45f,-0.3f}};
    for(int i=0;i<(lod?1:3);i++) blob(mb,c[i],vec3(0.75f,0.6f,0.75f)*(lod?1.3f:1.0f),11+i,lod?3:4,lod?6:8,vec3(0.21f+0.03f*i,0.31f,0.14f));
    mb.flag=0;
}
static void fiberPlantMesh(MeshBuilder&mb,int lod){
    mb.flag=127;
    int n=lod?3:6;
    for(int i=0;i<n;i++){ float a=i*2*PI/n+0.3f; float h=0.9f+0.3f*((i*37)%5)/5.0f;
        mat4 m=mat4::rotY(a)*mat4::rotZ(0.18f);
        mb.color(0.38f,0.52f,0.2f,0.6f); mb.cylinder(vec3(0,0,0),0.035f,0.015f,h,3,&m,false);
        // Blätter
        mb.color(0.32f,0.5f,0.18f,0.6f);
        vec3 b=m.transformPoint(vec3(0,h*0.55f,0)), tip=m.transformPoint(vec3(0.32f,h*0.75f,0)), s=m.transformPoint(vec3(0.05f,h*0.7f,0.1f));
        mb.triFlat(b,tip,s); mb.triFlat(b,s,tip);
        vec3 b2=m.transformPoint(vec3(0,h,0)), tip2=m.transformPoint(vec3(0.05f,h+0.3f,0)), s2=m.transformPoint(vec3(0.12f,h+0.1f,0.08f));
        mb.color(0.45f,0.55f,0.22f,0.5f); mb.triFlat(b2,tip2,s2); mb.triFlat(b2,s2,tip2);
    }
    mb.flag=0;
}
static void nodeMesh(MeshBuilder&mb,int type,int lod){
    int det=lod?0:1;
    if(type==P_NODE_WOOD){
        mb.color(0.45f,0.33f,0.21f,1);
        for(int r=0;r<3;r++) for(int i=0;i<3-r;i++){
            mat4 m=mat4::translate(vec3(-0.7f,0.25f+r*0.43f,(i-(2-r)*0.5f)*0.46f))*mat4::rotZ(-PI*0.5f);
            mb.cylinder(vec3(0,0,0),0.22f,0.22f,1.6f,lod?5:7,&m,true);
        }
        return;
    }
    vec3 base = type==P_NODE_COAL?vec3(0.2f,0.2f,0.21f) : vec3(0.5f,0.49f,0.46f);
    mb.color(base,1); mb.rock(vec3(0,0.35f,0),vec3(1.0f,0.85f,0.95f),type*31,det);
    if(lod) return;
    for(int k=0;k<6;k++){
        float a=k*1.05f; vec3 p(std::cos(a)*0.62f,0.35f+0.3f*std::sin(k*2.3f),std::sin(a)*0.62f);
        if(type==P_NODE_IRON) mb.color(0.62f,0.36f,0.2f,0.7f);
        else if(type==P_NODE_COAL) mb.color(0.07f,0.07f,0.08f,0.4f);
        else mb.color(0.6f,0.59f,0.55f,0.8f);
        mb.rock(p,vec3(0.28f,0.24f,0.28f),type*7+k,0);
    }
}

// ------------------------------------------------------------------ Gegenstände
static void pickMesh(MeshBuilder&mb,const vec3&head,bool axe){
    mb.color(0.45f,0.32f,0.2f,0.6f); mb.boxMinMax(vec3(-0.022f,-0.18f,-0.022f),vec3(0.022f,0.62f,0.022f));
    mb.color(head,0.7f);
    if(axe){ mb.boxMinMax(vec3(-0.04f,0.47f,-0.03f),vec3(0.05f,0.62f,0.03f));
             mb.boxMinMax(vec3(0.05f,0.42f,-0.012f),vec3(0.2f,0.66f,0.012f)); }
    else { mat4 a=mat4::translate(vec3(0,0.6f,0))*mat4::rotZ(0.22f); mb.box(vec3(0.15f,0,0),vec3(0.16f,0.032f,0.028f),&a);
           mat4 b=mat4::translate(vec3(0,0.6f,0))*mat4::rotZ(-0.22f); mb.box(vec3(-0.15f,0,0),vec3(0.16f,0.032f,0.028f),&b); }
}
static void swordMesh(MeshBuilder&mb,const vec3&blade,float thick){
    mb.color(0.22f,0.15f,0.1f,0.5f); mb.boxMinMax(vec3(-0.022f,-0.12f,-0.022f),vec3(0.022f,0.12f,0.022f));
    mb.color(blade*0.7f,0.5f); mb.boxMinMax(vec3(-0.11f,0.12f,-0.03f),vec3(0.11f,0.16f,0.03f));
    mb.color(blade,0.4f); mb.boxMinMax(vec3(-0.035f,0.16f,-thick),vec3(0.035f,0.92f,thick));
    vec3 a(-0.035f,0.92f,0), b(0.035f,0.92f,0), t(0,1.04f,0);
    mb.triFlat(a+vec3(0,0,thick),b+vec3(0,0,thick),t); mb.triFlat(b+vec3(0,0,-thick),a+vec3(0,0,-thick),t);
}
static void hammerMesh(MeshBuilder&mb,const vec3&head){
    mb.color(0.45f,0.32f,0.2f,0.6f); mb.boxMinMax(vec3(-0.022f,-0.18f,-0.022f),vec3(0.022f,0.5f,0.022f));
    mb.color(head,0.8f); mb.boxMinMax(vec3(-0.13f,0.45f,-0.05f),vec3(0.13f,0.57f,0.05f));
}

void buildItemMesh(int id,MeshBuilder&mb){
    vec3 wood(0.5f,0.36f,0.22f), stone(0.55f,0.54f,0.5f), iron(0.62f,0.64f,0.68f);
    switch(id){
    case I_WOOD: mb.color(wood,1); for(int i=0;i<3;i++){ mat4 m=mat4::translate(vec3(-0.25f,0.07f+(i==2)*0.12f,(i==2?0:(i-0.5f)*0.15f)))*mat4::rotZ(-PI*0.5f); mb.cylinder(vec3(0,0,0),0.07f,0.07f,0.5f,6,&m,true);} break;
    case I_STONE: mb.color(stone,1); mb.rock(vec3(0,0.1f,0),vec3(0.16f,0.12f,0.14f),3,1); mb.rock(vec3(0.15f,0.06f,0.1f),vec3(0.1f),4,0); break;
    case I_METAL_ORE: mb.color(0.5f,0.42f,0.36f,1); mb.rock(vec3(0,0.1f,0),vec3(0.16f,0.12f,0.14f),5,1); mb.color(0.65f,0.36f,0.2f,0.6f); mb.rock(vec3(0.1f,0.12f,0.05f),vec3(0.07f),6,0); break;
    case I_COAL: mb.color(0.1f,0.1f,0.11f,0.6f); mb.rock(vec3(0,0.09f,0),vec3(0.14f,0.1f,0.13f),7,1); mb.rock(vec3(0.13f,0.05f,-0.08f),vec3(0.08f),8,0); break;
    case I_METAL: mb.color(iron*0.85f,0.4f); mb.boxMinMax(vec3(-0.15f,0,-0.06f),vec3(0.15f,0.07f,0.06f)); mb.boxMinMax(vec3(-0.12f,0.07f,-0.05f),vec3(0.12f,0.13f,0.05f)); break;
    case I_FIBER: mb.color(0.45f,0.58f,0.24f,0.6f); for(int i=0;i<5;i++){ mat4 m=mat4::rotZ(-PI*0.5f+(i-2)*0.06f)*mat4::rotX((i-2)*0.06f); mb.cylinder(vec3(0,-0.25f,0),0.015f,0.01f,0.5f,3,&m,false);} mb.color(0.6f,0.5f,0.3f,0.5f); mb.boxMinMax(vec3(-0.03f,-0.03f,-0.04f),vec3(0.03f,0.03f,0.04f)); break;
    case I_CLOTH: mb.color(0.78f,0.72f,0.6f,0.7f); { mat4 m=mat4::translate(vec3(-0.15f,0.07f,0))*mat4::rotZ(-PI*0.5f); mb.cylinder(vec3(0,0,0),0.07f,0.07f,0.3f,8,&m,true);} break;
    case I_LEATHER: mb.color(0.5f,0.33f,0.2f,0.8f); mb.boxMinMax(vec3(-0.18f,0,-0.13f),vec3(0.18f,0.04f,0.13f)); mb.color(0.42f,0.27f,0.16f,0.8f); mb.boxMinMax(vec3(-0.14f,0.04f,-0.1f),vec3(0.12f,0.07f,0.1f)); break;
    case I_RAW_MEAT: mb.color(0.7f,0.2f,0.2f,0.6f); mb.rock(vec3(0,0.06f,0),vec3(0.15f,0.07f,0.11f),9,1); mb.color(0.92f,0.85f,0.8f,0.3f); mb.cylinder(vec3(0.1f,0.06f,0),0.02f,0.02f,0.12f,4); break;
    case I_COOKED_MEAT: mb.color(0.42f,0.24f,0.12f,0.6f); mb.rock(vec3(0,0.06f,0),vec3(0.15f,0.07f,0.11f),9,1); break;
    case I_APPLE: mb.color(0.75f,0.12f,0.1f,0.3f); mb.rock(vec3(0,0.07f,0),vec3(0.075f,0.07f,0.075f),12,1); mb.color(0.3f,0.2f,0.1f,0); mb.cylinder(vec3(0,0.13f,0),0.006f,0.006f,0.04f,3); break;
    case I_CAN_BEANS: case I_CAN_TUNA: { vec3 l= id==I_CAN_BEANS?vec3(0.7f,0.25f,0.15f):vec3(0.2f,0.35f,0.6f); float h= id==I_CAN_BEANS?0.14f:0.06f; float r= id==I_CAN_BEANS?0.05f:0.07f;
        mb.color(0.7f,0.7f,0.72f,0.3f); mb.cylinder(vec3(0,0,0),r,r,h,10); mb.color(l,0.3f); mb.cylinder(vec3(0,h*0.2f,0),r+0.002f,r+0.002f,h*0.6f,10,nullptr,false); } break;
    case I_CHOCOLATE: mb.color(0.35f,0.2f,0.12f,0.3f); mb.boxMinMax(vec3(-0.08f,0,-0.03f),vec3(0.08f,0.02f,0.03f)); mb.color(0.85f,0.65f,0.2f,0.3f); mb.boxMinMax(vec3(-0.05f,0,-0.032f),vec3(0.05f,0.022f,0.032f)); break;
    case I_BANDAGE: mb.color(0.93f,0.92f,0.88f,0.4f); mb.cylinder(vec3(0,0,0),0.05f,0.05f,0.08f,10); mb.color(0.85f,0.84f,0.8f,0.4f); mb.boxMinMax(vec3(0.03f,0,-0.02f),vec3(0.12f,0.005f,0.02f)); break;
    case I_MEDKIT: mb.color(0.75f,0.15f,0.12f,0.3f); mb.boxMinMax(vec3(-0.15f,0,-0.1f),vec3(0.15f,0.1f,0.1f)); mb.color(0.95f,0.95f,0.95f,0.1f);
        mb.boxMinMax(vec3(-0.06f,0.1f,-0.018f),vec3(0.06f,0.105f,0.018f)); mb.boxMinMax(vec3(-0.018f,0.1f,-0.06f),vec3(0.018f,0.105f,0.06f)); break;
    case I_AMMO_PISTOL: mb.color(0.7f,0.6f,0.3f,0.5f); mb.boxMinMax(vec3(-0.07f,0,-0.05f),vec3(0.07f,0.06f,0.05f)); mb.color(0.8f,0.65f,0.3f,0.2f); for(int i=0;i<3;i++) mb.cylinder(vec3(-0.04f+i*0.04f,0.06f,0),0.009f,0.006f,0.025f,5); break;
    case I_AMMO_RIFLE: mb.color(0.3f,0.38f,0.22f,0.5f); mb.boxMinMax(vec3(-0.09f,0,-0.06f),vec3(0.09f,0.08f,0.06f)); mb.color(0.85f,0.7f,0.3f,0.2f); for(int i=0;i<3;i++) mb.cylinder(vec3(-0.05f+i*0.05f,0.08f,0),0.01f,0.006f,0.035f,5); break;
    case I_PISTOL: {
        vec3 dk(0.16f,0.16f,0.17f);
        mb.color(0.2f,0.2f,0.21f,0.4f); mat4 g=mat4::rotX(-0.25f); mb.box(vec3(0,-0.05f,0.01f),vec3(0.018f,0.06f,0.03f),&g);
        mb.color(dk,0.3f); mb.boxMinMax(vec3(-0.02f,0.02f,-0.17f),vec3(0.02f,0.06f,0.04f));
        mb.color(0.12f,0.12f,0.13f,0.3f); mb.boxMinMax(vec3(-0.021f,0.045f,-0.18f),vec3(0.021f,0.085f,0.045f));
        mb.boxMinMax(vec3(-0.004f,0.085f,-0.17f),vec3(0.004f,0.095f,-0.16f));
        mb.color(0.2f,0.2f,0.2f,0.3f); mb.boxMinMax(vec3(-0.006f,0.0f,-0.04f),vec3(0.006f,0.02f,-0.0f)); break; }
    case I_RIFLE: {
        vec3 met(0.13f,0.13f,0.14f), wd(0.55f,0.29f,0.13f);
        mb.color(met,0.3f); mb.boxMinMax(vec3(-0.028f,0.02f,-0.3f),vec3(0.028f,0.1f,0.08f));      // Gehäuse
        mb.color(0.16f,0.16f,0.17f,0.3f); mb.boxMinMax(vec3(-0.03f,0.095f,-0.28f),vec3(0.03f,0.115f,0.06f)); // Deckel
        mb.color(wd,0.6f); mb.boxMinMax(vec3(-0.032f,0.025f,-0.52f),vec3(0.032f,0.085f,-0.3f));    // Handschutz
        mb.color(met,0.3f); { mat4 b=mat4::translate(vec3(0,0.06f,-0.52f))*mat4::rotX(-PI*0.5f); mb.cylinder(vec3(0,0,0),0.011f,0.011f,0.28f,6,&b); }
        { mat4 b=mat4::translate(vec3(0,0.1f,-0.3f))*mat4::rotX(-PI*0.5f); mb.cylinder(vec3(0,0,0),0.012f,0.012f,0.2f,6,&b); }  // Gasrohr
        mb.boxMinMax(vec3(-0.006f,0.07f,-0.74f),vec3(0.006f,0.12f,-0.72f));                          // Korn
        mb.color(wd,0.6f); { mat4 s=mat4::translate(vec3(0,0.05f,0.08f))*mat4::rotX(0.12f); mb.box(vec3(0,-0.02f,0.18f),vec3(0.026f,0.045f,0.19f),&s); } // Schaft
        { mat4 g=mat4::translate(vec3(0,0.02f,0.03f))*mat4::rotX(-0.3f); mb.box(vec3(0,-0.06f,0),vec3(0.022f,0.065f,0.028f),&g); } // Griff
        mb.color(0.18f,0.17f,0.16f,0.4f);                                                             // gebogenes Magazin
        for(int k=0;k<4;k++){ mat4 m=mat4::translate(vec3(0,0.02f-k*0.045f,-0.14f-k*0.022f))*mat4::rotX(0.25f*k); mb.box(vec3(0,-0.022f,0),vec3(0.022f,0.025f,0.035f),&m); }
        break; }
    case I_AMMO_SNIPER: mb.color(0.35f,0.3f,0.22f,0.5f); mb.boxMinMax(vec3(-0.08f,0,-0.05f),vec3(0.08f,0.07f,0.05f)); mb.color(0.85f,0.65f,0.3f,0.2f); for(int i=0;i<2;i++) mb.cylinder(vec3(-0.03f+i*0.06f,0.07f,0),0.012f,0.007f,0.06f,5); break;
    case I_SNIPER: {
        vec3 met(0.12f,0.12f,0.13f), stk(0.2f,0.27f,0.18f);
        mb.color(stk,0.5f); mb.boxMinMax(vec3(-0.03f,0.0f,-0.45f),vec3(0.03f,0.07f,0.05f));            // Schaft vorne
        { mat4 s2=mat4::translate(vec3(0,0.03f,0.05f))*mat4::rotX(0.1f); mb.box(vec3(0,-0.02f,0.2f),vec3(0.028f,0.055f,0.21f),&s2); } // Kolben
        { mat4 g=mat4::translate(vec3(0,0.0f,0.02f))*mat4::rotX(-0.35f); mb.box(vec3(0,-0.06f,0),vec3(0.022f,0.06f,0.028f),&g); }
        mb.color(met,0.3f); mb.boxMinMax(vec3(-0.026f,0.06f,-0.25f),vec3(0.026f,0.1f,0.06f));          // Verschluss
        { mat4 b=mat4::translate(vec3(0,0.08f,-0.25f))*mat4::rotX(-PI*0.5f); mb.cylinder(vec3(0,0,0),0.013f,0.011f,0.75f,7,&b); } // Lauf
        { mat4 b=mat4::translate(vec3(0,0.08f,-0.99f))*mat4::rotX(-PI*0.5f); mb.cylinder(vec3(0,0,0),0.02f,0.02f,0.06f,7,&b); }  // Mündungsbremse
        mb.color(0.08f,0.08f,0.09f,0.2f);                                                                // Zielfernrohr
        { mat4 sc=mat4::translate(vec3(0,0.155f,0.02f))*mat4::rotX(-PI*0.5f); mb.cylinder(vec3(0,0,0),0.026f,0.026f,0.3f,10,&sc); }
        { mat4 sc=mat4::translate(vec3(0,0.155f,-0.28f))*mat4::rotX(-PI*0.5f); mb.cylinder(vec3(0,0,0),0.034f,0.034f,0.06f,10,&sc); }
        mb.boxMinMax(vec3(-0.012f,0.1f,-0.2f),vec3(0.012f,0.13f,-0.17f)); mb.boxMinMax(vec3(-0.012f,0.1f,-0.03f),vec3(0.012f,0.13f,0.0f));
        mb.color(met,0.3f); { mat4 bo=mat4::translate(vec3(0.03f,0.085f,0.0f))*mat4::rotZ(-1.2f); mb.box(vec3(0,0.04f,0),vec3(0.008f,0.04f,0.008f),&bo); } // Kammerstängel
        mb.color(0.15f,0.15f,0.15f,0.3f); mb.boxMinMax(vec3(-0.02f,-0.05f,-0.12f),vec3(0.02f,0.0f,-0.05f));                   // Magazin
        break; }
    case I_ARMOR_LEATHER: case I_ARMOR_WOOD: case I_ARMOR_IRON: {
        vec3 c= id==I_ARMOR_LEATHER?vec3(0.48f,0.32f,0.19f): id==I_ARMOR_WOOD?vec3(0.6f,0.45f,0.28f):vec3(0.55f,0.57f,0.6f);
        mb.color(c,0.8f); mb.boxMinMax(vec3(-0.16f,0,-0.07f),vec3(0.16f,0.36f,0.07f));
        mb.color(c*0.8f,0.8f); mb.boxMinMax(vec3(-0.21f,0.26f,-0.08f),vec3(-0.12f,0.36f,0.08f)); mb.boxMinMax(vec3(0.12f,0.26f,-0.08f),vec3(0.21f,0.36f,0.08f));
        if(id==I_ARMOR_WOOD) for(int k=0;k<4;k++){ mb.color(c*(0.85f+0.08f*(k%2)),0.8f); mb.boxMinMax(vec3(-0.165f,0.03f+k*0.08f,-0.08f),vec3(0.165f,0.09f+k*0.08f,-0.07f)); }
        if(id==I_ARMOR_IRON){ mb.color(c*1.15f,0.4f); mb.boxMinMax(vec3(-0.12f,0.08f,-0.085f),vec3(0.12f,0.3f,-0.07f)); }
        if(id==I_ARMOR_LEATHER){ mb.color(0.3f,0.2f,0.12f,0.6f); mb.boxMinMax(vec3(-0.165f,0.12f,-0.075f),vec3(0.165f,0.15f,0.075f)); }
        break; }
    case I_ARROW: {
        mb.color(0.55f,0.42f,0.26f,0.6f); { mat4 b=mat4::translate(vec3(0,0,0.08f))*mat4::rotX(-PI*0.5f); mb.cylinder(vec3(0,0,0),0.006f,0.006f,0.74f,5,&b); }   // Schaft
        mb.color(0.45f,0.44f,0.42f,0.5f); { mat4 t=mat4::translate(vec3(0,0,-0.66f))*mat4::rotX(-PI*0.5f); mb.cone(vec3(0,0,0),0.016f,0.07f,5,&t); }          // Steinspitze
        mb.color(0.85f,0.82f,0.75f,0.3f); for(int k=0;k<3;k++){ mat4 f=mat4::translate(vec3(0,0,0.03f))*mat4::rotZ(k*2.094f); mb.box(vec3(0,0.015f,0.025f),vec3(0.002f,0.011f,0.045f),&f); } // Federn
        break; }
    case I_BOW: {
        vec3 wd(0.42f,0.29f,0.16f);
        mb.color(0.25f,0.17f,0.1f,0.6f); mb.boxMinMax(vec3(-0.018f,-0.07f,-0.02f),vec3(0.018f,0.07f,0.02f));   // Griff mit Lederwicklung
        for(int side=-1;side<=1;side+=2) for(int k=0;k<6;k++){                                                     // gebogene Wurfarme
            float a0=k/6.0f, a1=(k+1)/6.0f; vec3 p0(0,side*(0.06f+a0*0.56f),a0*a0*0.2f), p1(0,side*(0.06f+a1*0.56f),a1*a1*0.2f);
            vec3 m=(p0+p1)*0.5f, dv=p1-p0; float L=length(dv), ang=std::atan2(dv.z,std::fabs(dv.y))*(float)side;
            mb.color(wd*(0.9f+0.1f*(k%2)),0.6f); mat4 T=mat4::translate(m)*mat4::rotX(ang); float w=0.016f-0.008f*a1;
            mb.box(vec3(0,0,0),vec3(w,L*0.55f,w*0.8f),&T); }
        mb.color(0.9f,0.88f,0.8f,0.2f); mb.boxMinMax(vec3(-0.002f,-0.62f,0.198f),vec3(0.002f,0.62f,0.204f));   // Sehne
        break; }
    case I_FAT: mb.color(0.92f,0.86f,0.62f,0.3f); mb.rock(vec3(0,0.06f,0),vec3(0.12f,0.07f,0.1f),61,1); break;
    case I_C4: mb.color(0.62f,0.58f,0.42f,0.4f); mb.boxMinMax(vec3(-0.12f,0,-0.07f),vec3(0.12f,0.08f,0.07f));
        mb.color(0.15f,0.15f,0.15f,0.3f); mb.boxMinMax(vec3(-0.05f,0.08f,-0.04f),vec3(0.05f,0.11f,0.04f));
        mb.color(0.8f,0.15f,0.1f,0.2f); mb.boxMinMax(vec3(-0.08f,0.035f,-0.072f),vec3(0.08f,0.045f,0.072f)); mb.color(0.2f,0.5f,0.9f,0.2f); mb.boxMinMax(vec3(-0.08f,0.055f,-0.072f),vec3(0.08f,0.062f,0.072f)); break;
    case I_ROCK: mb.color(stone,1); mb.rock(vec3(0,0.08f,0),vec3(0.11f,0.09f,0.1f),21,1); break;
    case I_PICK_WOOD: pickMesh(mb,wood*0.85f,false); break;
    case I_PICK_STONE: pickMesh(mb,stone,false); break;
    case I_PICK_IRON: pickMesh(mb,iron,false); break;
    case I_AXE_WOOD: pickMesh(mb,wood*0.8f,true); break;
    case I_AXE_STONE: pickMesh(mb,stone,true); break;
    case I_AXE_IRON: pickMesh(mb,iron,true); break;
    case I_SWORD_WOOD: swordMesh(mb,wood*1.05f,0.014f); break;
    case I_SWORD_STONE: swordMesh(mb,stone*0.95f,0.02f); break;
    case I_SWORD_IRON: swordMesh(mb,iron*1.1f,0.01f); break;
    case I_HAMMER_STONE: hammerMesh(mb,stone); break;
    case I_CAMPFIRE: mb.color(0.45f,0.44f,0.42f,1); for(int i=0;i<6;i++){ float a=i*PI/3; mb.rock(vec3(std::cos(a)*0.16f,0.03f,std::sin(a)*0.16f),vec3(0.05f),30+i,0);} mb.color(wood,1); mb.boxMinMax(vec3(-0.12f,0.02f,-0.02f),vec3(0.12f,0.06f,0.02f)); break;
    case I_FURNACE: mb.color(stone,1); mb.boxMinMax(vec3(-0.12f,0,-0.12f),vec3(0.12f,0.26f,0.12f)); mb.boxMinMax(vec3(-0.04f,0.26f,-0.04f),vec3(0.04f,0.38f,0.04f)); mb.color(0.1f,0.08f,0.07f,0.2f); mb.boxMinMax(vec3(-0.06f,0.04f,-0.125f),vec3(0.06f,0.12f,-0.12f)); break;
    case I_WOODBOX: mb.color(wood,1); mb.boxMinMax(vec3(-0.15f,0,-0.1f),vec3(0.15f,0.18f,0.1f)); mb.color(wood*0.7f,1); mb.boxMinMax(vec3(-0.155f,0.07f,-0.105f),vec3(0.155f,0.09f,0.105f)); break;
    case I_SLEEPBAG: mb.color(0.25f,0.4f,0.3f,0.6f); { mat4 m=mat4::translate(vec3(-0.14f,0.08f,0))*mat4::rotZ(-PI*0.5f); mb.cylinder(vec3(0,0,0),0.08f,0.08f,0.28f,8,&m,true);} break;
    case I_DOOR: mb.color(0.45f,0.31f,0.18f,1); mb.boxMinMax(vec3(-0.1f,0,-0.01f),vec3(0.1f,0.4f,0.01f)); mb.color(0.3f,0.2f,0.12f,1); mb.boxMinMax(vec3(-0.1f,0.1f,-0.015f),vec3(0.1f,0.12f,0.015f)); mb.boxMinMax(vec3(-0.1f,0.28f,-0.015f),vec3(0.1f,0.3f,0.015f)); break;
    case I_BACKPACK: mb.color(0.42f,0.33f,0.22f,0.8f); mb.boxMinMax(vec3(-0.14f,0,-0.08f),vec3(0.14f,0.32f,0.08f)); mb.color(0.36f,0.28f,0.18f,0.8f); mb.boxMinMax(vec3(-0.145f,0.2f,-0.085f),vec3(0.145f,0.33f,0.06f)); mb.boxMinMax(vec3(-0.1f,0.04f,-0.11f),vec3(0.1f,0.16f,-0.08f)); break;
    default: mb.color(1,0,1,0); mb.boxMinMax(vec3(-0.1f),vec3(0.1f)); break;
    }
}

// ------------------------------------------------------------------ Tiere (Blickrichtung +Z), rundliche Formen
static void fur(MeshBuilder&mb,const vec3&c,const vec3&sz,uint32_t seed,const vec3&col,int q=1){ blob(mb,c,sz,seed,q?5:4,q?9:7,col); }
static void limb(MeshBuilder&mb,const vec3&top,float r0,float r1,float len,const vec3&col){
    mb.color(col,0.7f); mat4 m=mat4::translate(top)*mat4::rotX(PI); mb.cylinder(vec3(0,0,0),r0,r1,len,6,&m,true);
}
static void animalMesh(int a,AnimalModel&am){
    MeshBuilder b, l; b.flag=0;
    switch(a){
    case A_WOLF: { vec3 c(0.47f,0.45f,0.42f), d(0.33f,0.31f,0.29f), lt(0.66f,0.63f,0.58f);
        fur(b,vec3(0,0.8f,-0.05f),vec3(0.24f,0.25f,0.56f),201,c);           // Rumpf
        fur(b,vec3(0,0.86f,0.38f),vec3(0.27f,0.29f,0.25f),202,d);           // Brust/Mähne
        fur(b,vec3(0,0.98f,0.7f),vec3(0.15f,0.15f,0.18f),203,c);            // Kopf
        fur(b,vec3(0,0.92f,0.9f),vec3(0.07f,0.07f,0.14f),204,lt);           // Schnauze
        b.color(0.06f,0.06f,0.06f,0); b.box(vec3(0,0.94f,1.03f),vec3(0.03f,0.025f,0.015f));
        b.color(d,0.6f); for(int s=-1;s<=1;s+=2){ mat4 m=mat4::translate(vec3(s*0.08f,1.08f,0.67f))*mat4::rotZ(-s*0.25f); b.cone(vec3(0,0,0),0.05f,0.14f,4,&m); }
        b.color(0.05f,0.05f,0.05f,0); for(int s=-1;s<=1;s+=2) b.box(vec3(s*0.07f,1.01f,0.83f),vec3(0.015f,0.012f,0.01f));
        { mat4 t=mat4::translate(vec3(0,0.85f,-0.58f))*mat4::rotX(-2.2f); b.color(d,0.7f); b.cylinder(vec3(0,0,0),0.07f,0.03f,0.5f,6,&t,true); }
        limb(l,vec3(0,0,0),0.065f,0.04f,0.62f,d);
        am.legPos[0]=vec3(-0.12f,0.64f,0.38f); am.legPos[1]=vec3(0.12f,0.64f,0.38f); am.legPos[2]=vec3(-0.12f,0.64f,-0.42f); am.legPos[3]=vec3(0.12f,0.64f,-0.42f);
        am.legLen=0.62f; am.radius=0.45f; am.height=1.1f; break; }
    case A_BEAR: { vec3 c(0.3f,0.2f,0.12f), d(0.22f,0.15f,0.09f), sn(0.42f,0.32f,0.22f);
        fur(b,vec3(0,1.15f,-0.1f),vec3(0.52f,0.5f,0.9f),211,c);
        fur(b,vec3(0,1.32f,0.45f),vec3(0.56f,0.55f,0.45f),212,c*1.05f);     // Schulterbuckel
        fur(b,vec3(0,1.32f,1.0f),vec3(0.3f,0.28f,0.3f),213,d);
        fur(b,vec3(0,1.2f,1.27f),vec3(0.15f,0.13f,0.16f),214,sn);
        b.color(0.05f,0.05f,0.05f,0); b.box(vec3(0,1.25f,1.42f),vec3(0.05f,0.04f,0.015f));
        for(int s=-1;s<=1;s+=2) fur(b,vec3(s*0.2f,1.6f,0.95f),vec3(0.08f,0.08f,0.05f),215+s,d,0);
        limb(l,vec3(0,0,0),0.17f,0.13f,0.84f,d);
        am.legPos[0]=vec3(-0.3f,0.86f,0.6f); am.legPos[1]=vec3(0.3f,0.86f,0.6f); am.legPos[2]=vec3(-0.3f,0.86f,-0.62f); am.legPos[3]=vec3(0.3f,0.86f,-0.62f);
        am.legLen=0.84f; am.radius=0.8f; am.height=1.8f; break; }
    case A_BOAR: { vec3 c(0.3f,0.22f,0.16f), d(0.2f,0.15f,0.11f);
        fur(b,vec3(0,0.66f,-0.05f),vec3(0.3f,0.33f,0.62f),221,c);
        fur(b,vec3(0,0.78f,0.15f),vec3(0.12f,0.12f,0.5f),222,d);            // Borstenkamm
        fur(b,vec3(0,0.6f,0.66f),vec3(0.2f,0.21f,0.26f),223,c);
        fur(b,vec3(0,0.52f,0.92f),vec3(0.09f,0.08f,0.08f),224,vec3(0.55f,0.4f,0.35f));
        b.color(0.92f,0.9f,0.82f,0.2f); for(int s=-1;s<=1;s+=2){ mat4 m=mat4::translate(vec3(s*0.1f,0.48f,0.88f))*mat4::rotX(-0.5f)*mat4::rotZ(s*0.3f); b.cone(vec3(0,0,0),0.022f,0.12f,4,&m); }
        b.color(d,0.6f); for(int s=-1;s<=1;s+=2){ mat4 m=mat4::translate(vec3(s*0.12f,0.8f,0.6f))*mat4::rotZ(-s*0.4f); b.cone(vec3(0,0,0),0.05f,0.1f,4,&m); }
        limb(l,vec3(0,0,0),0.065f,0.045f,0.4f,d);
        am.legPos[0]=vec3(-0.15f,0.4f,0.38f); am.legPos[1]=vec3(0.15f,0.4f,0.38f); am.legPos[2]=vec3(-0.15f,0.4f,-0.42f); am.legPos[3]=vec3(0.15f,0.4f,-0.42f);
        am.legLen=0.4f; am.radius=0.5f; am.height=1.0f; break; }
    case A_CHICKEN: { vec3 w(0.93f,0.91f,0.86f);
        fur(b,vec3(0,0.36f,-0.02f),vec3(0.15f,0.15f,0.2f),231,w);
        fur(b,vec3(0,0.44f,-0.2f),vec3(0.08f,0.12f,0.08f),232,w*0.95f);   // Schwanz
        fur(b,vec3(0,0.56f,0.14f),vec3(0.075f,0.085f,0.075f),233,w);
        b.color(0.9f,0.6f,0.15f,0.2f); { mat4 m=mat4::translate(vec3(0,0.55f,0.21f))*mat4::rotX(PI*0.5f); b.cone(vec3(0,0,0),0.025f,0.07f,4,&m); }
        b.color(0.85f,0.12f,0.1f,0.2f); b.box(vec3(0,0.66f,0.14f),vec3(0.012f,0.035f,0.05f)); b.box(vec3(0,0.5f,0.2f),vec3(0.01f,0.025f,0.012f));
        b.color(0.05f,0.05f,0.05f,0); for(int s=-1;s<=1;s+=2) b.box(vec3(s*0.06f,0.58f,0.18f),vec3(0.008f,0.01f,0.008f));
        limb(l,vec3(0,0,0),0.015f,0.012f,0.24f,vec3(0.9f,0.65f,0.2f)); l.color(0.9f,0.65f,0.2f,0.2f); l.box(vec3(0,-0.235f,0.03f),vec3(0.03f,0.01f,0.045f));
        am.legPos[0]=vec3(-0.06f,0.24f,0); am.legPos[1]=vec3(0.06f,0.24f,0); am.legCount=2;
        am.legLen=0.24f; am.radius=0.2f; am.height=0.7f; break; }
    }
    am.body.upload(b); am.leg.upload(l);
}

static void deployMesh(int d,MeshBuilder&mb){
    switch(d){
    case D_CAMPFIRE:
        mb.color(0.45f,0.44f,0.42f,1); for(int i=0;i<9;i++){ float a=i*2*PI/9; mb.rock(vec3(std::cos(a)*0.55f,0.08f,std::sin(a)*0.55f),vec3(0.16f,0.13f,0.16f),40+i,0); }
        mb.color(0.4f,0.29f,0.18f,1); for(int i=0;i<4;i++){ mat4 m=mat4::rotY(i*PI/2+0.3f)*mat4::translate(vec3(0,0.05f,0.35f))*mat4::rotX(-1.0f); mb.cylinder(vec3(0,0,0),0.06f,0.05f,0.5f,5,&m,true); }
        mb.color(0.1f,0.08f,0.07f,0.3f); mb.cylinder(vec3(0,0,0),0.4f,0.4f,0.02f,8); break;
    case D_FURNACE:
        mb.color(0.5f,0.49f,0.46f,1); mb.boxMinMax(vec3(-0.55f,0,-0.5f),vec3(0.55f,1.1f,0.5f)); mb.color(0.45f,0.44f,0.41f,1);
        mb.boxMinMax(vec3(-0.45f,1.1f,-0.4f),vec3(0.45f,1.3f,0.4f)); mb.boxMinMax(vec3(-0.15f,1.3f,-0.15f),vec3(0.15f,1.9f,0.15f));
        mb.color(0.08f,0.06f,0.05f,0.2f); mb.boxMinMax(vec3(-0.3f,0.15f,0.48f),vec3(0.3f,0.6f,0.52f)); break;
    case D_BOX:
        mb.color(0.5f,0.36f,0.22f,1); mb.mat(2); mb.boxMinMax(vec3(-0.5f,0,-0.33f),vec3(0.5f,0.65f,0.33f)); mb.color(0.4f,0.29f,0.17f,1);
        mb.boxMinMax(vec3(-0.52f,0.28f,-0.35f),vec3(0.52f,0.35f,0.35f)); mb.boxMinMax(vec3(-0.52f,0.6f,-0.35f),vec3(0.52f,0.67f,0.35f));
        for(int s=-1;s<=1;s+=2) mb.boxMinMax(vec3(s*0.5f-0.03f,0,-0.35f),vec3(s*0.5f+0.03f,0.67f,0.35f)); break;
    case D_SLEEPBAG:
        mb.color(0.25f,0.4f,0.3f,0.6f); mb.boxMinMax(vec3(-0.4f,0,-0.95f),vec3(0.4f,0.12f,0.95f)); mb.color(0.7f,0.68f,0.6f,0.5f); mb.boxMinMax(vec3(-0.3f,0.12f,0.55f),vec3(0.3f,0.2f,0.9f)); break;
    case D_LOOTBAG:
        mb.color(0.45f,0.36f,0.24f,0.8f); mb.rock(vec3(0,0.25f,0),vec3(0.35f,0.3f,0.3f),55,1); mb.color(0.3f,0.24f,0.16f,0.8f); mb.cylinder(vec3(0,0.48f,0),0.08f,0.12f,0.15f,6); break;
    }
}

static void airboatMesh(MeshBuilder&mb){
    // Flacher Rumpf (Länge entlang +Z = vorne)
    vec3 hull(0.32f,0.42f,0.36f), al(0.62f,0.64f,0.66f);
    mb.color(al,0.6f); mb.boxMinMax(vec3(-1.15f,0.0f,-2.4f),vec3(1.15f,0.35f,2.0f));
    mb.color(hull,0.7f); mb.boxMinMax(vec3(-1.2f,0.35f,-2.45f),vec3(-1.05f,0.65f,2.0f)); mb.boxMinMax(vec3(1.05f,0.35f,-2.45f),vec3(1.2f,0.65f,2.0f));
    mb.boxMinMax(vec3(-1.2f,0.35f,-2.45f),vec3(1.2f,0.65f,-2.3f));
    // Bug schräg
    mb.color(al,0.6f); mb.quad(vec3(-1.15f,0.35f,2.0f),vec3(1.15f,0.35f,2.0f),vec3(1.0f,0.55f,2.6f),vec3(-1.0f,0.55f,2.6f));
    mb.quad(vec3(-1.15f,0.0f,2.0f),vec3(-1.0f,0.55f,2.6f),vec3(1.0f,0.55f,2.6f),vec3(1.15f,0.0f,2.0f));
    mb.triFlat(vec3(-1.15f,0,2.0f),vec3(-1.15f,0.35f,2.0f),vec3(-1.0f,0.55f,2.6f)); mb.triFlat(vec3(1.15f,0,2.0f),vec3(1.0f,0.55f,2.6f),vec3(1.15f,0.35f,2.0f));
    // Sitzbank vorn, erhöhter Fahrersitz
    mb.color(0.25f,0.22f,0.2f,0.6f); mb.boxMinMax(vec3(-0.9f,0.35f,0.6f),vec3(0.9f,0.75f,1.1f));
    mb.color(0.4f,0.4f,0.42f,0.5f); for(int s=-1;s<=1;s+=2) mb.boxMinMax(vec3(s*0.35f-0.04f,0.35f,-0.75f),vec3(s*0.35f+0.04f,1.35f,-0.65f));
    mb.color(0.22f,0.2f,0.18f,0.6f); mb.boxMinMax(vec3(-0.45f,1.35f,-0.95f),vec3(0.45f,1.5f,-0.45f)); mb.boxMinMax(vec3(-0.45f,1.5f,-0.98f),vec3(0.45f,2.0f,-0.88f));
    // Motor + Propellerkäfig
    mb.color(0.2f,0.21f,0.22f,0.5f); mb.boxMinMax(vec3(-0.35f,0.35f,-1.65f),vec3(0.35f,1.15f,-1.1f));
    mb.color(0.5f,0.52f,0.55f,0.4f);
    mat4 cage=mat4::translate(vec3(0,1.55f,-1.95f))*mat4::rotX(PI*0.5f);
    for(int i=0;i<16;i++){ float a=i*2*PI/16, a2=(i+1)*2*PI/16; float R=1.15f;
        vec3 p0(std::cos(a)*R,0,std::sin(a)*R), p1(std::cos(a2)*R,0,std::sin(a2)*R);
        mat4 m=cage; vec3 mid=(p0+p1)*0.5f; vec3 d=p1-p0; float len=length(d);
        mat4 seg=m*mat4::translate(mid)*mat4::rotY(-std::atan2(d.z,d.x));
        mb.box(vec3(0,0,0),vec3(len*0.5f,0.04f,0.04f),&seg); }
    for(int i=0;i<4;i++){ mat4 m=cage*mat4::rotY(i*PI/4); mb.box(vec3(0,0.05f,0),vec3(1.15f,0.015f,0.015f),&m); }
    mb.color(0.4f,0.4f,0.42f,0.5f); for(int s=-1;s<=1;s+=2) mb.boxMinMax(vec3(s*0.6f-0.04f,0.35f,-2.0f),vec3(s*0.6f+0.04f,1.6f,-1.9f));
    // Ruder
    mb.color(0.3f,0.3f,0.32f,0.5f); for(int s=-1;s<=1;s+=2) mb.boxMinMax(vec3(s*0.4f-0.02f,0.6f,-2.55f),vec3(s*0.4f+0.02f,2.3f,-2.15f));
}
static void fanMesh(MeshBuilder&mb){
    mb.color(0.35f,0.25f,0.15f,0.5f);
    for(int i=0;i<2;i++){ mat4 m=mat4::rotZ(i*PI); mb.box(vec3(0.55f,0,0),vec3(0.5f,0.07f,0.02f),&m); }
    mb.color(0.2f,0.2f,0.2f,0.3f); mb.box(vec3(0,0,0),vec3(0.1f,0.1f,0.08f));
}

void Models::build(){
    for(int t=0;t<P_COUNT;t++) for(int lod=0;lod<2;lod++){
        MeshBuilder mb;
        switch(t){
            case P_PINE: pineMesh(mb,lod); break; case P_LEAFTREE: leafTreeMesh(mb,lod); break; case P_DEADTREE: deadTreeMesh(mb,lod); break;
            case P_BUSH: bushMesh(mb,lod); break;
            case P_BOULDER: mb.color(0.5f,0.49f,0.46f,1); mb.rock(vec3(0,0.4f,0),vec3(1.4f,1.1f,1.25f),99,lod?0:1); break;
            case P_PLANT_FIBER: fiberPlantMesh(mb,lod); break;
            default: nodeMesh(mb,t,lod); break;
        }
        prop[t][lod].upload(mb);
    }
    for(int i=1;i<ITEM_COUNT;i++){ MeshBuilder mb; buildItemMesh(i,mb); item[i].upload(mb); muzzle[i]=vec3(0,0,0); }
    muzzle[I_PISTOL]=vec3(0,0.065f,-0.2f); muzzle[I_RIFLE]=vec3(0,0.06f,-0.82f); muzzle[I_BOW]=vec3(0,0,0);
    for(int a=0;a<A_COUNT;a++) animalMesh(a,animal[a]);
    for(int t=0;t<BP_COUNT;t++) for(int m=0;m<M_COUNT;m++){ MeshBuilder mb; partMesh(t,m,mb); part[t][m].upload(mb); }
    for(int d=0;d<D_COUNT;d++){ MeshBuilder mb; deployMesh(d,mb); deploy[d].upload(mb); }
    { MeshBuilder mb; // Arm: Ärmel + Hand, Hand am Ursprung
      mb.color(0.3f,0.33f,0.26f,0.8f); mb.boxMinMax(vec3(-0.055f,-0.06f,0.05f),vec3(0.055f,0.06f,0.5f));
      mb.color(0.85f,0.66f,0.52f,0.3f); mb.boxMinMax(vec3(-0.045f,-0.05f,-0.07f),vec3(0.045f,0.05f,0.06f)); arm.upload(mb); }
    { MeshBuilder mb; mb.flag=127; // Grasbüschel aus dünnen Halmen, beidseitig
      for(int i=0;i<9;i++){ float a=i*2.39996f; float r=0.05f+0.12f*((i*7)%5)/5.0f; vec3 base(std::cos(a)*r,0,std::sin(a)*r);
          vec3 side(std::cos(a+1.57f)*0.028f,0,std::sin(a+1.57f)*0.028f); float h=0.28f+0.18f*((i*3)%4)/4.0f;
          vec3 tip=base+vec3(std::cos(a)*0.09f,h,std::sin(a)*0.09f);
          mb.color(0.30f+0.03f*(i%3),0.38f+0.02f*(i%2),0.17f,0.3f);
          mb.triFlat(base-side,base+side,tip); mb.triFlat(base+side,base-side,tip); }
      grass.upload(mb); }
    { MeshBuilder mb; mb.color(1.0f,0.85f,0.4f,0);
      for(int i=0;i<3;i++){ mat4 m=mat4::rotZ(i*PI/3); mb.box(vec3(0,0,-0.06f),vec3(0.07f,0.012f,0.1f),&m); } muzzleFlash.upload(mb); }
    { MeshBuilder mb; airboatMesh(mb); airboat.upload(mb); }
    // Spielermodell, Blick +Z; helle Grundfarbe, eingefärbt per Tönung (Kleidung/Rüstung)
    { MeshBuilder mb; mb.color(0.82f,0.82f,0.8f,0.6f); mb.boxMinMax(vec3(-0.23f,0.0f,-0.12f),vec3(0.23f,0.62f,0.12f)); // Oberkörper (0 = Hüfte)
      mb.color(0.6f,0.6f,0.58f,0.6f); mb.boxMinMax(vec3(-0.24f,-0.08f,-0.13f),vec3(0.24f,0.04f,0.13f));                // Gürtel
      mb.color(0.7f,0.7f,0.68f,0.6f); mb.boxMinMax(vec3(-0.16f,0.12f,-0.2f),vec3(0.16f,0.5f,-0.12f));                 // Rucksack-Andeutung
      pTorso.upload(mb); }
    { MeshBuilder mb; mb.color(0.86f,0.66f,0.52f,0.3f); mb.boxMinMax(vec3(-0.13f,0,-0.13f),vec3(0.13f,0.28f,0.13f));
      mb.color(0.25f,0.2f,0.16f,0.5f); mb.boxMinMax(vec3(-0.135f,0.2f,-0.135f),vec3(0.135f,0.3f,0.135f));            // Haare/Mütze
      mb.color(0.08f,0.08f,0.08f,0); mb.boxMinMax(vec3(-0.08f,0.15f,0.13f),vec3(-0.04f,0.18f,0.135f)); mb.boxMinMax(vec3(0.04f,0.15f,0.13f),vec3(0.08f,0.18f,0.135f));
      pHead.upload(mb); }
    { MeshBuilder mb; mb.color(0.82f,0.82f,0.8f,0.6f); mb.boxMinMax(vec3(-0.07f,-0.55f,-0.07f),vec3(0.07f,0.0f,0.07f));
      mb.color(0.86f,0.66f,0.52f,0.3f); mb.boxMinMax(vec3(-0.06f,-0.68f,-0.06f),vec3(0.06f,-0.55f,0.06f)); pArm.upload(mb); }
    { MeshBuilder mb; mb.color(0.3f,0.33f,0.38f,0.6f); mb.boxMinMax(vec3(-0.09f,-0.82f,-0.09f),vec3(0.09f,0.0f,0.09f));
      mb.color(0.2f,0.16f,0.12f,0.5f); mb.boxMinMax(vec3(-0.1f,-0.92f,-0.1f),vec3(0.1f,-0.8f,0.15f)); pLeg.upload(mb); }
    { MeshBuilder mb; fanMesh(mb); airboatFan.upload(mb); }
}

void Models::destroy(){
    for(auto&a:prop) for(auto&m:a) m.destroy();
    for(auto&m:item) m.destroy();
    for(auto&a:animal){ a.body.destroy(); a.leg.destroy(); }
    for(auto&a:part) for(auto&m:a) m.destroy();
    for(auto&m:deploy) m.destroy();
    arm.destroy(); grass.destroy(); muzzleFlash.destroy(); airboat.destroy(); airboatFan.destroy(); pTorso.destroy(); pHead.destroy(); pArm.destroy(); pLeg.destroy();
}
