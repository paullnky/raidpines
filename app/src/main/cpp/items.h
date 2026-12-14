// Raidpines - Gegenstände, Rezepte, Inventar
#pragma once
#include <vector>
#include <cstdint>
#include "mathx.h"

enum ItemId : uint16_t {
    I_NONE=0,
    // Rohstoffe
    I_WOOD, I_STONE, I_METAL_ORE, I_COAL, I_METAL, I_FIBER, I_CLOTH, I_LEATHER,
    // Nahrung
    I_RAW_MEAT, I_COOKED_MEAT, I_APPLE, I_CAN_BEANS, I_CAN_TUNA, I_CHOCOLATE,
    // Medizin
    I_BANDAGE, I_MEDKIT,
    // Munition + Waffen
    I_AMMO_PISTOL, I_AMMO_RIFLE, I_PISTOL, I_RIFLE,
    // Werkzeuge + Nahkampf
    I_ROCK, I_PICK_WOOD, I_PICK_STONE, I_PICK_IRON, I_AXE_WOOD, I_AXE_STONE, I_AXE_IRON, I_SWORD_WOOD, I_SWORD_STONE, I_SWORD_IRON, I_HAMMER_WOOD, I_HAMMER_STONE,
    // Platzierbares
    I_CAMPFIRE, I_FURNACE, I_WOODBOX, I_SLEEPBAG, I_DOOR,
    // Ausrüstung
    I_BACKPACK,
    ITEM_COUNT
};

enum ItemCat : uint8_t { C_RES, C_FOOD, C_MED, C_AMMO, C_GUN, C_TOOL, C_MELEE, C_BUILD, C_DEPLOY, C_EQUIP };

struct ItemDef {
    const char* name; const char* desc; ItemCat cat; int maxStack;
    float food=0, heal=0;                 // Sättigung, Heilung
    float meleeDmg=0, swingTime=0.8f, range=2.0f;
    float gatherWood=0, gatherOre=0;      // Abbau-Stärke
    float gunDmg=0, fireDelay=0, spread=0, recoil=0; int magSize=0; ItemId ammo=I_NONE; bool automatic=false;
};
const ItemDef& itemDef(int id);

struct ItemStack { uint16_t id=I_NONE; int16_t count=0; int16_t ammo=0; void clear(){id=I_NONE;count=0;ammo=0;} bool empty()const{return id==I_NONE||count<=0;} };

struct Recipe { ItemId out; int outCount; float time; std::vector<std::pair<ItemId,int>> cost; const char* group; };
const std::vector<Recipe>& recipes();

// Lootlisten: 0 Haus, 1 Lager/Industrie, 2 Tankstelle, 3 Straßenrand
ItemStack rollLoot(int table, Rng&rng);

struct Inventory {
    static const int HOTBAR=6, MAIN=18, PACK=12, TOTAL=HOTBAR+MAIN+PACK;
    ItemStack slot[TOTAL];
    ItemStack backpack;      // Ausrüstungsplatz
    bool hasPack()const{return !backpack.empty();}
    int usable()const{return HOTBAR+MAIN+(hasPack()?PACK:0);}
    int count(int id)const;
    int add(int id,int n,int ammo=0);       // gibt Rest zurück, der nicht passte
    bool remove(int id,int n);
    bool canAfford(const Recipe&r)const;
    void clearAll(){ for(auto&s:slot) s.clear(); backpack.clear(); }
};

// Container (Kiste, Ofen, Lagerfeuer, Beutel)
struct Container { std::vector<ItemStack> slots; int add(int id,int n,int ammo=0); };
