// Raidpines - Spiel
#pragma once
#include "world.h"
#include "models.h"
#include "scene.h"
#include "items.h"
#include "ui.h"
#include "audio.h"
#include "perf.h"
#include <string>
#include "net.h"

#define RAIDPINES_VERSION "0.2.0"

enum Screen { SC_MAIN=0, SC_SETTINGS, SC_MANUAL, SC_PLAY, SC_INVENTORY, SC_CONTAINER, SC_PAUSE, SC_DEAD, SC_MAP,
              SC_NEWGAME, SC_LOBBY, SC_LOADING, SC_KEYPAD, SC_KEYBOARD };

struct Settings {
    int preset=1;            // 0 Niedrig 1 Mittel 2 Hoch 3 Ultra 4 Benutzerdefiniert
    float renderScale=85;    // 50..100 %
    float viewDist=320;      // m
    int grass=2, detail=2, water=1, clouds=1, shadows=1;
    float lodScale=1.0f;
    int fpsLimit=1;          // 0=30 1=60 2=unbegrenzt
    float fov=75, sens=1.0f, uiScale=1.0f; bool invertY=false;
    bool showFps=true, showPerf=false;
    std::string playerName="Überlebender";
    float vol[7]={80,90,80,85,60,80,70}; // Gesamt, Waffen, Effekte, Tiere, Umgebung, Fahrzeuge, Menü
    void applyPreset(int p);
};

struct Player {
    vec3 pos; vec3 vel; float yaw=0, pitch=0;
    bool onGround=false, swimming=false; float hp=100, hunger=100; bool bleeding=false; float bleedT=0;
    float healPool=0; float regenT=0, starveT=0;
    Inventory inv; int active=0;
    float swingT=0, fireCd=0, reloadT=0; bool reloading=false, swingHitDone=true;
    float recoil=0, bob=0, stepAcc=0, hurtFlash=0, useT=0;
    int boat=-1; bool alive=true; bool aiming=false;
    float lastStepSound=0;
};

struct Animal {
    int type=0; vec3 pos, home; float yaw=0; float hp=100, maxHp=100;
    int state=0; float stateT=0, attackCd=0, anim=0, speed=0, soundT=0, aggroT=0, chaseT=0;
    vec3 target; bool dead=false; float corpseT=0; int meat=0, leather=0, fat=0; uint16_t netId=0; float hitT=0;
};
enum { AS_IDLE=0, AS_WANDER, AS_CHASE, AS_FLEE, AS_DEAD };

struct GroundItem { ItemStack st; vec3 pos; float rot=0; int spawn=-1; float life=0; uint32_t id=0; };
struct Deployable { int type; vec3 pos; float rot=0; Container cont; bool on=false; float prog=0, fuel=0; float life=0; int fireVoice=-1; uint32_t id=0; };
struct Part { uint8_t type=0, mat=0, rot=0; vec3 pos; bool open=false; int gx=0,gz=0; uint32_t id=0; int code=-1; std::vector<std::string> auth; std::string owner; };
struct Arrow { vec3 pos, vel; float life=0; float dmg=0; bool local=false, stuck=false, intact=true; };
struct C4Charge { vec3 pos; uint32_t partId; float t; };
struct RemotePlayer { int id; std::string name; vec3 pos, tpos; float yaw=0, pitch=0, tyaw=0; int held=0; int armor=0; float hp=100; bool alive=true; float anim=0, speed=0; float swing=0; bool inBoat=false; };
struct Boat { vec3 pos; float yaw=0, speed=0, fan=0; float steer=0; int voice=-1; };
struct Notice { std::string text; float t; Col c; };

class Game {
public:
    Renderer r; World world; Models models; Scene scene; UI ui; PerfMonitor perf;
    Settings set; Screen screen=SC_MAIN, prevScreen=SC_MAIN;
    Player pl; std::vector<Animal> animals; std::vector<GroundItem> ground; std::vector<Deployable> deploys; std::vector<Part> parts; std::vector<Boat> boats;
    std::vector<float> lootTimer; std::vector<int> lootItem; // je Lootpunkt
    std::vector<Particle> particles; std::vector<Notice> notices;
    std::vector<AABB> partBoxes; std::vector<int> partBoxOwner;
    std::vector<C4Charge> charges; std::vector<Arrow> arrows; std::vector<RemotePlayer> remotes;
    float timeOfDay=0.32f, playTime=0; bool hasSave=false, inGame=false;
    uint32_t worldSeed=1; std::string seedText; int worldSize=1536; bool worldReady=false;
    Net net; uint32_t nextId=1;
    int pxW=1280, pxH=720; GLuint screenFbo=0;
    float frameDt=0.016f;

    bool init();                 // nach GL-Kontext
    void onContextLost();        // GL-Objekte ungültig
    void onContextRestored();
    void frame(float dt);        // Update + Zeichnen
    void setScreenSize(int w,int h){ pxW=w; pxH=h; }
    void onBack(); int swapInterval()const;
    void save(); bool load();
    void onPause(){ if(inGame&&pl.alive&&net.role!=Net::CLIENT) save(); saveSettings(); g_audio.stopAll(); ambient[0]=ambient[1]=ambient[2]=ambient[3]=-1; for(auto&b:boats) b.voice=-1; for(auto&d:deploys) d.fireVoice=-1; }

