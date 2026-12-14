// Raidpines - Renderer-Implementierung
#include "render.h"
#include "platform.h"
#include <cstdio>

// ------------------------------------------------------------------ Shader
static const char* kCommonFS = R"(
uniform vec3 uSunDir, uSunCol, uSkyAmb, uGroundAmb, uFogCol, uCamPos;
uniform float uFogDens, uExposure; uniform int uDetail; uniform vec2 uFade; uniform vec4 uTint;
uniform vec4 uPL[4]; uniform vec3 uPLCol[4]; uniform int uPLCount;
uniform sampler2D uDetailTex, uMatTex; uniform highp sampler2DShadow uShadow; uniform mat4 uLightVP; uniform int uShadowOn; uniform float uShadowRange;
uniform int uTerrain;
vec3 tonemap(vec3 x){ x*=uExposure; vec3 a=x*(2.51*x+0.03), b=x*(2.43*x+0.59)+0.14; vec3 c=clamp(a/b,0.0,1.0); float l=dot(c,vec3(0.299,0.587,0.114)); return mix(vec3(l),c,1.12); }
vec3 fogColor(vec3 wp){ vec3 v=normalize(wp-uCamPos); float s=pow(max(dot(v,uSunDir),0.0),6.0); return mix(uFogCol,uFogCol*0.55+uSunCol*0.55,s*0.55); }
float shadowAt(vec3 wp,vec3 n){
  if(uShadowOn==0) return 1.0;
  float d=length(wp.xz-uCamPos.xz); if(d>uShadowRange) return 1.0;
  vec4 lp=uLightVP*vec4(wp+n*0.06,1.0); vec3 p=lp.xyz/lp.w*0.5+0.5;
  if(p.x<0.0||p.x>1.0||p.y<0.0||p.y>1.0||p.z>1.0) return 1.0;
  float ts=1.0/float(textureSize(uShadow,0).x); float b=0.0012;
  float sh=0.25*(texture(uShadow,vec3(p.xy+vec2(-ts,-ts)*0.75,p.z-b))+texture(uShadow,vec3(p.xy+vec2(ts,-ts)*0.75,p.z-b))+texture(uShadow,vec3(p.xy+vec2(-ts,ts)*0.75,p.z-b))+texture(uShadow,vec3(p.xy+vec2(ts,ts)*0.75,p.z-b)));
  return mix(sh,1.0,smoothstep(uShadowRange*0.8,uShadowRange,d));
}
vec3 shade(vec3 base,vec3 n,vec3 wp,float detail){
  vec3 c=base;
  if(uDetail>0){
    if(uTerrain==1){
      vec2 uv=wp.xz;
      vec4 t1=texture(uDetailTex,uv/2.3);
      vec4 t2=texture(uDetailTex,uv/11.0+0.37);
      float grassW=clamp((c.g-max(c.r,c.b))*9.0,0.0,1.0);
      float sat=max(c.r,max(c.g,c.b))-min(c.r,min(c.g,c.b));
      float rockW=clamp(1.0-sat*7.0,0.0,1.0)*(1.0-grassW);
      float rock=texture(uDetailTex,vec2(uv.x+wp.y*0.6,uv.y-wp.y*0.4)/4.0).b;
      float d=mix(mix(t1.g,rock,rockW),t1.r,grassW);
      if(uDetail>1) d=mix(d,mix(t2.g,t2.r,grassW),0.35);
      c*=0.62+0.76*d;
      c=mix(c,c*vec3(1.18,1.12,0.78),grassW*smoothstep(0.55,0.9,t1.r)*0.6);
      c*=0.86+0.28*t2.a;
    } else if(detail>1.05){
      // Bauwerks-Materialien (Beton, Wellblech, Bretter, Steinblöcke), Projektion nach Hauptachse
      int m=int((detail*170.0-190.0)/12.0+0.5);
      vec3 an=abs(n); vec2 uv= an.y>max(an.x,an.z)? wp.xz : (an.x>an.z? vec2(wp.z,wp.y) : vec2(wp.x,wp.y));
      vec4 tm= m==1? texture(uMatTex,uv/vec2(1.3,2.6)) : (m==2? texture(uMatTex,uv/vec2(2.4,2.0)) : texture(uMatTex,uv/2.3));
      float v= m==0? tm.r : (m==1? tm.g : (m==2? tm.b : tm.r*0.5+tm.b*0.5));
      if(m==3){ vec4 tb=texture(uMatTex,uv/vec2(1.6,0.8)+0.5); v=mix(tm.r,tb.b,0.55); }
      c*=0.55+0.9*v;
      if(uDetail>1){ float st=texture(uMatTex,uv/6.0+0.31).a; c=mix(c,c*vec3(0.72,0.58,0.42),smoothstep(0.55,0.85,st)*0.55); c*=0.9+0.2*texture(uDetailTex,uv/0.9).g; }
    } else {
      vec3 w=pow(abs(n),vec3(4.0)); w/=(w.x+w.y+w.z);
      float g=texture(uDetailTex,wp.zy/1.6).g*w.x+texture(uDetailTex,wp.xz/1.6).g*w.y+texture(uDetailTex,wp.xy/1.6).g*w.z;
      c*=1.0+(g-0.5)*0.75*detail;
      if(uDetail>1){ float a=texture(uDetailTex,wp.xz/9.0+wp.y*0.05).a; c*=1.0+(a-0.5)*0.25*detail; }
    }
  }
  float sun=max(dot(n,uSunDir),0.0)*shadowAt(wp,n);
  float hemi=n.y*0.5+0.5;
  vec3 light=mix(uGroundAmb,uSkyAmb,hemi)+uSunCol*sun;
  for(int i=0;i<4;i++){ if(i>=uPLCount) break;
    vec3 dd=uPL[i].xyz-wp; float l=length(dd); float att=clamp(1.0-l/uPL[i].w,0.0,1.0);
    light+=uPLCol[i]*att*att*(0.35+0.65*max(dot(n,dd/max(l,0.001)),0.0)); }
  vec3 col=c*light;
  float dist=length(wp-uCamPos)*uFogDens;
  float fog=1.0-exp(-dist*dist);
  return tonemap(mix(col,fogColor(wp),clamp(fog,0.0,1.0)));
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
  o=vec4(shade(vCol.rgb*uTint.rgb,n,vPos,vCol.a*255.0/170.0),uTint.a); }
)"; }

