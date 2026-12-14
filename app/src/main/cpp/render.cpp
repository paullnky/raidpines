// Raidpines - Renderer-Implementierung
#include "render.h"
#include "platform.h"
#include <cstdio>

// ------------------------------------------------------------------ Shader
static const char* kCommonFS = R"(
uniform vec3 uSunDir, uSunCol, uSkyAmb, uGroundAmb, uFogCol, uCamPos;
uniform float uFogDens; uniform int uDetail; uniform vec2 uFade; uniform vec4 uTint;
uniform vec4 uPL[4]; uniform vec3 uPLCol[4]; uniform int uPLCount;
float h3(vec3 p){p=fract(p*0.1031);p+=dot(p,p.zyx+31.32);return fract((p.x+p.y)*p.z);}
float n3(vec3 x){vec3 i=floor(x),f=fract(x);f=f*f*(3.0-2.0*f);
 return mix(mix(mix(h3(i),h3(i+vec3(1,0,0)),f.x),mix(h3(i+vec3(0,1,0)),h3(i+vec3(1,1,0)),f.x),f.y),
            mix(mix(h3(i+vec3(0,0,1)),h3(i+vec3(1,0,1)),f.x),mix(h3(i+vec3(0,1,1)),h3(i+vec3(1,1,1)),f.x),f.y),f.z);}
vec3 shade(vec3 base,vec3 n,vec3 wp,float detail){
  vec3 c=base;
  if(uDetail>0){
    float d1=n3(wp*2.3);
    float d2=uDetail>1? n3(wp*8.7) : 0.5;
    float d3=n3(wp*0.31);
    c*=1.0+detail*((d1-0.5)*0.42+(d2-0.5)*0.34+(d3-0.5)*0.34);
  }
  float sun=max(dot(n,uSunDir),0.0);
  float hemi=n.y*0.5+0.5;
  vec3 light=mix(uGroundAmb,uSkyAmb,hemi)+uSunCol*sun;
  for(int i=0;i<4;i++){ if(i>=uPLCount) break;
    vec3 d=uPL[i].xyz-wp; float l=length(d); float att=clamp(1.0-l/uPL[i].w,0.0,1.0);
    light+=uPLCol[i]*att*att*(0.35+0.65*max(dot(n,d/max(l,0.001)),0.0)); }
  vec3 col=c*light;
  float dist=length(wp-uCamPos)*uFogDens;
  float fog=1.0-exp(-dist*dist);
  return mix(col,uFogCol,clamp(fog,0.0,1.0));
}
void ditherFade(){
  if(uFade.x<0.999){
    float d=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(0.06711056,0.00583715))));
    if(uFade.y<0.5){ if(d>uFade.x) discard; } else { if(d<=uFade.x) discard; }
  }
}
)";

const char* kLitVS = R"(#version 300 es
layout(location=0) in vec3 aPos; layout(location=1) in vec4 aN; layout(location=2) in vec4 aCol;
uniform mat4 uVP; uniform mat4 uModel;
out vec3 vPos; out vec3 vN; out vec4 vCol;
void main(){ vec4 wp=uModel*vec4(aPos,1.0); vPos=wp.xyz; vN=mat3(uModel)*aN.xyz; vCol=aCol; gl_Position=uVP*wp; }
)";

const char* kInstVS = R"(#version 300 es
layout(location=0) in vec3 aPos; layout(location=1) in vec4 aN; layout(location=2) in vec4 aCol;
layout(location=3) in vec4 iPR; layout(location=4) in float iS; layout(location=5) in vec4 iTint; layout(location=6) in vec2 iSXY;
uniform mat4 uVP; uniform float uTime, uWind;
out vec3 vPos; out vec3 vN; out vec4 vCol;
void main(){
  vec3 p=aPos*vec3(iSXY.x,iSXY.y,iSXY.x)*iS; float c=cos(iPR.w), s=sin(iPR.w);
  p=vec3(c*p.x+s*p.z, p.y, -s*p.x+c*p.z);
  vec3 n=vec3(c*aN.x+s*aN.z, aN.y, -s*aN.x+c*aN.z);
  if(aN.w>0.5){ float ph=iPR.x*0.13+iPR.z*0.17; float sw=(sin(uTime*1.7+ph)+0.4*sin(uTime*3.1+ph*2.0))*uWind*max(p.y,0.0)*0.025; p.x+=sw; p.z+=sw*0.6; }
  vec3 wp=p+iPR.xyz; vPos=wp; vN=n; vCol=vec4(aCol.rgb*iTint.rgb,aCol.a);
  gl_Position=uVP*vec4(wp,1.0);
}
)";

