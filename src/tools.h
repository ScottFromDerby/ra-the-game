#pragma once

#include "wasm4.h"

void tostr(char* buffer, int value);
char* tostrdirty(int value);

//  Random numbers. One shared generator for the whole game (state lives in tools.c).
u8 rand_u8();
//  Random int in [lower, upper)
int rand_range(int lower, int upper);

//  Byte fill/copy. Named mem_set/mem_copy so they don't clash with the C library's
//  memset/memcpy, which the compiler itself may call for struct copies.
static inline void* mem_set(void* s, int c, unsigned int len)
{
    unsigned char* p = (unsigned char*)s;
    while (len--)
    {
        *p++ = (unsigned char)c;
    }
    return s;
}

static inline void* mem_copy(void* dest, const void* src, unsigned int n)
{
    const unsigned char* csrc = (const unsigned char*)src;
    unsigned char* cdest = (unsigned char*)dest;
    for (unsigned int i = 0; i < n; i++)
    {
        cdest[i] = csrc[i];
    }
    return dest;
}

static inline int clamp(int val, int lower, int upper)
{
    return (val < lower) ? lower : (val > upper) ? upper
                                                 : val;
}

static inline float clampf(float val, float lower, float upper)
{
    return (val < lower) ? lower : (val > upper) ? upper
                                                 : val;
}

static inline u8 clampu8(u8 val, u8 lower, u8 upper)
{
    return (val < lower) ? lower : (val > upper) ? upper
                                                 : val;
}

static inline int abs(int v)
{
    return v >= 0 ? v : -v;
}

static inline int max(int a, int b)
{
    return a > b ? a : b;
}

static inline float maxf(float a, float b)
{
    return a > b ? a : b;
}

static inline int min(int a, int b)
{
    return a < b ? a : b;
}

static inline float minf(float a, float b)
{
    return a < b ? a : b;
}

static inline bool rc_intersect(int x1, int w1, int y1, int h1, int x2, int w2, int y2, int h2)
{
    return !(x1 > x2+w2 || x1+w1 < x2 || y1 > y2+h2 || y1+h1 < y2);
}

static inline bool rc_intersect2(struct Rect* rc1, struct Rect* rc2)
{
    return !(rc1->x > rc2->x+rc2->w || rc1->x+rc1->w < rc2->x || rc1->y > rc2->y+rc2->h || rc1->y+rc1->h < rc2->y);
}

