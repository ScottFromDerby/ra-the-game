#include "wasm4.h"
#include "hud.h"
#include "main.h"
#include "room.h"

#include "gfx.h"
#include "mapdata.h"
#include "pause.h"
#include "player.h"
#include "progress.h"
#include "rendering.h"
#include "tools.h"
#include "gfx_hud.h"

void draw_statusbar()
{
    *DRAW_COLORS = 0x0021;
    //  Clear
    for (int i = 0; i < 20; ++i)
    {
        draw_metatile(i, 9, Empt, 0, 0, 0);
    }

    for (int i = 0; i < SCREEN_WIDTH; ++i)
    {
        gfx_setpixel(i, SCREEN_HEIGHT, 0x0003);
    }

    //  Micromap
    const int MapX = 4;
    const int MapY = 149;
    const int col_white = 0x0000;
    const int col_visited = 0x0001;
    const int col_unknown = 0x0002;
    const int col_black = 0x0003;

    for (int i = 0; i < WORLD_MAX_X + 2; ++i)
    {
        gfx_setpixel(MapX + i - 1, MapY - 1, col_black);
        gfx_setpixel(MapX + i - 1, MapY + 8, col_black);
    }
    for (int i = 0; i < WORLD_MAX_Y + 2; ++i)
    {
        gfx_setpixel(MapX - 1, MapY + i - 1, col_black);
        gfx_setpixel(MapX + 8, MapY + i - 1, col_black);
    }

    for (int i = 0; i < WORLD_MAX_X; ++i)
    {
        for (int j = 0; j < WORLD_MAX_Y; ++j)
        {
            if (i == g_currentWorldX && j == g_currentWorldY)
            {
                //  Local pixel
                gfx_setpixel(MapX + i, MapY + j, (g_uTicks % 40 < 20) ? col_visited : col_white);
            }
            else
            {
                //  Visited?
                gfx_setpixel(MapX + i, MapY + j, g_Progress.visited[i + j * WORLD_MAX_X] ? col_visited : col_unknown);
            }
        }
    }

    char buffer[16];

    //  Inventory
    //  No transparency
    *DRAW_COLORS = 0x4321;

    //  Two item boxes (passive at x=12, active at x=16), each 3x2 half-tiles
    const int itemBoxX[2] = {12, 16};
    for (int box = 0; box < 2; ++box)
    {
        int x = itemBoxX[box];
        blitHalfTile_SPRITE_Hud(x, 18, 0, 4, 0);
        blitHalfTile_SPRITE_Hud(x, 19, 0, 4, BLIT_FLIP_Y);
        blitHalfTile_SPRITE_Hud(x + 1, 18, 0, 5, BLIT_ROTATE | BLIT_FLIP_X);
        blitHalfTile_SPRITE_Hud(x + 1, 19, 0, 5, BLIT_ROTATE);
        blitHalfTile_SPRITE_Hud(x + 2, 18, 0, 4, BLIT_FLIP_X);
        blitHalfTile_SPRITE_Hud(x + 2, 19, 0, 4, BLIT_FLIP_X | BLIT_FLIP_Y);
    }

    //  Inventory Item
    //  Active:
    if (g_selectedActiveItem != AI_None)
    {
        *DRAW_COLORS = 0x4321; //  0x4320 = White = transparent
        blitSub(SPRITE_Hud, TILESIZE * 8 + 4, TILESIZE * 9, TILESIZE, TILESIZE, TILESIZE * (u32)g_selectedActiveItem, TILESIZE * 3, SPRITE_HudWidth, SPRITE_HudFlags);
    }

    //  Passive:
    if (g_selectedPassiveItem != PI_None)
    {
        *DRAW_COLORS = 0x4321; //  0x4320 = White = transparent
        blitSub(SPRITE_Hud, TILESIZE * 6 + 4, TILESIZE * 9, TILESIZE, TILESIZE, TILESIZE * (u32)g_selectedPassiveItem, TILESIZE * 4, SPRITE_HudWidth, SPRITE_HudFlags);
    }

    *DRAW_COLORS = 0x4320; //  0x4320 = White = transparent

    //  Hearts: up to 12, in two rows of 6. Each heart is two half-hearts.
    const u32 HEART_E = 1; //  Empty
    const u32 HEART_H = 2; //  Half
    const u32 HEART_F = 3; //  Full
    const int NUM_HEART_SLOTS = 12;
    for (int i = 0; i < NUM_HEART_SLOTS; ++i)
    {
        int halvesForFull = (i + 1) * 2;
        u32 tileX = (g_playerNumHalfHearts >= halvesForFull)       ? HEART_F
                  : (g_playerNumHalfHearts >= halvesForFull - 1)   ? HEART_H
                                                                   : HEART_E;
        int x = HALFTILE * (2 + (i % 6));
        int y = HALFTILE * 18 + ((i < 6) ? 0 : 7);
        blitSub(SPRITE_Hud, x, y, HALFTILE, HALFTILE, HALFTILE * tileX, HALFTILE * 5, SPRITE_HudWidth, SPRITE_HudFlags);
    }

    //  Currency
    blitSub(SPRITE_Hud, HALFTILE * 8 + 4, HALFTILE * 18 + 4, HALFTILE, HALFTILE, HALFTILE * 2, HALFTILE * 4, SPRITE_HudWidth, SPRITE_HudFlags);
    blitSub(SPRITE_Hud, HALFTILE * 9 + 4, HALFTILE * 18 + 4, HALFTILE, HALFTILE, HALFTILE * 3, HALFTILE * 4, SPRITE_HudWidth, SPRITE_HudFlags);

    tostr(buffer, g_playerNumCoins);
    gfx_drawstr(buffer, HALFTILE * 10 + 4, HALFTILE * 18 + 5, 0x41, false);

#ifdef DEBUG
    //  Frame counter
    tostr(buffer, (int)g_uTicks % 60);
    gfx_drawstr(buffer, SCREEN_WIDTH + 1, 153, 0x21, true);
#endif
}
