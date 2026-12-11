#include "progress.h"
#include "main.h"
#include "player.h"
#include "doors.h"
#include "room.h"

struct PlayerProgress g_Progress;

enum
{
    SAVE_MAGIC = 0x31474152,    //  "RAG1" in little-endian bytes
    SAVE_VERSION = 1,           //  Bump whenever struct SaveData changes; older saves are then ignored
};

//  Everything a brand-new game starts with. All other fields (inventory,
//  visited screens, music box...) start at zero.
static struct SaveData make_new_game()
{
    struct SaveData savefile = {0};
    savefile.magic = SAVE_MAGIC;
    savefile.version = SAVE_VERSION;
    savefile.worldX = START_WORLD_X;
    savefile.worldY = START_WORLD_Y;
    savefile.playerX = 100;
    savefile.playerY = 100;
    savefile.coins = 69;
    savefile.hearts = 12;
    savefile.maxHearts = 24;
    return savefile;
}

static bool is_valid_save(const struct SaveData* pSave, uint32_t bytesRead)
{
    return bytesRead == sizeof(*pSave) &&
           pSave->magic == SAVE_MAGIC &&
           pSave->version == SAVE_VERSION &&
           pSave->worldX < WORLD_MAX_X &&
           pSave->worldY < WORLD_MAX_Y;
}

//  Copies a save into the live game state and moves to its screen.
static void apply_save(const struct SaveData* pSave)
{
    g_rcPlayer.x = pSave->playerX;
    g_rcPlayer.y = pSave->playerY;
    g_Progress = pSave->progress;
    g_playerNumHalfHearts = pSave->hearts;
    g_playerMaxNumHalfHearts = pSave->maxHearts;
    g_playerNumCoins = pSave->coins;
    set_screen(pSave->worldX, pSave->worldY, true);
}

void reset_game()
{
    struct SaveData savefile = make_new_game();
    diskw(&savefile, sizeof(savefile));
    //  The caller then restarts the game (start()), which loads this fresh save.
}

void load_game()
{
    struct SaveData savefile = {0};
    uint32_t read = diskr(&savefile, sizeof(savefile));

    if (!is_valid_save(&savefile, read))
    {
        //  First run, or a save from an older version of the game
        trace("No valid save found: starting a new game");
        savefile = make_new_game();
    }

    tracef("loading save: world %d,%d player %d,%d", savefile.worldX, savefile.worldY, savefile.playerX, savefile.playerY);
    apply_save(&savefile);
}

void save_game()
{
    struct SaveData savefile = make_new_game();     //  Sets magic/version; everything else is overwritten below
    savefile.playerX = g_rcPlayer.x;
    savefile.playerY = g_rcPlayer.y;
    //  Indoors: save as standing outside the door instead (interiors aren't saved)
    get_door_return_position(&savefile.playerX, &savefile.playerY);
    savefile.worldX = g_currentWorldX;
    savefile.worldY = g_currentWorldY;
    savefile.progress = g_Progress;
    savefile.hearts = g_playerNumHalfHearts;
    savefile.maxHearts = g_playerMaxNumHalfHearts;
    savefile.coins = g_playerNumCoins;
    diskw(&savefile, sizeof(savefile));
}
