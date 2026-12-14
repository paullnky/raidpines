// Raidpines - Feste Spielwelt: Gelände, Wasser, Straßen, Gebäude, Vegetation
#pragma once
#include "mathx.h"
#include "render.h"
#include <vector>

static const float WORLD_SIZE = 1024.0f;
static const float HM_CELL = 2.0f;
static const int   HM_N = 513;              // Gitterpunkte pro Achse
static const float CHUNK_SIZE = 64.0f;
static const int   CHUNKS = 16;

enum PropType : uint8_t {
    P_PINE=0, P_LEAFTREE, P_DEADTREE, P_BUSH, P_BOULDER,
    P_NODE_STONE, P_NODE_IRON, P_NODE_COAL, P_NODE_WOOD, P_PLANT_FIBER,
    P_COUNT
};
bool propIsNode(int t);

struct Prop {
    uint8_t type; uint8_t variant=0; bool alive=true;
    float x,y,z,rot,scale;
    float hp=100, maxHp=100;
    float respawnTimer=0;
    int chunk=0;
};

struct AABB { vec3 mn, mx; uint8_t kind=0; }; // kind 0=Gebäude 1=Brücke 2=Fels

enum BuildingType { B_HOUSE=0, B_HOUSE_RUIN, B_SHACK, B_WAREHOUSE, B_GASSTATION, B_CONTAINER, B_CABIN, B_COUNT };
struct Building { int type; float x,z; int rot; float groundY; float w,d; };

struct LootSpawn { vec3 pos; int table; int building; };

struct RoadSample { vec3 c; vec3 n; bool bridge; float waterY; };
struct Road { std::vector<vec2> pts; std::vector<RoadSample> s; };
struct River { std::vector<vec2> pts; std::vector<float> level; float width; };
struct Lake { float x,z,r,level; };

struct Chunk {
    int cx, cz; vec3 bmin, bmax;
    Mesh terrain[3]; Mesh water; Mesh statics;
    bool hasWater=false;
    int lod=-1, prevLod=-1; float fade=1.0f;
    std::vector<int> props;      // Indizes in World::props
    std::vector<int> colliders;  // Indizes in World::boxes
    std::vector<int> loot;       // Indizes in World::lootSpawns
};

struct RayHit {
    enum Kind { NONE=0, TERRAIN, STATIC, PROP, WATER } kind=NONE;
    float dist=0; vec3 point, normal; int index=-1;
};

class World {
public:
    std::vector<float> hm;       // Höhenkarte
    std::vector<float> wl;       // Wasserstand (Meer=0, Fluss/See eigene Höhe)
    std::vector<uint8_t> surf;   // Oberflächenkennung (für Farbe, Gras, Schritte)
    std::vector<Prop> props;
    std::vector<AABB> boxes;
    std::vector<Building> buildings;
    std::vector<LootSpawn> lootSpawns;
    std::vector<Road> roads;
    std::vector<River> rivers;
    std::vector<Lake> lakes;
    std::vector<vec3> spawnPoints; // Strandspawns
    Chunk chunks[CHUNKS*CHUNKS];
    Mesh ocean;

    void generate();             // erzeugt die feste Karte (deterministisch)
    void buildMeshes();          // GPU-Meshes erzeugen (nach GL-Init)
    void destroyMeshes();

    float height(float x,float z) const;          // Gelände
    float waterLevel(float x,float z) const;
    vec3  normal(float x,float z) const;
    int   surface(float x,float z) const;         // 0 Gras 1 Erde 2 Fels 3 Sand 4 Schnee 5 Straße 6 Wald 7 Kies
    float forestMask(float x,float z) const;
    float groundHeight(float x,float z,float footY,float stepUp=0.6f) const; // inkl. Kollisionsboxen
    bool  raycast(const vec3&o,const vec3&d,float maxDist,RayHit&hit,bool includeProps=true) const;
    void  collideCircle(vec3&pos,float radius,float height) const;          // schiebt Spieler/Tiere aus Hindernissen
    int   chunkIndex(float x,float z) const { int cx=(int)clampf(x/CHUNK_SIZE,0,CHUNKS-1), cz=(int)clampf(z/CHUNK_SIZE,0,CHUNKS-1); return cz*CHUNKS+cx; }
    void  propsNear(float x,float z,float r,std::vector<int>&out) const;
    float distToRoad(float x,float z) const;

private:
    float baseHeight(float x,float z) const;
    vec3  terrainColor(float x,float z,float h,const vec3&n,int s) const;
    void  carveLake(const Lake&l);
    void  carveRiver(River&r);
    void  buildRoad(Road&r);
    void  addBuilding(int type,float x,float z,int rot);
    void  placeProps();
    void  genBuildingGeometry(const Building&b,MeshBuilder*mb,std::vector<AABB>*cols,std::vector<vec3>*loot) const;
    void  buildChunkMeshes(Chunk&c);
    float hmAt(int i,int j) const { i=std::max(0,std::min(HM_N-1,i)); j=std::max(0,std::min(HM_N-1,j)); return hm[j*HM_N+i]; }
    std::vector<uint8_t> roadMask; // 0..255 Nähe zur Straße
};
