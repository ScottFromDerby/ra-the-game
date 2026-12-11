#include "player.h"
#include "collectable.h"
#include "main.h"
#include "dialog.h"
#include "doors.h"
#include "input.h"
#include "interactables.h"
#include "sfx.h"
#include "room.h"
#include "enemy.h"
#include "mapdata.h"
#include "rendering.h"
#include "gfx.h"
#include "gfx_weapon.h"
#include "gfx_player.h"
#include "tools.h"
#include "vfx.h"

enum SwordSwingState g_swordSwingState = Swing_Off;
u8 g_swordSwingTicks = 0;

int g_playerNumHalfHearts = 12;
int g_playerMaxNumHalfHearts = 24;
int g_playerNumCoins = 69;

void start_swing_sword()
{
    g_swordSwingState = Swing_Side;
    g_swordSwingTicks = 0;
}

void draw_player_sprite()
{
    //  How fast the player animates
    const int FRAME_CYCLE = 7;

    u32 spriteSheetOffsetX = 0;
    u32 spriteSheetOffsetY = 0;
    u32 spriteSheetRenderFlags = 0;
    switch (g_currentFacing)
    {
    case DIR_Up:
        spriteSheetOffsetX = TILESIZE;
        spriteSheetOffsetY = TILESIZE;
        //  NB. Plus 6 so that char immediately goes into alt-step as soon as it is pressed
        //spriteSheetRenderFlags = (((g_upHeldFrames + 6) % 14) > 7) ? BLIT_FLIP_X : 0;
        spriteSheetRenderFlags = (((g_upHeldFrames + (FRAME_CYCLE - 1)) % (FRAME_CYCLE * 2)) > FRAME_CYCLE) ? BLIT_FLIP_X : 0;
        break;
    case DIR_Down:
        spriteSheetOffsetX = 0;
        spriteSheetOffsetY = TILESIZE;

        if (g_debugPlayerSpriteAlt)
        {
            spriteSheetOffsetX = TILESIZE;
            spriteSheetOffsetY = 0;
        }

        spriteSheetRenderFlags = (((g_downHeldFrames + (FRAME_CYCLE - 1)) % (FRAME_CYCLE * 2)) > FRAME_CYCLE) ? BLIT_FLIP_X : 0;
        break;
    case DIR_Right:
        spriteSheetOffsetX = (((g_rightHeldFrames + (FRAME_CYCLE - 1)) % (FRAME_CYCLE * 2)) > FRAME_CYCLE) ? 3 * TILESIZE : 2 * TILESIZE;
        spriteSheetOffsetY = TILESIZE;
        spriteSheetRenderFlags = BLIT_FLIP_X;
        break;
    case DIR_Left:
        spriteSheetOffsetX = (((g_leftHeldFrames + (FRAME_CYCLE - 1)) % (FRAME_CYCLE * 2)) > FRAME_CYCLE) ? 3 * TILESIZE : 2 * TILESIZE;
        spriteSheetOffsetY = TILESIZE;
        spriteSheetRenderFlags = 0;
        break;
    default:
        break;
    }

    int playerExtraOffsetX = 0;
    int playerExtraOffsetY = 0;
    if (g_transitionFramesLeft > 0)
    {
        if (g_transitionDirection == DIR_Left)
        {
            playerExtraOffsetX = -g_transitionFramesLeft;
        }
        else if (g_transitionDirection == DIR_Right)
        {
            playerExtraOffsetX = g_transitionFramesLeft;
        }

        if (g_transitionDirection == DIR_Up)
        {
            playerExtraOffsetY = -g_transitionFramesLeft;
        }
        else if (g_transitionDirection == DIR_Down)
        {
            playerExtraOffsetY = g_transitionFramesLeft;
        }
    }

    u16 NORMAL_PLY_SPRITE = 0x0421;
    u16 INVERTED_PLY_SPRITE = 0x0234;
    if (g_damageFramesLeft > 0)
    {
        *DRAW_COLORS = (g_damageFramesLeft % 8 > 4) ? NORMAL_PLY_SPRITE : INVERTED_PLY_SPRITE;
    }
    else
    {
        *DRAW_COLORS = NORMAL_PLY_SPRITE;
    }
    

    if (g_swordSwingState == Swing_Off)
    {
        //  Regular
        //blitSub(SPRITE_Player, g_rcPlayer.x - HALFTILE + playerExtraOffsetX, g_rcPlayer.y - HALFTILE + playerExtraOffsetY, TILESIZE, TILESIZE, spriteSheetOffsetX, spriteSheetOffsetY, SPRITE_PlayerWidth, SPRITE_PlayerFlags | spriteSheetRenderFlags);
        blitSub(SPRITE_Player, g_rcPlayer.x + playerExtraOffsetX, g_rcPlayer.y + playerExtraOffsetY, TILESIZE, TILESIZE, spriteSheetOffsetX, spriteSheetOffsetY, SPRITE_PlayerWidth, SPRITE_PlayerFlags | spriteSheetRenderFlags);
    }
    else if (g_swordSwingState == Swing_Side)
    {
        //blitSub(SPRITE_Player, g_rcPlayer.x - HALFTILE + playerExtraOffsetX, g_rcPlayer.y - HALFTILE + playerExtraOffsetY, TILESIZE, TILESIZE, spriteSheetOffsetX, spriteSheetOffsetY, SPRITE_PlayerWidth, SPRITE_PlayerFlags | spriteSheetRenderFlags);
        blitSub(SPRITE_Player, g_rcPlayer.x + playerExtraOffsetX, g_rcPlayer.y + playerExtraOffsetY, TILESIZE, TILESIZE, spriteSheetOffsetX, spriteSheetOffsetY, SPRITE_PlayerWidth, SPRITE_PlayerFlags | spriteSheetRenderFlags);
    }
    else if (g_swordSwingState == Swing_Diagonal)
    {
        //blitSub(SPRITE_Player, g_rcPlayer.x - HALFTILE + playerExtraOffsetX, g_rcPlayer.y - HALFTILE + playerExtraOffsetY, TILESIZE, TILESIZE, spriteSheetOffsetX, spriteSheetOffsetY, SPRITE_PlayerWidth, SPRITE_PlayerFlags | spriteSheetRenderFlags);
        blitSub(SPRITE_Player, g_rcPlayer.x + playerExtraOffsetX, g_rcPlayer.y + playerExtraOffsetY, TILESIZE, TILESIZE, spriteSheetOffsetX, spriteSheetOffsetY, SPRITE_PlayerWidth, SPRITE_PlayerFlags | spriteSheetRenderFlags);
    }
    else if (g_swordSwingState == Swing_Forwards)
    {
        // tracef("Swingforwards plysprite %u", g_currentFacing);

        u32 tileWantedX = TILESIZE * 2;
        u32 tileWantedY = TILESIZE * 3;

        if (g_currentFacing == DIR_Left)
        {
            spriteSheetRenderFlags = 0;
            tileWantedX = TILESIZE * 2;
            tileWantedY = TILESIZE * 3;
        }
        else if (g_currentFacing == DIR_Right)
        {
            spriteSheetRenderFlags = BLIT_FLIP_X;
            tileWantedX = TILESIZE * 2;
            tileWantedY = TILESIZE * 3;
        }
        else if (g_currentFacing == DIR_Up)
        {
            spriteSheetRenderFlags = 0;
            tileWantedX = TILESIZE * 1;
            tileWantedY = TILESIZE * 3;
            playerExtraOffsetY = -2;
        }
        else if (g_currentFacing == DIR_Down)
        {
            spriteSheetRenderFlags = 0;
            tileWantedX = TILESIZE * 0;
            tileWantedY = TILESIZE * 3;
            playerExtraOffsetY = 2;
        }

        //blitSub(SPRITE_Player, g_rcPlayer.x - HALFTILE + playerExtraOffsetX, g_rcPlayer.y - HALFTILE + playerExtraOffsetY, TILESIZE, TILESIZE, tileWantedX, tileWantedY, SPRITE_PlayerWidth, SPRITE_PlayerFlags | spriteSheetRenderFlags);
        blitSub(SPRITE_Player, g_rcPlayer.x + playerExtraOffsetX, g_rcPlayer.y + playerExtraOffsetY, TILESIZE, TILESIZE, tileWantedX, tileWantedY, SPRITE_PlayerWidth, SPRITE_PlayerFlags | spriteSheetRenderFlags);
    }
}

