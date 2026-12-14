// Raidpines - Szenen-Renderer: LOD, Sichtbarkeits-Culling, Instancing, Gras
#pragma once
#include "world.h"
#include "models.h"

struct SceneSettings {
    float viewDist=320;      // Sichtweite in m
    float lodScale=1.0f;     // >1 = Details länger sichtbar
    int grass=2;             // 0 aus, 1 wenig, 2 mittel, 3 viel
    float propDist=160;      // Kleinzeug (Büsche, Pflanzen, Nodes)
};

class Scene {
public:
    World* world=nullptr; Models* models=nullptr; Renderer* r=nullptr;
    SceneSettings set;
    int visibleChunks=0;
    void update(float dt,const vec3&cam);
    void drawOpaque(const vec3&cam);   // im Schattendurchgang nur Schattenwerfer in Reichweite
    void drawWater(const vec3&cam);
private:
    std::vector<InstData> inst[P_COUNT][2];
    std::vector<InstData> grassInst; float gcx=-1e9f, gcz=-1e9f; int gDensity=-1;
    void rebuildGrass(const vec3&cam);
    std::vector<int> visible;
};
