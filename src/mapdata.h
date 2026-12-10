#pragma once

#include "wasm4.h"

enum MetaTileLookup
{
    Empt,
    IWal,   //  Empty but blocking
    Gras,
    Gra2,   //  Grass backwards
    TGrs,   //  Tall grass
    Path,
    HsWn,   //  House window
    HsDr,   //  House door
    RfTL,   //  Roof TL
    RfTC,   //  Roof TC
    RfTR,   //  Roof TR
    RfBL,   //  Roof BL
    RfBC,   //  Roof BC
    RfBR,   //  Roof BR
    Tre1,   //  Tree TL
    Tre2,   //  Tree TR
    Tre3,   //  Tree BL
    Tre4,   //  Tree BR
    Kenl,   //  Kennel
    Fenc,   //  Double Fence
    Barl,   //  Barrel thing

    //  Interiors
    IFlr,   //  Interior floor
    IMat,   //  Interior floor rug
    IWll,   //  Interior wall (blocking)
    IExt,   //  Interior exit: walking onto it takes the player back outside
};

enum
{
    //  Returned in get_meta_tile_info()'s flags: draw this metatile from SPRITE_Interiors
    //  instead of SPRITE_Overworld. Sits above the BLIT_* bits; stripped before blitting.
    METATILE_FLAG_INTERIOR_SHEET = (1 << 8),
};

typedef uint8_t MetaTile;

struct ScreenMeta
{
    MetaTile screen_metatiles[9*10];
};

extern struct ScreenMeta TestScreenMeta;

enum
{
    WORLD_MAX_X = 8,
    WORLD_MAX_Y = 8,
    START_WORLD_X = 2,
    START_WORLD_Y = 2,
};

struct WorldMap
{
    struct ScreenMeta* World[WORLD_MAX_X*WORLD_MAX_Y];
};

extern struct WorldMap MainWorldMap;

struct ScreenMeta* get_screen(uint8_t x, uint8_t y);

extern void copy_screen(struct ScreenMeta* pSrc, struct ScreenMeta* pDest);

uint32_t get_meta_tile_info(MetaTile metaTile, uint8_t* TL, uint8_t* TR, uint8_t* BL, uint8_t* BR);

bool can_move_onto_tile(MetaTile metaTile);

//  Interiors (rooms inside buildings)
enum InteriorId
{
    INTERIOR_None,
    INTERIOR_StartHouse,
    NUM_INTERIORS
};

//  Links a door on the overworld to an exit tile inside an interior.
//  Walking onto the door enters the interior just above the exit tile;
//  walking onto that exit tile comes back out just below the door.
struct Door
{
    uint8_t worldX;     //  Overworld screen the door is on
    uint8_t worldY;
    uint8_t tileX;      //  Door metatile (HsDr) on that screen
    uint8_t tileY;
    uint8_t interior;   //  enum InteriorId
    uint8_t exitTileX;  //  Exit metatile (IExt) inside the interior
    uint8_t exitTileY;
};

const struct Door* find_door_at(uint8_t worldX, uint8_t worldY, uint8_t tileX, uint8_t tileY);
const struct Door* find_door_for_exit(uint8_t interior, uint8_t exitTileX, uint8_t exitTileY);
struct ScreenMeta* get_interior_screen(uint8_t interior);