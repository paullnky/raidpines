// Raidpines - 2D-Oberfläche
#include "ui.h"
#include "font_data.h"
#include <cstdio>

int utf8Next(const std::string&s,size_t&i){
    unsigned char c=(unsigned char)s[i++];
    if(c<0x80) return c;
    if((c>>5)==6 && i<s.size()){ int r=((c&0x1f)<<6)|(s[i]&0x3f); i++; return r; }
    if((c>>4)==14 && i+1<s.size()){ int r=((c&0x0f)<<12)|((s[i]&0x3f)<<6)|(s[i+1]&0x3f); i+=2; return r; }
    return '?';
}

void UI::init(){
    std::vector<uint8_t> px(FONT_AW*FONT_AH);
    for(int k=0;k<FONT_AW*FONT_AH/2;k++){ uint8_t b=FONT_PIXELS4[k]; px[k*2]=(uint8_t)((b&15)*17); px[k*2+1]=(uint8_t)((b>>4)*17); }
    glGenTextures(1,&fontTex); glBindTexture(GL_TEXTURE_2D,fontTex);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R8,FONT_AW,FONT_AH,0,GL_RED,GL_UNSIGNED_BYTE,px.data());
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glGenVertexArrays(1,&vao); glGenBuffers(1,&vbo);
    glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,sizeof(UV),(void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(UV),(void*)8);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,GL_TRUE,sizeof(UV),(void*)16);
    glEnableVertexAttribArray(3); glVertexAttribPointer(3,1,GL_FLOAT,GL_FALSE,sizeof(UV),(void*)20);
    glBindVertexArray(0);
}

void UI::begin(int pxW,int pxH,float uiScale){
    scale=pxH/720.0f*uiScale; W=pxW/scale; H=pxH/scale;
    verts.clear(); lastZones=zones; zones.clear(); sliderCounter=0;
}
bool UI::inZone(float x,float y)const{ for(auto&z:zones) if(x>=z.x&&x<=z.x+z.w&&y>=z.y&&y<=z.y+z.h) return true; for(auto&z:lastZones) if(x>=z.x&&x<=z.x+z.w&&y>=z.y&&y<=z.y+z.h) return true; return false; }

void UI::quad(float x,float y,float w,float h,float u0,float v0,float u1,float v1,const Col&c,float kind){
    uint8_t r=(uint8_t)(clampf(c.r,0,1)*255),g=(uint8_t)(clampf(c.g,0,1)*255),b=(uint8_t)(clampf(c.b,0,1)*255),a=(uint8_t)(clampf(c.a,0,1)*255);
    UV p[4]={{x,y,u0,v0,r,g,b,a,kind},{x+w,y,u1,v0,r,g,b,a,kind},{x+w,y+h,u1,v1,r,g,b,a,kind},{x,y+h,u0,v1,r,g,b,a,kind}};
    verts.push_back(p[0]);verts.push_back(p[1]);verts.push_back(p[2]);verts.push_back(p[0]);verts.push_back(p[2]);verts.push_back(p[3]);
}
void UI::rect(float x,float y,float w,float h,const Col&c){ float u=(FONT_AW-4)/(float)FONT_AW, v=(FONT_AH-4)/(float)FONT_AH; quad(x,y,w,h,u,v,u,v,c,0); }
void UI::frame(float x,float y,float w,float h,float t,const Col&c){ rect(x,y,w,t,c); rect(x,y+h-t,w,t,c); rect(x,y+t,t,h-2*t,c); rect(x+w-t,y+t,t,h-2*t,c); }
void UI::panel(float x,float y,float w,float h,float a){ rect(x,y,w,h,Col(0.08f,0.085f,0.08f,a)); frame(x,y,w,h,2,Col(0.55f,0.5f,0.42f,0.55f*a/0.82f)); }
void UI::circle(float cx,float cy,float r,const Col&c){ quad(cx-r,cy-r,2*r,2*r,-1,-1,1,1,c,2); }
void UI::ring(float cx,float cy,float r,const Col&c){ quad(cx-r,cy-r,2*r,2*r,-1,-1,1,1,c,3); }
void UI::icon(float x,float y,float s,int item,const Col&c){
    if(item<=0) return; int col=item%iconCols, row=item/iconCols;
    float u0=col*iconCell/iconAtlas, v0=row*iconCell/iconAtlasH, u1=(col+1)*iconCell/iconAtlas, v1=(row+1)*iconCell/iconAtlasH;
    quad(x,y,s,s,u0,v1,u1,v0,c,1);  // FBO-Bild ist vertikal gespiegelt
}

