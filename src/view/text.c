/* Texts. The original has a small language for them: characters, and commands below 0x20 for
 * place, colour and size. This reads those texts from the player's file and shows them on the
 * tilemap. A tile is made for each letter that a text uses. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "game/machine.h"
#include "game/pages.h"
#include "view/inside.h"

#define LETTERS   0x7D00            /* 8 bytes for each character, less 0x20 of them */
#define FIRST     2                 /* tiles 0 and 1 are empty and black */
#define MOST      (TILE_HILLS - FIRST)
#define DARK      8                 /* palette of black letters */
#define PAPER     4                 /* colours 5 to 11 of each palette are the papers 1 to 7 */

static uint8_t x, y, left, ink, way, tall;
static uint16_t font;

/* WORKAROUND(z88dk #3217): z80asm warns "integer range" for an index into an array of a
 * 16K bank, so each has a pointer to it. The plain form has none. */
static uint16_t made_body[MOST];    /* the place of the letter that each tile shows */
static uint16_t *const made = made_body;
static uint8_t made_n;

static const uint16_t papers[8] = { 0, 0115, 0700, 0707, 0070, 0077, 0761, 0777 };
static const uint16_t inks[9 * 4] = {       /* 9 bits; the upper lines are lighter */
    0, 0, 0, 0,
    0335, 0225, 0115, 0114,
    0744, 0722, 0700, 0500,
    0747, 0727, 0707, 0505,
    0474, 0272, 0171, 0050,
    0477, 0277, 0166, 0055,
    0775, 0773, 0761, 0540,
    0777, 0777, 0667, 0556,
    0000, 0000, 0000, 0000
};

/* The tile of a letter. part: 0 the whole, 1 and 2 the halves of a tall one. The letters are
 * from 0x7000 to 0x8FFF, on multiples of 8, so the key has room for part and paper. */
static uint8_t letter(uint16_t at, uint8_t part, uint8_t paper)
{
    uint16_t key = (at - 0x7000) | part | (uint16_t)paper << 13, *m = made;
    uint8_t n, row, b, v, on, *p;

    for (n = 0; n != made_n; ++n)
        if (*m++ == key)
            return FIRST + n;
    if (n == MOST)
        return TILE_BLACK;
    made[n] = key;
    ++made_n;
    p = TILE_BASE + ((uint16_t)(FIRST + n) << 5);
    if (paper)
        paper += PAPER;
    for (row = 0; row != 8; ++row) {
        b = orig(at + (part ? (row >> 1) + (part == 2 ? 4 : 0) : row));
        on = 1 + (part ? (part == 2 ? 2 : 0) + (row >> 2) : row >> 1);
        for (n = 4; n; --n) {
            v = b & 0x80 ? on << 4 : paper << 4;
            v |= b & 0x40 ? on : paper;
            *p++ = v;
            b <<= 2;
        }
    }
    return FIRST + made_n - 1;
}

static void cell(uint8_t cx, uint8_t cy, uint8_t tile, uint8_t palette)
{
    uint8_t *p;

    if (cx >= 32 || cy >= 24)
        return;
    p = TILE_MAP + 2 * (((uint16_t)cy + 4) * 40 + 4 + cx);
    p[0] = tile;
    p[1] = palette << 4;
}

