/* The scenery. Layer 2 holds 32 columns of the stage, column k at (16 + 8 k) & 255, and moves
 * with its scroll register. A move paints only the columns that come in. The sky is
 * transparent there. Behind it is the tilemap with the far country, and the copper gives the
 * sky a colour for each line. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "copper/copper.h"
#include "rules/rules.h"
#include "game/data.h"
#include "game/machine.h"
#include "game/pages.h"
#include "view/inside.h"

#define SUBS 0x683C                 /* the scripts that command 3 calls */
#define PAIRS 0x6D87                /* two scripts for each stage */

typedef struct {
    uint16_t at;
    uint16_t stack[6];
    uint16_t loop_at[4];
    uint8_t loops[4];
    uint8_t depth, loop;
} script_t;

static script_t script[2];
static uint8_t second;              /* the second set of characters */
/* WORKAROUND(z88dk #3217): z80asm warns "integer range" for an index into an array of a
 * 16K bank, so each has a pointer to it. The plain form has none. */
static uint8_t cells_body[8];
static uint8_t *const cells = cells_body;

static const uint8_t map_pages[5] = { D_MAP0_PAGE, D_MAP1_PAGE, D_MAP2_PAGE, D_MAP3_PAGE, D_MAP4_PAGE };
static const uint16_t map_ats[5] = { D_MAP0_AT, D_MAP1_AT, D_MAP2_AT, D_MAP3_AT, D_MAP4_AT };
static const uint8_t tile_pages[5] = { D_TILES0_PAGE, D_TILES1_PAGE, D_TILES2_PAGE, D_TILES3_PAGE, D_TILES4_PAGE };
static const uint8_t country_pages_body[4] = { D_COUNTRY0_PAGE, D_COUNTRY1_PAGE, D_COUNTRY2_PAGE, D_COUNTRY3_PAGE };
static const uint8_t *const country_pages = country_pages_body;
static const uint16_t country_ats[4] = { D_COUNTRY0_AT, D_COUNTRY1_AT, D_COUNTRY2_AT, D_COUNTRY3_AT };

static uint8_t scene, tiles_at;
static uint16_t tiles_n, wide, drawn;
static uint8_t ready[5][32];        /* a bit for each tile that has the original's bits */

static uint16_t copper[8];
static uint16_t copper_end;

/* Four characters of the next column. 0: the stage is over. */
static uint8_t column_read(script_t *s, uint8_t *to)
{
    uint8_t n = 0, c;
    uint16_t a;

    while (n != 4) {
        c = orig(s->at++);
        if (c >= 0x20) {
            to[n++] = c;
            continue;
        }
        switch (c) {
        case 0:
            return 0;
        case 1:                     /* colours: ours are in the tiles */
            s->at += 4;
            break;
        case 2:
        case 11:
            ++s->at;
            break;
        case 3:
            a = orig16(SUBS + 2 * orig(s->at++));
            s->stack[s->depth++] = s->at;
            s->at = a;
            break;
        case 4:
            if (!s->depth)
                return 0;
            s->at = s->stack[--s->depth];
            break;
        case 5:
            a = orig16(s->at);
            s->stack[s->depth++] = s->at + 2;
            s->at = a;
            break;
        case 6:
            while (n != 4)
                to[n++] = 0x2B;
            break;
        case 7:
            s->loops[s->loop] = orig(s->at++);
            s->loop_at[s->loop++] = s->at;
            break;
        case 8:
            if (--s->loops[s->loop - 1])
                s->at = s->loop_at[s->loop - 1];
            else
                --s->loop;
            break;
        case 9:
            c = orig(s->at++);
            while (n != 4)
                to[n++] = c;
            break;
        case 10:
            second = !second;
            break;
        }
    }
    return 1;
}

/* A tile that is still a mask gets the bits of its character. */
static void tile_ready(uint16_t tile, uint8_t c, uint8_t set)
{
    uint8_t bit = 1 << (tile & 7), y, b, n, *p = &ready[scene][tile >> 3];
    uint16_t from = (set ? 0x7748 : 0x7048) + ((uint16_t)c << 3);

    if (*p & bit)
        return;
    *p |= bit;
    ZXN_WRITE_MMU1(tiles_at + (uint8_t)(tile >> 7));
    p = (uint8_t *)(0x2000 + ((uint16_t)(tile & 127) << 6));
    for (y = 0; y != 8; ++y) {
        b = orig(from++);
        for (n = 8; n; --n, ++p, b <<= 1)
            if (b & 0x80)
                *p = ~*p;
    }
}

