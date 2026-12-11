#include "wasm4.h"
#include "main.h"

#include "animtiles.h"
#include "collectable.h"
#include "dialog.h"
#include "dialog_data.h"
#include "doors.h"
#include "enemy.h"
#include "gfx.h"
#include "input.h"
#include "interactables.h"
#include "mapdata.h"
#include "music.h"
#include "player.h"
#include "progress.h"
#include "hud.h"
#include "room.h"
#include "rendering.h"
#include "pause.h"
#include "sfx.h"
#include "splash.h"
#include "tools.h"
#include "vfx.h"

u32 g_uTicks = 0;

u8 g_upHeldFrames = 0;
u8 g_downHeldFrames = 0;
u8 g_leftHeldFrames = 0;
u8 g_rightHeldFrames = 0;

enum Direction g_currentFacing = Down;
enum GameState g_gameState = INGAME;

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

bool is_tile_blocked_by_npc(u8 x, u8 y)
{
    for (int i = 0; i < NUM_INTERACTABLES; ++i)
    {
        if (((g_Interactables[i].interactableFlags & INTERACTABLE_BLOCK_PLAYER) != 0) &&
            (g_Interactables[i].xPos == x) &&
            (g_Interactables[i].yPos == y))
        {
            // trace("Blocked by NPC");
            return true;
        }
    }
    return false;
}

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

static void tick_player_knockback()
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
    if (g_gameState == INGAME)
    {
        if (button_held(BUTTON_RIGHT))
        {
            bWantsMoveRight = true;
            g_leftHeldFrames = 0;
            g_rightHeldFrames++;
            if (g_upHeldFrames == 0 && g_downHeldFrames == 0)
            {
                g_currentFacing = Right;
            }
        }
        else if (button_held(BUTTON_LEFT))
        {
            bWantsMoveLeft = true;
            g_rightHeldFrames = 0;
            g_leftHeldFrames++;
            if (g_upHeldFrames == 0 && g_downHeldFrames == 0)
            {
                g_currentFacing = Left;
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
                g_currentFacing = Down;
            }
        }
        else if (button_held(BUTTON_UP))
        {
            bWantsMoveUp = true;
            g_downHeldFrames = 0;
            g_upHeldFrames++;
            if (g_leftHeldFrames == 0 && g_rightHeldFrames == 0)
            {
                g_currentFacing = Up;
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

void start()
{
    // PALETTE[0] = 0x000000;    //  Black
    // PALETTE[1] = 0xcccccc;    //  Grey
    // PALETTE[2] = 0xff0000;    //  Red
    // PALETTE[3] = 0xffff00;    //  Yellow
    // PALETTE[0] = 0xe0f8cf; //
    // PALETTE[1] = 0x86c06c; //  GB
    // PALETTE[2] = 0x306850; //
    // PALETTE[3] = 0x071821; //
    PALETTE[0] = 0xffffff; //
    PALETTE[1] = 0xaaaaaa; //  black greys and white
    PALETTE[2] = 0x666666; //
    PALETTE[3] = 0x000000; //

    clear_screen();
    reset_doors();

    //  Saveload progress? TBD
    init_progress();

    load_game();
}

void update()
{
    if (do_dirty_splash_screen())
    {
        return;
    }

    input_update_early();
    g_uTicks++;

    static int resetCount = 0;
    if (g_gameState == INGAME && !g_bShowingDialogBG && !is_fading())
    {
        if (button_held(BUTTON_1) && button_held(BUTTON_2) && button_held(BUTTON_UP) && button_held(BUTTON_LEFT))
        {
            resetCount++;
            if (resetCount == 60)
            {
                trace("Resetting save...");
                resetCount = 0;
                reset_game();
                start();
            }
        }
        else
        {
            resetCount = 0;
            // if (button_held(BUTTON_1) && button_held(BUTTON_2))
            if (button_newly_pressed(BUTTON_2))
            {
                toggle_pause();
            }
        }
    }

    if (g_gameState == INGAME)
    {
        if (g_damageFramesLeft > 0)
        {
            g_damageFramesLeft--;
        }
        tick_player_knockback();
    }

    if (g_transitionFramesLeft == 0 && !is_fading())
    {
        //  process_interaction
        if (button_newly_pressed(BUTTON_1))
        {
            // trace("button newly pressed!");
            if (g_bShowingDialogBG)
            {
                if (g_bDialogFinished)
                {
                    on_dialog_confirm();
                }
                else
                {
                    g_bDialogSpeedup = true;
                }
            }
            else
            {
                // trace("testing for interactables!");
                //   Test for interactable
                bool bInteractableFound = false;
                for (int i = 0; i < NUM_INTERACTABLES; ++i)
                {
                    if (g_Interactables[i].type != IT_None)
                    {
                        u8 targetXTile;
                        u8 targetYTile;
                        get_tile_infront_of_player(&targetXTile, &targetYTile);
                        // tracef("tileinfront= %d %d", targetXTile, targetYTile);
                        if (g_Interactables[i].xPos == targetXTile && g_Interactables[i].yPos == targetYTile)
                        {
                            //  Trying to interact
                            on_interact(&g_Interactables[i]);
                            bInteractableFound = true;
                            break;
                        }
                    }
                }

                if (!bInteractableFound)
                {
                    start_swing_sword();
                }
            }
        }
        else
        {
            process_player_movement();
            //  Debug go faster
            if (button_held(BUTTON_2))
            {
                process_player_movement();
                process_player_movement();
                process_player_movement();
                process_player_movement();
            }
        }
    }

    //	not sure about this?
    if (g_gameState == PAUSE)
    {
        if (button_newly_pressed(BUTTON_2))
        {
            toggle_pause();
        }
    }

    //  Walking onto a door/exit: fade out, swap room, fade in
    tick_doors();

    music_tick(g_Progress.musicBoxState == 1, g_Progress.musicBoxState == 1);

    tick_sfx();

    update_room();

    draw_room();

    tick_interactables();

    draw_interactables();

    tick_enemies();

    draw_enemies();

    tick_collectables();

    draw_collectables();

    draw_player();

    tick_weapon();

    tick_vfx();

    draw_vfx();

    tick_pause();

    draw_pause();

    draw_statusbar();

    draw_dialog();

    input_update_late();

    gfx_drawdebugpixels();

    // tracef("%dx%d", g_rcPlayer.x, g_rcPlayer.y);
}