static std::string litFS(){ return std::string("#version 300 es\nprecision highp float;\n")+kCommonFS+R"(
in vec3 vPos; in vec3 vN; in vec4 vCol; out vec4 o;
void main(){ ditherFade(); vec3 n=normalize(vN); if(!gl_FrontFacing) n=-n;
  o=vec4(shade(vCol.rgb*uTint.rgb,n,vPos,vCol.a),uTint.a); }
)"; }

static const char* kWaterVS = R"(#version 300 es
layout(location=0) in vec3 aPos; uniform mat4 uVP; out vec3 vPos;
void main(){ vPos=aPos; gl_Position=uVP*vec4(aPos,1.0); }
)";
static std::string waterFS(){ return std::string("#version 300 es\nprecision highp float;\n")+kCommonFS+R"(
in vec3 vPos; out vec4 o; uniform float uTime; uniform int uWQ; uniform vec3 uSkyTop, uSkyHor;
void main(){
  vec3 n=vec3(0,1,0);
  if(uWQ>0){ vec2 p=vPos.xz;
    float a=cos(p.x*0.35+uTime*1.3)*0.06+cos(p.x*0.9+p.y*0.6+uTime*2.1)*0.035+cos(p.y*1.7-uTime*1.7)*0.02;
    float b=cos(p.y*0.31+uTime*1.1)*0.06+cos(p.y*1.1-p.x*0.4+uTime*1.9)*0.035+cos(p.x*1.9+uTime*2.3)*0.02;
    n=normalize(vec3(a,1.0,b)); }
  vec3 v=normalize(uCamPos-vPos);
  float fres=pow(1.0-max(dot(v,n),0.0),3.0);
  vec3 r=reflect(-v,n);
  vec3 sky=mix(uSkyHor,uSkyTop,clamp(r.y*1.5,0.0,1.0));
  vec3 deep=vec3(0.07,0.17,0.19)*(uSkyAmb+uSunCol*0.5);
  vec3 col=mix(deep,sky,0.25+0.6*fres);
  float spec=pow(max(dot(r,uSunDir),0.0),120.0)*1.6;
  col+=uSunCol*spec;
  float dist=length(vPos-uCamPos)*uFogDens; float fog=1.0-exp(-dist*dist);
  col=mix(col,uFogCol,clamp(fog,0.0,1.0));
  o=vec4(col,0.78+0.2*fres);
}
)"; }