static const char* kWaterVS = R"(#version 300 es
layout(location=0) in vec3 aPos; uniform mat4 uVP; out vec3 vPos;
void main(){ vPos=aPos; gl_Position=uVP*vec4(aPos,1.0); }
)";
static std::string waterFS(){ return std::string("#version 300 es\nprecision highp float;\n")+kCommonFS+R"(
in vec3 vPos; out vec4 o; uniform float uTime, uWorldSize; uniform int uWQ; uniform vec3 uSkyTop, uSkyHor; uniform sampler2D uWaterDepth;
float hgt(vec2 p){ return texture(uDetailTex,p/7.0+vec2(uTime*0.012,uTime*0.007)).a*0.6+texture(uDetailTex,p/3.1-vec2(uTime*0.02,-uTime*0.015)).g*0.4; }
void main(){
  vec3 n=vec3(0,1,0);
  float dist=length(vPos-uCamPos);
  if(uWQ>0){ vec2 p=vPos.xz; float e=0.35; float h0=hgt(p); float hx=hgt(p+vec2(e,0)), hz=hgt(p+vec2(0,e));
    float k=1.3*clamp(1.0-dist/250.0,0.25,1.0); n=normalize(vec3((h0-hx)*k,e*0.6,(h0-hz)*k)); }
  vec3 v=normalize(uCamPos-vPos);
  float fres=0.04+0.96*pow(1.0-max(dot(v,n),0.0),5.0);
  vec3 r=reflect(-v,n); r.y=abs(r.y);
  vec3 sky=mix(uSkyHor,uSkyTop,pow(clamp(r.y,0.0,1.0),0.6));
  // Wassertiefe aus Höhenkarte: flach = klar/türkis, tief = dunkel
  float depth=8.0; if(vPos.x>0.0&&vPos.z>0.0&&vPos.x<uWorldSize&&vPos.z<uWorldSize) depth=texture(uWaterDepth,vPos.xz/uWorldSize).r*12.0;
  float df=1.0-exp(-depth*0.35);
  vec3 shallow=vec3(0.16,0.34,0.30), deep=vec3(0.02,0.09,0.12);
  vec3 body=mix(shallow,deep,df)*(uSkyAmb*1.3+uSunCol*0.45);
  vec3 col=mix(body,sky,fres*0.85);
  float spec=pow(max(dot(r,uSunDir),0.0),220.0)*3.0+pow(max(dot(r,uSunDir),0.0),24.0)*0.12;
  col+=uSunCol*spec;
  float foam=0.0; if(uWQ>0){ foam=smoothstep(0.35,0.0,depth)*(0.55+0.45*texture(uDetailTex,vPos.xz/2.0+uTime*0.03).g); col=mix(col,vec3(0.85)*(uSkyAmb+uSunCol*0.6),foam*0.6); }
  float alpha=clamp(mix(0.25,0.92,df)+fres*0.35+foam*0.4,0.0,0.97);
  float fd=dist*uFogDens; float fog=1.0-exp(-fd*fd);
  col=mix(col,fogColor(vPos),clamp(fog,0.0,1.0));
  alpha=mix(alpha,1.0,clamp(fog,0.0,1.0));
  o=vec4(tonemap(col),alpha);
}
)"; }