/* From 0 on: up, then clockwise. */
static void step(uint8_t w)
{
    static const int8_t across[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
    static const int8_t down[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };

    x = (x + across[w & 7]) & 31;
    y += down[w & 7];
}

static void put(uint8_t c)
{
    uint16_t at = font + ((uint16_t)c << 3);
    uint8_t paper = ink >> 3 & 7, pal = ink & 7 ? ink & 7 : DARK;

    if (tall) {
        cell(x, y, letter(at, 1, paper), pal);
        cell(x, y + 1, letter(at, 2, paper), pal);
    } else
        cell(x, y, letter(at, 0, paper), pal);
    step(way);
}

void text_start(void)
{
    const uint16_t *c = inks;
    uint8_t n, k;

    NR(0x6B, 0x82);                 /* 40 x 32, 512 tiles */
    NR(0x6C, 0);
    NR(0x6E, 0x00);
    NR(0x6F, 0x0A);
    NR(0x4C, 15);
    NR(0x68, 0x80);                 /* no ULA */
    NR(0x4A, 0);
    memset(TILE_BASE, 0xFF, 32);
    memset(TILE_BASE + 32, 0, 32);
    made_n = 0;
    NR(0x43, 0x30);
    for (n = 0; n != 9; ++n) {
        NR(0x40, n << 4);
        k = 0;
        do {
            uint16_t v = k && k <= PAPER ? *c++ : k > PAPER && k <= PAPER + 7 ? papers[k - PAPER] : 0;

            NR(0x44, (uint8_t)(v >> 1));
            NR(0x44, (uint8_t)v & 1);
        } while (++k != 16);
    }
    font = LETTERS;
    ink = 7;
    way = 2;
    tall = 0;
}

void text_clear(void)
{
    memset(TILE_MAP, 0, 2560);
}

void text_blank(uint8_t bx, uint8_t by, uint8_t n)
{
    while (n--)
        cell(bx++, by, TILE_BLACK, 7);      /* colour 0 of palette 0 is the sky */
}

void text_colour(uint8_t cx, uint8_t cy, uint8_t n, uint8_t c)
{
    uint8_t *p = TILE_MAP + 2 * (((uint16_t)cy + 4) * 40 + 4 + cx) + 1;

    while (n--) {
        *p = c << 4;
        p += 2;
    }
}

/* `part`: a text that command 15 repeats. It ends at the next command 15, its own. */
static void say(uint16_t at, uint8_t part)
{
    uint8_t c, n, k;
    uint16_t a;

    while ((c = orig(at++)) != 0xFF) {
        if (c >= 0x20) {
            put(c);
            continue;
        }
        switch (c) {
        case 0:
            x = orig(at++);
            y = orig(at++);
            break;
        case 1:
            way = orig(at++);
            break;
        case 2:
            n = orig(at++);
            if (n == 4)
                tall = orig(at++) == 2;
            else if (n == 5)
                tall = 0;
            break;
        case 3:
            left = orig(at++);
            break;
        case 4:
            c = orig(at++);
            n = orig(at++);
            while (n--)
                put(c);
            break;
        case 5:
            n = orig(at++);
            ink = n == 0xFF ? 0x47 : n;     /* 0xFF leaves the colours that are there: the panel's */
            break;
        case 6:
            font = orig16(at);
            at += 2;
            break;
        case 8:                     /* code: only the one that fills boxes with a colour */
            a = orig16(at);
            at += 2;
            if (a != 0x5B09)
                return;
            while ((c = orig(at)) != 0xFF) {
                n = orig(at + 2) - c + 1;
                for (k = orig(at + 1); k <= orig(at + 3); ++k)
                    text_blank(c, k, n);
                at += 5;
            }
            ++at;
            break;
        case 9:
            a = at;
            say(orig16(at), 0);
            at = a + 2;
            break;
        case 10:
            text_clear();
            break;
        case 13:
            x = left;
            ++y;
            break;
        case 14:
            step(orig(at++));
            break;
        case 15:
            if (part)
                return;
            n = orig(at++);
            a = orig16(at);
            at += 2;
            while (n--)
                say(a, 1);
            break;
        case 17:
            left = x;
            break;
        case 18:
            x = orig(at++);
            break;
        case 19:
            y = orig(at++);
            break;
        }
    }
}

void text_say(uint16_t at)
{
    say(at, 0);
}

/* Six digits, with nothing in place of the zeros before a number. */
void text_digits(uint8_t dx, uint8_t dy, uint16_t from, const uint8_t *digits)
{
    uint8_t n, c, seen = 0;

    x = dx;
    y = dy;
    ink = 7;
    tall = 0;
    way = 2;
    font = LETTERS;
    for (n = 0; n != 6; ++n) {
        c = digits ? digits[n] : orig(from + n);
        if (c != '0')
            seen = 1;
        if (seen)
            put(c);
        else
            text_blank(x++, y, 1);
    }
}