static const char* kSkyVS = R"(#version 300 es
out vec2 vNdc;
void main(){ vec2 p=vec2((gl_VertexID<<1)&2, gl_VertexID&2)*2.0-1.0; vNdc=p; gl_Position=vec4(p,0.9999,1.0); }
)";
static const char* kSkyFS = R"(#version 300 es
precision highp float;
in vec2 vNdc; out vec4 o;
uniform vec3 uRight, uUp, uFwd, uSunDir, uSunCol, uSkyTop, uSkyHor, uFogCol; uniform vec2 uTanAsp; uniform float uTime, uNight; uniform int uClouds;
float h2(vec2 p){vec3 q=fract(vec3(p.xyx)*0.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
float n2(vec2 x){vec2 i=floor(x),f=fract(x);f=f*f*(3.0-2.0*f);return mix(mix(h2(i),h2(i+vec2(1,0)),f.x),mix(h2(i+vec2(0,1)),h2(i+vec2(1,1)),f.x),f.y);}
void main(){
  vec3 d=normalize(uFwd+vNdc.x*uTanAsp.x*uTanAsp.y*uRight+vNdc.y*uTanAsp.x*uUp);
  float t=clamp(d.y,0.0,1.0);
  vec3 col=mix(uSkyHor,uSkyTop,pow(t,0.55));
  col=mix(uFogCol,col,smoothstep(-0.05,0.18,d.y));
  float sd=max(dot(d,uSunDir),0.0);
  col+=uSunCol*(pow(sd,900.0)*3.0+pow(sd,12.0)*0.18);
  if(uNight>0.0 && d.y>0.0){ vec2 sp=floor(d.xz/(d.y+0.3)*300.0); float s=step(0.9975,h2(sp)); col+=vec3(s*uNight*0.9); }
  if(uClouds>0 && d.y>0.0){
    vec2 uv=d.xz/(d.y+0.12)*1.4+vec2(uTime*0.006,uTime*0.002);
    float c=n2(uv*1.3)*0.55+n2(uv*2.9)*0.28+(uClouds>1? n2(uv*6.1)*0.17:0.08);
    c=smoothstep(0.48,0.82,c)*smoothstep(0.0,0.25,d.y);
    vec3 cc=mix(vec3(0.95,0.96,0.97),vec3(0.6,0.63,0.68),c*0.6)*(1.0-uNight*0.85);
    col=mix(col,cc,c*0.85);
  }
  o=vec4(col,1.0);
}
)";

static const char* kUiVS = R"(#version 300 es
layout(location=0) in vec2 aPos; layout(location=1) in vec2 aUV; layout(location=2) in vec4 aCol; layout(location=3) in float aKind;
uniform mat4 uProj; out vec2 vUV; out vec4 vCol; flat out int vKind;
void main(){ vUV=aUV; vCol=aCol; vKind=int(aKind+0.5); gl_Position=uProj*vec4(aPos,0.0,1.0); }
)";
static const char* kUiFS = R"(#version 300 es
precision mediump float;
in vec2 vUV; in vec4 vCol; flat in int vKind; out vec4 o;
uniform sampler2D uFont; uniform sampler2D uIcons;
void main(){
  if(vKind==0){ float a=texture(uFont,vUV).r; o=vec4(vCol.rgb,vCol.a*a); }
  else if(vKind==1){ o=texture(uIcons,vUV)*vCol; }
  else if(vKind==2){ float l=length(vUV); float a=1.0-smoothstep(0.92,1.0,l); o=vec4(vCol.rgb,vCol.a*a); }
  else { float l=length(vUV); float a=(1.0-smoothstep(0.92,1.0,l))*smoothstep(0.78,0.84,l); o=vec4(vCol.rgb,vCol.a*a); }
}
)";

static const char* kPartVS = R"(#version 300 es
layout(location=0) in vec3 aPos; layout(location=1) in vec2 aUV; layout(location=2) in vec4 aCol;
uniform mat4 uVP; out vec2 vUV; out vec4 vCol; out vec3 vPos;
void main(){ vUV=aUV; vCol=aCol; vPos=aPos; gl_Position=uVP*vec4(aPos,1.0); }
)";
static const char* kPartFS = R"(#version 300 es
precision mediump float;
in vec2 vUV; in vec4 vCol; in vec3 vPos; out vec4 o; uniform vec3 uFogCol, uCamPos; uniform float uFogDens;
void main(){ float l=dot(vUV,vUV); if(l>1.0) discard; float a=(1.0-l)*vCol.a;
  float dist=length(vPos-uCamPos)*uFogDens; float fog=clamp(1.0-exp(-dist*dist),0.0,1.0);
  o=vec4(mix(vCol.rgb,uFogCol,fog),a); }
)";

