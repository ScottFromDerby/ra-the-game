#pragma once
#include "wasm4.h"
#include "main.h"
#include "mapdata.h"

//  The current screen of the world: which one it is, its tiles, the scroll
//  transition between neighbouring screens, and what gets spawned on arrival.

extern u8 g_currentWorldX;
extern u8 g_currentWorldY;

extern struct ScreenMeta g_currentScreen;
extern struct ScreenMeta g_transitionFromScreen;

extern int g_transitionFramesLeft;
extern enum Direction g_transitionDirection;

void set_screen(u8 x, u8 y, bool bForce);
void clear_screen();

void update_room();
void draw_room();
