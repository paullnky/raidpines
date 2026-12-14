// Raidpines - Sound-Synthese und Mixer (keine Audiodateien nötig)
#include "audio.h"
#include "mathx.h"
#include <cmath>

Audio g_audio;
const char* soundCatName(int c){ static const char* n[]={"Waffen","Effekte","Tiere","Umgebung","Fahrzeuge","Menü"}; return c>=0&&c<CAT_COUNT?n[c]:"?"; }

namespace {
struct Gen {
    std::vector<float> s; Rng rng{1234};
    explicit Gen(float sec){ s.assign((size_t)(sec*Audio::RATE),0); }
    float noise(){ return rng.f()*2-1; }
    int N()const{ return (int)s.size(); }
};
float env(float t,float a,float d){ return t<a? t/a : std::exp(-(t-a)/d); }
void lowpass(std::vector<float>&s,float cut){ float k=1-std::exp(-2*PI*cut/Audio::RATE), y=0; for(auto&v:s){ y+=k*(v-y); v=y; } }
void highpass(std::vector<float>&s,float cut){ float k=1-std::exp(-2*PI*cut/Audio::RATE), y=0; for(auto&v:s){ y+=k*(v-y); v=v-y; } }
void normalize(std::vector<float>&s,float peak){ float m=1e-6f; for(float v:s) m=std::max(m,std::fabs(v)); for(auto&v:s) v*=peak/m; }
void loopFade(std::vector<float>&s,float sec){ // nahtlose Schleife durch Überblenden
    int n=(int)(sec*Audio::RATE); if(n*2>(int)s.size()) return; int L=(int)s.size()-n;
    for(int i=0;i<n;i++){ float t=(float)i/n; s[i]=s[i]*t+s[L+i]*(1-t); } s.resize(L);
}

std::vector<float> shot(bool rifle){
    Gen g(rifle?0.55f:0.45f); float ph=0;
    for(int i=0;i<g.N();i++){ float t=(float)i/Audio::RATE;
        float n=g.noise()*env(t,0.001f,rifle?0.07f:0.05f);
        float f=rifle?95:130; ph+=2*PI*(f*std::exp(-t*14))/Audio::RATE;
        float thump=std::sin(ph)*env(t,0.002f,0.06f)*1.3f;
        float tail=g.noise()*env(t,0.02f,rifle?0.22f:0.16f)*0.25f;
        g.s[i]=n+thump+tail; }
    lowpass(g.s,rifle?5200:6500); normalize(g.s,0.95f); return g.s;
}
std::vector<float> click(float f,float dur,float noiseAmt){
    Gen g(dur); for(int i=0;i<g.N();i++){ float t=(float)i/Audio::RATE; g.s[i]=(std::sin(2*PI*f*t)*0.6f+g.noise()*noiseAmt)*env(t,0.0005f,dur*0.25f); }
    normalize(g.s,0.8f); return g.s;
}
std::vector<float> reload(){
    Gen g(0.9f);
    auto add=[&](float at,float f,float a){ int o=(int)(at*Audio::RATE); for(int i=0;i<4000&&o+i<g.N();i++){ float t=i/(float)Audio::RATE; g.s[o+i]+=(std::sin(2*PI*f*t)*0.5f+g.noise()*0.6f)*env(t,0.0005f,0.012f)*a; } };
    add(0.05f,1800,0.7f); add(0.12f,900,0.5f); add(0.55f,2400,0.8f); add(0.62f,1200,0.9f); add(0.78f,3000,0.6f);
    highpass(g.s,400); normalize(g.s,0.8f); return g.s;
}
std::vector<float> swing(){ Gen g(0.3f); for(int i=0;i<g.N();i++){ float t=(float)i/Audio::RATE; float e=std::sin(PI*t/0.3f); g.s[i]=g.noise()*e*e; } lowpass(g.s,1200); highpass(g.s,200); normalize(g.s,0.5f); return g.s; }
std::vector<float> hit(float f,float dec,float noiseAmt,float lp){
    Gen g(dec*6); float ph=0;
    for(int i=0;i<g.N();i++){ float t=(float)i/Audio::RATE; ph+=2*PI*f*(1+0.3f*std::exp(-t*40))/Audio::RATE;
        g.s[i]=(std::sin(ph)+0.5f*std::sin(ph*2.7f))*env(t,0.0008f,dec)+g.noise()*noiseAmt*env(t,0.0005f,dec*0.5f); }
    lowpass(g.s,lp); normalize(g.s,0.85f); return g.s;
}
std::vector<float> step(bool hard){ Gen g(0.16f); for(int i=0;i<g.N();i++){ float t=(float)i/Audio::RATE; g.s[i]=g.noise()*env(t,0.004f,hard?0.02f:0.035f); } lowpass(g.s,hard?2500:1100); normalize(g.s,0.5f); return g.s; }
std::vector<float> tone(std::vector<std::pair<float,float>> notes,float dur){ // kurze Melodie (UI)
    Gen g(dur*notes.size()); int per=(int)(dur*Audio::RATE);
    for(size_t k=0;k<notes.size();k++) for(int i=0;i<per;i++){ float t=(float)i/Audio::RATE; g.s[k*per+i]+=std::sin(2*PI*notes[k].first*t)*notes[k].second*env(t,0.003f,dur*0.35f); }
    normalize(g.s,0.5f); return g.s;
}
std::vector<float> growl(float base,float dur,float rough,float formant){
    Gen g(dur); float ph=0;
    for(int i=0;i<g.N();i++){ float t=(float)i/Audio::RATE; float f=base*(1+0.25f*std::sin(t*7)+0.15f*std::sin(t*31));
        ph+=2*PI*f/Audio::RATE; float saw=std::fmod(ph/(2*PI),1.0f)*2-1;
        float e=std::sin(PI*std::min(1.0f,t/dur))*(0.7f+0.3f*std::sin(t*23));
        g.s[i]=(saw+g.noise()*rough)*e; }
    lowpass(g.s,formant); normalize(g.s,0.85f); return g.s;
}
std::vector<float> howl(){ Gen g(1.8f); float ph=0;
    for(int i=0;i<g.N();i++){ float t=(float)i/Audio::RATE; float f=380+260*std::sin(std::min(1.0f,t/1.4f)*PI*0.5f)-120*std::max(0.0f,t-1.3f)*2; ph+=2*PI*f/Audio::RATE;
        float e=std::min(1.0f,t*4)*std::min(1.0f,(1.8f-t)*3); g.s[i]=(std::sin(ph)+0.2f*std::sin(ph*2)+g.noise()*0.05f)*e; }
    normalize(g.s,0.7f); return g.s; }
std::vector<float> cluck(){ Gen g(0.5f);
    for(int k=0;k<3;k++){ int o=(int)(k*0.13f*Audio::RATE); float ph=0; for(int i=0;i<3500&&o+i<g.N();i++){ float t=i/(float)Audio::RATE; ph+=2*PI*(700-2000*t)/Audio::RATE; g.s[o+i]+=(std::sin(ph)+g.noise()*0.3f)*env(t,0.002f,0.025f); } }
    normalize(g.s,0.6f); return g.s; }
std::vector<float> loopNoise(float sec,float lp,float hp,float mod,float modRate){
    Gen g(sec+0.5f); for(int i=0;i<g.N();i++){ float t=(float)i/Audio::RATE; g.s[i]=g.noise()*(1-mod+mod*(0.5f+0.5f*std::sin(t*modRate*2*PI)*std::sin(t*modRate*1.37f*2*PI))); }
    lowpass(g.s,lp); if(hp>0) highpass(g.s,hp); loopFade(g.s,0.5f); normalize(g.s,0.6f); return g.s;
}
std::vector<float> birds(){ Gen g(6.0f); Rng r(77);
    for(int k=0;k<9;k++){ float st=r.range(0,5.4f); float f0=r.range(2500,4200); int n=r.irange(2,5);
        for(int c=0;c<n;c++){ int o=(int)((st+c*0.11f)*Audio::RATE); float ph=0; for(int i=0;i<3000&&o+i<g.N();i++){ float t=i/(float)Audio::RATE; ph+=2*PI*(f0+1500*std::sin(t*60))/Audio::RATE; g.s[o+i]+=std::sin(ph)*env(t,0.004f,0.02f)*0.5f; } } }
    loopFade(g.s,0.4f); normalize(g.s,0.4f); return g.s; }
std::vector<float> crickets(){ Gen g(4.0f);
    for(int i=0;i<g.N();i++){ float t=(float)i/Audio::RATE; float gate=std::fmod(t*14,1.0f)<0.45f && std::fmod(t*0.9f,1.0f)<0.6f; g.s[i]=std::sin(2*PI*4300*t)*gate*0.5f+std::sin(2*PI*4900*t+1)*(std::fmod(t*11+0.3f,1.0f)<0.4f)*0.3f; }
    lowpass(g.s,7000); loopFade(g.s,0.3f); normalize(g.s,0.3f); return g.s; }
std::vector<float> fire(){ Gen g(3.0f); for(int i=0;i<g.N();i++) g.s[i]=g.noise()*0.3f; lowpass(g.s,900);
    Rng r(5); for(int k=0;k<60;k++){ int o=r.irange(0,g.N()-800); for(int i=0;i<600;i++) g.s[o+i]+=(r.f()*2-1)*env(i/(float)Audio::RATE,0.0002f,0.002f)*1.2f; }
    loopFade(g.s,0.4f); normalize(g.s,0.5f); return g.s; }
std::vector<float> airboat(){ Gen g(2.0f); float ph=0;
    for(int i=0;i<g.N();i++){ float t=(float)i/Audio::RATE; ph+=2*PI*55/Audio::RATE; float saw=std::fmod(ph/(2*PI),1.0f)*2-1;
        float blade=0.5f+0.5f*std::sin(t*2*PI*22); g.s[i]=saw*0.6f+g.noise()*0.5f*blade; }
    lowpass(g.s,1400); loopFade(g.s,0.3f); normalize(g.s,0.7f); return g.s; }
std::vector<float> splash(){ Gen g(0.7f); for(int i=0;i<g.N();i++){ float t=(float)i/Audio::RATE; g.s[i]=g.noise()*env(t,0.01f,0.15f); } lowpass(g.s,3000); highpass(g.s,300); normalize(g.s,0.6f); return g.s; }
std::vector<float> explosion(){ Gen g(2.6f); float ph=0;
    for(int i=0;i<g.N();i++){ float t=(float)i/Audio::RATE; ph+=2*PI*(55*std::exp(-t*2.5f)+25)/Audio::RATE;
        g.s[i]=g.noise()*env(t,0.002f,0.35f)*1.2f+std::sin(ph)*env(t,0.004f,0.5f)*1.4f+g.noise()*(g.rng.f()<0.004f?2.0f:0.0f)*env(t,0.05f,0.6f); }
    lowpass(g.s,1600); normalize(g.s,0.98f); return g.s; }
std::vector<float> bowTwang(){ // gezupfte Sehne + kurzes Zischen
    Gen g(0.5f); float ph=0;
    for(int i=0;i<g.N();i++){ float t=(float)i/Audio::RATE; ph+=2*PI*(120+60*std::exp(-t*30))/Audio::RATE;
        g.s[i]=std::sin(ph)*env(t,0.001f,0.09f)*0.9f + std::sin(ph*3.01f)*env(t,0.001f,0.04f)*0.3f + g.noise()*env(t,0.002f,0.05f)*0.35f; }
    lowpass(g.s,3500); normalize(g.s,0.8f); return g.s;
}
std::vector<float> treeFall(){ Gen g(1.6f); for(int i=0;i<g.N();i++){ float t=(float)i/Audio::RATE; float crack=(t<0.5f)? g.noise()*(g.rng.f()<0.02f?1.5f:0.15f):0; float boom=(t>0.9f)? g.noise()*env(t-0.9f,0.005f,0.18f):0; g.s[i]=crack+boom*1.4f; } lowpass(g.s,1800); normalize(g.s,0.8f); return g.s; }
}