bool Shader::build(const char*vs,const char*fs,const char*name){
    auto comp=[&](GLenum t,const char*src)->GLuint{
        GLuint s=glCreateShader(t); glShaderSource(s,1,&src,nullptr); glCompileShader(s);
        GLint ok=0; glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
        if(!ok){ char log[2048]; glGetShaderInfoLog(s,2048,nullptr,log); logMsg("Shader %s (%s) Fehler: %s",name,t==GL_VERTEX_SHADER?"VS":"FS",log); }
        return s;
    };
    GLuint v=comp(GL_VERTEX_SHADER,vs), f=comp(GL_FRAGMENT_SHADER,fs);
    prog=glCreateProgram(); glAttachShader(prog,v); glAttachShader(prog,f); glLinkProgram(prog);
    GLint ok=0; glGetProgramiv(prog,GL_LINK_STATUS,&ok);
    if(!ok){ char log[2048]; glGetProgramInfoLog(prog,2048,nullptr,log); logMsg("Programm %s Linkfehler: %s",name,log); return false; }
    glDeleteShader(v); glDeleteShader(f);
    return true;
}

// ------------------------------------------------------------------ MeshBuilder
void MeshBuilder::box(const vec3&c,const vec3&h,const mat4*xf,bool bottom){
    vec3 p[8]={ {c.x-h.x,c.y-h.y,c.z-h.z},{c.x+h.x,c.y-h.y,c.z-h.z},{c.x+h.x,c.y+h.y,c.z-h.z},{c.x-h.x,c.y+h.y,c.z-h.z},
                {c.x-h.x,c.y-h.y,c.z+h.z},{c.x+h.x,c.y-h.y,c.z+h.z},{c.x+h.x,c.y+h.y,c.z+h.z},{c.x-h.x,c.y+h.y,c.z+h.z} };
    if(xf) for(auto&q:p) q=xf->transformPoint(q);
    quad(p[4],p[5],p[6],p[7]); // +z
    quad(p[1],p[0],p[3],p[2]); // -z
    quad(p[5],p[1],p[2],p[6]); // +x
    quad(p[0],p[4],p[7],p[3]); // -x
    quad(p[7],p[6],p[2],p[3]); // +y
    if(bottom) quad(p[0],p[1],p[5],p[4]); // -y
}
void MeshBuilder::cylinder(const vec3&base,float r0,float r1,float h,int seg,const mat4*xf,bool caps){
    std::vector<vec3> lo(seg), hi(seg), nn(seg);
    float slope=(r0-r1)/std::max(h,0.001f);
    for(int i=0;i<seg;i++){ float a=2*PI*i/seg; float c=std::cos(a), s=std::sin(a);
        lo[i]=base+vec3(c*r0,0,s*r0); hi[i]=base+vec3(c*r1,h,s*r1); nn[i]=normalize(vec3(c,slope,s)); }
    vec3 top=base+vec3(0,h,0), bot=base;
    if(xf){ for(int i=0;i<seg;i++){lo[i]=xf->transformPoint(lo[i]);hi[i]=xf->transformPoint(hi[i]);nn[i]=normalize(xf->transformDir(nn[i]));}
            top=xf->transformPoint(top); bot=xf->transformPoint(bot); }
    vec3 axis=normalize(top-bot);
    for(int i=0;i<seg;i++){ int j=(i+1)%seg;
        uint32_t a=vert(lo[i],nn[i]),b=vert(lo[j],nn[j]),c=vert(hi[j],nn[j]),d=vert(hi[i],nn[i]);
        tri(a,c,b); if(r1>0.0001f) tri(a,d,c);
    }
    if(caps){
        if(r1>0.0001f){ uint32_t ct=vert(top,axis); std::vector<uint32_t> ids; for(int i=0;i<seg;i++) ids.push_back(vert(hi[i],axis));
            for(int i=0;i<seg;i++) tri(ct,ids[(i+1)%seg],ids[i]); }
        uint32_t cb=vert(bot,-axis); std::vector<uint32_t> ids; for(int i=0;i<seg;i++) ids.push_back(vert(lo[i],-axis));
        for(int i=0;i<seg;i++) tri(cb,ids[i],ids[(i+1)%seg]);
    }
}
void MeshBuilder::rock(const vec3&c,const vec3&s,uint32_t seed,int detail){
    // verformte Kugel (Ikosaeder-artig) mit flachen Facetten
    int rings=detail>0?5:3, segs=detail>0?7:5;
    std::vector<vec3> pts;
    for(int r=0;r<=rings;r++){ float v=(float)r/rings; float phi=v*PI;
        for(int i=0;i<segs;i++){ float th=2*PI*i/segs + (r%2)*PI/segs;
            vec3 d(std::sin(phi)*std::cos(th), std::cos(phi), std::sin(phi)*std::sin(th));
            float n=0.78f+0.38f*hashf(r*17+i,(int)seed,seed);
            if(r==0||r==rings) n=0.9f;
            vec3 p=d*n; p.y=std::max(p.y,-0.35f);
            pts.push_back(c+p*s);
        } }
    for(int r=0;r<rings;r++) for(int i=0;i<segs;i++){
        int j=(i+1)%segs;
        vec3 a=pts[r*segs+i], b=pts[r*segs+j], cc=pts[(r+1)*segs+j], d=pts[(r+1)*segs+i];
        triFlat(a,b,cc); triFlat(a,cc,d);
    }
}
void MeshBuilder::append(const MeshBuilder&o,const mat4&xf){
    uint32_t base=(uint32_t)v.size();
    for(auto t:o.v){ vec3 p=xf.transformPoint(vec3(t.px,t.py,t.pz)); vec3 n=normalize(xf.transformDir(vec3(t.nx,t.ny,t.nz)));
        t.px=p.x;t.py=p.y;t.pz=p.z; t.nx=(int8_t)(n.x*127);t.ny=(int8_t)(n.y*127);t.nz=(int8_t)(n.z*127); v.push_back(t); }
    for(auto i:o.idx) idx.push_back(base+i);
}

