#include "wasm4.h"
#include "pause.h"
#include "main.h"
#include "room.h"

#include "gfx.h"
#include "input.h"
#include "mapdata.h"
#include "gfx_hud.h"

enum ActiveItemType g_selectedActiveItem = AI_Sword;
enum PassiveItemType g_selectedPassiveItem = PI_None;
static int g_pauseCursorIndexX = 0;
static int g_pauseCursorIndexY = 0;

enum PauseState
{
    PM_Off,
    PM_Entering,
    PM_Visible,
    PM_Leaving,
};
static enum PauseState g_pauseState;
static int g_pauseStateFramesLeft = 0;

void toggle_pause()
{
    if (g_pauseState == PM_Off)
    {
        g_pauseState = PM_Entering;
        g_pauseStateFramesLeft = SCREEN_HEIGHT;
        g_gameState = GS_Paused;
    }
    else if (g_pauseState == PM_Visible)
    {
        g_pauseState = PM_Leaving;
        g_pauseStateFramesLeft = SCREEN_HEIGHT;
    }
}

void tick_pause()
{
    if (g_pauseStateFramesLeft > 0 && ((g_pauseState == PM_Entering) || (g_pauseState == PM_Leaving)))
    {
        g_pauseStateFramesLeft -= 8;
        if (g_pauseStateFramesLeft <= 0)    //  <= so a step size that doesn't divide the screen height can't overshoot forever
        {
            g_pauseStateFramesLeft = 0;
            if (g_pauseState == PM_Entering)
            {
                g_pauseState = PM_Visible;
            }
            if (g_pauseState == PM_Leaving)
            {
                g_pauseState = PM_Off;
                g_gameState = GS_InGame;
            }
        }
    }

    if (g_pauseState == PM_Visible)
    {
        if (button_newly_pressed(BUTTON_DOWN))
        {
            if (g_pauseCursorIndexY < 3)
            {
                g_pauseCursorIndexY++;
                //  sound
            }
        }
        else if (button_newly_pressed(BUTTON_UP))
        {
            if (g_pauseCursorIndexY > 0)
            {
                g_pauseCursorIndexY--;
                //  sound
            }
        }
        else if (button_newly_pressed(BUTTON_RIGHT))
        {
            if (g_pauseCursorIndexX < 1)
            {
                g_pauseCursorIndexX++;
                //  sound
            }
        }
        else if (button_newly_pressed(BUTTON_LEFT))
        {
            if (g_pauseCursorIndexX > 0)
            {
                g_pauseCursorIndexX--;
                //  sound
            }
        }
        else if (button_newly_pressed(BUTTON_1))
        {
            if (g_pauseCursorIndexX == 0)
            {
                //  Change selected active weapon
                if (g_selectedPassiveItem != (enum PassiveItemType)g_pauseCursorIndexY)
                {
                    g_selectedPassiveItem = (enum PassiveItemType)g_pauseCursorIndexY;
                }
                else
                {
                    g_selectedPassiveItem = PI_None;
                }
            }
            else if (g_pauseCursorIndexX == 1)
            {
                //  Change selected passive weapon

                if (g_selectedActiveItem != (enum ActiveItemType)g_pauseCursorIndexY)
                {
                    g_selectedActiveItem = (enum ActiveItemType)g_pauseCursorIndexY;
                }
                else
                {
                    g_selectedActiveItem = AI_None;
                }
            }
        }
        else if (button_newly_pressed(BUTTON_2))
        {
            toggle_pause();
        }
    }
}

