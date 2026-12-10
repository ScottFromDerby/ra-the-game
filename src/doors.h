#pragma once
#include "wasm4.h"

//  Entering and leaving buildings: walking onto a door fades the screen to black,
//  moves the player into the interior, then fades back in (and the same in reverse
//  when walking onto an interior's exit tile).

extern u8 g_currentInterior;    //  enum InteriorId; INTERIOR_None when outdoors

bool is_indoors();
bool is_fading();

//  Call once per frame after player movement: starts a fade when the player
//  steps onto a door/exit, and runs any fade in progress.
void tick_doors();

//  Abandon any fade/interior (e.g. when the game is reset).
void reset_doors();

//  While indoors, gets the outdoor position to save (just outside the door the
//  player came in through) and returns true. Returns false when outdoors.
bool get_door_return_position(int* x, int* y);
