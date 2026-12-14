// Raidpines - Sound: Synthese, Mixer, Lautstärke-Kategorien
#pragma once
#include <vector>
#include <mutex>
#include <cstdint>

enum SoundId {
    S_SHOT_PISTOL=0, S_SHOT_RIFLE, S_RELOAD, S_EMPTY, S_SWING, S_HIT_WOOD, S_HIT_STONE, S_HIT_FLESH,
    S_STEP_GRASS, S_STEP_HARD, S_PICKUP, S_CLICK, S_CRAFT, S_BUILD, S_HURT, S_EAT, S_BANDAGE,
    S_WOLF, S_BEAR, S_BOAR, S_CHICKEN, S_TREE_FALL, S_ROCK_BREAK, S_SPLASH, S_DEATH, S_DOOR, S_EXPLOSION, S_BOW, S_ARROW_HIT,
    S_WIND, S_BIRDS, S_CRICKETS, S_WATER, S_FIRE, S_AIRBOAT, S_COUNT
};
enum SoundCat { CAT_WEAPONS=0, CAT_SFX, CAT_ANIMALS, CAT_AMBIENT, CAT_VEHICLES, CAT_UI, CAT_COUNT };
const char* soundCatName(int c);

class Audio {
public:
    static const int RATE=44100;
    float master=0.8f, cat[CAT_COUNT]={0.9f,0.8f,0.85f,0.6f,0.8f,0.7f};
    void init();                         // erzeugt alle Klänge
    int  play(int id,float vol=1,float pitch=1,float pan=0,bool loop=false);
    void setVoice(int handle,float vol,float pitch,float pan);
    void stop(int handle);
    void stopAll();
    void mix(int16_t*out,int frames);    // vom Audio-Thread aufgerufen
    bool ready=false;
private:
    struct Buf { std::vector<int16_t> s; int cat; };
    struct Voice { int id=-1; double pos=0; float vol=0, pitch=1, pan=0; bool loop=false; int gen=0; float curVol=0; };
    Buf bufs[S_COUNT];
    Voice voices[40];
    int genCounter=1;
    std::mutex mtx;
    std::vector<float> acc;
};
extern Audio g_audio;