void draw_weapon()
{
    //g_rcPlayer.x = 90;
    //g_rcPlayer.y = 90;

    //  NB. All sword rendering needs moving probably 8 pixels left and 8 pixels up!

    //trace("draw_weapon");
    switch (g_currentFacing)
    {
        case DIR_Down:
        switch (g_swordSwingState)
        {
            case Swing_Side:
                *DRAW_COLORS = 0x0421;
                //trace("downswing side");
                blitSub(SPRITE_Weapon, g_rcPlayer.x-8, g_rcPlayer.y, HALFTILE, HALFTILE, HALFTILE * 4, HALFTILE * 1, SPRITE_WeaponWidth, SPRITE_WeaponFlags);
                blitSub(SPRITE_Weapon, g_rcPlayer.x-16, g_rcPlayer.y, HALFTILE, HALFTILE, HALFTILE * 3, HALFTILE * 1, SPRITE_WeaponWidth, SPRITE_WeaponFlags);
            break;
            case Swing_Diagonal:
                *DRAW_COLORS = 0x0421;
                //trace("downswing diagonal");
                blitSub(SPRITE_Weapon, g_rcPlayer.x-13, g_rcPlayer.y+14, TILESIZE, TILESIZE, HALFTILE * 5, HALFTILE * 0, SPRITE_WeaponWidth, SPRITE_WeaponFlags | BLIT_ROTATE);
            break;
            case Swing_Forwards:
                *DRAW_COLORS = 0x0421;
                //trace("downswing forwards");
                blitSub(SPRITE_Weapon, g_rcPlayer.x+8, g_rcPlayer.y+18, HALFTILE, HALFTILE, HALFTILE * 2, HALFTILE * 0, SPRITE_WeaponWidth, SPRITE_WeaponFlags);
                blitSub(SPRITE_Weapon, g_rcPlayer.x+8, g_rcPlayer.y+26, HALFTILE, HALFTILE, HALFTILE * 2, HALFTILE * 1, SPRITE_WeaponWidth, SPRITE_WeaponFlags);
            break;

            case Swing_Off:
            default:
            break;
        }
        break;
        case DIR_Left:
        
        switch (g_swordSwingState)
        {
            case Swing_Side:
                *DRAW_COLORS = 0x0421;
                //trace("leftswing side");
                blitSub(SPRITE_Weapon, g_rcPlayer.x, g_rcPlayer.y-8, HALFTILE, HALFTILE, HALFTILE * 2, HALFTILE * 0, SPRITE_WeaponWidth, SPRITE_WeaponFlags | BLIT_FLIP_Y);
                blitSub(SPRITE_Weapon, g_rcPlayer.x, g_rcPlayer.y-16, HALFTILE, HALFTILE, HALFTILE * 2, HALFTILE * 1, SPRITE_WeaponWidth, SPRITE_WeaponFlags | BLIT_FLIP_Y);
            break;
            case Swing_Diagonal:
                *DRAW_COLORS = 0x0421;
                //trace("leftswing diagonal");
                blitSub(SPRITE_Weapon, g_rcPlayer.x-12, g_rcPlayer.y-13, TILESIZE, TILESIZE, HALFTILE * 5, HALFTILE * 0, SPRITE_WeaponWidth, SPRITE_WeaponFlags);
            break;
            case Swing_Forwards:
                *DRAW_COLORS = 0x0421;
                //trace("leftswing forwards");
                blitSub(SPRITE_Weapon, g_rcPlayer.x-8, g_rcPlayer.y+8, HALFTILE, HALFTILE, HALFTILE * 4, HALFTILE * 1, SPRITE_WeaponWidth, SPRITE_WeaponFlags);
                blitSub(SPRITE_Weapon, g_rcPlayer.x-16, g_rcPlayer.y+8, HALFTILE, HALFTILE, HALFTILE * 3, HALFTILE * 1, SPRITE_WeaponWidth, SPRITE_WeaponFlags);
            break;

            case Swing_Off:
            default:
            break;
        }
        break;
        case DIR_Right:
        
        switch (g_swordSwingState)
        {
            case Swing_Side:
                *DRAW_COLORS = 0x0421;
                //trace("rightswing side");
                blitSub(SPRITE_Weapon, g_rcPlayer.x+8, g_rcPlayer.y-8, HALFTILE, HALFTILE, HALFTILE * 2, HALFTILE * 0, SPRITE_WeaponWidth, SPRITE_WeaponFlags | BLIT_FLIP_Y);
                blitSub(SPRITE_Weapon, g_rcPlayer.x+8, g_rcPlayer.y-16, HALFTILE, HALFTILE, HALFTILE * 2, HALFTILE * 1, SPRITE_WeaponWidth, SPRITE_WeaponFlags | BLIT_FLIP_Y);
            break;
            case Swing_Diagonal:
                *DRAW_COLORS = 0x0421;
                //trace("rightswing diagonal");
                blitSub(SPRITE_Weapon, g_rcPlayer.x+13, g_rcPlayer.y-13, TILESIZE, TILESIZE, HALFTILE * 5, HALFTILE * 0, SPRITE_WeaponWidth, SPRITE_WeaponFlags | BLIT_FLIP_X);
            break;
            case Swing_Forwards:
                *DRAW_COLORS = 0x0421;
                //trace("rightswing forwards");
                blitSub(SPRITE_Weapon, g_rcPlayer.x+16, g_rcPlayer.y+8, HALFTILE, HALFTILE, HALFTILE * 4, HALFTILE * 1, SPRITE_WeaponWidth, SPRITE_WeaponFlags | BLIT_FLIP_X);
                blitSub(SPRITE_Weapon, g_rcPlayer.x+24, g_rcPlayer.y+8, HALFTILE, HALFTILE, HALFTILE * 3, HALFTILE * 1, SPRITE_WeaponWidth, SPRITE_WeaponFlags | BLIT_FLIP_X);
            break;

            case Swing_Off:
            default:
            break;
        }
        break;
        case DIR_Up:
        switch (g_swordSwingState)
        {
            case Swing_Side:
                *DRAW_COLORS = 0x0421;
                //trace("upswing side");
                blitSub(SPRITE_Weapon, g_rcPlayer.x+15, g_rcPlayer.y, HALFTILE, HALFTILE, HALFTILE * 4, HALFTILE * 1, SPRITE_WeaponWidth, SPRITE_WeaponFlags | BLIT_FLIP_X);
                blitSub(SPRITE_Weapon, g_rcPlayer.x+23, g_rcPlayer.y, HALFTILE, HALFTILE, HALFTILE * 3, HALFTILE * 1, SPRITE_WeaponWidth, SPRITE_WeaponFlags | BLIT_FLIP_X);
            break;
            case Swing_Diagonal:
                *DRAW_COLORS = 0x0421;
                //trace("upswing diagonal");
                blitSub(SPRITE_Weapon, g_rcPlayer.x+13, g_rcPlayer.y-14, TILESIZE, TILESIZE, HALFTILE * 5, HALFTILE * 0, SPRITE_WeaponWidth, SPRITE_WeaponFlags | BLIT_FLIP_X);
            break;
            case Swing_Forwards:
                *DRAW_COLORS = 0x0421;
                //trace("upswing forwards");
                blitSub(SPRITE_Weapon, g_rcPlayer.x, g_rcPlayer.y-10, HALFTILE, HALFTILE, HALFTILE * 2, HALFTILE * 0, SPRITE_WeaponWidth, SPRITE_WeaponFlags | BLIT_FLIP_Y);
                blitSub(SPRITE_Weapon, g_rcPlayer.x, g_rcPlayer.y-18, HALFTILE, HALFTILE, HALFTILE * 2, HALFTILE * 1, SPRITE_WeaponWidth, SPRITE_WeaponFlags | BLIT_FLIP_Y);
            break;

            case Swing_Off:
            default:
            break;
        }
        break;

        default:
        break;
    }

}

