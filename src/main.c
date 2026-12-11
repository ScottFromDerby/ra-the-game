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

enum GameState g_gameState = INGAME;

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

//  Reset-save combo (hold A+B+Up+Left for a second) and opening the pause menu
static void handle_system_input()
{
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
            if (button_newly_pressed(BUTTON_2))
            {
                toggle_pause();
            }
        }
    }
}

//  A button: advance dialog, talk to the NPC in front of the player, or swing the sword.
//  Otherwise, walk.
static void handle_player_input()
{
    if (g_gameState != INGAME || g_transitionFramesLeft > 0 || is_fading())
    {
        return;
    }

    if (button_newly_pressed(BUTTON_1))
    {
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
            //  Test for interactable
            bool bInteractableFound = false;
            for (int i = 0; i < NUM_INTERACTABLES; ++i)
            {
                if (g_Interactables[i].type != IT_None)
                {
                    u8 targetXTile;
                    u8 targetYTile;
                    get_tile_infront_of_player(&targetXTile, &targetYTile);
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

//  Game logic for one frame. Nothing in here draws.
static void tick_game()
{
    handle_system_input();

    if (g_gameState == INGAME)
    {
        if (g_damageFramesLeft > 0)
        {
            g_damageFramesLeft--;
        }
        tick_player_knockback();
    }

    handle_player_input();

    //  Walking onto a door/exit: fade out, swap room, fade in
    tick_doors();

    music_tick(g_Progress.musicBoxState == 1, g_Progress.musicBoxState == 1);
    tick_sfx();

    //  The world is frozen while the pause menu is open
    if (g_gameState == INGAME)
    {
        //  Scenery keeps animating behind a dialog box...
        update_room();
        tick_interactables();
        tick_vfx();

        //  ...but enemies, pickups and the sword wait until it's closed
        if (!g_bShowingDialogBG)
        {
            tick_enemies();
            tick_collectables();
            tick_weapon();
        }
    }

    tick_pause();
}

//  Draws one frame, back to front. Should not change game state
//  (exception: draw_dialog advances the typewriter text).
static void draw_game()
{
    draw_room();
    draw_interactables();
    draw_enemies();
    draw_collectables();
    draw_player();
    draw_vfx();
    draw_pause();
    draw_statusbar();
    draw_dialog();
    gfx_drawdebugpixels();
}

void update()
{
    if (do_dirty_splash_screen())
    {
        return;
    }

    input_update_early();
    g_uTicks++;

    tick_game();
    draw_game();

    input_update_late();
}
