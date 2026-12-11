#include "wasm4.h"
#include "mapdata.h"
#include "main.h"
#include "player.h"
#include "room.h"

#include "dialog.h"
#include "doors.h"
#include "rendering.h"
#include "tools.h"

enum
{
    FADE_BANDING = 3,       //  Num different colours for fading
    FADE_FRAMES = 15,       //  Frames to fade to black, and again to fade back in
    FADE_HOLD_FRAMES = 5,   //  Frames to stay fully black in between
    DOOR_TRIGGER_Y = 10,    //  Point within the player rect (x + HALFTILE, y + this) that must be on the door
    PLAYER_FEET_OFFSET = 6, //  y = (tileRow * TILESIZE) - this puts the player's feet inside tileRow
};

enum FadeState
{
    FADE_None,
    FADE_Out,
    FADE_Hold,
    FADE_In,
};

u8 g_currentInterior = INTERIOR_None;

static enum FadeState s_fadeState = FADE_None;
static u8 s_fadeFramesLeft = 0;
static u32 s_savedPalette[4];

static const struct Door *s_pendingDoor = 0; //  Door to go through when the fade-out finishes
static bool s_pendingIsEnter = false;        //  true = going in, false = coming out
static const struct Door *s_activeDoor = 0;  //  Door the player came in through, while indoors

bool is_indoors()
{
    return g_currentInterior != INTERIOR_None;
}

bool is_fading()
{
    return s_fadeState != FADE_None;
}

bool get_door_return_position(int *x, int *y)
{
    if (!is_indoors() || s_activeDoor == 0)
    {
        return false;
    }
    *x = s_activeDoor->tileX * TILESIZE;
    *y = (s_activeDoor->tileY + 1) * TILESIZE - PLAYER_FEET_OFFSET;
    return true;
}

//  level: 0 = black, FADE_FRAMES = the palette as it was when the fade started
static void set_palette_level(u32 level)
{
    const int FADE_AMOUNT = (FADE_FRAMES / FADE_BANDING);

    //  Make fade more GB-like
    if (level > 0)
    {
        level = level / FADE_AMOUNT;
        level = level * FADE_AMOUNT;
    }

    for (int i = 0; i < 4; ++i)
    {
        u32 c = s_savedPalette[i];
        u32 r = (((c >> 16) & 0xff) * level) / FADE_FRAMES;
        u32 g = (((c >> 8) & 0xff) * level) / FADE_FRAMES;
        u32 b = ((c & 0xff) * level) / FADE_FRAMES;
        PALETTE[i] = (r << 16) | (g << 8) | b;
    }
}

static void restore_palette()
{
    for (int i = 0; i < 4; ++i)
    {
        PALETTE[i] = s_savedPalette[i];
        tracef("Restoring palette: %d", s_savedPalette[i]);
    }
}

static void start_door_fade(const struct Door *pDoor, bool bEnter)
{
    for (int i = 0; i < 4; ++i)
    {
        s_savedPalette[i] = PALETTE[i];
        tracef("Saving palette: %d", s_savedPalette[i]);
    }
    s_pendingDoor = pDoor;
    s_pendingIsEnter = bEnter;
    s_fadeState = FADE_Out;
    s_fadeFramesLeft = FADE_FRAMES;
}

static void stop_walk_anim()
{
    g_upHeldFrames = 0;
    g_downHeldFrames = 0;
    g_leftHeldFrames = 0;
    g_rightHeldFrames = 0;
}

//  Runs while the screen is black: swap the room and move the player.
static void go_through_door()
{
    const struct Door *pDoor = s_pendingDoor;
    s_pendingDoor = 0;
    if (pDoor == 0)
    {
        return;
    }

    stop_walk_anim();

    if (s_pendingIsEnter)
    {
        struct ScreenMeta *pInterior = get_interior_screen(pDoor->interior);
        if (pInterior == 0)
        {
            trace("Door leads to a missing interior!");
            return;
        }

        //  NB. g_currentWorldX/Y stay as the outdoor screen, so the map still shows where the building is.
        clear_screen();
        copy_screen(pInterior, &g_currentScreen);
        g_currentInterior = pDoor->interior;
        s_activeDoor = pDoor;

        //  Stand just inside, above the exit tile, facing into the room
        g_rcPlayer.x = pDoor->exitTileX * TILESIZE;
        g_rcPlayer.y = (pDoor->exitTileY - 1) * TILESIZE - PLAYER_FEET_OFFSET;
        g_currentFacing = DIR_Up;
    }
    else
    {
        g_currentInterior = INTERIOR_None;
        s_activeDoor = 0;

        //  Stand just outside, below the door, facing away from it.
        //  NB. set position before set_screen(), as that saves the game.
        g_rcPlayer.x = pDoor->tileX * TILESIZE;
        g_rcPlayer.y = (pDoor->tileY + 1) * TILESIZE - PLAYER_FEET_OFFSET;
        g_currentFacing = DIR_Down;
        set_screen(pDoor->worldX, pDoor->worldY, true);
    }
}

static void check_for_door()
{
    if (g_gameState != GS_InGame || g_bShowingDialogBG || g_transitionFramesLeft > 0)
    {
        return;
    }

    int px = g_rcPlayer.x + HALFTILE;
    int py = g_rcPlayer.y + DOOR_TRIGGER_Y;
    if (px < 0 || py < 0 || px >= SCREEN_WIDTH || py >= SCREEN_HEIGHT)
    {
        return;
    }

    u8 xTile;
    u8 yTile;
    get_tile_from_point(px, py, &xTile, &yTile);
    MetaTile tile = get_meta_tile(xTile, yTile);

    if (!is_indoors())
    {
        if (tile == HsDr)
        {
            const struct Door *pDoor = find_door_at(g_currentWorldX, g_currentWorldY, xTile, yTile);
            if (pDoor != 0)
            {
                start_door_fade(pDoor, true);
            }
        }
    }
    else if (tile == IExt)
    {
        const struct Door *pDoor = find_door_for_exit(g_currentInterior, xTile, yTile);
        if (pDoor == 0)
        {
            pDoor = s_activeDoor; //  Exit not in the door table: go back out the way we came in
        }
        if (pDoor != 0)
        {
            start_door_fade(pDoor, false);
        }
    }
}

void tick_doors()
{
    switch (s_fadeState)
    {
    case FADE_None:
        check_for_door();
        break;

    case FADE_Out:
        s_fadeFramesLeft--;
        set_palette_level(s_fadeFramesLeft);
        if (s_fadeFramesLeft == 0)
        {
            go_through_door();
            s_fadeState = FADE_Hold;
            s_fadeFramesLeft = FADE_HOLD_FRAMES;
        }
        break;

    case FADE_Hold:
        s_fadeFramesLeft--;
        if (s_fadeFramesLeft == 0)
        {
            s_fadeState = FADE_In;
            s_fadeFramesLeft = FADE_FRAMES;
        }
        break;

    case FADE_In:
        s_fadeFramesLeft--;
        set_palette_level(FADE_FRAMES - s_fadeFramesLeft);
        if (s_fadeFramesLeft == 0)
        {
            restore_palette();
            s_fadeState = FADE_None;
        }
        break;
    }
}

void reset_doors()
{
    s_fadeState = FADE_None;
    s_fadeFramesLeft = 0;
    s_pendingDoor = 0;
    s_activeDoor = 0;
    g_currentInterior = INTERIOR_None;
}