void draw_pause()
{
    if (g_pauseState == PM_Off)
    {
        return;
    }

    int yOffset = 0;
    if (g_pauseState == PM_Entering)
    {
        yOffset = g_pauseStateFramesLeft;
    }
    else if (g_pauseState == PM_Leaving)
    {
        yOffset = SCREEN_HEIGHT - g_pauseStateFramesLeft;
    }

    for (int i = 0; i < SCREEN_WIDTH; ++i)
    {
        for (int j = yOffset; j < SCREEN_HEIGHT; ++j)
        {
            gfx_setpixel(i, j, 0x1234);
        }
    }

    *DRAW_COLORS = 0x3240;

    //  Draw borders
    blitSub(SPRITE_Hud, HALFTILE * 0, HALFTILE * 0 + yOffset, HALFTILE, HALFTILE, HALFTILE * 2, HALFTILE * 0, SPRITE_HudWidth, SPRITE_HudFlags);
    blitSub(SPRITE_Hud, HALFTILE * 19, HALFTILE * 0 + yOffset, HALFTILE, HALFTILE, HALFTILE * 2, HALFTILE * 0, SPRITE_HudWidth, SPRITE_HudFlags | BLIT_FLIP_X);
    blitSub(SPRITE_Hud, HALFTILE * 0, HALFTILE * 17 + yOffset, HALFTILE, HALFTILE, HALFTILE * 2, HALFTILE * 0, SPRITE_HudWidth, SPRITE_HudFlags | BLIT_FLIP_Y);
    blitSub(SPRITE_Hud, HALFTILE * 19, HALFTILE * 17 + yOffset, HALFTILE, HALFTILE, HALFTILE * 2, HALFTILE * 0, SPRITE_HudWidth, SPRITE_HudFlags | BLIT_FLIP_X | BLIT_FLIP_Y);
    for (int i = 1; i < 19; ++i)
    {
        blitSub(SPRITE_Hud, HALFTILE * i, HALFTILE * 0 + yOffset, HALFTILE, HALFTILE, HALFTILE * 3, HALFTILE * 0, SPRITE_HudWidth, SPRITE_HudFlags);
        blitSub(SPRITE_Hud, HALFTILE * i, HALFTILE * 17 + yOffset, HALFTILE, HALFTILE, HALFTILE * 3, HALFTILE * 0, SPRITE_HudWidth, SPRITE_HudFlags | BLIT_FLIP_Y);
    }
    for (int i = 1; i < 17; ++i)
    {
        blitSub(SPRITE_Hud, HALFTILE * 0, HALFTILE * i + yOffset, HALFTILE, HALFTILE, HALFTILE * 3, HALFTILE * 0, SPRITE_HudWidth, SPRITE_HudFlags | BLIT_ROTATE);
        blitSub(SPRITE_Hud, HALFTILE * 19, HALFTILE * i + yOffset, HALFTILE, HALFTILE, HALFTILE * 3, HALFTILE * 0, SPRITE_HudWidth, SPRITE_HudFlags | BLIT_ROTATE | BLIT_FLIP_Y);
    }

    *DRAW_COLORS = 0x4321;

    //  Passive
    for (int i = 0; i < 4; ++i)
    {
        *DRAW_COLORS = 0x4301;
        if (g_selectedPassiveItem == (enum PassiveItemType)i)
        {
            *DRAW_COLORS = 0x4321;
        }
        blitHalfTileOffs_SPRITE_Hud(12, 6 + (i * 3), 0, yOffset, 0, 4, 0);
        blitHalfTileOffs_SPRITE_Hud(13, 6 + (i * 3), 0, yOffset, 0, 5, BLIT_ROTATE | BLIT_FLIP_X);
        blitHalfTileOffs_SPRITE_Hud(14, 6 + (i * 3), 0, yOffset, 0, 4, BLIT_FLIP_X);
        blitHalfTileOffs_SPRITE_Hud(12, 7 + (i * 3), 0, yOffset, 0, 4, BLIT_FLIP_Y);
        blitHalfTileOffs_SPRITE_Hud(13, 7 + (i * 3), 0, yOffset, 0, 5, BLIT_ROTATE);
        blitHalfTileOffs_SPRITE_Hud(14, 7 + (i * 3), 0, yOffset, 0, 4, BLIT_FLIP_X | BLIT_FLIP_Y);
    }

    //  Active
    for (int i = 0; i < 4; ++i)
    {
        *DRAW_COLORS = 0x4301;
        if (g_selectedActiveItem == (enum ActiveItemType)i)
        {
            *DRAW_COLORS = 0x4321;
        }
        blitHalfTileOffs_SPRITE_Hud(16, 6 + (i * 3), 0, yOffset, 0, 4, 0);
        blitHalfTileOffs_SPRITE_Hud(17, 6 + (i * 3), 0, yOffset, 0, 5, BLIT_ROTATE | BLIT_FLIP_X);
        blitHalfTileOffs_SPRITE_Hud(18, 6 + (i * 3), 0, yOffset, 0, 4, BLIT_FLIP_X);
        blitHalfTileOffs_SPRITE_Hud(16, 7 + (i * 3), 0, yOffset, 0, 4, BLIT_FLIP_Y);
        blitHalfTileOffs_SPRITE_Hud(17, 7 + (i * 3), 0, yOffset, 0, 5, BLIT_ROTATE);
        blitHalfTileOffs_SPRITE_Hud(18, 7 + (i * 3), 0, yOffset, 0, 4, BLIT_FLIP_X | BLIT_FLIP_Y);
    }

    //  Draw items:
    //  Sword
    *DRAW_COLORS = g_selectedActiveItem == AI_Sword ? 0x4321 : 0x4301;
    blitSub(SPRITE_Hud, TILESIZE * 8 + 4, HALFTILE * 6 + yOffset, TILESIZE, TILESIZE, TILESIZE * 0, TILESIZE * 3, SPRITE_HudWidth, SPRITE_HudFlags);

    //  Slingshot
    *DRAW_COLORS = g_selectedActiveItem == AI_Slingshot ? 0x4321 : 0x4301;
    blitSub(SPRITE_Hud, TILESIZE * 8 + 4, HALFTILE * 9 + yOffset, TILESIZE, TILESIZE, TILESIZE * 1, TILESIZE * 3, SPRITE_HudWidth, SPRITE_HudFlags);

    //  ActiveItem3
    *DRAW_COLORS = g_selectedActiveItem == AI_Item3 ? 0x4321 : 0x4301;
    blitSub(SPRITE_Hud, TILESIZE * 8 + 4, HALFTILE * 12 + yOffset, TILESIZE, TILESIZE, TILESIZE * 2, TILESIZE * 3, SPRITE_HudWidth, SPRITE_HudFlags);

    //  ActiveItem4
    *DRAW_COLORS = g_selectedActiveItem == AI_Item4 ? 0x4321 : 0x4301;
    blitSub(SPRITE_Hud, TILESIZE * 8 + 4, HALFTILE * 15 + yOffset, TILESIZE, TILESIZE, TILESIZE * 3, TILESIZE * 3, SPRITE_HudWidth, SPRITE_HudFlags);

    //  Passive Items:
    //  Shield
    *DRAW_COLORS = g_selectedPassiveItem == PI_Shield ? 0x4321 : 0x4301;
    blitSub(SPRITE_Hud, TILESIZE * 6 + 4, HALFTILE * 6 + yOffset, TILESIZE, TILESIZE, TILESIZE * 0, TILESIZE * 4, SPRITE_HudWidth, SPRITE_HudFlags);

    //  Passive2
    *DRAW_COLORS = g_selectedPassiveItem == PI_SlingshotP ? 0x4321 : 0x4301;
    blitSub(SPRITE_Hud, TILESIZE * 6 + 4, HALFTILE * 9 + yOffset, TILESIZE, TILESIZE, TILESIZE * 1, TILESIZE * 4, SPRITE_HudWidth, SPRITE_HudFlags);

    //  Passive3
    *DRAW_COLORS = g_selectedPassiveItem == PI_Item3 ? 0x4321 : 0x4301;
    blitSub(SPRITE_Hud, TILESIZE * 6 + 4, HALFTILE * 12 + yOffset, TILESIZE, TILESIZE, TILESIZE * 2, TILESIZE * 4, SPRITE_HudWidth, SPRITE_HudFlags);

    //  Passive4
    *DRAW_COLORS = g_selectedPassiveItem == PI_Item4 ? 0x4321 : 0x4301;
    blitSub(SPRITE_Hud, TILESIZE * 6 + 4, HALFTILE * 15 + yOffset, TILESIZE, TILESIZE, TILESIZE * 3, TILESIZE * 4, SPRITE_HudWidth, SPRITE_HudFlags);

    //  Draw cursor:
    *DRAW_COLORS = 0x4300; //  0x4320 = White = transparent
    // blitSub(SPRITE_Hud, TILESIZE * 7 + 12, TILESIZE * 4 + yOffset, TILESIZE, TILESIZE, TILESIZE * 1, TILESIZE * 3, SPRITE_HudWidth, SPRITE_HudFlags);

    u32 xAnimFrame = (g_uTicks % 20 > 7) ? 0 : 1;

    int xCursorOffs = (g_pauseCursorIndexX == 0) ? 12 : 16;
    int yCursorOffs = 6 + (g_pauseCursorIndexY * 3);

    blitHalfTileOffs_SPRITE_Hud(xCursorOffs, yCursorOffs, -3, yOffset - 3, xAnimFrame, 2, 0);
    blitHalfTileOffs_SPRITE_Hud(xCursorOffs + 2, yCursorOffs, 3, yOffset - 3, xAnimFrame, 2, BLIT_FLIP_X);
    blitHalfTileOffs_SPRITE_Hud(xCursorOffs, yCursorOffs + 2, -3, yOffset - 5, xAnimFrame, 2, BLIT_FLIP_Y);
    blitHalfTileOffs_SPRITE_Hud(xCursorOffs + 2, yCursorOffs + 2, 3, yOffset - 5, xAnimFrame, 2, BLIT_FLIP_X | BLIT_FLIP_Y);

    *DRAW_COLORS = 0x4321; //  0x4320 = White = transparent
    const int MapTLX = 15;
    const int MapTLY = 64;
    for (int j = 0; j < WORLD_MAX_Y; ++j)
    {
        for (int i = 0; i < WORLD_MAX_X; ++i)
        {
            u32 xSprite = 0;
            u32 ySprite = 3;
            if (i == 2 && j == 2)
            {
                xSprite = 2;
            }
            else if (i == 2 && j == 1)
            {
                xSprite = 3;
            }
            else if (i == 1 && j == 2)
            {
                xSprite = 3;
            }
            else if (i == 1 && j == 3)
            {
                xSprite = 3;
            }

            if (i == g_currentWorldX && j == g_currentWorldY)
            {
                //  Here
                *DRAW_COLORS = (g_uTicks % 25 > 10) ? 0x4321 : 0x0021;
                blitHalfTileOffs_SPRITE_Hud(i, j, MapTLX, MapTLY + yOffset, xSprite, ySprite, 0);
            }
            else
            {
                *DRAW_COLORS = 0x4321;
                blitHalfTileOffs_SPRITE_Hud(i, j, MapTLX, MapTLY + yOffset, xSprite, ySprite, 0);
            }
        }
    }

    //  Gridlines over map
    for (int j = 0; j < (WORLD_MAX_X + 1); ++j)
    {
        for (int i = 0; i < (WORLD_MAX_X * HALFTILE) + 1; ++i)
        {
            gfx_setpixel(MapTLX + (j * 8), MapTLY + i + yOffset, 0x3);
            gfx_setpixel(MapTLX + i, MapTLY + (j * 8) + yOffset, 0x3);
        }
    }
}
