// Raidpines - Gegenstandsdaten
#include "items.h"

static ItemDef makeDefs(int id){
    ItemDef d{"?","",C_RES,1};
    auto R=[&](const char*n,const char*ds,int st){ d.name=n; d.desc=ds; d.cat=C_RES; d.maxStack=st; };
    switch(id){
    case I_WOOD: R("Holz","Baumaterial und Brennstoff.",1000); break;
    case I_STONE: R("Stein","Für Werkzeuge, Öfen und Steinbauten.",1000); break;
    case I_METAL_ORE: R("Eisenerz","Im Brennofen zu Eisen schmelzen.",1000); break;
    case I_COAL: R("Kohle","Guter Brennstoff für den Brennofen.",1000); break;
    case I_METAL: R("Eisen","Geschmolzenes Eisen für Werkzeuge und Eisenbauten.",1000); break;
    case I_FIBER: R("Pflanzenfaser","Daraus wird Stoff hergestellt.",500); break;
    case I_CLOTH: R("Stoff","Für Verbände, Rucksack und Schlafsack.",250); break;
    case I_LEATHER: R("Leder","Von Tieren. Für Rucksack und Eisenschwert.",250); break;
    case I_RAW_MEAT: d={"Rohes Fleisch","Am Lagerfeuer braten! Roh ungesund.",C_FOOD,20}; d.food=8; d.heal=-3; break;
    case I_COOKED_MEAT: d={"Gebratenes Fleisch","Macht satt und heilt etwas.",C_FOOD,20}; d.food=30; d.heal=6; break;
    case I_APPLE: d={"Apfel","Ein frischer Apfel.",C_FOOD,10}; d.food=12; d.heal=2; break;
    case I_CAN_BEANS: d={"Dosenbohnen","Sehr sättigend.",C_FOOD,10}; d.food=35; d.heal=3; break;
    case I_CAN_TUNA: d={"Thunfischdose","Sättigend.",C_FOOD,10}; d.food=30; d.heal=4; break;
    case I_CHOCOLATE: d={"Schokoriegel","Schnelle Energie.",C_FOOD,10}; d.food=18; d.heal=2; break;
    case I_BANDAGE: d={"Verband","Stoppt Blutungen, heilt 15 HP.",C_MED,10}; d.heal=15; break;
    case I_MEDKIT: d={"Medkit","Stoppt Blutungen, heilt 60 HP.",C_MED,5}; d.heal=60; break;
    case I_AMMO_PISTOL: d={"Pistolenmunition","9-mm-Patronen.",C_AMMO,128}; break;
    case I_AMMO_RIFLE: d={"Gewehrmunition","7,62-mm-Patronen.",C_AMMO,120}; break;
    case I_AMMO_SNIPER: d={"Scharfschützenmunition","Schwere Patronen für das Scharfschützengewehr.",C_AMMO,40}; break;
    case I_SNIPER: d={"Scharfschützengewehr","Repetierer mit Zielfernrohr, 5 Schuss, sehr hoher Schaden.",C_GUN,1}; d.gunDmg=95; d.fireDelay=1.35f; d.spread=3.0f; d.recoil=4.0f; d.magSize=5; d.ammo=I_AMMO_SNIPER; d.range=450; d.meleeDmg=10; d.scope=true; break;
    case I_PISTOL: d={"Pistole","Halbautomatisch, 12 Schuss.",C_GUN,1}; d.gunDmg=30; d.fireDelay=0.22f; d.spread=0.9f; d.recoil=1.6f; d.magSize=12; d.ammo=I_AMMO_PISTOL; d.range=120; d.meleeDmg=8; break;
    case I_RIFLE: d={"Sturmgewehr","Vollautomatisch, 30 Schuss.",C_GUN,1}; d.gunDmg=34; d.fireDelay=0.11f; d.spread=1.6f; d.recoil=1.25f; d.magSize=30; d.ammo=I_AMMO_RIFLE; d.automatic=true; d.range=220; d.meleeDmg=10; break;
    case I_ROCK: d={"Stein-Werkzeug","Ein einfacher Stein zum Schlagen und Sammeln.",C_TOOL,1}; d.meleeDmg=10; d.swingTime=0.85f; d.gatherWood=1.0f; d.gatherOre=1.0f; break;
    case I_PICK_WOOD: d={"Holzspitzhacke","Baut Holz, Stein, Kohle und Eisen ab.",C_TOOL,1}; d.meleeDmg=14; d.swingTime=0.8f; d.gatherWood=1.1f; d.gatherOre=1.6f; break;
    case I_PICK_STONE: d={"Steinspitzhacke","Deutlich besserer Abbau.",C_TOOL,1}; d.meleeDmg=18; d.swingTime=0.8f; d.gatherWood=1.3f; d.gatherOre=2.4f; break;
    case I_PICK_IRON: d={"Eisenspitzhacke","Die beste Spitzhacke.",C_TOOL,1}; d.meleeDmg=24; d.swingTime=0.72f; d.gatherWood=1.5f; d.gatherOre=3.4f; break;
    case I_AXE_WOOD: d={"Holzaxt","Fällt Bäume und Holzstapel schneller.",C_TOOL,1}; d.meleeDmg=13; d.swingTime=0.8f; d.gatherWood=2.6f; d.gatherOre=0.6f; break;
    case I_AXE_STONE: d={"Steinaxt","Fällt Bäume deutlich schneller.",C_TOOL,1}; d.meleeDmg=17; d.swingTime=0.78f; d.gatherWood=3.8f; d.gatherOre=0.8f; break;
    case I_AXE_IRON: d={"Eisenaxt","Die schnellste Axt.",C_TOOL,1}; d.meleeDmg=23; d.swingTime=0.7f; d.gatherWood=5.2f; d.gatherOre=1.0f; break;
    case I_SWORD_WOOD: d={"Holzschwert","Leichte Nahkampfwaffe.",C_MELEE,1}; d.meleeDmg=22; d.swingTime=0.6f; d.range=2.3f; d.gatherWood=0.5f; d.gatherOre=0.3f; break;
    case I_SWORD_STONE: d={"Steinschwert","Solide Nahkampfwaffe.",C_MELEE,1}; d.meleeDmg=33; d.swingTime=0.6f; d.range=2.4f; d.gatherWood=0.6f; d.gatherOre=0.4f; break;
    case I_SWORD_IRON: d={"Eisenschwert","Starke Nahkampfwaffe.",C_MELEE,1}; d.meleeDmg=48; d.swingTime=0.55f; d.range=2.5f; d.gatherWood=0.7f; d.gatherOre=0.5f; break;
    case I_HAMMER_STONE: d={"Steinhammer","Zum Bauen: Fundament, Wand, Fenster, Türrahmen, Decke, Treppe in Holz, Stein oder Eisen.",C_BUILD,1}; d.meleeDmg=12; d.swingTime=0.8f; break;
    case I_CAMPFIRE: d={"Lagerfeuer","Brät Fleisch. Braucht Holz.",C_DEPLOY,5}; break;
    case I_FURNACE: d={"Brennofen","Schmilzt Eisenerz. Braucht Holz oder Kohle.",C_DEPLOY,3}; break;
    case I_WOODBOX: d={"Holzkiste","Lager mit 18 Plätzen.",C_DEPLOY,5}; break;
    case I_SLEEPBAG: d={"Schlafsack","Neuer Startpunkt nach dem Tod.",C_DEPLOY,3}; break;
    case I_DOOR: d={"Holztür","In einen Türrahmen setzen.",C_DEPLOY,5}; break;
    case I_BACKPACK: d={"Rucksack","Ausrüsten: +12 Inventarplätze.",C_EQUIP,1}; break;
    case I_ARMOR_LEATHER: d={"Lederrüstung","Leichter Schutz: -20 % Schaden.",C_ARMOR,1}; d.armor=0.20f; break;
    case I_ARMOR_WOOD: d={"Holzrüstung","Mittlerer Schutz: -35 % Schaden.",C_ARMOR,1}; d.armor=0.35f; break;
    case I_ARMOR_IRON: d={"Eisenrüstung","Starker Schutz: -55 % Schaden.",C_ARMOR,1}; d.armor=0.55f; break;
    case I_FAT: R("Tierfett","Von Tieren. Wichtig für C4.",250); break;
    case I_ARROW: d={"Pfeil","Munition für den Bogen. Steckt nach dem Schuss oft noch im Ziel und kann wieder aufgesammelt werden.",C_AMMO,64}; break;
    case I_BOW: d={"Bogen","Leise Fernwaffe. Pfeile fliegen im Bogen – weiter weg höher zielen.",C_GUN,1}; d.gunDmg=48; d.fireDelay=0.9f; d.spread=1.1f; d.recoil=0.8f; d.magSize=1; d.ammo=I_ARROW; d.range=160; d.meleeDmg=8; break;
    case I_C4: d={"C4","Sprengladung: an ein Bauteil heften, zerstört es nach 10 Sekunden.",C_EXPLOSIVE,5}; break;
    }
    return d;
}