// ------------------------------------------------------------------ Mesh
void Mesh::upload(const MeshBuilder&b){
    destroy();
    if(b.idx.empty()) return;
    bmin=vec3(1e9f); bmax=vec3(-1e9f);
    for(auto&t:b.v){ bmin.x=std::min(bmin.x,t.px);bmin.y=std::min(bmin.y,t.py);bmin.z=std::min(bmin.z,t.pz);
                     bmax.x=std::max(bmax.x,t.px);bmax.y=std::max(bmax.y,t.py);bmax.z=std::max(bmax.z,t.pz); }
    glGenVertexArrays(1,&vao); glBindVertexArray(vao);
    glGenBuffers(1,&vbo); glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,b.v.size()*sizeof(Vtx),b.v.data(),GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vtx),(void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1,4,GL_BYTE,GL_TRUE,sizeof(Vtx),(void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,GL_TRUE,sizeof(Vtx),(void*)16);
    glGenBuffers(1,&ibo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo);
    if(b.v.size()<65536){
        std::vector<uint16_t> s(b.idx.begin(),b.idx.end());
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,s.size()*2,s.data(),GL_STATIC_DRAW); indexType=GL_UNSIGNED_SHORT;
    } else { glBufferData(GL_ELEMENT_ARRAY_BUFFER,b.idx.size()*4,b.idx.data(),GL_STATIC_DRAW); indexType=GL_UNSIGNED_INT; }
    indexCount=(int)b.idx.size(); triCount=indexCount/3;
    glBindVertexArray(0);
}
void Mesh::destroy(){
    if(vao)glDeleteVertexArrays(1,&vao); if(vaoInst)glDeleteVertexArrays(1,&vaoInst);
    if(vbo)glDeleteBuffers(1,&vbo); if(ibo)glDeleteBuffers(1,&ibo); if(instVbo)glDeleteBuffers(1,&instVbo);
    vao=vbo=ibo=vaoInst=instVbo=0; indexCount=0; instCap=0;
}

// ------------------------------------------------------------------ Renderer
bool Renderer::init(){
    bool ok=true;
    ok&=lit.build(kLitVS,litFS().c_str(),"lit");
    ok&=inst.build(kInstVS,litFS().c_str(),"inst");
    ok&=water.build(kWaterVS,waterFS().c_str(),"water");
    ok&=sky.build(kSkyVS,kSkyFS,"sky");
    ok&=ui.build(kUiVS,kUiFS,"ui");
    ok&=part.build(kPartVS,kPartFS,"particle");
    glGenVertexArrays(1,&skyVao);
    glGenVertexArrays(1,&partVao); glGenBuffers(1,&partVbo);
    glBindVertexArray(partVao); glBindBuffer(GL_ARRAY_BUFFER,partVbo);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,24,(void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,24,(void*)12);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,GL_TRUE,24,(void*)20);
    glBindVertexArray(0);
    return ok;
}

