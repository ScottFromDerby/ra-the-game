#pragma once
#include "wasm4.h"

//  Sound effects. These play on the PULSE1 channel, which the music doesn't use,
//  so they never cut off the tune.

void sfx_coin();
void sfx_heart();
void sfx_damage();

//  Call once per frame: plays any notes queued for later frames.
void tick_sfx();