const ItemDef& itemDef(int id){
    static std::vector<ItemDef> defs;
    if(defs.empty()) for(int i=0;i<ITEM_COUNT;i++) defs.push_back(makeDefs(i));
    if(id<0||id>=ITEM_COUNT) id=0;
    return defs[id];
}

const std::vector<Recipe>& recipes(){
    static std::vector<Recipe> r = {
        {I_CLOTH,1,1.5f,{{I_FIBER,6}},"Grundlagen"},
        {I_BANDAGE,1,2.5f,{{I_CLOTH,2}},"Medizin"},
        {I_MEDKIT,1,5.0f,{{I_BANDAGE,3},{I_CLOTH,2}},"Medizin"},
        {I_PICK_WOOD,1,4.0f,{{I_WOOD,40}},"Werkzeuge"},
        {I_PICK_STONE,1,6.0f,{{I_WOOD,25},{I_STONE,50}},"Werkzeuge"},
        {I_PICK_IRON,1,8.0f,{{I_WOOD,30},{I_METAL,30}},"Werkzeuge"},
        {I_AXE_WOOD,1,4.0f,{{I_WOOD,40}},"Werkzeuge"},
        {I_AXE_STONE,1,6.0f,{{I_WOOD,25},{I_STONE,45}},"Werkzeuge"},
        {I_AXE_IRON,1,8.0f,{{I_WOOD,30},{I_METAL,25}},"Werkzeuge"},
        {I_HAMMER_STONE,1,4.0f,{{I_WOOD,20},{I_STONE,30}},"Werkzeuge"},
        {I_SWORD_WOOD,1,4.0f,{{I_WOOD,50}},"Waffen"},
        {I_SWORD_STONE,1,6.0f,{{I_WOOD,30},{I_STONE,60},{I_CLOTH,2}},"Waffen"},
        {I_SWORD_IRON,1,9.0f,{{I_WOOD,20},{I_METAL,45},{I_LEATHER,3}},"Waffen"},
        {I_BOW,1,6.0f,{{I_WOOD,80},{I_FIBER,30},{I_LEATHER,2}},"Waffen"},
        {I_ARROW,5,3.0f,{{I_WOOD,15},{I_STONE,10},{I_FIBER,5}},"Waffen"},
        {I_AMMO_PISTOL,6,4.0f,{{I_METAL,6},{I_COAL,8}},"Waffen"},
        {I_AMMO_RIFLE,6,5.0f,{{I_METAL,10},{I_COAL,12}},"Waffen"},
        {I_AMMO_SNIPER,3,6.0f,{{I_METAL,15},{I_COAL,20}},"Waffen"},
        {I_ARMOR_LEATHER,1,6.0f,{{I_LEATHER,15},{I_CLOTH,6}},"Rüstung"},
        {I_ARMOR_WOOD,1,8.0f,{{I_WOOD,150},{I_LEATHER,6},{I_CLOTH,4}},"Rüstung"},
        {I_ARMOR_IRON,1,12.0f,{{I_METAL,80},{I_LEATHER,10},{I_CLOTH,6}},"Rüstung"},
        {I_C4,1,30.0f,{{I_FAT,40},{I_METAL,100},{I_COAL,150},{I_CLOTH,20},{I_LEATHER,10}},"Sprengstoff"},
        {I_CAMPFIRE,1,3.0f,{{I_WOOD,30},{I_STONE,10}},"Lager"},
        {I_FURNACE,1,8.0f,{{I_STONE,120},{I_WOOD,30}},"Lager"},
        {I_WOODBOX,1,4.0f,{{I_WOOD,60}},"Lager"},
        {I_SLEEPBAG,1,4.0f,{{I_CLOTH,20}},"Lager"},
        {I_DOOR,1,5.0f,{{I_WOOD,80}},"Lager"},
        {I_BACKPACK,1,6.0f,{{I_CLOTH,12},{I_LEATHER,6}},"Ausrüstung"},
    };
    return r;
}