void Renderer::beginScene(const mat4&v,const mat4&p,const vec3&cam){
    view=v; proj=p; vp=p*v; camPos=cam; viewCone.fromMatrix(vp);
}

static std::vector<vec4> g_pl; static std::vector<vec3> g_plc;
void setPointLights(const std::vector<vec4>&p,const std::vector<vec3>&c){ g_pl=p; g_plc=c; }

void Renderer::setLitUniforms(const Shader&s){
    glUseProgram(s.prog);
    glUniformMatrix4fv(s.u("uVP"),1,GL_FALSE,vp.m);
    glUniform3f(s.u("uSunDir"),env.sunDir.x,env.sunDir.y,env.sunDir.z);
    glUniform3f(s.u("uSunCol"),env.sunCol.x,env.sunCol.y,env.sunCol.z);
    glUniform3f(s.u("uSkyAmb"),env.skyAmb.x,env.skyAmb.y,env.skyAmb.z);
    glUniform3f(s.u("uGroundAmb"),env.groundAmb.x,env.groundAmb.y,env.groundAmb.z);
    glUniform3f(s.u("uFogCol"),env.fogCol.x,env.fogCol.y,env.fogCol.z);
    glUniform3f(s.u("uCamPos"),camPos.x,camPos.y,camPos.z);
    glUniform1f(s.u("uFogDens"),env.fogDensity);
    glUniform1i(s.u("uDetail"),detailLevel);
    glUniform2f(s.u("uFade"),1.0f,0.0f);
    glUniform4f(s.u("uTint"),1,1,1,1);
    int n=(int)std::min<size_t>(4,g_pl.size());
    glUniform1i(s.u("uPLCount"),n);
    if(n>0){ glUniform4fv(s.u("uPL"),n,&g_pl[0].x);
        float tmp[12]; for(int i=0;i<n;i++){tmp[i*3]=g_plc[i].x;tmp[i*3+1]=g_plc[i].y;tmp[i*3+2]=g_plc[i].z;}
        glUniform3fv(s.u("uPLCol"),n,tmp); }
}

void Renderer::beginMeshes(){ setLitUniforms(lit); }

void Renderer::drawMesh(const Mesh&m,const mat4&model,const vec4&tint,float fadeT,float fadeInv){
    if(!m.valid()) return;
    glUniformMatrix4fv(lit.u("uModel"),1,GL_FALSE,model.m);
    glUniform4f(lit.u("uTint"),tint.x,tint.y,tint.z,tint.w);
    glUniform2f(lit.u("uFade"),fadeT,fadeInv);
    glBindVertexArray(m.vao);
    glDrawElements(GL_TRIANGLES,m.indexCount,m.indexType,nullptr);
    stats.drawCalls++; stats.tris+=m.triCount;
}

void Renderer::beginInstanced(float windStrength){
    setLitUniforms(inst); wind=windStrength;
    glUniform1f(inst.u("uTime"),env.time); glUniform1f(inst.u("uWind"),wind);
}

