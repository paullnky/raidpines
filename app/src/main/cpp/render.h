// Raidpines - Renderer
#pragma once
#include "gl_inc.h"
#include "mathx.h"
#include <vector>
#include <string>

#pragma pack(push,1)
struct Vtx {
    float px,py,pz;
    int8_t nx,ny,nz,nw;      // nw: 127 = Laub (Wind-Bewegung)
    uint8_t r,g,b,a;         // a: Stärke der Detailstruktur
};
struct InstData {            // pro Instanz
    float x,y,z,rot;         // Position + Drehung um Y
    float scale; uint8_t r,g,b,a; float sx,sy;   // Skalierung, Tönung, Zusatz-Skalierung XZ/Y
};
#pragma pack(pop)

struct MeshBuilder {
    std::vector<Vtx> v;
    std::vector<uint32_t> idx;
    uint8_t cr=255,cg=255,cb=255,ca=255; int8_t flag=0;
    // Alpha: 0..170 = Stärke der Feinstruktur; 190+12*m = Material m (0 Beton, 1 Wellblech, 2 Holzbretter, 3 Steinblöcke)
    void color(float r,float g,float b,float detail=1.0f){cr=(uint8_t)(clampf(r,0,1)*255);cg=(uint8_t)(clampf(g,0,1)*255);cb=(uint8_t)(clampf(b,0,1)*255);ca=(uint8_t)(clampf(detail,0,1)*170);}
    void mat(int m){ ca=(uint8_t)(190+12*m); }
    void color(const vec3&c,float detail=1.0f){color(c.x,c.y,c.z,detail);}
    uint32_t vert(const vec3&p,const vec3&n){
        Vtx t; t.px=p.x;t.py=p.y;t.pz=p.z; vec3 nn=normalize(n);
        t.nx=(int8_t)(nn.x*127);t.ny=(int8_t)(nn.y*127);t.nz=(int8_t)(nn.z*127);t.nw=flag;
        t.r=cr;t.g=cg;t.b=cb;t.a=ca; v.push_back(t); return (uint32_t)v.size()-1;
    }
    void tri(uint32_t a,uint32_t b,uint32_t c){idx.push_back(a);idx.push_back(b);idx.push_back(c);}
    void quad(const vec3&a,const vec3&b,const vec3&c,const vec3&d){ // gegen den Uhrzeigersinn
        vec3 n=normalize(cross(b-a,c-a)); uint32_t i0=vert(a,n),i1=vert(b,n),i2=vert(c,n),i3=vert(d,n);
        tri(i0,i1,i2); tri(i0,i2,i3);
    }
    void triFlat(const vec3&a,const vec3&b,const vec3&c){vec3 n=normalize(cross(b-a,c-a)); tri(vert(a,n),vert(b,n),vert(c,n));}
    // Quader (Mittelpunkt, halbe Ausdehnung), optional per Matrix transformiert
    void box(const vec3&c,const vec3&h,const mat4*xf=nullptr,bool bottom=true);
    void boxMinMax(const vec3&mn,const vec3&mx,bool bottom=true){box((mn+mx)*0.5f,(mx-mn)*0.5f,nullptr,bottom);}
    void cylinder(const vec3&base,float r0,float r1,float h,int seg,const mat4*xf=nullptr,bool caps=true);
    void cone(const vec3&base,float r,float h,int seg,const mat4*xf=nullptr){cylinder(base,r,0.0f,h,seg,xf,true);}
    void rock(const vec3&c,const vec3&size,uint32_t seed,int detail=1);  // unregelmäßiger Felsbrocken
    void append(const MeshBuilder&o,const mat4&xf);
    void clear(){v.clear();idx.clear();}
};

struct Mesh {
    GLuint vao=0, vbo=0, ibo=0, vaoInst=0, instVbo=0;
    int indexCount=0; GLenum indexType=GL_UNSIGNED_INT; size_t instCap=0;
    vec3 bmin, bmax; int triCount=0;
    void upload(const MeshBuilder&b);
    void destroy();
    bool valid()const{return vao!=0 && indexCount>0;}
};

struct Shader {
    GLuint prog=0;
    bool build(const char*vs,const char*fs,const char*name);
    GLint u(const char*n)const{return glGetUniformLocation(prog,n);}
};

struct LightEnv {
    vec3 sunDir=normalize(vec3(0.45f,0.7f,0.3f)), sunCol=vec3(1.0f,0.92f,0.8f);
    vec3 skyAmb=vec3(0.36f,0.4f,0.47f), groundAmb=vec3(0.22f,0.2f,0.17f);
    vec3 fogCol=vec3(0.62f,0.68f,0.74f); float fogDensity=0.004f;
    vec3 skyTop=vec3(0.32f,0.48f,0.72f), skyHorizon=vec3(0.66f,0.72f,0.78f);
    float time=0; float night=0;
    float exposure=0.92f;
};

struct RenderStats { int drawCalls=0; int tris=0; int chunksDrawn=0; int instances=0; void reset(){drawCalls=tris=chunksDrawn=instances=0;} };

struct Particle { vec3 p, v; vec3 col; float life, maxLife, size, grow; float alpha; float gravity; };

class Renderer {
public:
    Shader lit, inst, water, sky, ui, part;
    LightEnv env; mat4 view, proj, vp; vec3 camPos; ViewCone viewCone;
    RenderStats stats; int detailLevel=2; // 0=aus 1=einfach 2=voll
    int waterQuality=1; int cloudQuality=1;
    // Detailtextur (Gras, Körnung, Fels) mit Mipmaps -> kein Flimmern/Verpixeln
    GLuint detailTex=0, matTex=0;
    // Schatten
    Shader shadow, shadowInst; GLuint shadowFbo=0, shadowTex=0; int shadowRes=0; bool shadowPass=false; int shadowQuality=1; float shadowRange=60;
    mat4 lightVP; bool shadowsReady=false;
    void ensureShadowMap(int res); void genDetailTexture();
    void beginShadowPass(const vec3&center);
    void endShadowPass();
    bool terrainMode=false; void setTerrain(bool t);
    GLuint waterDepthTex=0; float worldSize=1536; void uploadWaterDepth(const std::vector<uint8_t>&d,int n);

    bool init();
    void beginScene(const mat4&v,const mat4&p,const vec3&cam);
    void setLitUniforms(const Shader&s);
    void drawMesh(const Mesh&m,const mat4&model,const vec4&tint=vec4(1,1,1,1),float fadeT=1.0f,float fadeInv=0.0f);
    void beginMeshes(); // aktiviert Lit-Shader
    void drawInstanced(Mesh&m,const std::vector<InstData>&data,int start,int count,bool foliage=false);
    void beginInstanced(float windStrength);
    void drawSky();
    void drawWater(const Mesh&m);
    void beginWater();
    void endWater();
    void drawParticles(const std::vector<Particle>&ps);

    // Offscreen-Ziel für Renderskalierung
    GLuint fbo=0, colorRb=0, depthRb=0; int fbW=0, fbH=0;
    void ensureTarget(int w,int h);
    void blitToScreen(GLuint screenFbo,int sw,int sh);
private:
    GLuint skyVao=0, partVao=0, partVbo=0; size_t partCap=0;
    float wind=0;
};

// Shader-Quelltexte
extern const char* kLitVS; extern const char* kLitFS; extern const char* kInstVS;
