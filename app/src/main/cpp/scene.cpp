// Raidpines - Szenen-Renderer
#include "scene.h"

static float chunkDist(const Chunk&c,const vec3&p){
    float dx=std::max(0.0f,std::max(c.bmin.x-p.x,p.x-c.bmax.x));
    float dz=std::max(0.0f,std::max(c.bmin.z-p.z,p.z-c.bmax.z));
    return std::sqrt(dx*dx+dz*dz);
}

void Scene::update(float dt,const vec3&cam){
    // LOD je Chunk mit weichem Dither-Übergang (kein harter Wechsel)
    for(auto&c:world->chunks){
        float d=chunkDist(c,cam);
        int want = d<85*set.lodScale ? 0 : (d<190*set.lodScale ? 1 : 2);
        // Hysterese, damit an der Grenze nicht ständig gewechselt wird
        if(c.lod>=0 && want!=c.lod){
            float edge = (std::min(want,c.lod)==0?85:190)*set.lodScale;
            if(std::fabs(d-edge)<6) want=c.lod;
        }
        if(c.lod<0){ c.lod=want; c.prevLod=-1; c.fade=1; }
        else if(want!=c.lod){ c.prevLod=c.lod; c.lod=want; c.fade=0; }
        if(c.fade<1){ c.fade+=dt/0.6f; if(c.fade>=1){c.fade=1;c.prevLod=-1;} }
    }
}

void Scene::rebuildGrass(const vec3&cam){
    grassInst.clear(); gcx=cam.x; gcz=cam.z; gDensity=set.grass;
    if(set.grass<=0) return;
    // zwei Ringe: dicht in der Nähe, lockerer und größer in der Ferne, weich ausgeblendet
    float Rin  = set.grass==1?14.0f : set.grass==2?20.0f : 26.0f;
    float Rout = set.grass==1?34.0f : set.grass==2?50.0f : 70.0f;
    float spIn = set.grass==1?1.15f : set.grass==2?0.85f : 0.7f;
    auto ring=[&](float r0,float r1,float sp,float scaleMul,uint32_t salt){
        int i0=(int)std::floor((cam.x-r1)/sp), i1=(int)std::ceil((cam.x+r1)/sp), j0=(int)std::floor((cam.z-r1)/sp), j1=(int)std::ceil((cam.z+r1)/sp);
        for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++){
            float x=(i+hashf(i,j,501+salt))*sp, z=(j+hashf(i,j,502+salt))*sp;
            float d=dist2D(x,z,cam.x,cam.z); if(d>r1||d<r0) continue;
            if(x<1||z<1||x>WORLD_SIZE-1||z>WORLD_SIZE-1) continue;
            int s=world->surface(x,z); if(s!=0&&s!=6) continue;
            float h=world->height(x,z); if(world->waterLevel(x,z)>h-0.3f) continue;
            if(world->distToRoad(x,z)<6) continue;
            float n=hashf(i,j,503+salt);
            InstData id; id.x=x; id.y=h-0.03f; id.z=z; id.rot=n*6.28f;
            float fadeOut=1.0f-smoothstepf(Rout*0.72f,Rout,d);
            id.scale=(0.65f+0.6f*hashf(i,j,504+salt))*fadeOut*scaleMul; if(id.scale<0.06f) continue;
            id.sx=1; id.sy=1.0f+0.5f*n;
            float g=0.85f+0.3f*hashf(i,j,505+salt); id.r=(uint8_t)std::min(255.0f,195*g); id.g=(uint8_t)std::min(255.0f,215*g); id.b=(uint8_t)std::min(255.0f,170*g); id.a=255;
            grassInst.push_back(id);
        }
    };
    ring(0,Rin,spIn,1.0f,0);
    ring(Rin,Rout,spIn*1.9f,1.35f,77);
}