static const char* kSkyVS = R"(#version 300 es
out vec2 vNdc;
void main(){ vec2 p=vec2((gl_VertexID<<1)&2, gl_VertexID&2)*2.0-1.0; vNdc=p; gl_Position=vec4(p,0.9999,1.0); }
)";
static const char* kSkyFS = R"(#version 300 es
precision highp float;
in vec2 vNdc; out vec4 o;
uniform vec3 uRight, uUp, uFwd, uSunDir, uSunCol, uSkyTop, uSkyHor, uFogCol; uniform vec2 uTanAsp; uniform float uTime, uNight, uExposure; uniform int uClouds;
vec3 tonemap(vec3 x){ x*=uExposure; vec3 a=x*(2.51*x+0.03), b=x*(2.43*x+0.59)+0.14; vec3 c=clamp(a/b,0.0,1.0); float l=dot(c,vec3(0.299,0.587,0.114)); return mix(vec3(l),c,1.12); }
float h2(vec2 p){vec3 q=fract(vec3(p.xyx)*0.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
float n2(vec2 x){vec2 i=floor(x),f=fract(x);f=f*f*(3.0-2.0*f);return mix(mix(h2(i),h2(i+vec2(1,0)),f.x),mix(h2(i+vec2(0,1)),h2(i+vec2(1,1)),f.x),f.y);}
void main(){
  vec3 d=normalize(uFwd+vNdc.x*uTanAsp.x*uTanAsp.y*uRight+vNdc.y*uTanAsp.x*uUp);
  float t=clamp(d.y,0.0,1.0);
  vec3 col=mix(uSkyHor,uSkyTop,pow(t,0.55));
  float sh=pow(max(dot(d,uSunDir),0.0),6.0); vec3 fc=mix(uFogCol,uFogCol*0.55+uSunCol*0.55,sh*0.55);
  col=mix(fc,col,smoothstep(-0.05,0.22,d.y));
  float sd=max(dot(d,uSunDir),0.0);
  col+=uSunCol*(pow(sd,900.0)*3.0+pow(sd,12.0)*0.18);
  if(uNight>0.0 && d.y>0.0){ vec2 sp=floor(d.xz/(d.y+0.3)*300.0); float s=step(0.9975,h2(sp)); col+=vec3(s*uNight*0.9); }
  if(uClouds>0 && d.y>0.0){
    vec2 uv=d.xz/(d.y+0.12)*1.4+vec2(uTime*0.006,uTime*0.002);
    float c=n2(uv*1.3)*0.55+n2(uv*2.9)*0.28+(uClouds>1? n2(uv*6.1)*0.17:0.08);
    c=smoothstep(0.48,0.82,c)*smoothstep(0.0,0.25,d.y);
    vec3 cc=mix(vec3(0.95,0.96,0.97),vec3(0.6,0.63,0.68),c*0.6)*(1.0-uNight*0.85);
    float lit=0.75+0.35*max(dot(normalize(vec3(d.x,0.3,d.z)),uSunDir),0.0);
    col=mix(col,cc*lit,c*0.85);
  }
  o=vec4(tonemap(col),1.0);
}
)";

static const char* kShadowVS = R"(#version 300 es
layout(location=0) in vec3 aPos; uniform mat4 uVP; uniform mat4 uModel;
void main(){ gl_Position=uVP*uModel*vec4(aPos,1.0); }
)";
static const char* kShadowInstVS = R"(#version 300 es
layout(location=0) in vec3 aPos; layout(location=1) in vec4 aN;
layout(location=3) in vec4 iPR; layout(location=4) in float iS; layout(location=6) in vec2 iSXY;
uniform mat4 uVP; uniform float uTime, uWind;
void main(){
  vec3 p=aPos*vec3(iSXY.x,iSXY.y,iSXY.x)*iS; float c=cos(iPR.w), s=sin(iPR.w);
  p=vec3(c*p.x+s*p.z, p.y, -s*p.x+c*p.z);
  if(aN.w>0.5){ float ph=iPR.x*0.13+iPR.z*0.17; float sw=(sin(uTime*1.7+ph)+0.4*sin(uTime*3.1+ph*2.0))*uWind*max(p.y,0.0)*0.025; p.x+=sw; p.z+=sw*0.6; }
  gl_Position=uVP*vec4(p+iPR.xyz,1.0);
}
)";
static const char* kShadowFS = R"(#version 300 es
precision mediump float; out vec4 o; void main(){ o=vec4(1.0); }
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
// ------------------------------------------------------------------ Detailtextur (kachelbar, 256x256)
// R: Grashalme  G: feine Körnung  B: Fels/Risse  A: großflächige Variation
static float tnoise(float x,float y,int per,uint32_t seed){ // kachelbares Value-Noise
    int ix=(int)std::floor(x), iy=(int)std::floor(y); float fx=x-ix, fy=y-iy; float ux=fx*fx*(3-2*fx), uy=fy*fy*(3-2*fy);
    auto h=[&](int a,int b){ a=((a%per)+per)%per; b=((b%per)+per)%per; return hashf(a,b,seed); };
    return lerpf(lerpf(h(ix,iy),h(ix+1,iy),ux),lerpf(h(ix,iy+1),h(ix+1,iy+1),ux),uy);
}
void Renderer::genDetailTexture(){
    const int N=256; std::vector<float> R(N*N,0.45f), G(N*N), B(N*N), A(N*N);
    for(int y=0;y<N;y++) for(int x=0;x<N;x++){
        float u=(float)x/N, v=(float)y/N; float g=0,b=0,a=0,amp=0.5f,tot=0;
        for(int o=0;o<5;o++){ int per=8<<o; g+=amp*tnoise(u*per,v*per,per,11+o); tot+=amp; amp*=0.55f; } g/=tot;
        float rg=0; amp=0.5f; tot=0; for(int o=0;o<4;o++){ int per=4<<o; float n=1-std::fabs(tnoise(u*per,v*per,per,31+o)*2-1); rg+=amp*n*n; tot+=amp; amp*=0.5f; } b=rg/tot;
        a=0; amp=0.5f; tot=0; for(int o=0;o<3;o++){ int per=2<<o; a+=amp*tnoise(u*per,v*per,per,51+o); tot+=amp; amp*=0.5f; } a/=tot;
        G[y*N+x]=g; B[y*N+x]=b; A[y*N+x]=a;
    }
    // Grashalme: viele kurze, schmale Striche mit Helligkeitsverlauf (Fuß dunkel, Spitze hell)
    Rng rng(777);
    for(int k=0;k<9000;k++){
        float x0=rng.f()*N, y0=rng.f()*N, ang=rng.range(0,6.28f), len=rng.range(3,9), br=rng.range(0.55f,1.0f);
        float dx=std::cos(ang), dy=std::sin(ang);
        for(float t=0;t<len;t+=0.5f){ int px=((int)(x0+dx*t)%N+N)%N, py=((int)(y0+dy*t)%N+N)%N; float val=lerpf(0.15f,br,t/len); float&r=R[py*N+px]; r=std::max(r*0.6f,val); }
    }
    std::vector<uint8_t> px(N*N*4);
    for(int i=0;i<N*N;i++){ px[i*4]=(uint8_t)(clampf(R[i],0,1)*255); px[i*4+1]=(uint8_t)(clampf(G[i],0,1)*255); px[i*4+2]=(uint8_t)(clampf(B[i],0,1)*255); px[i*4+3]=(uint8_t)(clampf(A[i],0,1)*255); }
    // Materialtextur: R Beton, G Wellblech, B Holzbretter, A Rost-/Schmutzflecken
    {
        std::vector<uint8_t> mp(N*N*4); Rng mr(4711);
        std::vector<float> crack(N*N,0.0f);
        for(int k=0;k<14;k++){ float x=mr.f()*N, y=mr.f()*N, a=mr.range(0,6.28f); for(int t=0;t<70;t++){ a+=mr.range(-0.5f,0.5f); x+=std::cos(a); y+=std::sin(a); int ix=((int)x%N+N)%N, iy=((int)y%N+N)%N; crack[iy*N+ix]=1; } }
        std::vector<float> plankOff(16), plankShade(16); for(int k=0;k<16;k++){ plankOff[k]=mr.f()*N; plankShade[k]=mr.range(0.8f,1.1f); }
        for(int y=0;y<N;y++) for(int x=0;x<N;x++){
            float u=(float)x/N, v=(float)y/N; int i=y*N+x;
            float grit=G[i], big=A[i];
            float conc=0.62f+(grit-0.5f)*0.45f+(tnoise(u*4,v*4,4,91)-0.5f)*0.3f-crack[i]*0.35f;
            float rid=std::fabs(std::sin(u*PI*24)); float corr=0.42f+0.45f*std::pow(rid,0.6f)+(grit-0.5f)*0.2f; if(y%128<2) corr*=0.55f;
            int row=y/16; float gx=std::fmod(x+plankOff[row],(float)N); float grain=tnoise(gx/N*3,v*40,3,(uint32_t)(171+row))*0.5f+tnoise(gx/N*12,v*90,12,(uint32_t)(271+row))*0.3f;
            float plank=(0.5f+grain*0.6f)*plankShade[row]; if(y%16<1) plank*=0.4f; if(std::fmod(gx,(float)N*0.5f)<1.0f) plank*=0.5f;
            float stain=tnoise(u*3,v*3,3,333)*0.65f+tnoise(u*9,v*9,9,334)*0.35f;
            mp[i*4]=(uint8_t)(clampf(conc,0,1)*255); mp[i*4+1]=(uint8_t)(clampf(corr,0,1)*255); mp[i*4+2]=(uint8_t)(clampf(plank,0,1)*255); mp[i*4+3]=(uint8_t)(clampf(stain*0.6f+big*0.4f,0,1)*255);
        }
        glGenTextures(1,&matTex); glBindTexture(GL_TEXTURE_2D,matTex); glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,N,N,0,GL_RGBA,GL_UNSIGNED_BYTE,mp.data()); glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    }
    glGenTextures(1,&detailTex); glBindTexture(GL_TEXTURE_2D,detailTex);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,N,N,0,GL_RGBA,GL_UNSIGNED_BYTE,px.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
}
void Renderer::uploadWaterDepth(const std::vector<uint8_t>&d,int n){
    if(!waterDepthTex) glGenTextures(1,&waterDepthTex);
    glBindTexture(GL_TEXTURE_2D,waterDepthTex); glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R8,n,n,0,GL_RED,GL_UNSIGNED_BYTE,d.data());
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
}
void Renderer::ensureShadowMap(int res){
    if(res==shadowRes&&shadowFbo) return;
    if(shadowFbo){ glDeleteFramebuffers(1,&shadowFbo); glDeleteTextures(1,&shadowTex); shadowFbo=0; shadowTex=0; }
    shadowRes=res; if(res<=0) return;
    glGenTextures(1,&shadowTex); glBindTexture(GL_TEXTURE_2D,shadowTex);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,res,res,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
    glGenFramebuffers(1,&shadowFbo); glBindFramebuffer(GL_FRAMEBUFFER,shadowFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,shadowTex,0);
    GLenum none=GL_NONE; glDrawBuffers(1,&none); glReadBuffer(GL_NONE);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE) logMsg("Schatten-Framebuffer unvollständig");
}
static mat4 g_camV, g_camP; static vec3 g_camPos;
void Renderer::beginShadowPass(const vec3&center){
    shadowPass=true; g_camV=view; g_camP=proj; g_camPos=camPos;
    float R=shadowRange*0.55f+8;
    vec3 c=center; vec3 L=normalize(env.sunDir);
    mat4 V=mat4::lookDir(c+L*250.0f,-L,std::fabs(L.y)>0.98f?vec3(1,0,0):vec3(0,1,0));
    // auf Texelraster einrasten -> kein Flimmern beim Laufen
    float texel=2*R/shadowRes; vec3 o=V.transformPoint(vec3(0,0,0)); float sx=std::fmod(o.x,texel), sy=std::fmod(o.y,texel);
    mat4 P=mat4::ortho(-R+sx,R+sx,-R+sy,R+sy,1,520);
    beginScene(V,P,center); lightVP=vp;
    glBindFramebuffer(GL_FRAMEBUFFER,shadowFbo); glViewport(0,0,shadowRes,shadowRes);
    glClear(GL_DEPTH_BUFFER_BIT); glEnable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE);
    glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(2.0f,4.0f); glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
}
void Renderer::endShadowPass(){
    shadowPass=false; shadowsReady=true;
    glDisable(GL_POLYGON_OFFSET_FILL); glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE); glEnable(GL_CULL_FACE);
    beginScene(g_camV,g_camP,g_camPos);
}
void Renderer::setTerrain(bool t){ terrainMode=t; if(!shadowPass) glUniform1i(lit.u("uTerrain"),t?1:0); }