void Audio::init(){
    auto put=[&](int id,const std::vector<float>&f,int c){ bufs[id].cat=c; bufs[id].s.resize(f.size()); for(size_t i=0;i<f.size();i++) bufs[id].s[i]=(int16_t)(clampf(f[i],-1,1)*32000); };
    put(S_SHOT_PISTOL,shot(false),CAT_WEAPONS); put(S_SHOT_RIFLE,shot(true),CAT_WEAPONS);
    put(S_RELOAD,reload(),CAT_WEAPONS); put(S_EMPTY,click(2500,0.06f,0.4f),CAT_WEAPONS);
    put(S_SWING,swing(),CAT_SFX); put(S_HIT_WOOD,hit(180,0.06f,0.4f,2500),CAT_SFX); put(S_HIT_STONE,hit(900,0.05f,0.6f,6000),CAT_SFX); put(S_HIT_FLESH,hit(90,0.05f,0.8f,900),CAT_SFX);
    put(S_STEP_GRASS,step(false),CAT_SFX); put(S_STEP_HARD,step(true),CAT_SFX);
    put(S_PICKUP,tone({{660,1},{990,0.8f}},0.07f),CAT_UI); put(S_CLICK,click(1500,0.04f,0.2f),CAT_UI); put(S_CRAFT,tone({{520,1},{780,1},{1040,0.8f}},0.08f),CAT_UI);
    put(S_BUILD,hit(140,0.09f,0.6f,1800),CAT_SFX); put(S_HURT,growl(170,0.25f,0.6f,1500),CAT_SFX); put(S_EAT,loopNoise(0.4f,1500,300,0.9f,9),CAT_SFX);
    put(S_BANDAGE,loopNoise(0.6f,4000,800,0.8f,6),CAT_SFX);
    put(S_WOLF,howl(),CAT_ANIMALS); put(S_BEAR,growl(70,1.0f,0.7f,700),CAT_ANIMALS); put(S_BOAR,growl(120,0.5f,0.9f,1100),CAT_ANIMALS); put(S_CHICKEN,cluck(),CAT_ANIMALS);
    put(S_TREE_FALL,treeFall(),CAT_SFX); put(S_ROCK_BREAK,hit(400,0.15f,1.0f,3000),CAT_SFX); put(S_SPLASH,splash(),CAT_SFX);
    put(S_DEATH,growl(110,0.8f,0.5f,900),CAT_SFX); put(S_DOOR,hit(220,0.12f,0.3f,1500),CAT_SFX); put(S_EXPLOSION,explosion(),CAT_WEAPONS); put(S_BOW,bowTwang(),CAT_WEAPONS); put(S_ARROW_HIT,hit(320,0.04f,0.7f,3500),CAT_WEAPONS);
    put(S_WIND,loopNoise(6,280,40,0.7f,0.12f),CAT_AMBIENT); put(S_BIRDS,birds(),CAT_AMBIENT); put(S_CRICKETS,crickets(),CAT_AMBIENT);
    put(S_WATER,loopNoise(3,1800,250,0.4f,1.3f),CAT_AMBIENT); put(S_FIRE,fire(),CAT_AMBIENT); put(S_AIRBOAT,airboat(),CAT_VEHICLES);
    ready=true;
}

