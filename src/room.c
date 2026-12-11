#include "wasm4.h"
#include "room.h"
#include "main.h"
#include "player.h"

#include "animtiles.h"
#include "collectable.h"
#include "enemy.h"
#include "interactables.h"
#include "mapdata.h"
#include "progress.h"
#include "rendering.h"

struct ScreenMeta g_currentScreen;
struct ScreenMeta g_transitionFromScreen;
u8 g_currentWorldX = (u8)-1;
u8 g_currentWorldY = (u8)-1;
int g_transitionFramesLeft = 0;
enum Direction g_transitionDirection = DIR_Left;

//  What gets placed on each overworld screen when the player arrives.
//  Entries are added in this order (which decides interactable/enemy slots).
enum SpawnKind
{
    SPAWN_Interactable, //  type = enum InteractableType, x/y in tiles, param = INTERACTABLE_* flags
    SPAWN_AnimTile,     //  type = enum AnimatedTileType, x/y in half-tiles, param = starting phase
    SPAWN_Enemy,        //  type = enum EnemyType, x/y in pixels
};

struct Spawn
{
    u8 worldX;
    u8 worldY;
    u8 kind;    //  enum SpawnKind
    u8 type;
    u8 x;
    u8 y;
    u8 param;
};

#define NPC_FLAGS (INTERACTABLE_ACTIVE | INTERACTABLE_BLOCK_PLAYER)

static const struct Spawn s_spawns[] =
{
    //  Screen 2,1 (north of the start screen)
    {2, 1, SPAWN_Interactable, IT_RA_NPC01, 2, 1, NPC_FLAGS},
    {2, 1, SPAWN_Interactable, IT_RA_NPC02, 1, 5, NPC_FLAGS},
    {2, 1, SPAWN_Interactable, IT_RA_NPC03, 8, 2, NPC_FLAGS},
    {2, 1, SPAWN_Interactable, IT_RA_NPC04, 7, 6, NPC_FLAGS},

    //  Screen 1,2 (west of the start screen)
    {1, 2, SPAWN_Interactable, IT_AnotherNPC, 4, 4, NPC_FLAGS},

    //  Screen 2,2: the start screen
    {2, 2, SPAWN_AnimTile, ATT_Flower, 16, 12, 0},
    {2, 2, SPAWN_AnimTile, ATT_Flower, 17, 13, 2},
    {2, 2, SPAWN_AnimTile, ATT_Flower, 4, 10, 0},
    {2, 2, SPAWN_AnimTile, ATT_Flower, 5, 11, 2},
    {2, 2, SPAWN_AnimTile, ATT_Flower, 12, 4, 0},
    {2, 2, SPAWN_AnimTile, ATT_Flower, 13, 5, 2},
    {2, 2, SPAWN_Interactable, IT_StartTestNPC, 7, 3, NPC_FLAGS},
    {2, 2, SPAWN_Interactable, IT_MusicBox, 4, 4, NPC_FLAGS},

    //  Screen 1,3 (south-west of the start screen)
    {1, 3, SPAWN_Enemy, ET_Octorok, 40, 40, 0},
};

static void spawn_screen_contents()
{
    for (unsigned int i = 0; i < sizeof(s_spawns) / sizeof(s_spawns[0]); ++i)
    {
        const struct Spawn* pSpawn = &s_spawns[i];
        if (pSpawn->worldX != g_currentWorldX || pSpawn->worldY != g_currentWorldY)
        {
            continue;
        }

        switch ((enum SpawnKind)pSpawn->kind)
        {
        case SPAWN_Interactable:
            add_interactable((enum InteractableType)pSpawn->type, pSpawn->x, pSpawn->y, pSpawn->param);
            break;
        case SPAWN_AnimTile:
            add_anim_tile((enum AnimatedTileType)pSpawn->type, pSpawn->x, pSpawn->y, pSpawn->param);
            break;
        case SPAWN_Enemy:
            add_enemy((enum EnemyType)pSpawn->type, pSpawn->x, pSpawn->y);
            break;
        }
    }
}

static void on_start_screen()
{
    g_Progress.visited[g_currentWorldX + (g_currentWorldY * WORLD_MAX_X)] = true;

    // clear_foliage();

    // for (int i = 0; i < NUM_TILES_HEIGHT; ++i)
    // {
    //     for (int j = 0; j < NUM_TILES_WIDTH; ++j)
    //     {
    //         if (g_currentScreen.screen_metatiles[i * NUM_TILES_HEIGHT + j] == TGrs)
    //         {
    //             add_foliage(i, j, Foliage_TallGrass);
    //         }
    //     }
    // }

    spawn_screen_contents();

    save_game();

#ifdef DEBUG
    g_debugPlayerSpriteAlt = !g_debugPlayerSpriteAlt;
#endif
}

