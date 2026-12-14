// Raidpines - Mathe-Grundlagen, Hashing und Noise
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>

static const float PI = 3.14159265358979f;

struct vec2 { float x=0, y=0; vec2(){} vec2(float a,float b):x(a),y(b){} };
struct vec3 {
    float x=0, y=0, z=0;
    vec3(){} vec3(float a,float b,float c):x(a),y(b),z(c){} explicit vec3(float s):x(s),y(s),z(s){}
    vec3 operator+(const vec3&o)const{return {x+o.x,y+o.y,z+o.z};}
    vec3 operator-(const vec3&o)const{return {x-o.x,y-o.y,z-o.z};}
    vec3 operator*(float s)const{return {x*s,y*s,z*s};}
    vec3 operator*(const vec3&o)const{return {x*o.x,y*o.y,z*o.z};}
    vec3 operator/(float s)const{return {x/s,y/s,z/s};}
    vec3 operator-()const{return {-x,-y,-z};}
    vec3& operator+=(const vec3&o){x+=o.x;y+=o.y;z+=o.z;return *this;}
    vec3& operator-=(const vec3&o){x-=o.x;y-=o.y;z-=o.z;return *this;}
    vec3& operator*=(float s){x*=s;y*=s;z*=s;return *this;}
};
struct vec4 { float x=0,y=0,z=0,w=0; vec4(){} vec4(float a,float b,float c,float d):x(a),y(b),z(c),w(d){} vec4(const vec3&v,float d):x(v.x),y(v.y),z(v.z),w(d){} };