void Renderer::drawInstanced(Mesh&m,const std::vector<InstData>&data,int start,int count,bool){
    if(!m.valid()||count<=0) return;
    if(!m.vaoInst){
        glGenVertexArrays(1,&m.vaoInst); glBindVertexArray(m.vaoInst);
        glBindBuffer(GL_ARRAY_BUFFER,m.vbo);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vtx),(void*)0);
        glEnableVertexAttribArray(1); glVertexAttribPointer(1,4,GL_BYTE,GL_TRUE,sizeof(Vtx),(void*)12);
        glEnableVertexAttribArray(2); glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,GL_TRUE,sizeof(Vtx),(void*)16);
        glGenBuffers(1,&m.instVbo); glBindBuffer(GL_ARRAY_BUFFER,m.instVbo);
        glEnableVertexAttribArray(3); glVertexAttribPointer(3,4,GL_FLOAT,GL_FALSE,sizeof(InstData),(void*)0); glVertexAttribDivisor(3,1);
        glEnableVertexAttribArray(4); glVertexAttribPointer(4,1,GL_FLOAT,GL_FALSE,sizeof(InstData),(void*)16); glVertexAttribDivisor(4,1);
        glEnableVertexAttribArray(5); glVertexAttribPointer(5,4,GL_UNSIGNED_BYTE,GL_TRUE,sizeof(InstData),(void*)20); glVertexAttribDivisor(5,1);
        glEnableVertexAttribArray(6); glVertexAttribPointer(6,2,GL_FLOAT,GL_FALSE,sizeof(InstData),(void*)24); glVertexAttribDivisor(6,1);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,m.ibo);
    }
    glBindVertexArray(m.vaoInst);
    glBindBuffer(GL_ARRAY_BUFFER,m.instVbo);
    size_t bytes=(size_t)count*sizeof(InstData);
    if(bytes>m.instCap){ m.instCap=bytes*3/2; glBufferData(GL_ARRAY_BUFFER,m.instCap,nullptr,GL_STREAM_DRAW); }
    else glBufferData(GL_ARRAY_BUFFER,m.instCap,nullptr,GL_STREAM_DRAW); // Puffer verwaisen lassen
    glBufferSubData(GL_ARRAY_BUFFER,0,bytes,&data[start]);
    glDrawElementsInstanced(GL_TRIANGLES,m.indexCount,m.indexType,nullptr,count);
    stats.drawCalls++; stats.tris+=m.triCount*count; stats.instances+=count;
}

void Renderer::drawSky(){
    glUseProgram(sky.prog);
    glDisable(GL_DEPTH_TEST); glDepthMask(GL_FALSE); glDisable(GL_CULL_FACE);
    // Kamerabasis aus View-Matrix
    vec3 right(view.m[0],view.m[4],view.m[8]), up(view.m[1],view.m[5],view.m[9]), fwd(-view.m[2],-view.m[6],-view.m[10]);
    float tanHalf=1.0f/proj.m[5], asp=proj.m[5]/proj.m[0];
    glUniform3f(sky.u("uRight"),right.x,right.y,right.z); glUniform3f(sky.u("uUp"),up.x,up.y,up.z); glUniform3f(sky.u("uFwd"),fwd.x,fwd.y,fwd.z);
    glUniform2f(sky.u("uTanAsp"),tanHalf,asp);
    glUniform3f(sky.u("uSunDir"),env.sunDir.x,env.sunDir.y,env.sunDir.z);
    glUniform3f(sky.u("uSunCol"),env.sunCol.x,env.sunCol.y,env.sunCol.z);
    glUniform3f(sky.u("uSkyTop"),env.skyTop.x,env.skyTop.y,env.skyTop.z);
    glUniform3f(sky.u("uSkyHor"),env.skyHorizon.x,env.skyHorizon.y,env.skyHorizon.z);
    glUniform3f(sky.u("uFogCol"),env.fogCol.x,env.fogCol.y,env.fogCol.z);
    glUniform1f(sky.u("uTime"),env.time); glUniform1f(sky.u("uNight"),env.night);
    glUniform1i(sky.u("uClouds"),cloudQuality);
    glBindVertexArray(skyVao); glDrawArrays(GL_TRIANGLES,0,3); stats.drawCalls++;
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glEnable(GL_CULL_FACE);
}

void Renderer::beginWater(){
    setLitUniforms(water);
    glUniform1f(water.u("uTime"),env.time); glUniform1i(water.u("uWQ"),waterQuality);
    glUniform3f(water.u("uSkyTop"),env.skyTop.x,env.skyTop.y,env.skyTop.z);
    glUniform3f(water.u("uSkyHor"),env.skyHorizon.x,env.skyHorizon.y,env.skyHorizon.z);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); glDisable(GL_CULL_FACE);
}
void Renderer::drawWater(const Mesh&m){
    if(!m.valid()) return; glBindVertexArray(m.vao); glDrawElements(GL_TRIANGLES,m.indexCount,m.indexType,nullptr);
    stats.drawCalls++; stats.tris+=m.triCount;
}
void Renderer::endWater(){ glDisable(GL_BLEND); glDepthMask(GL_TRUE); glEnable(GL_CULL_FACE); }