void get_sword_rect(struct Rect* rcSwordPos)
{
    if (g_swordSwingState == Swing_Forwards)
    {
        switch (g_currentFacing)
        {
            case DIR_Up:
                rcSwordPos->w = 10;
                rcSwordPos->h = 16;
                rcSwordPos->x = g_rcPlayer.x-1;
                rcSwordPos->y = g_rcPlayer.y-17;
                //gfx_debughighlightrect(*rcSwordPos);
                return;
            case DIR_Down:
                rcSwordPos->w = 10;
                rcSwordPos->h = 16;
                rcSwordPos->x = g_rcPlayer.x+5;
                rcSwordPos->y = g_rcPlayer.y+17;
                //gfx_debughighlightrect(*rcSwordPos);
                return;
            case DIR_Left:
                rcSwordPos->w = 16;
                rcSwordPos->h = 10;
                rcSwordPos->x = g_rcPlayer.x-15;
                rcSwordPos->y = g_rcPlayer.y+5;
                //gfx_debughighlightrect(*rcSwordPos);
                return;
            case DIR_Right:
                rcSwordPos->w = 16;
                rcSwordPos->h = 10;
                rcSwordPos->x = g_rcPlayer.x+15;
                rcSwordPos->y = g_rcPlayer.y+5;
                //gfx_debughighlightrect(*rcSwordPos);
                return;
        }
    }
    else
    {
        rcSwordPos = NULL;
    }
}

