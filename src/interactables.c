#include "wasm4.h"
#include "interactables.h"
#include "main.h"
#include "progress.h"
#include "dialog.h"
#include "dialog_data.h"
#include "gfx_npcs.h"

struct Interactable g_Interactables[NUM_INTERACTABLES];

struct Interactable* g_currentInteractable = 0;

void clear_interactables()
{
    for( int i = 0 ; i < NUM_INTERACTABLES; ++i)
    {
        g_Interactables[i].type = IT_None;
        g_Interactables[i].interactableFlags = 0;
    }
}

void add_interactable(enum InteractableType type, u8 xPos, u8 yPos, u8 interactableFlags)
{
    //tracef("add_interactable: %d %d %d %d", type, xPos, yPos, interactableFlags);
    for (int i = 0; i < NUM_INTERACTABLES; ++i)
    {
        if (g_Interactables[i].type == IT_None)
        {
            g_Interactables[i].type = type;
            g_Interactables[i].xPos = xPos;
            g_Interactables[i].yPos = yPos;
            g_Interactables[i].interactableFlags = interactableFlags;
            //  Slots are reused between screens: don't inherit the previous occupant's state
            g_Interactables[i].ticks = 0;
            g_Interactables[i].gfxPhase = 0;
            g_Interactables[i].interactPhase = 0;
            return;
        }
    }

    trace("Can't add interactable?!");
}

void tick_interactable(struct Interactable* pInteractable)
{
    //  Every interactable flips its sprite every 30 frames; the music box only while it's playing
    bool bAnimates = (pInteractable->type != IT_MusicBox) || (g_Progress.musicBoxState == 1);

    pInteractable->ticks++;
    if (bAnimates && pInteractable->ticks == 30)
    {
        pInteractable->ticks = 0;
        pInteractable->gfxPhase = (pInteractable->gfxPhase + 1) % 2;
    }
}

void tick_interactables()
{
    for (int i = 0; i < NUM_INTERACTABLES; ++i)
    {
        if (g_Interactables[i].type != IT_None)
        {
            tick_interactable(&g_Interactables[i]);
        }
    }
}

void do_start_test_npc()
{
    if( g_Progress.musicBoxState == 1)
    {
        toggle_dialog(DLGTEXT_WelcomeNPCEnjoyingMusic);
    }
    else
    {
        if (g_currentInteractable->interactPhase == 0)
        {
            show_dialog(DLGTEXT_WelcomeNPC1);
            //show_dialog("Hey, I recognise you! Aren't you #the", "#one that we found ~on the #beach~?", "It's pretty quiet around here.");
            g_currentInteractable->interactPhase = 1;
        }
        else if (g_currentInteractable->interactPhase == 1)
        {
            show_dialog(DLGTEXT_WelcomeNPC2);
            g_currentInteractable->interactPhase = 2;
        }
        else if (g_currentInteractable->interactPhase == 2)
        {
            close_dialog();
            g_currentInteractable->interactPhase = 3;
            g_currentInteractable = 0;
        }
        else if(g_currentInteractable->interactPhase == 3)
        {
            show_dialog(DLGTEXT_WelcomeNPC2);
            //show_dialog("Can you talk to #that spiky thing~", "please? I think it will help.", "");
            g_currentInteractable->interactPhase = 4;
        }
        else if(g_currentInteractable->interactPhase == 4)
        {
            close_dialog();
            g_currentInteractable->interactPhase = 3;
            g_currentInteractable = 0;
        }
    }
}

