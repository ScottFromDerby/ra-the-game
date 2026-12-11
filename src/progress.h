#pragma once
#include "wasm4.h"
#include "mapdata.h"

//  Player progress

enum
{
    NUM_INVENTORY_ITEMS = 16
};

enum InventoryItemType
{
    INV_None,
    INV_Shield,
    INV_Sword,
    INV_Book,
    INV_Gameboy,
};

struct PlayerProgress
{
    //  NB. merge into savedata?
    bool bHasVisitedOtherScreens;
    u8 musicBoxState;
    enum InventoryItemType inventoryItems[NUM_INVENTORY_ITEMS];
    bool visited[WORLD_MAX_X*WORLD_MAX_Y];
};

struct SaveData
{
    u32 magic;          //  SAVE_MAGIC (see progress.c); anything else means "no save"
    u16 version;        //  SAVE_VERSION when written
    u8 worldX;
    u8 worldY;
    int playerX;
    int playerY;
    
    int coins;
    int hearts;
    int maxHearts;

    struct PlayerProgress progress;
};

_Static_assert(sizeof(struct SaveData) <= 1024, "WASM-4 save data is limited to 1024 bytes");

extern struct PlayerProgress g_Progress;

//  Overwrites the save with a brand-new game. Call start() afterwards to load it.
void reset_game();

//  Loads the save, or starts a new game if there is no valid one.
void load_game();
void save_game();