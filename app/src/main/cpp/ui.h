// Raidpines - 2D-Oberfläche (Text, Flächen, Symbole, Touch-Widgets)
#pragma once
#include "render.h"
#include <vector>
#include <string>

struct Touch {
    int id=-1; float x=0,y=0, sx=0,sy=0, px=0,py=0; // aktuell, Start, vorheriges Bild (logische Einheiten)
    bool down=false, pressed=false, released=false;
    int owner=0;   // 0 frei, 1 Bewegung, 2 Blick, 3 Oberfläche
    float t0=0;
};

struct Col { float r,g,b,a; Col(float R=1,float G=1,float B=1,float A=1):r(R),g(G),b(B),a(A){} Col alpha(float k)const{return Col(r,g,b,a*k);} };

class UI {
public:
    float W=1280, H=720, scale=1;   // logische Größe; scale = Pixel pro Einheit
    std::vector<Touch> touches;
    GLuint fontTex=0, iconTex=0;
    int iconCols=8; float iconCell=64; int iconAtlas=512, iconAtlasH=512;

    void init();
    void begin(int pxW,int pxH,float uiScale);
    void end(Renderer&r);

    // Zeichnen
    void rect(float x,float y,float w,float h,const Col&c);
    void frame(float x,float y,float w,float h,float t,const Col&c);
    void panel(float x,float y,float w,float h,float alpha=0.82f);
    void circle(float cx,float cy,float r,const Col&c);
    void ring(float cx,float cy,float r,const Col&c);
    float text(float x,float y,float size,const std::string&s,const Col&c,int align=0,int font=0); // align 0 links 1 Mitte 2 rechts; font 1 = Titel
    float textWidth(const std::string&s,float size,int font=0);
    float title(float x,float y,float size,const std::string&s,const Col&c,int align=0){ return text(x,y,size,upper(s),c,align,1); }
    static std::string upper(const std::string&s);
    // Formen im Survival-Stil
    void tri(float ax,float ay,float bx,float by,float cx,float cy,const Col&c);
    void line(float ax,float ay,float bx,float by,float t,const Col&c);
    void chamfer(float x,float y,float w,float h,float cut,const Col&c);
    void chamferFrame(float x,float y,float w,float h,float cut,float t,const Col&c);
    void poly(float cx,float cy,float r,int n,float rot,const Col&c);
    void polyFrame(float cx,float cy,float r,int n,float rot,float t,const Col&c);
    void brackets(float x,float y,float w,float h,float len,float t,const Col&c);
    void stripes(float x,float y,float w,float h,const Col&c);
    void textWrap(float x,float y,float w,float size,const std::string&s,const Col&c,float lineH=1.25f,float*outH=nullptr);
    void icon(float x,float y,float s,int item,const Col&c=Col());

    // Widgets
    bool hit(float x,float y,float w,float h,const Touch&t)const{return t.x>=x&&t.x<=x+w&&t.y>=y&&t.y<=y+h;}
    void claim(float x,float y,float w,float h){ zones.push_back({x,y,w,h}); }
    bool inZone(float x,float y)const;
    bool button(float x,float y,float w,float h,const std::string&label,bool active=false,float fs=24,bool enabled=true);
    bool tapped(float x,float y,float w,float h);            // losgelassen innerhalb
    bool held(float x,float y,float w,float h,int*touchId=nullptr);
    bool slider(float x,float y,float w,const std::string&label,float&val,float mn,float mx,float step,const char*fmt);
    bool toggle(float x,float y,float w,const std::string&label,bool&val);
    int  choice(float x,float y,float w,const std::string&label,const std::vector<std::string>&opts,int cur);
    float scrollDrag(float x,float y,float w,float h);         // gibt vertikale Bewegung zurück

    std::vector<float> zonesPrev; // für Besitz neuer Berührungen
private:
    struct Z{float x,y,w,h;}; std::vector<Z> zones, lastZones;
    struct UV{float x,y,u,v; uint8_t r,g,b,a; float k;};
    std::vector<UV> verts;
    GLuint vao=0, vbo=0; size_t cap=0;
    void quad(float x,float y,float w,float h,float u0,float v0,float u1,float v1,const Col&c,float kind);
    const struct FontGlyph* glyph(int code,int font=0)const;
    int activeSlider=-1; int sliderCounter=0;
    friend class Game;
};

int utf8Next(const std::string&s,size_t&i);