const FontGlyph* UI::glyph(int code)const{ for(int i=0;i<FONT_GLYPH_COUNT;i++) if(FONT_GLYPHS[i].code==code) return &FONT_GLYPHS[i]; return code=='?'?nullptr:glyph('?'); }
float UI::textWidth(const std::string&s,float size){ float k=size/FONT_SIZE, w=0; size_t i=0; while(i<s.size()){ int c=utf8Next(s,i); const FontGlyph*g=glyph(c); if(g) w+=g->adv*k; } return w; }
float UI::text(float x,float y,float size,const std::string&s,const Col&c,int align){
    float k=size/FONT_SIZE; float w=textWidth(s,size);
    if(align==1) x-=w*0.5f; else if(align==2) x-=w;
    float cx=x; size_t i=0;
    while(i<s.size()){ int code=utf8Next(s,i); const FontGlyph*g=glyph(code); if(!g) continue;
        if(code!=' ') quad(cx-2*k,y-2*k,FONT_CW*k,FONT_CH*k,(float)g->x/FONT_AW,(float)g->y/FONT_AH,(float)(g->x+FONT_CW)/FONT_AW,(float)(g->y+FONT_CH)/FONT_AH,c,0);
        cx+=g->adv*k; }
    return w;
}
void UI::textWrap(float x,float y,float w,float size,const std::string&s,const Col&c,float lh,float*outH){
    std::string line, word; float cy=y;
    auto flush=[&](){ text(x,cy,size,line,c); cy+=size*lh; line.clear(); };
    for(size_t i=0;i<=s.size();i++){
        char ch= i<s.size()?s[i]:' ';
        if(ch=='\n'){ if(!word.empty()){ std::string t=line.empty()?word:line+" "+word; if(textWidth(t,size)>w&&!line.empty()){flush(); line=word;} else line=t; word.clear(); } flush(); continue; }
        if(ch==' '){ if(word.empty()) continue; std::string t=line.empty()?word:line+" "+word; if(textWidth(t,size)>w&&!line.empty()){ flush(); line=word; } else line=t; word.clear(); }
        else word+=ch;
    }
    if(!line.empty()) flush();
    if(outH) *outH=cy-y;
}