    // Eingabe (Pixelkoordinaten)
    void touchDown(int id,float x,float y); void touchMove(int id,float x,float y); void touchUp(int id,float x,float y);
    // Desktop/Test: direkte Steuerung
    vec2 moveInput, lookInput; bool attackHeld=false;

private:
    bool glReady=false; GLuint iconFbo=0, mapTex=0;
    int ambient[4]={-1,-1,-1,-1};
    // Steuerung
    int moveTouch=-1, lookTouch=-1; vec2 stickCenter, stickPos; bool jumpReq=false, attackReq=false;
    int selSlot=-1, selRecipe=0; float craftScroll=0, manualScroll=0, settingsScroll=0; int settingsTab=0; int manualPage=0;
    int openDeploy=-1; int selContSlot=-1;
    struct CraftJob { int recipe; float t; }; std::vector<CraftJob> craftQueue;
    int buildType=BP_FOUNDATION, buildMat=M_WOOD, placeRot=0; bool ghostValid=false; Part ghost; bool ghostIsDeploy=false; vec3 ghostDeployPos; int ghostDoorTarget=-1;
    std::string prompt; int promptKind=0, promptIndex=-1;
    float hitMarker=0, spawnTimer=0, autosaveT=0, menuCam=0;
    // neues Spiel / Mehrspieler / Eingaben
    bool newGameMulti=false; int newGameSize=1; std::string seedInput; int loadingStep=0; bool loadFromSave=false; bool joining=false;
    std::string kbText; int kbTarget=0; Screen kbReturn=SC_MAIN; int kbMaxLen=16; bool kbNumeric=false;
    std::string keypadText; int keypadPart=-1; bool keypadSetMode=false; Screen keypadReturn=SC_PLAY;
    float holdT=0; int holdTouch=-1;
    float netSendT=0, animalSyncT=0, timeSyncT=0; bool helloSent=false; std::string joinIp; float lobbyRefresh=0;
    Rng rng{4242};

    // Kern
    void startNewGame(); void beginWorld(uint32_t seed,int size,bool fromSave); void finishWorldLoad(); void respawn(bool bag); void loadSettings(); void saveSettings(); void applySettings();
    void buildIcons(); void buildMapTexture(); void uploadWaterDepth();
    void update(float dt); void updatePlayer(float dt); void updateCamera(vec3&eye,vec3&fwd);
    void updateAnimals(float dt); void spawnAnimals(float dt); void updateBoats(float dt);
    void updateWorldState(float dt); void updateDeployables(float dt); void updateCrafting(float dt);
    void updateAmbient(float dt); void updateParticles(float dt); void updateC4(float dt); void updateArrows(float dt); void renderArrows(); void hitRemote(int idx,float dmg,const vec3&at,bool head);
    void render(); void renderWorld(const vec3&eye,const vec3&fwd); void renderEntities(); void renderViewmodel(const vec3&eye,const vec3&fwd);
    void setupEnvironment();
    // Aktionen
    void primaryAction(); void doMelee(); void doShoot(); void reload(); void useItem(int slot); void interact();
    void findPrompt(const vec3&eye,const vec3&fwd);
    bool rayAll(const vec3&o,const vec3&d,float maxDist,RayHit&h,int&animal,int&part,int&dep,int&gitem,int&boat);
    void damageAnimal(int i,float dmg,const vec3&from);
    void damagePlayer(float dmg,bool canBleed);
    void gather(int propIdx,const ItemDef&tool,const vec3&at);
    void giveItem(int id,int n,int ammo=0,bool notify=true);
    void dropStack(const ItemStack&s,const vec3&at);
    void die(); void explode(const vec3&p,uint32_t partId);
    float armorFactor()const;
    uint32_t newId(){ return nextId++; }
    int partById(uint32_t id)const; int depById(uint32_t id)const; int groundById(uint32_t id)const;
    // Bauen
    void computeGhost(const vec3&eye,const vec3&fwd); void placeGhost(); void rebuildPartBoxes(); bool partAt(int type,const vec3&pos,float tol=0.2f);
    float supportTopAt(int gx,int gz,float nearY,bool&found);
    void demolishAimed();
    // Physik
    void collideAll(vec3&pos,float radius,float height,bool isPlayer);
    float groundAt(float x,float z,float footY);
    // Effekte
    void emit(const vec3&p,const vec3&col,int n,float speed,float size,float life,float grav=4,float alpha=0.9f,float grow=0.5f);
    void notify(const std::string&s,Col c=Col(0.95f,0.92f,0.8f));
    void sound3D(int id,const vec3&p,float vol=1,float pitch=1);
    // Oberfläche
    void drawHUD(); void drawNewGame(); void drawLobby(); void drawLoading(); void drawKeypad(); void drawKeyboard(); void drawRemoteNames();
    void openKeyboard(int target,const std::string&init,int maxLen,bool numeric,Screen ret);
    void renderPlayers(); void drawInventory(); void drawContainer(); void drawMainMenu(); void drawSettings(); void drawManual(); void drawPause(); void drawDead(); void drawMap(); void drawPerf();
    void drawSlot(float x,float y,float s,ItemStack&st,bool sel,bool hot=false);
    void drawCrafting(float x,float y,float w,float h);
    bool slotTap(ItemStack*arr,int idx,float x,float y,float s,int base);
    void handleControls(float dt);
    std::string fmtCost(const std::vector<std::pair<ItemId,int>>&c);
    // Mehrspieler (game_net.cpp)
    void netUpdate(float dt); void netHandle(int peer,const NetMsg&m); void sendFullState(int peer);
    void netSendPlayer(); void netSendAnimals();
    void netProp(int idx); void netGround(const GroundItem&g,bool add); void netPart(const Part&p,bool add); void netDeploy(const Deployable&d,bool add); void netContainer(const Deployable&d);
    void netGive(int peer,int item,int count,int ammo);
    bool isClient()const{ return net.role==Net::CLIENT; } bool isHost()const{ return net.role==Net::HOST; }
    void leaveGame();
};