ItemStack rollLoot(int table, Rng&rng){
    struct E{ItemId id; int w; int mn,mx;};
    static const std::vector<E> T[4]={
        {{I_APPLE,14,1,3},{I_CAN_BEANS,10,1,2},{I_CAN_TUNA,10,1,2},{I_CHOCOLATE,8,1,2},{I_BANDAGE,10,1,2},{I_CLOTH,8,3,8},
         {I_AMMO_PISTOL,10,6,18},{I_AMMO_RIFLE,3,5,12},{I_ARMOR_LEATHER,3,1,1},{I_PISTOL,5,1,1},{I_MEDKIT,4,1,1},{I_METAL,5,8,20},{I_PICK_STONE,3,1,1},{I_AXE_STONE,3,1,1},{I_BOW,3,1,1},{I_ARROW,6,4,12},{I_SWORD_STONE,2,1,1},{I_BACKPACK,2,1,1}},
        {{I_RIFLE,6,1,1},{I_SNIPER,3,1,1},{I_AMMO_SNIPER,6,2,6},{I_PISTOL,8,1,1},{I_AMMO_RIFLE,14,10,30},{I_ARMOR_WOOD,2,1,1},{I_ARMOR_IRON,1,1,1},{I_AMMO_PISTOL,12,10,24},{I_MEDKIT,7,1,1},{I_METAL,14,15,40},{I_COAL,6,10,25},
         {I_PICK_IRON,3,1,1},{I_AXE_IRON,2,1,1},{I_SWORD_IRON,2,1,1},{I_BACKPACK,4,1,1},{I_CAN_BEANS,6,1,2},{I_BANDAGE,8,1,3}},
        {{I_CAN_BEANS,14,1,3},{I_CAN_TUNA,14,1,3},{I_CHOCOLATE,14,1,3},{I_APPLE,6,1,2},{I_BANDAGE,10,1,2},{I_AMMO_PISTOL,10,8,20},{I_MEDKIT,5,1,1},{I_PISTOL,4,1,1}},
        {{I_APPLE,20,1,3},{I_CAN_BEANS,8,1,1},{I_CLOTH,12,2,6},{I_WOOD,10,20,50},{I_BANDAGE,8,1,1},{I_AMMO_PISTOL,6,4,10},{I_METAL,6,5,12}},
    };
    const auto&t=T[table&3]; int sum=0; for(auto&e:t) sum+=e.w;
    int r=(int)(rng.f()*sum); for(auto&e:t){ if(r<e.w){ ItemStack s; s.id=e.id; s.count=(int16_t)rng.irange(e.mn,e.mx); if(itemDef(e.id).cat==C_GUN) s.ammo=(int16_t)rng.irange(0,itemDef(e.id).magSize/2); return s; } r-=e.w; }
    ItemStack s; s.id=I_APPLE; s.count=1; return s;
}

