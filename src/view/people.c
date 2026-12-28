/* Everything that moves, on hardware sprites. The loader makes the picture of each pose from
 * the original's bits and our mask: 32 x 32 pixels in 4 patterns.
 *
 * The rules move a thing once in a pass. Between two passes it goes from its old place to
 * its new one, a step in each frame. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "sprite/sprite.h"
#include "rules/rules.h"
#include "game/data.h"
#include "game/machine.h"
#include "game/pages.h"
#include "view/inside.h"

/* Palettes, in the order of tools/pack_data.py. */
enum { P_PLAYER, P_RUNNER, P_GUNNER, P_HOPPER, P_THROWER, P_CHIEF, P_DOG, P_BLAST, P_MACHINE, P_CHUTE, P_FIRE };

/* The things, the nearest first. The first N_FIGURES have a pose and 4 patterns each. */
enum {
    O_BLAST, O_FOE, O_PLAYER = O_FOE + 5, O_GUN, N_FIGURES,
    O_BOMB = N_FIGURES, O_SHOT, O_ROUND = O_SHOT + N_SHOTS, O_KNIFE, O_FLAME, O_GYRO, O_CHUTE = O_GYRO + 3, O_TRUCK,
    O_MINE, O_NOSE = O_MINE + 3, N_THINGS_SHOWN = O_NOSE + 3
};
#define THING_FIRST (4 * N_FIGURES)     /* the patterns of the things come after those of the figures */

typedef struct {
    uint8_t on;
    int16_t x, was_x;
    int16_t y, was_y;
    uint8_t look;                       /* the pose, or the thing */
    uint8_t palette;
} shown_t;

/* WORKAROUND(z88dk #3217): z80asm warns "integer range" for an index into an array of a
 * 16K bank, so each has a pointer to it. The plain form has none. */
static shown_t shown_body[N_THINGS_SHOWN];
static shown_t *const shown = shown_body;
static uint8_t loaded_body[N_FIGURES], kind_body[5];
static uint8_t *const loaded = loaded_body, *const kind = kind_body;
static uint8_t sprites_body[128 * 5];
static uint8_t *const sprites = sprites_body;
static uint8_t n_sprites, n_last;

/* (frame, copy) of each pose, as POSES in tools/art/people.py. */
static const uint8_t poses[N_POSES][2] = {
    { 0, 0 }, { 0, 1 }, { 0, 2 }, { 0, 3 }, { 1, 0 }, { 1, 1 }, { 1, 2 }, { 1, 3 }, { 2, 0 }, { 2, 1 }, { 2, 2 }, { 2, 3 },
    { 4, 0 }, { 5, 0 }, { 6, 0 }, { 7, 0 }, { 8, 0 }, { 9, 0 }, { 10, 0 }, { 11, 0 }, { 12, 0 }, { 13, 0 },
    { 14, 0 }, { 15, 0 }, { 16, 0 }, { 17, 0 }, { 18, 0 }, { 19, 0 }, { 20, 0 }, { 21, 0 }, { 22, 0 }, { 23, 0 },
    { 24, 0 }, { 25, 0 }, { 26, 0 }, { 27, 0 }, { 28, 0 }, { 29, 0 }, { 29, 2 }, { 30, 0 }, { 31, 0 },
    { 32, 0 }, { 32, 1 }, { 32, 2 }, { 32, 3 }, { 33, 0 }, { 33, 1 }, { 33, 2 }, { 33, 3 }, { 34, 0 }, { 34, 2 }, { 35, 0 }
};
/* The first pose of each frame. */
static const uint8_t pose_of[36] = { 0, 4, 8, 0, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
    32, 33, 34, 35, 36, 37, 39, 40, 41, 45, 49, 51 };

/* Things: tiles across and down, the original's picture, its bytes across, its lines, and how
 * it is stored. An address below 0x100 is the low byte of a word at 0xA000 that has it. */
