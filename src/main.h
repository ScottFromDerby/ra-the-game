#pragma once

#include "wasm4.h"

enum Direction
{
    Left,
    Right,
    Up,
    Down,
};

enum GameState
{
    INGAME,
    PAUSE,
    GAMEOVER
};

extern u32 g_uTicks;

extern enum GameState g_gameState;
