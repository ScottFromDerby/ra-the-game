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

    // tostr(buffer, sizeof(*MainWorldMap.World[0]));
    // gfx_drawstr(buffer, 64, 152, 0x21, false);

    // tostr(buffer, g_rcPlayer.x);
    // gfx_drawstr(buffer, 1, 152, 0x21, false);
    // tostr(buffer, g_rcPlayer.y);
    // gfx_drawstr(buffer, 14, 152, 0x21, false);

    // tostr(buffer, g_currentWorldX);
    // gfx_drawstr(buffer, 27, 152, 0x31, false);
    // tostr(buffer, g_currentWorldY);
    // gfx_drawstr(buffer, 41, 152, 0x31, false);

    // tostr(buffer, (int)g_gameState);
    // gfx_drawstr(buffer, 57, 152, 0x31, false);

    // tostr(buffer, (int)g_pauseState);
    // gfx_drawstr(buffer, 67, 152, 0x31, false);

    // tostr(buffer, (int)g_pauseStateFramesLeft);
    // gfx_drawstr(buffer, 77, 152, 0x31, false);

    // tostr(buffer, (int)g_gamepad);
    // gfx_drawstr(buffer, 87, 152, 0x31, false);

    // tostr(buffer, (int)g_swordSwingState);
    // gfx_drawstr(buffer, 87, 152, 0x31, false);

    // tostr(buffer, sizeof(DLG_IDLOOKUP));
    // gfx_drawstr(buffer, 87, 152, 0x31, false);

    //  Inventory
    //  No transparency
    *DRAW_COLORS = 0x4321;

    blitHalfTile_SPRITE_Hud(12, 18, 0, 4, 0);
    blitHalfTile_SPRITE_Hud(12, 19, 0, 4, BLIT_FLIP_Y);
    blitHalfTile_SPRITE_Hud(13, 18, 0, 5, BLIT_ROTATE | BLIT_FLIP_X);
    blitHalfTile_SPRITE_Hud(13, 19, 0, 5, BLIT_ROTATE);
    blitHalfTile_SPRITE_Hud(14, 18, 0, 4, BLIT_FLIP_X);
    blitHalfTile_SPRITE_Hud(14, 19, 0, 4, BLIT_FLIP_X | BLIT_FLIP_Y);

    blitHalfTile_SPRITE_Hud(16, 18, 0, 4, 0);
    blitHalfTile_SPRITE_Hud(16, 19, 0, 4, BLIT_FLIP_Y);
    blitHalfTile_SPRITE_Hud(17, 18, 0, 5, BLIT_ROTATE | BLIT_FLIP_X);
    blitHalfTile_SPRITE_Hud(17, 19, 0, 5, BLIT_ROTATE);
    blitHalfTile_SPRITE_Hud(18, 18, 0, 4, BLIT_FLIP_X);
    blitHalfTile_SPRITE_Hud(18, 19, 0, 4, BLIT_FLIP_X | BLIT_FLIP_Y);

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

    //  Hearts
    const int HEART_E = 1; //  Empty
    const int HEART_H = 2; //  Half
    const int HEART_F = 3; //  Full
    int numHeartsReq = 2;

    u32 tileX = 0;
    tileX = g_playerNumHalfHearts >= (numHeartsReq) ? HEART_F : g_playerNumHalfHearts >= (numHeartsReq - 1) ? HEART_H
                                                                                                            : HEART_E;
    numHeartsReq += 2;
    blitSub(SPRITE_Hud, HALFTILE * 2, HALFTILE * 18 + 0, HALFTILE, HALFTILE, HALFTILE * tileX, HALFTILE * 5, SPRITE_HudWidth, SPRITE_HudFlags);
    tileX = g_playerNumHalfHearts >= (numHeartsReq) ? HEART_F : g_playerNumHalfHearts >= (numHeartsReq - 1) ? HEART_H
                                                                                                            : HEART_E;
    numHeartsReq += 2;
    blitSub(SPRITE_Hud, HALFTILE * 3, HALFTILE * 18 + 0, HALFTILE, HALFTILE, HALFTILE * tileX, HALFTILE * 5, SPRITE_HudWidth, SPRITE_HudFlags);
    tileX = g_playerNumHalfHearts >= (numHeartsReq) ? HEART_F : g_playerNumHalfHearts >= (numHeartsReq - 1) ? HEART_H
                                                                                                            : HEART_E;
    numHeartsReq += 2;
    blitSub(SPRITE_Hud, HALFTILE * 4, HALFTILE * 18 + 0, HALFTILE, HALFTILE, HALFTILE * tileX, HALFTILE * 5, SPRITE_HudWidth, SPRITE_HudFlags);
    tileX = g_playerNumHalfHearts >= (numHeartsReq) ? HEART_F : g_playerNumHalfHearts >= (numHeartsReq - 1) ? HEART_H
                                                                                                            : HEART_E;
    numHeartsReq += 2;
    blitSub(SPRITE_Hud, HALFTILE * 5, HALFTILE * 18 + 0, HALFTILE, HALFTILE, HALFTILE * tileX, HALFTILE * 5, SPRITE_HudWidth, SPRITE_HudFlags);
    tileX = g_playerNumHalfHearts >= (numHeartsReq) ? HEART_F : g_playerNumHalfHearts >= (numHeartsReq - 1) ? HEART_H
                                                                                                            : HEART_E;
    numHeartsReq += 2;
    blitSub(SPRITE_Hud, HALFTILE * 6, HALFTILE * 18 + 0, HALFTILE, HALFTILE, HALFTILE * tileX, HALFTILE * 5, SPRITE_HudWidth, SPRITE_HudFlags);
    tileX = g_playerNumHalfHearts >= (numHeartsReq) ? HEART_F : g_playerNumHalfHearts >= (numHeartsReq - 1) ? HEART_H
                                                                                                            : HEART_E;
    numHeartsReq += 2;
    blitSub(SPRITE_Hud, HALFTILE * 7, HALFTILE * 18 + 0, HALFTILE, HALFTILE, HALFTILE * tileX, HALFTILE * 5, SPRITE_HudWidth, SPRITE_HudFlags);
    tileX = g_playerNumHalfHearts >= (numHeartsReq) ? HEART_F : g_playerNumHalfHearts >= (numHeartsReq - 1) ? HEART_H
                                                                                                            : HEART_E;
    numHeartsReq += 2;
    blitSub(SPRITE_Hud, HALFTILE * 2, HALFTILE * 18 + 7, HALFTILE, HALFTILE, HALFTILE * tileX, HALFTILE * 5, SPRITE_HudWidth, SPRITE_HudFlags);
    tileX = g_playerNumHalfHearts >= (numHeartsReq) ? HEART_F : g_playerNumHalfHearts >= (numHeartsReq - 1) ? HEART_H
                                                                                                            : HEART_E;
    numHeartsReq += 2;
    blitSub(SPRITE_Hud, HALFTILE * 3, HALFTILE * 18 + 7, HALFTILE, HALFTILE, HALFTILE * tileX, HALFTILE * 5, SPRITE_HudWidth, SPRITE_HudFlags);
    tileX = g_playerNumHalfHearts >= (numHeartsReq) ? HEART_F : g_playerNumHalfHearts >= (numHeartsReq - 1) ? HEART_H
                                                                                                            : HEART_E;
    numHeartsReq += 2;
    blitSub(SPRITE_Hud, HALFTILE * 4, HALFTILE * 18 + 7, HALFTILE, HALFTILE, HALFTILE * tileX, HALFTILE * 5, SPRITE_HudWidth, SPRITE_HudFlags);
    tileX = g_playerNumHalfHearts >= (numHeartsReq) ? HEART_F : g_playerNumHalfHearts >= (numHeartsReq - 1) ? HEART_H
                                                                                                            : HEART_E;
    numHeartsReq += 2;
    blitSub(SPRITE_Hud, HALFTILE * 5, HALFTILE * 18 + 7, HALFTILE, HALFTILE, HALFTILE * tileX, HALFTILE * 5, SPRITE_HudWidth, SPRITE_HudFlags);
    tileX = g_playerNumHalfHearts >= (numHeartsReq) ? HEART_F : g_playerNumHalfHearts >= (numHeartsReq - 1) ? HEART_H
                                                                                                            : HEART_E;
    numHeartsReq += 2;
    blitSub(SPRITE_Hud, HALFTILE * 6, HALFTILE * 18 + 7, HALFTILE, HALFTILE, HALFTILE * tileX, HALFTILE * 5, SPRITE_HudWidth, SPRITE_HudFlags);
    tileX = g_playerNumHalfHearts >= (numHeartsReq) ? HEART_F : g_playerNumHalfHearts >= (numHeartsReq - 1) ? HEART_H
                                                                                                            : HEART_E;
    numHeartsReq += 2;
    blitSub(SPRITE_Hud, HALFTILE * 7, HALFTILE * 18 + 7, HALFTILE, HALFTILE, HALFTILE * tileX, HALFTILE * 5, SPRITE_HudWidth, SPRITE_HudFlags);

    //  Currency
    blitSub(SPRITE_Hud, HALFTILE * 8 + 4, HALFTILE * 18 + 4, HALFTILE, HALFTILE, HALFTILE * 2, HALFTILE * 4, SPRITE_HudWidth, SPRITE_HudFlags);
    blitSub(SPRITE_Hud, HALFTILE * 9 + 4, HALFTILE * 18 + 4, HALFTILE, HALFTILE, HALFTILE * 3, HALFTILE * 4, SPRITE_HudWidth, SPRITE_HudFlags);

    tostr(buffer, g_playerNumCoins);
    gfx_drawstr(buffer, HALFTILE * 10 + 4, HALFTILE * 18 + 5, 0x41, false);

    //  Frames
    tostr(buffer, (int)g_uTicks % 60);
    gfx_drawstr(buffer, SCREEN_WIDTH + 1, 153, 0x21, true);
}