int Inventory::count(int id)const{ int c=0; for(int i=0;i<usable();i++) if(slot[i].id==id) c+=slot[i].count; return c; }
int Inventory::add(int id,int n,int ammo){
    const ItemDef&d=itemDef(id); int U=usable();
    for(int i=0;i<U&&n>0;i++) if(slot[i].id==id&&slot[i].count<d.maxStack){ int k=std::min(n,d.maxStack-slot[i].count); slot[i].count+=k; n-=k; }
    for(int i=0;i<U&&n>0;i++) if(slot[i].empty()){ int k=std::min(n,d.maxStack); slot[i].id=(uint16_t)id; slot[i].count=(int16_t)k; slot[i].ammo=(int16_t)ammo; n-=k; }
    return n;
}
bool Inventory::remove(int id,int n){
    if(count(id)<n) return false;
    for(int i=usable()-1;i>=0&&n>0;i--) if(slot[i].id==id){ int k=std::min(n,(int)slot[i].count); slot[i].count-=k; n-=k; if(slot[i].count<=0) slot[i].clear(); }
    return true;
}
bool Inventory::canAfford(const Recipe&r)const{ for(auto&c:r.cost) if(count(c.first)<c.second) return false; return true; }

int Container::add(int id,int n,int ammo){
    const ItemDef&d=itemDef(id);
    for(auto&s:slots) if(n>0&&s.id==id&&s.count<d.maxStack){ int k=std::min(n,d.maxStack-s.count); s.count+=k; n-=k; }
    for(auto&s:slots) if(n>0&&s.empty()){ int k=std::min(n,d.maxStack); s.id=(uint16_t)id; s.count=(int16_t)k; s.ammo=(int16_t)ammo; n-=k; }
    return n;
}