void clear_screen()
{
    for (int i = 0; i < NUM_ANIM_TILES; ++i)
    {
        g_AnimTiles[i].type = ATT_None;
        g_AnimTiles[i].ticks = 0;
    }
    //  Clear NPC
    clear_interactables();
    clear_collectables();
    clear_enemies();
}

void set_screen(u8 x, u8 y, bool bForce)
{
    // tracef("doing set_screen %d %d %d %d", x, y, g_currentWorldX, g_currentWorldY);

    clear_screen();

    if (bForce)
    {
        copy_screen(get_screen(x, y), &g_currentScreen);
        g_currentWorldX = x;
        g_currentWorldY = y;
        on_start_screen();
    }
    else
    {
        g_Progress.bHasVisitedOtherScreens = true;

        g_transitionFromScreen = g_currentScreen;
        copy_screen(get_screen(x, y), &g_currentScreen);
        // g_currentScreen = get_screen(x, y);
        if (x > g_currentWorldX)
        {
            g_transitionFramesLeft = SCREEN_WIDTH;
            g_transitionDirection = DIR_Right;
        }
        else if (x < g_currentWorldX)
        {
            g_transitionFramesLeft = SCREEN_WIDTH;
            g_transitionDirection = DIR_Left;
        }
        else if (y < g_currentWorldY)
        {
            g_transitionFramesLeft = SCREEN_HEIGHT;
            g_transitionDirection = DIR_Up;
        }
        else if (y > g_currentWorldY)
        {
            g_transitionFramesLeft = SCREEN_HEIGHT;
            g_transitionDirection = DIR_Down;
        }
        else
        {
            trace("Unknown transition direction!");
        }
        g_currentWorldX = x;
        g_currentWorldY = y;
    }
}

void update_room()
{
    // if (g_currentScreen == 0)
    if (g_currentWorldX >= WORLD_MAX_X || g_currentWorldY >= WORLD_MAX_Y)
    {
        trace("Setting initial screen");
        set_screen(START_WORLD_X, START_WORLD_Y, true);
    }
    //  Update transitions
    if (g_transitionFramesLeft > 0)
    {
        g_transitionFramesLeft -= 4;
        if (g_transitionFramesLeft <= 0)    //  <= so a step size that doesn't divide the screen size can't overshoot forever
        {
            g_transitionFramesLeft = 0;
            on_start_screen();
        }
    }
    tick_animated_tiles();
}

//  Draws every metatile of a screen, shifted by (xOffs, yOffs) pixels.
//  bPrevious: draw the screen being scrolled away from, instead of the current one.
static void draw_screen_tiles(bool bPrevious, int xOffs, int yOffs)
{
    for (uint8_t i = 0; i < NUM_TILES_WIDTH; ++i)
    {
        for (uint8_t j = 0; j < NUM_TILES_HEIGHT; ++j)
        {
            MetaTile tile = bPrevious ? get_meta_tile_transition(i, j) : get_meta_tile(i, j);
            draw_metatile(i, j, tile, 0, xOffs, yOffs);
        }
    }
}

void draw_room()
{
    *DRAW_COLORS = 0x4321;

    if (g_transitionFramesLeft > 0)
    {
        //  The new screen slides in from the side we're heading towards,
        //  pushing the previous screen out of the other side.
        const int f = g_transitionFramesLeft;
        int newX = 0, newY = 0, oldX = 0, oldY = 0;
        switch (g_transitionDirection)
        {
        case DIR_Left:  newX = -f; oldX = SCREEN_WIDTH - f;  break;
        case DIR_Right: newX = f;  oldX = f - SCREEN_WIDTH;  break;
        case DIR_Up:    newY = -f; oldY = SCREEN_HEIGHT - f; break;
        case DIR_Down:  newY = f;  oldY = f - SCREEN_HEIGHT; break;
        }
        draw_screen_tiles(false, newX, newY);
        draw_screen_tiles(true, oldX, oldY);
    }
    else
    {
        draw_screen_tiles(false, 0, 0);
    }

    *DRAW_COLORS = 0x0002;

    //  draw animated tiles
    for (int i = 0; i < NUM_ANIM_TILES; ++i)
    {
        switch (g_AnimTiles[i].type)
        {
        case ATT_None:
            break;

        case ATT_Flower:
            draw_animtile(g_AnimTiles[i].xPos, g_AnimTiles[i].yPos, 0x23 + (0x4 * g_AnimTiles[i].phase), 0, 0, 0);
            break;
        }
    }
}