void Renderer::drawParticles(const std::vector<Particle>&ps){
    if(ps.empty()) return;
    struct PV{float x,y,z,u,v; uint8_t r,g,b,a;};
    static std::vector<PV> buf; buf.clear();
    vec3 right(view.m[0],view.m[4],view.m[8]), up(view.m[1],view.m[5],view.m[9]);
    for(auto&p:ps){
        float t=1-p.life/p.maxLife; float s=p.size*(1+p.grow*t);
        float a=p.alpha*std::min(1.0f,p.life/p.maxLife*3.0f);
        uint8_t r=(uint8_t)(clampf(p.col.x,0,1)*255),g=(uint8_t)(clampf(p.col.y,0,1)*255),b=(uint8_t)(clampf(p.col.z,0,1)*255),aa=(uint8_t)(clampf(a,0,1)*255);
        vec3 c[4]={p.p-right*s-up*s,p.p+right*s-up*s,p.p+right*s+up*s,p.p-right*s+up*s}; float uv[4][2]={{-1,-1},{1,-1},{1,1},{-1,1}};
        int o[6]={0,1,2,0,2,3};
        for(int k=0;k<6;k++){ PV q; q.x=c[o[k]].x;q.y=c[o[k]].y;q.z=c[o[k]].z;q.u=uv[o[k]][0];q.v=uv[o[k]][1];q.r=r;q.g=g;q.b=b;q.a=aa; buf.push_back(q);}
    }
    glUseProgram(part.prog);
    glUniformMatrix4fv(part.u("uVP"),1,GL_FALSE,vp.m);
    glUniform3f(part.u("uFogCol"),env.fogCol.x,env.fogCol.y,env.fogCol.z);
    glUniform3f(part.u("uCamPos"),camPos.x,camPos.y,camPos.z); glUniform1f(part.u("uFogDens"),env.fogDensity);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); glDisable(GL_CULL_FACE);
    glBindVertexArray(partVao); glBindBuffer(GL_ARRAY_BUFFER,partVbo);
    size_t bytes=buf.size()*sizeof(PV);
    if(bytes>partCap){partCap=bytes*2;} glBufferData(GL_ARRAY_BUFFER,partCap,nullptr,GL_STREAM_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER,0,bytes,buf.data());
    glDrawArrays(GL_TRIANGLES,0,(GLsizei)buf.size()); stats.drawCalls++;
    glDisable(GL_BLEND); glDepthMask(GL_TRUE); glEnable(GL_CULL_FACE);
}

void Renderer::ensureTarget(int w,int h){
    if(w==fbW&&h==fbH&&fbo) return;
    if(fbo){ glDeleteFramebuffers(1,&fbo); glDeleteRenderbuffers(1,&colorRb); glDeleteRenderbuffers(1,&depthRb); }
    fbW=w; fbH=h;
    glGenFramebuffers(1,&fbo); glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glGenRenderbuffers(1,&colorRb); glBindRenderbuffer(GL_RENDERBUFFER,colorRb); glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,w,h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,colorRb);
    glGenRenderbuffers(1,&depthRb); glBindRenderbuffer(GL_RENDERBUFFER,depthRb); glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,w,h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depthRb);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) logMsg("Offscreen-Framebuffer unvollständig");
}
void Renderer::blitToScreen(GLuint screenFbo,int sw,int sh){
    glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo); glBindFramebuffer(GL_DRAW_FRAMEBUFFER,screenFbo);
    glBlitFramebuffer(0,0,fbW,fbH,0,0,sw,sh,GL_COLOR_BUFFER_BIT,GL_LINEAR);
    GLenum att=GL_DEPTH_ATTACHMENT; glBindFramebuffer(GL_FRAMEBUFFER,fbo); glInvalidateFramebuffer(GL_FRAMEBUFFER,1,&att);
    glBindFramebuffer(GL_FRAMEBUFFER,screenFbo);
}