bool UI::tapped(float x,float y,float w,float h){
    claim(x,y,w,h);
    for(auto&t:touches) if(t.released&&t.owner==3&&hit(x,y,w,h,t)&&hit(x,y,w,h,Touch{t.id,t.sx,t.sy})&&std::fabs(t.y-t.sy)<30) return true;
    return false;
}
bool UI::held(float x,float y,float w,float h,int*id){
    claim(x,y,w,h);
    for(auto&t:touches) if(t.down&&t.owner==3&&hit(x,y,w,h,Touch{t.id,t.sx,t.sy})){ if(id)*id=t.id; return true; }
    return false;
}
bool UI::button(float x,float y,float w,float h,const std::string&label,bool active,float fs,bool enabled){
    bool pressedNow=false; for(auto&t:touches) if(t.down&&t.owner==3&&hit(x,y,w,h,t)&&hit(x,y,w,h,Touch{t.id,t.sx,t.sy})) pressedNow=true;
    Col bg = active? Col(0.55f,0.42f,0.2f,0.92f) : Col(0.17f,0.17f,0.15f,0.88f);
    if(pressedNow) bg=Col(0.7f,0.55f,0.28f,0.95f);
    if(!enabled) bg=Col(0.12f,0.12f,0.12f,0.7f);
    rect(x,y,w,h,bg); frame(x,y,w,h,2,active?Col(0.95f,0.75f,0.35f,0.9f):Col(0.5f,0.46f,0.38f,0.7f));
    text(x+w*0.5f,y+h*0.5f-fs*0.58f,fs,label,enabled?Col(0.95f,0.93f,0.88f):Col(0.5f,0.5f,0.5f),1);
    return enabled && tapped(x,y,w,h);
}
bool UI::slider(float x,float y,float w,const std::string&label,float&val,float mn,float mx,float step,const char*fmt){
    int myId=sliderCounter++;
    float h=64, bx=x+w*0.42f, bw=w*0.46f, by=y+h*0.5f;
    text(x+8,y+h*0.5f-14,24,label,Col(0.9f,0.88f,0.82f));
    char buf[32]; snprintf(buf,32,fmt,val); text(x+w-6,y+h*0.5f-14,24,buf,Col(1,0.85f,0.5f),2);
    rect(bx,by-4,bw,8,Col(0.25f,0.24f,0.22f,0.9f));
    float t=(val-mn)/(mx-mn); rect(bx,by-4,bw*t,8,Col(0.85f,0.6f,0.25f,0.95f));
    circle(bx+bw*t,by,16,Col(0.95f,0.9f,0.8f));
    claim(bx-20,y,bw+40,h);
    bool changed=false;
    for(auto&tc:touches){
        if(tc.pressed&&tc.owner==3&&tc.x>=bx-20&&tc.x<=bx+bw+20&&tc.y>=y&&tc.y<=y+h) activeSlider=myId;
        if(tc.down&&activeSlider==myId){ float nt=clampf((tc.x-bx)/bw,0,1); float nv=mn+nt*(mx-mn); nv=mn+std::round((nv-mn)/step)*step; nv=clampf(nv,mn,mx); if(nv!=val){val=nv;changed=true;} }
        if(tc.released&&activeSlider==myId) activeSlider=-1;
    }
    return changed;
}
bool UI::toggle(float x,float y,float w,const std::string&label,bool&val){
    float h=64; text(x+8,y+h*0.5f-14,24,label,Col(0.9f,0.88f,0.82f));
    float bw=120, bx=x+w-bw-6;
    if(button(bx,y+10,bw,h-20,val?"An":"Aus",val,22)){ val=!val; return true; }
    return false;
}
int UI::choice(float x,float y,float w,const std::string&label,const std::vector<std::string>&opts,int cur){
    float h=64; text(x+8,y+h*0.5f-14,24,label,Col(0.9f,0.88f,0.82f));
    float total=w*0.58f, bw=total/opts.size(), bx=x+w-total;
    int res=cur;
    for(size_t i=0;i<opts.size();i++) if(button(bx+i*bw+2,y+10,bw-4,h-20,opts[i],(int)i==cur,20)) res=(int)i;
    return res;
}
float UI::scrollDrag(float x,float y,float w,float h){
    float d=0; for(auto&t:touches) if(t.down&&t.owner==3&&hit(x,y,w,h,Touch{t.id,t.sx,t.sy})) d+=t.y-t.py;
    return d;
}

void UI::end(Renderer&r){
    if(verts.empty()) return;
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(r.ui.prog);
    mat4 P=mat4::ortho(0,W,H,0,-1,1);
    glUniformMatrix4fv(r.ui.u("uProj"),1,GL_FALSE,P.m);
    glUniform1i(r.ui.u("uFont"),0); glUniform1i(r.ui.u("uIcons"),1);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D,fontTex);
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D,iconTex); glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);
    size_t bytes=verts.size()*sizeof(UV); if(bytes>cap){cap=bytes*2;} glBufferData(GL_ARRAY_BUFFER,cap,nullptr,GL_STREAM_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER,0,bytes,verts.data());
    glDrawArrays(GL_TRIANGLES,0,(GLsizei)verts.size()); r.stats.drawCalls++;
    glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glEnable(GL_CULL_FACE);
}
