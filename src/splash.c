#include "wasm4.h"
#include "splash.h"

#include "gfx.h"
#include "tools.h"
#include "gfx_title.h"

//#define NO_SPLASH
const int FADE_STAGES = 5;
const int TotalDuration = 250;

bool do_dirty_splash_screen()
{
#ifdef NO_SPLASH
    static u32 g_splashFramesLeft = 0;
#else
    static u32 g_splashFramesLeft = TotalDuration;
#endif

    if (g_splashFramesLeft > 0)
    {
        g_splashFramesLeft--;

        if (g_splashFramesLeft <= 0)
        {
            //  Reset palette
            PALETTE[0] = 0xffffff; //
            PALETTE[1] = 0xaaaaaa; //  black greys and white
            PALETTE[2] = 0x666666; //
            PALETTE[3] = 0x000000; //
            return false;
        }

        const int FadeInFrames = 30;
        const int FadeOutFrames = 60;

        float pct = 1.0f;
        if (g_splashFramesLeft > (TotalDuration - FadeInFrames))
        {
            //  Fade in
            pct = 1.0f - ((float)(g_splashFramesLeft - (TotalDuration - FadeInFrames)) / FadeInFrames);
        }
        else if (g_splashFramesLeft < FadeOutFrames)
        {
            //  Fade out
            pct = (float)(g_splashFramesLeft) / FadeOutFrames;
        }
        // pct = clampf(pct, 0.0f, 1.0f);
        if (pct < 1.0f)
        {
            pct *= FADE_STAGES;
            pct = (int)pct % FADE_STAGES;
            pct /= FADE_STAGES;
        }

        u32 col1 = (u32)((float)0xff * pct);
        u32 col2 = (u32)((float)0xaa * pct);
        u32 col3 = (u32)((float)0x66 * pct);
        u32 col4 = 0;

        PALETTE[0] = col1 | col1 << 8 | col1 << 16 | col1 << 24;
        PALETTE[1] = col2 | col2 << 8 | col2 << 16 | col2 << 24;
        PALETTE[2] = col3 | col3 << 8 | col3 << 16 | col3 << 24;
        PALETTE[3] = 0x000000;

        // tracef("%d %d", (u32)pct, PALETTE[0]);

        *DRAW_COLORS = 0x4321;
        mem_set(FRAMEBUFFER, 0 | (0 << 2) | (0 << 4) | (0 << 6), 160 * 160 / 4);

        int yOffset = clamp((TotalDuration - g_splashFramesLeft) / 2, 0, 32) * 2;

        blitSub(SPRITE_Title, HALFTILE * 1, yOffset, 48, 32, 16, 0, SPRITE_TitleWidth, SPRITE_TitleFlags);
        blitSub(SPRITE_Title, HALFTILE * 7, yOffset, 64, 32, 0, 32, SPRITE_TitleWidth, SPRITE_TitleFlags);
        blitSub(SPRITE_Title, HALFTILE * 15, yOffset, 32, 32, 0, 64, SPRITE_TitleWidth, SPRITE_TitleFlags);

        if (g_splashFramesLeft < 150)
        {
            static int n = 0;
            n++;
            gfx_drawstrn("Presents...", 60, 94, 0x40, false, n / 2);
        }

        if (g_splashFramesLeft < 180)
        {
            static int delayFrames = 0;
            if (delayFrames > 0)
            {
                delayFrames--;
            }
            else
            {
                static int xPos = 64;
                static int yPos = 64;
                static int sparkleFrame = 0;
                static int sparkle1 = 0;
                sparkle1++;

                *DRAW_COLORS = 0x4320;
                u32 sparkleX = (u32)(2 + sparkleFrame % 2);
                u32 sparkleY = (u32)(4 + (sparkleFrame / 2));
                // tracef("sparkle %d %d", sparkleX, sparkleY);
                blitSub(SPRITE_Title, xPos, yPos, TILESIZE, TILESIZE, TILESIZE * sparkleX, TILESIZE * sparkleY, SPRITE_TitleWidth, SPRITE_TitleFlags);

                if (sparkle1 == 3)
                {
                    sparkle1 = 0;
                    sparkleFrame = (sparkleFrame + 1);
                    if (sparkleFrame == 4)
                    {
                        xPos = rand_range(8, 140);
                        yPos = rand_range(66, 80);
                        sparkleFrame = 0;
                        delayFrames = rand_range(0, 12);
                    }
                }
            }
        }

        return true;
    }
    else
    {
        return false;
    }
}
