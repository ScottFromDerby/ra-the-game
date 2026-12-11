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

extern struct Rect g_rcPlayer;
extern u8 g_currentWorldX;
extern u8 g_currentWorldY;

enum
{
    DAMAGE_FLASH_FRAMES = 60,   //  Player sprite flashes (and is invulnerable) for 1 second
    DAMAGE_PUSH_FRAMES = 30,    //  Player is knocked back for half a second
};

extern int g_damagePushX;       //  Knockback direction per axis: -1, 0 or +1
extern int g_damagePushY;
extern u8 g_damagePushFramesLeft;
extern u8 g_damageFramesLeft;
extern bool g_debugPlayerSpriteAlt;

extern u8 g_upHeldFrames;
extern u8 g_downHeldFrames;
extern u8 g_leftHeldFrames;
extern u8 g_rightHeldFrames;

extern int g_transitionFramesLeft;
extern enum Direction g_transitionDirection;

extern u32 g_uTicks;

extern enum Direction g_currentFacing;

extern enum GameState g_gameState;

extern struct ScreenMeta g_currentScreen;
extern struct ScreenMeta g_transitionFromScreen;

void set_screen(u8 x, u8 y, bool bForce);
void clear_screen();

struct Point get_player_center();
struct Rect get_player_floor_rect();

//  Hurt the player: knock them away from pRcSource, flash the sprite and play the damage sound.
//  Does nothing while the player is still flashing from a previous hit.
void damage_player(const struct Rect* pRcSource);