enum { PLAIN, UNDER, PAIRS };
typedef struct {
    uint8_t across, down;
    uint16_t at;
    uint8_t bytes, lines, form, palette;
} thing_t;
static const thing_t things_body[N_THINGS] = {
    { 4, 2, 0xB7B2, 7, 32, PLAIN, P_MACHINE }, { 4, 2, 0xB7BA, 7, 32, PLAIN, P_CHUTE }, { 4, 3, 0, 7, 40, PLAIN, P_MACHINE },
    { 4, 1, 1, 7, 8, PLAIN, P_FIRE }, { 4, 1, 2, 7, 8, PLAIN, P_FIRE }, { 2, 1, 0xA0DC, 3, 16, PLAIN, P_MACHINE },
    { 2, 1, 0x60, 3, 6, UNDER, P_FIRE }, { 2, 1, 0xC0, 3, 6, UNDER, P_FIRE },
    { 1, 1, 0xA112, 2, 8, PAIRS, P_MACHINE }, { 1, 1, 0xA114, 2, 8, PAIRS, P_MACHINE }, { 1, 1, 0xA116, 2, 8, PAIRS, P_MACHINE },
    { 1, 1, 0xA118, 2, 8, PAIRS, P_MACHINE }, { 1, 1, 0xA11A, 2, 8, PAIRS, P_MACHINE }, { 1, 1, 0xA11C, 2, 8, PAIRS, P_MACHINE },
    { 1, 1, 3, 2, 4, PLAIN, P_FIRE }
};
static const thing_t *const things = things_body;
static uint8_t thing_first_body[N_THINGS];
static uint8_t *const thing_first = thing_first_body;

/* --- the pictures ----------------------------------------------------------*/

/* Bits of one line; paper: what shows through. */
static uint8_t ink_body[8], paper_body[8];
static uint8_t *const ink_row = ink_body, *const paper_row = paper_body;

/* One line of 8 bytes of the original's bits over a line of the mask at 0x2000 + from, to the
 * patterns at `to`, 128 bytes apart for each 16 pixels. */
static void line_make(uint8_t *line, uint8_t bytes)
{
    uint8_t n, k, i, p, v;

    for (n = 0; n != bytes; ++n) {
        i = ink_row[n];
        p = paper_row[n];
        for (k = 4; k; --k) {
            v = 0;
            if (i & 0x80)
                v = 0x20;
            else if (!(p & 0x80))
                v = 0x10;
            if (i & 0x40)
                v |= 2;
            else if (!(p & 0x40))
                v |= 1;
            *line++ ^= v;
            i <<= 2;
            p <<= 2;
        }
    }
}

static uint8_t line_buf[32];

/* `bits` moves a line of 4 bytes to the left. */
static void shift_left(uint8_t *p, uint8_t bits, uint8_t fill)
{
    uint8_t n;

    while (bits--) {
        for (n = 0; n != 3; ++n)
            p[n] = p[n] << 1 | p[n + 1] >> 7;
        p[3] = p[3] << 1 | fill;
    }
}

static void figures_make(void)
{
    uint8_t i, y, n, frame, copy, back, half, page, *to;
    uint16_t at, out, from, a, b;

    for (i = 0; i != N_POSES; ++i) {
        frame = poses[i][0];
        copy = poses[i][1];
        back = frame == 2 || frame == 29 || frame == 32 || frame == 33 ? 0 : copy << 1;
        a = 0x5B3F + 4 * frame;
        half = orig(a + 2);
        at = orig16(a) + copy * ((uint16_t)half << 3);
        out = orig16(0xA080 + 2 * orig(a + 3)) + copy * ((uint16_t)half << 3);
        page = PAGE_DATA + D_FIGURES_PAGE + (i >> 4);
        from = 0x2000 + ((uint16_t)(i & 15) << 9);
        for (y = 0; y != 32; ++y) {
            if (y < half << 1)
                for (n = 0; n != 4; ++n) {
                    a = at + (y & 1 ? 3 - n : n);
                    b = out + (y & 1 ? 3 - n : n);
                    ink_row[n] = orig(a);
                    paper_row[n] = orig(b);
                }
            else {
                memset(ink_row, 0, 4);
                memset(paper_row, 0xFF, 4);
            }
            at += 4;
            out += 4;
            shift_left(ink_row, back, 0);
            shift_left(paper_row, back, 1);
            ZXN_WRITE_MMU1(page);
            memcpy(line_buf, (const void *)from, 16);
            from += 16;
            line_make(line_buf, 4);
            ZXN_WRITE_MMU1(PAGE_POSES + (i >> 4));
            to = (uint8_t *)(0x2000 + ((uint16_t)(i & 15) << 9) + ((uint16_t)(y & 16) << 4) + ((y & 15) << 3));
            memcpy(to, line_buf, 8);
            memcpy(to + 128, line_buf + 8, 8);
        }
    }
}