void Scene::drawOpaque(const vec3&cam){
    bool sh=r->shadowPass;
    float vd= sh? r->shadowRange+10 : set.viewDist;
    visible.clear();
    for(int k=0;k<CHUNKS*CHUNKS;k++){ const Chunk&c=world->chunks[k];
        if(chunkDist(c,cam)>vd) continue;
        if(!r->viewCone.boxVisible(c.bmin,c.bmax)) continue;
        visible.push_back(k); }
    if(!sh){ visibleChunks=(int)visible.size(); r->stats.chunksDrawn=visibleChunks; }

    r->beginMeshes();
    mat4 I;
    // Gelände (mit Grastextur)
    if(!sh) r->setTerrain(true);
    for(int k:visible){ Chunk&c=world->chunks[k];
        if(sh){ r->drawMesh(c.terrain[c.lod],I); continue; }
        if(c.prevLod>=0&&c.fade<1){
            r->drawMesh(c.terrain[c.lod],I,vec4(1,1,1,1),c.fade,0.0f);       // neue Stufe blendet ein
            r->drawMesh(c.terrain[c.prevLod],I,vec4(1,1,1,1),c.fade,1.0f);   // alte Stufe blendet aus
        } else r->drawMesh(c.terrain[c.lod],I);
    }
    if(!sh) r->setTerrain(false);
    for(int k:visible){ Chunk&c=world->chunks[k]; if(c.statics.valid()) r->drawMesh(c.statics,I); }

    // Vegetation + Rohstoffe als Instanzen
    for(auto&a:inst) for(auto&v:a) v.clear();
    float treeLod=70*set.lodScale;
    for(int k:visible){ const Chunk&c=world->chunks[k];
        for(int id:c.props){ const Prop&p=world->props[id]; if(!p.alive) continue;
            float d=dist2D(p.x,p.z,cam.x,cam.z);
            bool tree=p.type==P_PINE||p.type==P_LEAFTREE||p.type==P_DEADTREE||p.type==P_BOULDER;
            if(sh){ if(d>r->shadowRange) continue; if(p.type==P_PLANT_FIBER) continue; }
            else { if(!tree && d>set.propDist) continue; if(d>vd) continue; }
            if(d>40 && !r->viewCone.sphereVisible(vec3(p.x,p.y+3,p.z),tree?8.0f:2.0f)) continue;
            InstData in; in.x=p.x; in.y=p.y; in.z=p.z; in.rot=p.rot; in.scale=p.scale; in.sx=1; in.sy=1;
            if(propIsNode(p.type)) in.scale*=0.55f+0.45f*(p.hp/p.maxHp);
            if(p.type==P_PINE){ in.sy=0.9f+0.25f*(p.variant/3.0f); }
            float g=0.88f+0.08f*p.variant; in.r=(uint8_t)(255*std::min(1.0f,g)); in.g=(uint8_t)(255*std::min(1.0f,g*1.02f)); in.b=(uint8_t)(255*std::min(1.0f,g*0.95f)); in.a=255;
            int lod=(d<treeLod)?0:1;
            inst[p.type][lod].push_back(in);
        }
    }
    r->beginInstanced(1.0f);
    for(int t=0;t<P_COUNT;t++) for(int l=0;l<2;l++) if(!inst[t][l].empty()) r->drawInstanced(models->prop[t][l],inst[t][l],0,(int)inst[t][l].size());

    // Gras (wirft keine Schatten)
    if(!sh){
        if(set.grass!=gDensity || dist2D(cam.x,cam.z,gcx,gcz)>3.0f) rebuildGrass(cam);
        if(!grassInst.empty()){ glDisable(GL_CULL_FACE); r->drawInstanced(models->grass,grassInst,0,(int)grassInst.size()); glEnable(GL_CULL_FACE); }
    }
}

void Scene::drawWater(const vec3&cam){
    r->beginWater();
    for(int k:visible){ Chunk&c=world->chunks[k]; if(c.hasWater) r->drawWater(c.water); }
    if(cam.y<400) r->drawWater(world->ocean);
    r->endWater();
}
