#include "rendering.h"
#include "gfx_animtiles.h"
#include "gfx_overworld.h"
#include "gfx_interiors.h"
#include "main.h"
#include "player.h"
#include "room.h"

void get_tile_from_point(int x, int y, u8 *xTile, u8 *yTile)
{
    *xTile = (u8)(x / TILESIZE);
    *yTile = (u8)(y / TILESIZE);
}

void get_tile_centerpoint(int xTile, int yTile, int* x, int* y)
{
    *x = (xTile * TILESIZE) + HALFTILE;
    *y = (yTile * TILESIZE) + HALFTILE;
}

MetaTile get_meta_tile(uint8_t x, uint8_t y)
{
    if (x >= NUM_TILES_WIDTH || y >= NUM_TILES_HEIGHT)
    {
        return Empt;
    }
    return g_currentScreen.screen_metatiles[x + y * NUM_TILES_WIDTH];
}

MetaTile get_meta_tile_transition(uint8_t x, uint8_t y)
{
    return g_transitionFromScreen.screen_metatiles[x + y * 10];
}

MetaTile get_metatile_at_point(u8 x, u8 y)
{
    if (x >= SCREEN_WIDTH || y >= SCREEN_HEIGHT)
    {
        return Empt;
    }
    return get_meta_tile(x / TILESIZE, y / TILESIZE);
}

void get_tile_infront_of_player(u8* xTileOut, u8* yTileOut)
{
    //  NB. offset this; player center is (g_rcPlayer.x+HALFTILE, g_rcPlayer.y+HALFTILE)
    get_tile_from_point(g_rcPlayer.x + HALFTILE, g_rcPlayer.y + HALFTILE, xTileOut, yTileOut);
    switch (g_currentFacing)
    {
        case DIR_Up:
            if ((*yTileOut) > 0)
            {
                (*yTileOut)--;
            }
            return;
        case DIR_Down:
            if ((*yTileOut) < NUM_TILES_HEIGHT)
            {
                (*yTileOut)++;
            }
            return;
        case DIR_Left:
            if ((*xTileOut) > 0)
            {
                (*xTileOut)--;
            }
            return;
        case DIR_Right:
            if ((*xTileOut) < NUM_TILES_WIDTH)
            {
                (*xTileOut)++;
            }
            return;
    }
}

void draw_animtile(int x, int y, u32 tile, u32 flags, int xOffs, int yOffs)
{
    blitSub(SPRITE_AnimTiles, HALFTILE * x + xOffs, HALFTILE * y + yOffs, HALFTILE, HALFTILE, (tile % 0x04) * HALFTILE, (tile / 0x04) * HALFTILE, SPRITE_AnimTilesWidth, SPRITE_AnimTilesFlags | flags);
}

void draw_halftile(int x, int y, u32 tile, u32 flags, int xOffs, int yOffs)
{
    if ((flags & METATILE_FLAG_INTERIOR_SHEET) != 0)
    {
        flags &= ~(u32)METATILE_FLAG_INTERIOR_SHEET;
        blitSub(SPRITE_Interiors, HALFTILE * x + xOffs, HALFTILE * y + yOffs, HALFTILE, HALFTILE, (tile % 0x08) * HALFTILE, (tile / 0x08) * HALFTILE, SPRITE_InteriorsWidth, SPRITE_InteriorsFlags | flags);
        return;
    }
    blitSub(SPRITE_Overworld, HALFTILE * x + xOffs, HALFTILE * y + yOffs, HALFTILE, HALFTILE, (tile % 0x10) * HALFTILE, (tile / 0x10) * HALFTILE, SPRITE_OverworldWidth, SPRITE_OverworldFlags | flags);
}

void draw_metatile(int x, int y, MetaTile tile, u32 flags, int xOffs, int yOffs)
{
    uint8_t TL = 0;
    uint8_t TR = 0;
    uint8_t BL = 0;
    uint8_t BR = 0;
    u32 tile_flags = get_meta_tile_info(tile, &TL, &TR, &BL, &BR);
    draw_halftile(x * 2, y * 2, (u32)TL, tile_flags | flags, xOffs, yOffs);
    draw_halftile(x * 2 + 1, y * 2, (u32)TR, tile_flags | flags, xOffs, yOffs);
    draw_halftile(x * 2, y * 2 + 1, (u32)BL, tile_flags | flags, xOffs, yOffs);
    draw_halftile(x * 2 + 1, y * 2 + 1, (u32)BR, tile_flags | flags, xOffs, yOffs);
}