inline float dot(const vec3&a,const vec3&b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline vec3 cross(const vec3&a,const vec3&b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float length(const vec3&a){return std::sqrt(dot(a,a));}
inline vec3 normalize(const vec3&a){float l=length(a);return l>1e-6f?a/l:vec3(0,1,0);}
inline float clampf(float v,float a,float b){return v<a?a:(v>b?b:v);}
inline float lerpf(float a,float b,float t){return a+(b-a)*t;}
inline vec3 lerp3(const vec3&a,const vec3&b,float t){return a+(b-a)*t;}
inline float smoothstepf(float a,float b,float x){float t=clampf((x-a)/(b-a),0,1);return t*t*(3-2*t);}
inline float dist2D(float ax,float az,float bx,float bz){float dx=ax-bx,dz=az-bz;return std::sqrt(dx*dx+dz*dz);}

struct mat4 {
    float m[16]; // spaltenweise (OpenGL)
    mat4(){ std::memset(m,0,sizeof(m)); m[0]=m[5]=m[10]=m[15]=1; }
    static mat4 identity(){return mat4();}
    float& operator()(int r,int c){return m[c*4+r];}
    float operator()(int r,int c)const{return m[c*4+r];}
    mat4 operator*(const mat4&b)const{
        mat4 r; for(int c=0;c<4;c++)for(int rr=0;rr<4;rr++){float s=0;for(int k=0;k<4;k++)s+=(*this)(rr,k)*b(k,c);r(rr,c)=s;} return r;
    }
    vec3 transformPoint(const vec3&p)const{
        return {m[0]*p.x+m[4]*p.y+m[8]*p.z+m[12], m[1]*p.x+m[5]*p.y+m[9]*p.z+m[13], m[2]*p.x+m[6]*p.y+m[10]*p.z+m[14]};
    }
    vec3 transformDir(const vec3&p)const{
        return {m[0]*p.x+m[4]*p.y+m[8]*p.z, m[1]*p.x+m[5]*p.y+m[9]*p.z, m[2]*p.x+m[6]*p.y+m[10]*p.z};
    }
    static mat4 translate(const vec3&t){mat4 r; r.m[12]=t.x;r.m[13]=t.y;r.m[14]=t.z;return r;}
    static mat4 scale(const vec3&s){mat4 r; r.m[0]=s.x;r.m[5]=s.y;r.m[10]=s.z;return r;}
    static mat4 rotY(float a){mat4 r; float c=std::cos(a),s=std::sin(a); r.m[0]=c;r.m[2]=-s;r.m[8]=s;r.m[10]=c;return r;}
    static mat4 rotX(float a){mat4 r; float c=std::cos(a),s=std::sin(a); r.m[5]=c;r.m[6]=s;r.m[9]=-s;r.m[10]=c;return r;}
    static mat4 rotZ(float a){mat4 r; float c=std::cos(a),s=std::sin(a); r.m[0]=c;r.m[1]=s;r.m[4]=-s;r.m[5]=c;return r;}
    static mat4 perspective(float fovy,float aspect,float n,float f){
        mat4 r; float t=1.0f/std::tan(fovy*0.5f); std::memset(r.m,0,sizeof(r.m));
        r.m[0]=t/aspect; r.m[5]=t; r.m[10]=(f+n)/(n-f); r.m[11]=-1; r.m[14]=2*f*n/(n-f); return r;
    }
    static mat4 ortho(float l,float rr,float b,float t,float n,float f){
        mat4 r; r.m[0]=2/(rr-l); r.m[5]=2/(t-b); r.m[10]=-2/(f-n); r.m[12]=-(rr+l)/(rr-l); r.m[13]=-(t+b)/(t-b); r.m[14]=-(f+n)/(f-n); return r;
    }
    static mat4 lookDir(const vec3&eye,const vec3&fwd,const vec3&up){
        vec3 f=normalize(fwd), s=normalize(cross(f,up)), u=cross(s,f);
        mat4 r; r.m[0]=s.x;r.m[4]=s.y;r.m[8]=s.z; r.m[1]=u.x;r.m[5]=u.y;r.m[9]=u.z; r.m[2]=-f.x;r.m[6]=-f.y;r.m[10]=-f.z;
        r.m[12]=-dot(s,eye); r.m[13]=-dot(u,eye); r.m[14]=dot(f,eye); return r;
    }
};

// Sichtkegel (ViewCone) zum Culling
struct ViewCone {
    vec4 p[6];
    void fromMatrix(const mat4&vp){
        const float*m=vp.m;
        auto row=[&](int r){return vec4(m[r],m[4+r],m[8+r],m[12+r]);};
        vec4 r0=row(0),r1=row(1),r2=row(2),r3=row(3);
        p[0]=vec4(r3.x+r0.x,r3.y+r0.y,r3.z+r0.z,r3.w+r0.w);
        p[1]=vec4(r3.x-r0.x,r3.y-r0.y,r3.z-r0.z,r3.w-r0.w);
        p[2]=vec4(r3.x+r1.x,r3.y+r1.y,r3.z+r1.z,r3.w+r1.w);
        p[3]=vec4(r3.x-r1.x,r3.y-r1.y,r3.z-r1.z,r3.w-r1.w);
        p[4]=vec4(r3.x+r2.x,r3.y+r2.y,r3.z+r2.z,r3.w+r2.w);
        p[5]=vec4(r3.x-r2.x,r3.y-r2.y,r3.z-r2.z,r3.w-r2.w);
        for(auto&q:p){float l=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z); q.x/=l;q.y/=l;q.z/=l;q.w/=l;}
    }
    bool boxVisible(const vec3&mn,const vec3&mx)const{
        for(const auto&q:p){
            vec3 v(q.x>=0?mx.x:mn.x, q.y>=0?mx.y:mn.y, q.z>=0?mx.z:mn.z);
            if(q.x*v.x+q.y*v.y+q.z*v.z+q.w<0) return false;
        }
        return true;
    }
    bool sphereVisible(const vec3&c,float r)const{
        for(const auto&q:p) if(q.x*c.x+q.y*c.y+q.z*c.z+q.w<-r) return false;
        return true;
    }
};

// ---------- Hashing / Zufall ----------
inline uint32_t hash32(uint32_t x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;return x;}
inline uint32_t hash2i(int x,int y,uint32_t seed=0){return hash32((uint32_t)x*0x8da6b343U ^ hash32((uint32_t)y*0xd8163841U ^ seed));}
inline float hashf(int x,int y,uint32_t seed=0){return (hash2i(x,y,seed)&0xffffff)/16777216.0f;}

struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed=1):s(seed?seed:1){}
    uint32_t next(){s^=s<<13;s^=s>>17;s^=s<<5;return s;}
    float f(){return (next()&0xffffff)/16777216.0f;}
    float range(float a,float b){return a+(b-a)*f();}
    int irange(int a,int b){return a+(int)(next()%(uint32_t)(b-a+1));}
};

// ---------- Value-Noise ----------
inline float vnoise(float x,float y,uint32_t seed){
    int ix=(int)std::floor(x), iy=(int)std::floor(y); float fx=x-ix, fy=y-iy;
    float ux=fx*fx*(3-2*fx), uy=fy*fy*(3-2*fy);
    float a=hashf(ix,iy,seed),b=hashf(ix+1,iy,seed),c=hashf(ix,iy+1,seed),d=hashf(ix+1,iy+1,seed);
    return lerpf(lerpf(a,b,ux),lerpf(c,d,ux),uy)*2-1;
}
inline float fbm(float x,float y,int oct,uint32_t seed){
    float s=0,a=0.5f,f=1,n=0;
    for(int i=0;i<oct;i++){s+=a*vnoise(x*f,y*f,seed+i*131);n+=a;a*=0.5f;f*=2.03f;}
    return s/n;
}
inline float ridged(float x,float y,int oct,uint32_t seed){
    float s=0,a=0.5f,f=1,n=0;
    for(int i=0;i<oct;i++){float v=1-std::fabs(vnoise(x*f,y*f,seed+i*71)); s+=a*v*v; n+=a; a*=0.5f; f*=2.1f;}
    return s/n;
}