void tick_weapon()
{
    switch(g_swordSwingState)
    {
        case Swing_Side:
        g_swordSwingTicks++;
        if( g_swordSwingTicks == 3)
        {
            g_swordSwingTicks = 0;
            g_swordSwingState = Swing_Diagonal;
        }
        break;

        case Swing_Diagonal:
        g_swordSwingTicks++;
        if( g_swordSwingTicks == 3)
        {
            g_swordSwingTicks = 0;
            g_swordSwingState = Swing_Forwards;
        }
        break;

        case Swing_Forwards:
        g_swordSwingTicks++;
        if( g_swordSwingTicks == 8)
        {
            g_swordSwingTicks = 0;
            g_swordSwingState = Swing_Off;
        }
        break;

        default:
        break;
    }

    //  Attempt cut grass
    if (g_swordSwingState == Swing_Forwards)
    {
        //  Check grass under middle of sword
        u8 tileX;
        u8 tileY;
        get_tile_infront_of_player(&tileX, &tileY);

        MetaTile tile = get_meta_tile(tileX, tileY);
        
        //tracef("swing forwards, tile is %d", (int)tile);
        
        if (tile == TGrs)
        {
            for (int i = 0; i < 4; ++i)
            {
                //  Add vfx
                int startX;
                int startY;
                get_tile_centerpoint(tileX, tileY, &startX, &startY);
                startX += rand_range(-5, 5);
                startY += rand_range(-5, 5);
                int velX = (rand_u8() % 2 == 0) ? rand_range(-4, -1) : rand_range(1, 4);
                int velY = (rand_u8() % 2 == 0) ? rand_range(-4, -1) : rand_range(1, 4);
                add_vfx(VFX_LeafFoliage, startX, startY, velX, velY, 26, 0);
            }

            //  Maybe popup collectable
            if (rand_u8() % 8 == 0)
            {
                int centerX;
                int centerY;
                get_tile_centerpoint(tileX, tileY, &centerX, &centerY);
                add_collectable(COLL_Heart, centerX, centerY, 600);
            }
            else if (rand_u8() % 8 == 0)
            {
                int centerX;
                int centerY;
                get_tile_centerpoint(tileX, tileY, &centerX, &centerY);
                add_collectable(COLL_Coin, centerX, centerY, 600);
            }

            //  Set to grass
            g_currentScreen.screen_metatiles[tileX + tileY * NUM_TILES_WIDTH] = Gras;
        }

        if (g_swordSwingTicks == 0)
        {
            struct Rect rcSwordPos;
            get_sword_rect(&rcSwordPos);
            player_cause_damage_to(&rcSwordPos);
        }
    }
}