static void things_make(void)
{
    static const uint16_t direct[4] = { 0xC8B0, 0xCB92, 0xCBCA, 0xCF54 };
    uint8_t i, y, n, first = 0, row, wide, bytes, *to;
    uint16_t at, mask, from = 0x2000 + D_OBJECTS_AT, a;

    for (i = 0; i != N_THINGS; ++i) {
        thing_first[i] = first;
        a = things[i].at;
        bytes = things[i].bytes;
        wide = things[i].across << 3;
        mask = 0;
        if (things[i].form == UNDER) {
            mask = orig16(0xA0D4);
            at = mask + a;
        } else
            at = a < 4 ? direct[(uint8_t)a] : orig16(a);
        for (y = 0; y != things[i].down << 4; ++y) {
            memset(ink_row, 0, 8);
            memset(paper_row, 0xFF, 8);
            if (y < things[i].lines) {
                for (n = 0; n != bytes; ++n) {
                    row = y & 1 ? bytes - 1 - n : n;
                    if (things[i].form == PAIRS) {
                        ink_row[n] = orig(at + 2 * row + 1);
                        paper_row[n] = orig(at + 2 * row);
                    } else {
                        ink_row[n] = orig(at + row);
                        if (mask)
                            paper_row[n] = orig(mask + row);
                    }
                }
                n = things[i].form == PAIRS ? 4 : bytes;
                at += n;
                if (mask)
                    mask += n;
            }
            ZXN_WRITE_MMU1(PAGE_DATA + D_OBJECTS_PAGE);
            memcpy(line_buf, (const void *)from, wide);
            from += wide;
            line_make(line_buf, wide >> 2);
            ZXN_WRITE_MMU1(PAGE_THINGS);
            for (n = 0; n != things[i].across; ++n) {
                to = (uint8_t *)(0x2000 + ((uint16_t)(first + (y >> 4) * things[i].across + n) << 7) + ((y & 15) << 3));
                memcpy(to, line_buf + (n << 3), 8);
            }
        }
        first += things[i].across * things[i].down;
    }
}

/* Once, after the files are read. */
void people_make(void)
{
    figures_make();
    things_make();
}

/* --- what is where ---------------------------------------------------------*/

static void show(uint8_t n, int16_t x, int16_t y, uint8_t look, uint8_t palette)
{
    shown_t *s = &shown[n];
    int16_t d;

    s->was_x = s->x;
    s->was_y = s->y;
    s->x = x;
    s->y = y;
    s->look = look;
    s->palette = palette;
    if (s->on) {                            /* a thing that jumps is another one */
        d = x - s->was_x;
        if (d < -12 || d > 12)
            s->on = 0;
        d = y - s->was_y;
        if (d < -24 || d > 24)
            s->on = 0;
    }
    if (!s->on) {
        s->on = 1;
        s->was_x = x;
        s->was_y = y;
    }
}

static void figure(uint8_t n, uint8_t x, uint8_t y, uint8_t frame, uint8_t palette)
{
    uint8_t look, step = x >> 1 & 3;

    if (frame >= 36)
        frame = 0;
    look = pose_of[frame];
    switch (frame) {
    case 2:
    case 32:
    case 33:
        look += step;
        x &= 0xF8;
        break;
    case 29:
        look += step >> 1;
        x &= 0xF8;
        break;
    case 0:
    case 1:
        look += step;
        break;
    case 34:
        look += step >> 1;
        break;
    }
    show(n, x, y, look, palette);
}