int Audio::play(int id,float vol,float pitch,float pan,bool loop){
    if(!ready||id<0||id>=S_COUNT) return -1;
    std::lock_guard<std::mutex> lk(mtx);
    int best=-1; float bestV=1e9f;
    for(int i=0;i<40;i++){ if(voices[i].id<0){best=i;break;} if(!voices[i].loop&&voices[i].vol<bestV){bestV=voices[i].vol;best=i;} }
    if(best<0) return -1;
    Voice&v=voices[best]; v.id=id; v.pos=0; v.vol=vol; v.curVol=vol; v.pitch=pitch; v.pan=pan; v.loop=loop; v.gen=++genCounter;
    return best | (v.gen<<8);
}
void Audio::setVoice(int h,float vol,float pitch,float pan){ if(h<0) return; std::lock_guard<std::mutex> lk(mtx); Voice&v=voices[h&255]; if(v.gen!=(h>>8)) return; v.vol=vol; v.pitch=pitch; v.pan=pan; }
void Audio::stop(int h){ if(h<0) return; std::lock_guard<std::mutex> lk(mtx); Voice&v=voices[h&255]; if(v.gen==(h>>8)) v.id=-1; }
void Audio::stopAll(){ std::lock_guard<std::mutex> lk(mtx); for(auto&v:voices) v.id=-1; }