u8 g_upHeldFrames = 0;
u8 g_downHeldFrames = 0;
u8 g_leftHeldFrames = 0;
u8 g_rightHeldFrames = 0;

enum Direction g_currentFacing = DIR_Down;

//  Logical screen position and renderable w/h
struct Rect g_rcPlayer = {0, 0, TILESIZE, TILESIZE};

struct Point get_player_center()
{
    struct Point pt;
    pt.x = g_rcPlayer.x + HALFTILE;
    pt.y = g_rcPlayer.y + HALFTILE;
    return pt;
}

struct Rect get_player_floor_rect()
{
    struct Rect rc = g_rcPlayer;
    rc.y += 6;
    rc.h -= 6;
    return rc;
}

bool g_debugPlayerSpriteAlt = false;

int g_damagePushX = 0;
int g_damagePushY = 0;
u8 g_damagePushFramesLeft = 0;
u8 g_damageFramesLeft = 0;

void draw_player()
{
    draw_player_sprite();
    draw_weapon();
}

//  Corner points of the player's collision box (see the diagram in process_player_movement)
enum
{
    PLAYER_COLL_LEFT = 4,
    PLAYER_COLL_RIGHT = 12,
    PLAYER_COLL_TOP = 8,
    PLAYER_COLL_BOTTOM = 14,
};