/* Reads the scripts to the end: the numbers of the tiles go to PAGE_CELLS. */
static void cells_make(void)
{
    uint8_t page = PAGE_DATA + map_pages[scene], y, set;
    const uint8_t *map = (const uint8_t *)(0x2000 + map_ats[scene]), *which;
    uint8_t *to = (uint8_t *)0x2000;
    uint16_t tile[8], k = 0, i;

    memset(script, 0, sizeof script);
    second = 0;
    if (scene == 4) {
        script[0].at = 0x708D;
        script[1].at = 0x70DC;
    } else {
        script[0].at = orig16(PAIRS + 4 * scene);
        script[1].at = orig16(PAIRS + 2 + 4 * scene);
    }
    ZXN_WRITE_MMU1(page);
    wide = *(const uint16_t *)map;
    tiles_n = *(const uint16_t *)(map + 2);
    which = map + 4 + 1024;
    while (k != wide) {
        if (!column_read(&script[0], cells) || !column_read(&script[1], cells + 4))
            break;
        set = second;
        ZXN_WRITE_MMU1(page);
        for (y = 0; y != 8; ++y) {
            i = cells[y];
            if (set)
                i += 256;
            tile[y] = *(const uint16_t *)(map + 4 + 2 * i) + *which++;
        }
        for (y = 0; y != 8; ++y)
            tile_ready(tile[y], cells[y], set);
        ZXN_WRITE_MMU1(PAGE_CELLS);
        memcpy(to, tile, 16);
        to += 16;
        ++k;
    }
    wide = k;
}

static const uint8_t *cell_from;
static uint8_t *cell_to;

/* 8 x 8 pixels to Layer 2. */
static void cell_copy(void) __naked __preserves_regs(iyl,iyh)
{
/* for (n = 8; n; --n, cell_from += 8, cell_to += 256)
 *     memcpy(cell_to, cell_from, 8); */
__asm
    ld hl,(_cell_from)
    ld de,(_cell_to)
    ld a,8
cell_copy_1:
    push de
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    pop de
    inc d
    dec a
    jr nz,cell_copy_1
    ret
__endasm;
}

/* Column k of the stage: 8 cells, and the ground below them. */
static void column(uint16_t k)
{
    uint16_t tile[9], *t = tile;
    uint8_t x = (uint8_t)(16 + (k << 3)), y = LAND_TOP;

    ZXN_WRITE_MMU0(PAGE_CELLS);
    memcpy(tile, (const void *)((k < wide ? k : wide - 1) << 4), 16);
    tile[8] = tiles_n + (k & 3);
    do {
        ZXN_WRITE_MMU0(tiles_at + (uint8_t)(*t >> 7));
        ZXN_WRITE_MMU1(PAGE_L2 + (y >> 5));
        cell_from = (const uint8_t *)((*t & 127) << 6);
        cell_to = (uint8_t *)((0x20 | y & 31) << 8 | x);
        cell_copy();
        ++t;
        y += 8;
    } while (y != PLAY_END + 1);
}

void colours_load(uint8_t select, uint8_t page, uint16_t at, uint8_t first, uint16_t n)
{
    const uint8_t *p = (const uint8_t *)(0x2000 + at);

    ZXN_WRITE_MMU1(PAGE_DATA + page);
    NR(0x43, select);
    NR(0x40, first);
    n <<= 1;
    while (n--) {
        NR(0x44, *p);
        ++p;
    }
}

static void copper_put(uint16_t v)
{
    sp_copper_load(copper_end, &v, 1);
    ++copper_end;
}