static uint8_t palette_of(const foe_t *f, uint8_t was)
{
    switch (f->act) {
    case F_RUN:
        return g.kind ? P_THROWER : P_RUNNER;
    case F_AIM:
    case F_FIRED:
        return P_RUNNER;
    case F_GUNNER:
        return P_GUNNER;
    case F_HOPPER:
    case F_KICK:
    case F_CHUTE:
        return P_HOPPER;
    case F_THROWER:
        return P_THROWER;
    case F_CHIEF:
        return P_CHIEF;
    case F_DOG:
    case F_DOG_BACK:
    case F_DOG_JUMP:
        return P_DOG;
    }
    return was;
}

static void thing(uint8_t n, int16_t x, int16_t y, uint8_t look)
{
    show(n, x, y, look, things[look].palette);
}

static void off(uint8_t n)
{
    shown[n].on = 0;
}

/* The state after a pass. */
void people_state(void)
{
    uint8_t n, behind = g.scroll ? 2 : 0;
    const foe_t *f = g.foe;

    for (n = 0; n != 5; ++n, ++f)
        if (f->act & 0x80)
            off(O_FOE + n);
        else {
            kind[n] = palette_of(f, kind[n]);
            figure(O_FOE + n, f->x, f->y, f->pose, kind[n]);
        }
    if (f->act & 0x80)
        off(O_BLAST);
    else
        figure(O_BLAST, f->x, f->y, f->pose, P_BLAST);
    figure(O_PLAYER, g.x, g.y, g.pose, g.pose == 0x1D ? P_BLAST : P_PLAYER);
    if ((g.gun == 1 || g.gun == 2) && !g.dying)
        figure(O_GUN, g.gun_x, g.gun_y, g.gun == 1 ? 20 : 21, P_THROWER);
    else
        off(O_GUN);

    if (g.bomb)
        thing(O_BOMB, g.bomb_x, g.bomb_y, T_BOMB);
    else
        off(O_BOMB);
    for (n = 0; n != N_SHOTS; ++n)
        if (g.shot[n].kind & 0x80)
            off(O_SHOT + n);
        else
            thing(O_SHOT + n, g.shot[n].x, g.shot[n].y, T_SHOT);
    if (g.firing == 4)
        thing(O_ROUND, g.round.x, g.round.y, g.round.pose == 2 ? T_ROCKET_RIGHT : T_ROCKET_LEFT);
    else if (g.firing == 6)
        thing(O_ROUND, g.round.x, g.round.y, T_GRENADE);
    else
        off(O_ROUND);
    if (g.stabbing == 2)
        thing(O_KNIFE, g.knife.x, g.knife.y, g.knife.pose ? T_KNIFE_LEFT : T_KNIFE_RIGHT);
    else
        off(O_KNIFE);
    if (g.firing == 2 || (g.kind && g.boss_t && !(g.flame_way & 0x80)))
        thing(O_FLAME, g.flame_x, g.flame_y, g.flame_way & 1 ? T_FLAME_LEFT : T_FLAME_RIGHT);
    else
        off(O_FLAME);

    for (n = 0; n != 3; ++n) {
        if ((g.stage & 3) == 2 && g.boss & 0x80 && !(g.gyro[n].way & 0x80))
            thing(O_GYRO + n, g.gyro[n].x, g.gyro[n].y, T_GYRO);
        else
            off(O_GYRO + n);
        if (g.mine[n])                      /* the rules move these in the pass after */
            thing(O_MINE + n, g.mine[n] - behind, 162, g.passes & 1 ? T_MINE_1 : T_MINE_2);
        else
            off(O_MINE + n);
        if (!(g.stage & 3) && g.tower[n])
            thing(O_NOSE + n, g.tower[n] - behind, 88, T_NOSE);
        else
            off(O_NOSE + n);
    }
    if (g.chute_on & 0x80 && !g.chute_down)
        thing(O_CHUTE, g.chute_x, g.chute_y, T_CHUTE);
    else
        off(O_CHUTE);
    if (!(g.stage & 3) && g.boss & 0x80)
        thing(O_TRUCK, g.truck_x, 128, T_TRUCK);
    else
        off(O_TRUCK);
}

/* --- a frame ---------------------------------------------------------------*/