//  Gets the two points the player's collision box would touch after stepping one pixel in
//  (dx, dy). Only one of dx/dy should be non-zero.
static void get_player_step_points(int dx, int dy, int *x1, int *y1, int *x2, int *y2)
{
    if (dx != 0)
    {
        *x1 = *x2 = g_rcPlayer.x + (dx < 0 ? PLAYER_COLL_LEFT - 1 : PLAYER_COLL_RIGHT + 1);
        *y1 = g_rcPlayer.y + PLAYER_COLL_TOP;
        *y2 = g_rcPlayer.y + PLAYER_COLL_BOTTOM;
    }
    else
    {
        *x1 = g_rcPlayer.x + PLAYER_COLL_LEFT;
        *x2 = g_rcPlayer.x + PLAYER_COLL_RIGHT;
        *y1 = *y2 = g_rcPlayer.y + (dy < 0 ? PLAYER_COLL_TOP - 1 : PLAYER_COLL_BOTTOM + 1);
    }
}

//  Can the player move one pixel in (dx, dy) without walking into a wall or NPC?
static bool can_player_step(int dx, int dy)
{
    int x1, y1, x2, y2;
    get_player_step_points(dx, dy, &x1, &y1, &x2, &y2);

    u8 newX1, newY1, newX2, newY2;
    get_tile_from_point(x1, y1, &newX1, &newY1);
    get_tile_from_point(x2, y2, &newX2, &newY2);

    return can_move_onto_tile(get_meta_tile(newX1, newY1)) &&
           can_move_onto_tile(get_meta_tile(newX2, newY2)) &&
           !is_tile_blocked_by_npc(newX1, newY1) &&
           !is_tile_blocked_by_npc(newX2, newY2);
}

