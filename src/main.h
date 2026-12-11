#pragma once

#include "wasm4.h"

enum Direction
{
    DIR_Left,
    DIR_Right,
    DIR_Up,
    DIR_Down,
};

enum GameState
{
    GS_InGame,
    GS_Paused,
    GS_GameOver
};

extern u32 g_uTicks;

extern enum GameState g_gameState;
