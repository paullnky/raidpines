// Raidpines - prozedurale Modelle
#pragma once
#include "render.h"
#include "items.h"
#include "world.h"

enum BuildPartType { BP_FOUNDATION=0, BP_WALL, BP_WINDOW, BP_DOORWAY, BP_FLOOR, BP_STAIRS, BP_DOOR, BP_COUNT };
enum BuildMat { M_WOOD=0, M_STONE, M_METAL, M_COUNT };
enum DeployType { D_CAMPFIRE=0, D_FURNACE, D_BOX, D_SLEEPBAG, D_LOOTBAG, D_COUNT };
enum AnimalType { A_WOLF=0, A_BEAR, A_BOAR, A_CHICKEN, A_COUNT };

const char* partName(int t);
const char* matName(int m);
void partCost(int type,int mat,std::vector<std::pair<ItemId,int>>&out);
// lokale Kollisionsboxen eines Bauteils (vor Drehung/Verschiebung)
void partBoxes(int type,std::vector<std::pair<vec3,vec3>>&out);

struct AnimalModel { Mesh body, leg; vec3 legPos[4]; int legCount=4; float legLen=0.6f; float radius=0.5f, height=1.0f; };

struct Models {
    Mesh prop[P_COUNT][2];
    Mesh item[ITEM_COUNT];
    AnimalModel animal[A_COUNT];
    Mesh part[BP_COUNT][M_COUNT];
    Mesh deploy[D_COUNT];
    Mesh arm, grass, muzzleFlash, airboat, airboatFan;
    Mesh pTorso, pHead, pArm, pLeg;   // Spielermodell (Drehpunkte: Hüfte/Schulter oben)
    vec3 muzzle[ITEM_COUNT];
    void build();
    void destroy();
};

void buildItemMesh(int id, MeshBuilder&mb);