//  Like can_player_step, but also refuses to leave the screen: knockback should never
//  trigger a screen scroll.
static bool can_player_knockback_step(int dx, int dy)
{
    int x1, y1, x2, y2;
    get_player_step_points(dx, dy, &x1, &y1, &x2, &y2);

    if (x1 < 0 || y1 < 0 || x2 >= SCREEN_WIDTH || y2 >= SCREEN_HEIGHT)
    {
        return false;
    }

    return can_player_step(dx, dy);
}

void damage_player(const struct Rect *pRcSource)
{
    if (g_damageFramesLeft > 0)
    {
        return; //  Still invulnerable from the last hit
    }

    //  Push away from the source along whichever axis separates us most (4-way, Zelda style)
    int dx = (g_rcPlayer.x + g_rcPlayer.w / 2) - (pRcSource->x + pRcSource->w / 2);
    int dy = (g_rcPlayer.y + g_rcPlayer.h / 2) - (pRcSource->y + pRcSource->h / 2);
    g_damagePushX = 0;
    g_damagePushY = 0;
    if (abs(dx) >= abs(dy))
    {
        g_damagePushX = (dx < 0) ? -1 : 1;
    }
    else
    {
        g_damagePushY = (dy < 0) ? -1 : 1;
    }

    g_damageFramesLeft = DAMAGE_FLASH_FRAMES;
    g_damagePushFramesLeft = DAMAGE_PUSH_FRAMES;

    g_playerNumHalfHearts--;

    sfx_damage();
}

void tick_player_knockback()
{
    if (g_damagePushFramesLeft == 0)
    {
        return;
    }
    g_damagePushFramesLeft--;

    if (g_transitionFramesLeft > 0 || g_bShowingDialogBG)
    {
        return;
    }

    //  Fast to start with, then slowing down
    int speed = (g_damagePushFramesLeft >= DAMAGE_PUSH_FRAMES - 8) ? 2 : 1;
    for (int i = 0; i < speed; ++i)
    {
        if (g_damagePushX != 0 && can_player_knockback_step(g_damagePushX, 0))
        {
            g_rcPlayer.x += g_damagePushX;
        }
        if (g_damagePushY != 0 && can_player_knockback_step(0, g_damagePushY))
        {
            g_rcPlayer.y += g_damagePushY;
        }
    }
}

