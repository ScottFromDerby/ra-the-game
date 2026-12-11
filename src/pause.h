#pragma once
#include "wasm4.h"

//  Pause menu: item selection screen and world map.

enum ActiveItemType
{
    AI_Sword,
    AI_Slingshot,
    AI_Item3,
    AI_Item4,
    AI_NUM_ACTIVE_ITEM_TYPES,
    AI_None = -1
};

enum PassiveItemType
{
    PI_Shield,
    PI_SlingshotP,
    PI_Item3,
    PI_Item4,
    PI_None
};

extern enum ActiveItemType g_selectedActiveItem;
extern enum PassiveItemType g_selectedPassiveItem;

void toggle_pause();
void tick_pause();
void draw_pause();