bool Renderer::init(){
    bool ok=true;
    ok&=lit.build(kLitVS,litFS().c_str(),"lit");
    ok&=inst.build(kInstVS,litFS().c_str(),"inst");
    ok&=water.build(kWaterVS,waterFS().c_str(),"water");
    ok&=sky.build(kSkyVS,kSkyFS,"sky");
    ok&=ui.build(kUiVS,kUiFS,"ui");
    ok&=part.build(kPartVS,kPartFS,"particle");
    ok&=shadow.build(kShadowVS,kShadowFS,"shadow");
    ok&=shadowInst.build(kShadowInstVS,kShadowFS,"shadowInst");
    genDetailTexture();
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
    glUniform1f(s.u("uExposure"),env.exposure);
    glUniform1i(s.u("uTerrain"),0);
    glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D,detailTex); glUniform1i(s.u("uDetailTex"),2);
    glActiveTexture(GL_TEXTURE4); glBindTexture(GL_TEXTURE_2D,matTex); glUniform1i(s.u("uMatTex"),4);
    bool sh=shadowQuality>0&&shadowsReady&&shadowTex;
    glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D,sh?shadowTex:0); glUniform1i(s.u("uShadow"),3);
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(s.u("uShadowOn"),sh?1:0); glUniform1f(s.u("uShadowRange"),shadowRange);
    glUniformMatrix4fv(s.u("uLightVP"),1,GL_FALSE,lightVP.m);
    int n=(int)std::min<size_t>(4,g_pl.size());
    glUniform1i(s.u("uPLCount"),n);
    if(n>0){ glUniform4fv(s.u("uPL"),n,&g_pl[0].x);
        float tmp[12]; for(int i=0;i<n;i++){tmp[i*3]=g_plc[i].x;tmp[i*3+1]=g_plc[i].y;tmp[i*3+2]=g_plc[i].z;}
        glUniform3fv(s.u("uPLCol"),n,tmp); }
}

