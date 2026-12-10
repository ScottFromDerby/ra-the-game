#include "wasm4.h"
#include "sfx.h"

enum
{
    MAX_PENDING_NOTES = 6,
    SFX_CHANNEL = TONE_PULSE1,
};

//  A note waiting to be played a few frames from now (for multi-note effects).
struct PendingNote
{
    u32 freq;
    u32 duration;
    u32 volume;
    u32 flags;
    u8 framesLeft; //  0 = slot free
};

static struct PendingNote s_pendingNotes[MAX_PENDING_NOTES];

//  Packs an ADSR envelope (each value in frames) into tone()'s duration argument.
static u32 adsr(u32 attack, u32 decay, u32 sustain, u32 release)
{
    return attack | (decay << 8) | (sustain << 16) | (release << 24);
}

static void queue_note(u8 delayFrames, u32 freq, u32 duration, u32 volume, u32 flags)
{
    if (delayFrames == 0)
    {
        tone(freq, duration, volume, flags);
        return;
    }

    for (int i = 0; i < MAX_PENDING_NOTES; ++i)
    {
        if (s_pendingNotes[i].framesLeft == 0)
        {
            s_pendingNotes[i].freq = freq;
            s_pendingNotes[i].duration = duration;
            s_pendingNotes[i].volume = volume;
            s_pendingNotes[i].flags = flags;
            s_pendingNotes[i].framesLeft = delayFrames;
            return;
        }
    }
    //  Queue full: drop the note.
}

void sfx_coin()
{
    //  Classic two-note "ba-ding": B5 then E6, with a short ringing tail on the second note.
    const u32 B5 = 988;
    const u32 E6 = 1319;
    const u32 VOLUME = 40;
    const u32 FLAGS = SFX_CHANNEL | TONE_MODE2; //  25% duty cycle: bright, chiptune-y

    queue_note(0, B5, adsr(0, 0, 4, 2), VOLUME, FLAGS);
    queue_note(4, E6, adsr(0, 0, 6, 12), VOLUME, FLAGS);
}

void sfx_heart()
{
    //  Gentle rising arpeggio (C5 E5 G5 C6): softer and rounder than the coin's sharp "ba-ding".
    const u32 C5 = 523;
    const u32 E5 = 659;
    const u32 G5 = 784;
    const u32 C6 = 1046;
    const u32 VOLUME = 30;
    const u32 FLAGS = SFX_CHANNEL | TONE_MODE3; //  50% duty cycle: warm, square-wave tone
    const u8 GAP = 3;                           //  frames between notes

    queue_note(0, C5, adsr(1, 0, 2, 1), VOLUME, FLAGS);
    queue_note(GAP, E5, adsr(1, 0, 2, 1), VOLUME, FLAGS);
    queue_note(GAP * 2, G5, adsr(1, 0, 2, 1), VOLUME, FLAGS);
    queue_note(GAP * 3, C6, adsr(1, 0, 4, 14), VOLUME, FLAGS);
}

void sfx_damage()
{
    //  Harsh, thin "bzzt-bzzt": two quick downward pitch slides, the second lower than the first.
    //  The opposite of the pickup sounds, which rise and use fuller duty cycles.
    const u32 VOLUME = 50;
    const u32 FLAGS = SFX_CHANNEL | TONE_MODE1; //  12.5% duty cycle: buzzy and nasal

    //  tone() slides from the low 16 bits' frequency to the high 16 bits' frequency
    queue_note(0, 700 | (250 << 16), adsr(0, 0, 5, 2), VOLUME, FLAGS);
    queue_note(7, 500 | (120 << 16), adsr(0, 0, 6, 8), VOLUME, FLAGS);
}

void tick_sfx()
{
    for (int i = 0; i < MAX_PENDING_NOTES; ++i)
    {
        struct PendingNote *pNote = &s_pendingNotes[i];
        if (pNote->framesLeft > 0)
        {
            pNote->framesLeft--;
            if (pNote->framesLeft == 0)
            {
                tone(pNote->freq, pNote->duration, pNote->volume, pNote->flags);
            }
        }
    }
}