static void sprite(int16_t x, int16_t y, uint8_t pattern, uint8_t palette)
{
    uint8_t *p;

    if (n_sprites == 128 || x < 1 || x >= 240 || y < 16 || y >= 176)
        return;
    p = sprites + n_sprites * 5;
    ++n_sprites;
    x += 32;
    p[0] = (uint8_t)x;
    p[1] = (uint8_t)y + 32;
    p[2] = palette << 4 | (uint8_t)(x >> 8);
    p[3] = 0xC0 | pattern >> 1;
    p[4] = 0x80 | (pattern & 1) << 6;
}

static int16_t between(int16_t a, int16_t b, uint8_t sub)
{
    int16_t d = b - a;

    if (!d || sub >= PASS)
        return b;
    return d > 0 ? a + (uint8_t)((uint16_t)((uint8_t)d * sub) / PASS) : a - (uint8_t)((uint16_t)((uint8_t)-d * sub) / PASS);
}

static const uint8_t *send_from;
static uint16_t send_n;
static uint8_t send_port;

static void send(void) __naked __preserves_regs(iyl,iyh)
{
/* for (; send_n; --send_n)
 *     z80_outp(send_port, *send_from++); */
__asm
    ld hl,(_send_from)
    ld a,(_send_port)
    ld c,a
    ld de,(_send_n)
    ld b,e
    dec de
    inc d
send_1:
    otir
    dec d
    jr nz,send_1
    ret
__endasm;
}

static void sprites_send(void)
{
    uint8_t n, last = n_sprites, *p;

    for (n = last, p = sprites + n * 5; n < n_last; ++n, p += 5)
        p[3] = 0x40;                        /* hidden, and still 5 bytes */
    n = n_last > last ? n_last : last;
    n_last = last;
    if (!n)
        return;
    z80_outp(0x303B, 0);
    send_from = sprites;
    send_n = (uint16_t)n * 5;
    send_port = 0x57;
    send();
}

/* The pictures of the poses that are new. */
static void poses_send(void)
{
    uint8_t n, look;

    for (n = 0; n != N_FIGURES; ++n) {
        if (!shown[n].on)
            continue;
        look = shown[n].look;
        if (loaded[n] == look)
            continue;
        loaded[n] = look;
        ZXN_WRITE_MMU1(PAGE_POSES + (look >> 4));
        z80_outp(0x303B, n << 1);
        send_from = (const uint8_t *)(0x2000 + ((uint16_t)(look & 15) << 9));
        send_n = 512;
        send_port = 0x5B;
        send();
    }
}

void people_frame(uint8_t sub)
{
    const shown_t *s = shown;
    uint8_t n, i, j, pattern, across, down, palette;
    int16_t x, y, sx;

    n_sprites = 0;
    for (n = 0; n != N_THINGS_SHOWN; ++n, ++s) {
        if (!s->on)
            continue;
        x = between(s->was_x, s->x, sub);
        y = between(s->was_y, s->y, sub);
        if (n < N_FIGURES) {
            pattern = n << 2;
            across = down = 2;
        } else {
            pattern = THING_FIRST + thing_first[s->look];
            across = things[s->look].across;
            down = things[s->look].down;
        }
        /* Read once: with s->palette in the loop, the code of a release build moves its own copy of s
         * at each tile, and the second tile gets another thing's palette. */
        palette = s->palette;
        for (j = down; j; --j, y += 16)
            for (i = across, sx = x; i; --i, sx += 16)
                sprite(sx, y, pattern++, palette);
    }
    frame_wait();
    sprites_send();
    poses_send();
}

void people_gone(void)
{
    uint8_t n;

    for (n = 0; n != N_THINGS_SHOWN; ++n)
        off(n);
    n_sprites = 0;
    sprites_send();
}

/* Before a stage: no sprite shows, and pattern RAM has the things. */
void people_reset(void)
{
    uint8_t n, *p = sprites;

    for (n = 128; n; --n, p += 5) {
        memset(p, 0, 5);
        p[3] = 0x40;
    }
    n_last = 128;
    people_gone();
    memset(loaded, 0xFF, N_FIGURES);
    NR(0x4B, 0);
    colours_load(0x20, D_SPRITES_PAGE, D_SPRITES_AT, 0, 11 * 16);
    ZXN_WRITE_MMU1(PAGE_THINGS);
    sp_spr_4bpp_pattern_upload(THING_FIRST, THING_TILES, (const uint8_t *)0x2000);
}
