#pragma once
#include "wasm4.h"
#include "main.h"

void draw_player_sprite();
void draw_weapon();
void tick_weapon();
void start_swing_sword();

enum SwordSwingState
{
    Swing_Off,
    Swing_Side,
    Swing_Diagonal,
    Swing_Forwards,
};
extern enum SwordSwingState g_swordSwingState;
extern u8 g_swordSwingTicks;

extern int g_playerNumHalfHearts;
extern int g_playerMaxNumHalfHearts;
extern int g_playerNumCoins;

extern struct Rect g_rcPlayer;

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

extern enum Direction g_currentFacing;

struct Point get_player_center();
struct Rect get_player_floor_rect();

//  Hurt the player: knock them away from pRcSource, flash the sprite and play the damage sound.
//  Does nothing while the player is still flashing from a previous hit.
void damage_player(const struct Rect* pRcSource);

void draw_player();

//  Per-frame player updates: knockback from a hit, then walking (and scrolling to the next screen).
void tick_player_knockback();
void process_player_movement();