/* The far country of a stage, on the tilemap, and its sky, on the copper. */
static void country(uint8_t n)
{
    const uint8_t *p = (const uint8_t *)(0x2000 + country_ats[n]), *sky;
    uint16_t count, v, was = 0xFFFF;
    uint8_t y;

    ZXN_WRITE_MMU1(PAGE_DATA + country_pages[n]);
    count = *(const uint16_t *)p;
    sky = p + 2;
    p = sky + 272 + 32;
    memcpy(TILE_BASE + 32 * TILE_HILLS, p, count << 5);
    sp_copper_mode(SP_COPPER_STOP);
    colours_load(0x30, country_pages[n], country_ats[n] + 274, 0, 16);
    copper_end = 0;
    copper_put(SP_COPPER_WAIT(PLAY_TOP - 1, 40));
    copper_put(SP_COPPER_MOVE(0x2F, 0));
    copper_put(SP_COPPER_MOVE(0x30, 0));
    for (y = 0; y != 136; ++y) {
        v = *(const uint16_t *)sky;
        sky += 2;
        if (v == was)
            continue;
        was = v;
        if (y)
            copper_put(SP_COPPER_WAIT(PLAY_TOP - 1 + y, 40));
        copper_put(SP_COPPER_MOVE(0x40, 0));
        copper_put(SP_COPPER_MOVE(0x44, (uint8_t)v));
        copper_put(SP_COPPER_MOVE(0x44, (uint8_t)(v >> 8)));
    }
    copper_put(SP_COPPER_WAIT(PLAY_END, 40));
    copper_put(SP_COPPER_MOVE(0x2F, 0));
    copper_put(SP_COPPER_MOVE(0x30, 0));
    copper_put(SP_COPPER_HALT);
}

/* The cells of the far country. A text can clear the tilemap, so they come after the texts. */
static void country_cells(void)
{
    const uint8_t *p = (const uint8_t *)(0x2000 + country_ats[scene]);
    uint8_t *to = TILE_MAP + 8 * 80;
    uint16_t i, v;

    ZXN_WRITE_MMU1(PAGE_DATA + country_pages[scene]);
    p += 2 + 272 + 32 + (*(const uint16_t *)p << 5);
    for (i = 17 * 40; i; --i) {
        v = *(const uint16_t *)p + TILE_HILLS;
        *to++ = (uint8_t)v;
        *to++ = (uint8_t)(v >> 8);
        p += 2;
    }
}

static void l2_clear(void)
{
    uint8_t p;

    for (p = PAGE_L2; p != PAGE_L2 + 6; ++p) {
        ZXN_WRITE_MMU1(p);
        memset((void *)0x2000, 0xE3, 0x2000);
    }
}

/* n is 0 to 3, or 4 for the wall that is before each stage. */
void place_make(uint8_t n)
{
    uint8_t k;

    scene = n;
    tiles_at = PAGE_DATA + tile_pages[n];
    l2_clear();
    cells_make();
    if (n != 4) {
        country(n);
        g.columns = wide;
    }
    for (k = 0; k != 32; ++k)
        if (n != 4 || k < 28)
            column(k);
    drawn = 32;
    NR(0x16, 0);
    NR(0x17, 0);
}

void place_show(void)
{
    colours_load(0x10, D_COLOURS_PAGE, D_COLOURS_AT, 0, 256);
    NR(0x43, 0x30);                 /* the copper writes the palette of the tilemap */
    NR(0x1C, 0x0F);
    NR(0x18, 16);
    NR(0x18, 239);
    NR(0x18, PLAY_TOP);
    NR(0x18, scene == 4 ? 167 : PLAY_END);
    NR(0x1B, 24);
    NR(0x1B, 135);
    NR(0x1B, 0);
    NR(0x1B, 255);
    NR(0x19, 16);
    NR(0x19, 239);
    NR(0x19, PLAY_TOP);
    NR(0x19, PLAY_END);
    NR(0x15, 0x41);                 /* sprites, Layer 2, tilemap; sprite 0 in front */
    NR(0x69, 0x80);
    if (scene != 4) {
        country_cells();
        sp_copper_mode(SP_COPPER_FRAME);
    }
}

void place_scroll(uint16_t x)
{
    uint16_t hills = x >> 3;

    while (drawn < (x >> 3) + 31)
        column(drawn++);
    while (hills >= 320)
        hills -= 320;
    copper[0] = SP_COPPER_MOVE(0x2F, (uint8_t)(hills >> 8));
    copper[1] = SP_COPPER_MOVE(0x30, (uint8_t)hills);
    sp_copper_load(1, copper, 2);
    NR(0x16, (uint8_t)x);
}