void Renderer::beginMeshes(){
    if(shadowPass){ glUseProgram(shadow.prog); glUniformMatrix4fv(shadow.u("uVP"),1,GL_FALSE,vp.m); return; }
    setLitUniforms(lit);
}

void Renderer::drawMesh(const Mesh&m,const mat4&model,const vec4&tint,float fadeT,float fadeInv){
    if(!m.valid()) return;
    if(shadowPass){ if(tint.w<0.99f||fadeInv>0.5f) return; glUniformMatrix4fv(shadow.u("uModel"),1,GL_FALSE,model.m); glBindVertexArray(m.vao); glDrawElements(GL_TRIANGLES,m.indexCount,m.indexType,nullptr); stats.drawCalls++; return; }
    glUniformMatrix4fv(lit.u("uModel"),1,GL_FALSE,model.m);
    glUniform4f(lit.u("uTint"),tint.x,tint.y,tint.z,tint.w);
    glUniform2f(lit.u("uFade"),fadeT,fadeInv);
    glBindVertexArray(m.vao);
    glDrawElements(GL_TRIANGLES,m.indexCount,m.indexType,nullptr);
    stats.drawCalls++; stats.tris+=m.triCount;
}

void Renderer::beginInstanced(float windStrength){
    wind=windStrength;
    if(shadowPass){ glUseProgram(shadowInst.prog); glUniformMatrix4fv(shadowInst.u("uVP"),1,GL_FALSE,vp.m); glUniform1f(shadowInst.u("uTime"),env.time); glUniform1f(shadowInst.u("uWind"),wind); return; }
    setLitUniforms(inst);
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
    glUniform1f(sky.u("uTime"),env.time); glUniform1f(sky.u("uNight"),env.night); glUniform1f(sky.u("uExposure"),env.exposure);
    glUniform1i(sky.u("uClouds"),cloudQuality);
    glBindVertexArray(skyVao); glDrawArrays(GL_TRIANGLES,0,3); stats.drawCalls++;
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glEnable(GL_CULL_FACE);
}

void Renderer::beginWater(){
    setLitUniforms(water);
    glUniform1f(water.u("uTime"),env.time); glUniform1i(water.u("uWQ"),waterQuality); glUniform1f(water.u("uWorldSize"),worldSize);
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D,waterDepthTex); glUniform1i(water.u("uWaterDepth"),1); glActiveTexture(GL_TEXTURE0);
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