void Audio::mix(int16_t*out,int frames){
    if((int)acc.size()<frames*2) acc.resize(frames*2);
    std::fill(acc.begin(),acc.begin()+frames*2,0.0f);
    {
        std::lock_guard<std::mutex> lk(mtx);
        for(auto&v:voices){ if(v.id<0) continue;
            const Buf&b=bufs[v.id]; int n=(int)b.s.size(); if(n==0){v.id=-1;continue;}
            float catV=master*cat[b.cat];
            for(int i=0;i<frames;i++){
                v.curVol+= (v.vol-v.curVol)*0.002f;  // sanfte Lautstärkeänderung
                float g=v.curVol*catV;
                float l=g*std::min(1.0f,1-v.pan), r=g*std::min(1.0f,1+v.pan);
                int p=(int)v.pos; float fr=(float)(v.pos-p);
                int p2=p+1; if(p2>=n) p2=v.loop?0:p;
                float s=(b.s[p]*(1-fr)+b.s[p2]*fr)/32768.0f;
                acc[i*2]+=s*l; acc[i*2+1]+=s*r;
                v.pos+=v.pitch; if(v.pos>=n){ if(v.loop) v.pos-=n; else { v.id=-1; break; } }
            }
        }
    }
    for(int i=0;i<frames*2;i++){ float x=acc[i]; x=x/(1+std::fabs(x)*0.35f); out[i]=(int16_t)(clampf(x,-1,1)*32000); }
}