void process_player_movement()
{
    if (g_bShowingDialogBG)
    {
        return;
    }

    if (g_transitionFramesLeft > 0)
    {
        return;
    }

    if (g_swordSwingState != Swing_Off)
    {
        return;
    }

    if (g_damagePushFramesLeft > 0)
    {
        return;
    }

    bool bWantsMoveRight = false;
    bool bWantsMoveLeft = false;
    bool bWantsMoveDown = false;
    bool bWantsMoveUp = false;

    //  Process player movement
    if (g_gameState == GS_InGame)
    {
        if (button_held(BUTTON_RIGHT))
        {
            bWantsMoveRight = true;
            g_leftHeldFrames = 0;
            g_rightHeldFrames++;
            if (g_upHeldFrames == 0 && g_downHeldFrames == 0)
            {
                g_currentFacing = DIR_Right;
            }
        }
        else if (button_held(BUTTON_LEFT))
        {
            bWantsMoveLeft = true;
            g_rightHeldFrames = 0;
            g_leftHeldFrames++;
            if (g_upHeldFrames == 0 && g_downHeldFrames == 0)
            {
                g_currentFacing = DIR_Left;
            }
        }
        else
        {
            g_leftHeldFrames = 0;
            g_rightHeldFrames = 0;
        }
        if (button_held(BUTTON_DOWN))
        {
            bWantsMoveDown = true;
            g_upHeldFrames = 0;
            g_downHeldFrames++;
            if (g_leftHeldFrames == 0 && g_rightHeldFrames == 0)
            {
                g_currentFacing = DIR_Down;
            }
        }
        else if (button_held(BUTTON_UP))
        {
            bWantsMoveUp = true;
            g_downHeldFrames = 0;
            g_upHeldFrames++;
            if (g_leftHeldFrames == 0 && g_rightHeldFrames == 0)
            {
                g_currentFacing = DIR_Up;
            }
        }
        else
        {
            g_upHeldFrames = 0;
            g_downHeldFrames = 0;
        }
    }

    //  Test for wall bounding; if space is free, move to it!
    //  NB. Here is the actual player sprite.
    //   o = sprite, P = center (where g_playerX/Y refers to)
    //   the inner rect is the area we use for collisions below
    //  oooooooooooooooo
    //  oooooooooooooooo
    //  oooooooooooooooo
    //  oooooooooooooooo
    //  oooooooooooooooo
    //  oooooooooooooooo
    //  oooooooooooooooo
    //  oooooooooooooooo
    //  oooo----P----ooo
    //  oooo|ooooooo|ooo
    //  oooo|ooooooo|ooo
    //  oooo|ooooooo|ooo
    //  oooo|ooooooo|ooo
    //  oooo|ooooooo|ooo
    //  oooo---------ooo
    //  oooooooooooooooo

    if (bWantsMoveLeft)
    {
        if (can_player_step(-1, 0))
        {
            g_rcPlayer.x--;
        }
        else
        {
            // trace("blocking left");
        }
    }
    else if (bWantsMoveRight)
    {
        if (can_player_step(1, 0))
        {
            g_rcPlayer.x++;
        }
        else
        {
            // trace("blocking right");
        }
    }

    if (bWantsMoveUp)
    {
        if (can_player_step(0, -1))
        {
            g_rcPlayer.y--;
        }
        else
        {
            // trace("blocking top");
        }
    }
    else if (bWantsMoveDown)
    {
        if (can_player_step(0, 1))
        {
            g_rcPlayer.y++;
        }
        else
        {
            // trace("blocking bottom");
        }
    }

    //  Rooms inside buildings are walled in; never scroll to a neighbouring overworld screen from one
    if (is_indoors())
    {
        return;
    }

    //  FIX
    const int SCREEN_LIM_LEFT_PX = -2;
    const int SCREEN_LIM_RIGHT_PX = -2;

    if (g_rcPlayer.x < SCREEN_LIM_LEFT_PX)
    {
        set_screen(g_currentWorldX - 1, g_currentWorldY, false);
        g_rcPlayer.x = SCREEN_WIDTH - TILESIZE + SCREEN_LIM_RIGHT_PX;
    }
    else if (g_rcPlayer.x > SCREEN_WIDTH - TILESIZE + SCREEN_LIM_RIGHT_PX)
    {
        set_screen(g_currentWorldX + 1, g_currentWorldY, false);
        g_rcPlayer.x = 0;
    }

    if (g_rcPlayer.y < -HALFTILE)
    {
        set_screen(g_currentWorldX, g_currentWorldY - 1, false);
        g_rcPlayer.y = SCREEN_HEIGHT - 1 - TILESIZE;
    }
    else if (g_rcPlayer.y > SCREEN_HEIGHT - HALFTILE)
    {
        set_screen(g_currentWorldX, g_currentWorldY + 1, false);
        g_rcPlayer.y = 0;
    }

    // gfx_debughighlightpixel(g_rcPlayer.x + 4, g_rcPlayer.y + 8);
    // gfx_debughighlightpixel(g_rcPlayer.x + 4, g_rcPlayer.y + 14);
    // gfx_debughighlightpixel(g_rcPlayer.x + 12, g_rcPlayer.y + 8);
    // gfx_debughighlightpixel(g_rcPlayer.x + 12, g_rcPlayer.y + 14);

    // struct Rect rc;
    // rc.x = g_rcPlayer.x + 4;
    // rc.y = g_rcPlayer.y + 8;
    // rc.w = g_rcPlayer.w + 8;
    // rc.h = g_rcPlayer.h + 6;
    // gfx_debughighlightrect(rc);
}