void on_interact(struct Interactable* pInteractedWith)
{
    g_currentInteractable = pInteractedWith;
    if (g_currentInteractable == 0)
    {
        return;
    }
    
    switch (pInteractedWith->type)
    {
    case IT_StartTestNPC:
        do_start_test_npc();
        break;

    case IT_AnotherNPC:
        if (g_currentInteractable->interactPhase == 0)
        {
            show_dialog(DLGTEXT_ShieldMan);
            g_currentInteractable->interactPhase = 1;
        }
        else if (g_currentInteractable->interactPhase == 1)
        {
            show_dialog(DLGTEXT_ShieldMan2);
            g_currentInteractable->interactPhase = 2;
        }
        else if (g_currentInteractable->interactPhase == 2)
        {
            show_dialog(DLGTEXT_ShieldMan3);
            g_currentInteractable->interactPhase = 3;
        }
        else if (g_currentInteractable->interactPhase == 3)
        {
            show_dialog(DLGTEXT_ShieldMan4);
            g_currentInteractable->interactPhase = 4;
        }
        else if (g_currentInteractable->interactPhase == 4)
        {
            show_dialog(DLGTEXT_ShieldMan5);
            g_currentInteractable->interactPhase = 5;
        }
        else if (g_currentInteractable->interactPhase == 5)
        {
            close_dialog();
            g_currentInteractable->interactPhase = 0;
            g_currentInteractable = 0;
        }
        break;    
    case IT_MusicBox:
        trace("Music box interaction");
        if (g_bShowingDialogBG)
        {
            close_dialog();
        }
        else
        {
            if (g_Progress.musicBoxState == 0)
            {
                show_dialog(DLGTEXT_MusicBoxOn);
                g_Progress.musicBoxState = 1;
            }
            else
            {
                show_dialog(DLGTEXT_MusicBoxOff);
                g_Progress.musicBoxState = 0;
            }
        }
        break;
    case IT_RA_NPC01:
        toggle_dialog(DLGTEXT_NPCPlaceholder1);
        break;
    case IT_RA_NPC02:
        toggle_dialog(DLGTEXT_NPCPlaceholder2);
        break;
    case IT_RA_NPC03:
        toggle_dialog(DLGTEXT_NPCPlaceholder3);
        break;
    case IT_RA_NPC04:
        toggle_dialog(DLGTEXT_InstructionDialog);
        break;
    case IT_None:
        break;
    }
}

void on_dialog_confirm()
{
    tracef("on_dialog_confirm %d", g_currentInteractable?1:0);
    if (g_currentInteractable != 0)
    {
        on_interact(g_currentInteractable);
    }
}

//  Where each interactable's sprite is on SPRITE_NPCs, in 16px tiles
struct InteractableSprite
{
    u32 tileX;
    u32 tileY;
};

static const struct InteractableSprite s_interactableSprites[] =
{
    [IT_None]         = {0, 0},
    [IT_StartTestNPC] = {0, 4},
    [IT_AnotherNPC]   = {0, 14},
    [IT_MusicBox]     = {0, 7},
    [IT_RA_NPC01]     = {1, 0},
    [IT_RA_NPC02]     = {2, 0},
    [IT_RA_NPC03]     = {3, 0},
    [IT_RA_NPC04]     = {0, 1},
};
_Static_assert(sizeof(s_interactableSprites) / sizeof(s_interactableSprites[0]) == IT_RA_NPC04 + 1,
               "s_interactableSprites needs an entry for every InteractableType");

void draw_interactables()
{
    *DRAW_COLORS = 0x0421;
    for (int i = 0; i < NUM_INTERACTABLES; ++i)
    {
        const struct Interactable* pInteractable = &g_Interactables[i];
        if (pInteractable->type == IT_None)
        {
            continue;
        }

        const struct InteractableSprite* pSprite = &s_interactableSprites[pInteractable->type];
        u32 f = SPRITE_NPCsFlags | ((pInteractable->gfxPhase == 0) ? 0 : BLIT_FLIP_X);
        blitSub(SPRITE_NPCs, pInteractable->xPos * TILESIZE, pInteractable->yPos * TILESIZE, TILESIZE, TILESIZE,
                TILESIZE * pSprite->tileX, TILESIZE * pSprite->tileY, SPRITE_NPCsWidth, f);
    }
}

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
