#include <string.h>
#include "rules/rules.h"

#ifdef HOST
uint8_t immortal;                   /* for the tests */
#endif

#define LOW(a)   low[(uint16_t)((a) - LOW_AT)]
#define LOW16(a) ((uint16_t)(LOW(a) | (uint16_t)LOW((a) + 1) << 8))

#define FLOOR 0x90

/* Where the tables of the original are, and where they go.
 * WORKAROUND(z88dk #3217): z80asm warns "integer range" for an index into an array of a 16K
 * bank, so each has a pointer to it. The plain form has none. */
static uint8_t *const to_body[11] = { low, wave, drop, hop, shot_steps, gun_places, levels, ladder_ends, points, foe_first, foe_step };
static const uint16_t from_body[11] = { LOW_AT, 0xCAE0, 0xB463, 0xBBDD, 0xAF38, 0xB15F, 0xB361, 0xB120, 0xB9E5, 0xA020, 0xBD21 };
static const uint16_t length_body[11] = { LOW_LEN, sizeof wave, sizeof drop, sizeof hop, sizeof shot_steps, sizeof gun_places,
    sizeof levels, sizeof ladder_ends, sizeof points, sizeof foe_first, sizeof foe_step };
static uint8_t *const *const to = to_body;
static const uint16_t *const from = from_body, *const length = length_body;

void rules_tables(uint8_t (*read)(uint16_t))
{
    uint8_t n, *p;
    uint16_t k, at;

    for (n = 0; n != 11; ++n) {
        p = to[n];
        at = from[n];
        for (k = length[n]; k; --k)
            *p++ = read(at++);
    }
    for (n = 0; n != 4; ++n)
        towers[n] = read(0xB7EA + 2 * n) | (uint16_t)read(0xB7EB + 2 * n) << 8;
}

/* --- small things ----------------------------------------------------------*/

/* Two spans in bytes that wrap: `a` for `an`, and `b` for `bn`. */
static uint8_t meet(uint8_t a, uint8_t an, uint8_t b, uint8_t bn)
{
    if ((uint8_t)(a + an) < b)
        return 0;
    return (uint8_t)(b + bn) >= a;
}

void sound_ask(uint8_t n)
{
    if (g.sound && g.sound > n)
        return;
    g.sound = n;
    g.sound_at = LOW16(0x5BDF + 2 * n);
}

static uint8_t sound_step(void)
{
    uint8_t v;

    if (!g.sound)
        return S_NONE;
    v = LOW(g.sound_at);
    if (v == 0xFF) {
        g.sound = 0;
        return S_NONE;
    }
    ++g.sound_at;
    return v;
}

/* The digits are characters. An addend over 9 carries only once: a fault of the original. */
static void digit_add(uint8_t *p, uint8_t *first, uint8_t n)
{
    n += *p;
    for (;;) {
        if (n < '9' + 1) {
            *p = n;
            return;
        }
        *p = n - 10;
        if (p == first)
            return;
        n = *--p + 1;
    }
}

void score_add(uint8_t digit, uint8_t n)
{
    digit_add(&g.score[digit], g.score, n);
}

static void random_step(void)
{
    uint8_t c = (uint8_t)(g.random2[0] >> 3) ^ g.random2[1], in = c & 1, out, n = 3;

    while (n--) {
        out = g.random2[n] >> 7;
        g.random2[n] = g.random2[n] << 1 | in;
        in = out;
    }
}

/* --- the stage -------------------------------------------------------------*/

/* Up to n pieces of a floor, from `list`: does one hold a thing at `at`? */
static uint8_t on_piece(uint16_t list, uint16_t at, uint8_t n)
{
    uint16_t from;

    do {
        from = LOW16(list);
        if (from & 0x8000)
            return 0;
        if (from < at && LOW16(list + 2) >= at)
            return 1;
        list += 4;
    } while (--n);
    return 0;
}

static uint8_t on_floor(uint8_t y, uint16_t at)
{
    if (y == 0x50)
        return on_piece(g.upper, at, 4);
    if (y == 0x70)
        return on_piece(g.middle, at, 4);
    return y == FLOOR;
}

static uint8_t ladder_at(uint16_t at)
{
    uint16_t p = g.ladders, v, x;
    uint8_t n = 5;

    do {
        v = LOW16(p);
        if (v == 0xFFFF)
            return 0;
        x = v & 0x3FFF;
        if (x < at && x + 6 >= at)
            return 1 + (uint8_t)(v >> 14);
        p += 2;
    } while (--n);
    return 0;
}

/* One step on a ladder. */
static uint8_t climb(uint8_t ladder, uint8_t *y, uint8_t step, uint8_t ahead)
{
    const uint8_t *e;
    uint8_t to;

    if (!ladder)
        return 0;
    e = &ladder_ends[2 * (ladder - 1)];
    to = *y + ahead;
    if (to >= e[0] || to < e[1])
        return 0;
    *y += step;
    return 1;
}

static void left_edge(void)
{
    uint16_t v;

    g.left = g.right - 0x70;
    v = (LOW16(g.ladders) & 0x3FFF) + 6;
    if (v < g.left)
        g.ladders += 2;
}

static void drop_piece(uint16_t *list)
{
    if (LOW16(*list + 2) < g.left)
        *list += 4;
}

static uint16_t at_x(uint8_t x)
{
    return g.left + (x >> 1);
}

/* --- the player ------------------------------------------------------------*/

static void hit_player(void)
{
#ifdef HOST
    if (immortal)
        return;
#endif
    if (g.dying)
        return;
    g.dying = 0x28;
    g.pose = 0x1D;
    g.x &= 0xF8;
    if (g.prone)
        g.y -= 12;
    g.gun = 0;
    g.stabbing = 0;
    sound_ask(9);
}

static void maybe_hit(uint8_t px, uint8_t py, uint8_t x, uint8_t y, uint8_t wide, uint8_t high)
{
    if (meet(px, 1, x, wide) && meet(py, 4, y, high))
        hit_player();
}

static void player_floor(void)
{
    if (g.prone)
        return;
    left_edge();
    drop_piece(&g.upper);
    drop_piece(&g.middle);
    if (g.dying)
        return;
    g.at = at_x(g.climbing ? g.climb_x : g.x);
    g.ladder = ladder_at(g.at);
    if (g.climbing)
        return;
    if (!g.jumping) {
        if (on_floor(g.y, g.at))
            return;
        if (g.x >= g.hold_x)
            g.x = g.hold_x;
        g.jump_y = g.land = g.y;
        g.phase = g.jumping = 0x79;
        g.pose = (g.pose & 1) + 4;
        g.jump_keys = g.keys;
        return;
    }
    if (g.phase < 0x57)
        return;
    {
        uint8_t y = g.land;

        /* From a ladder that has gone, the original falls through the ground and never
         * stops: it writes over itself. Here the ground holds him. */
        if (g.y >= 0x94)
            y = FLOOR;
        else {
            if ((uint8_t)(g.y + 2) < y)
                return;
            g.land += 0x20;
            if (!on_floor(y, g.at))
                return;
        }
        g.y = y;
        g.pose &= 1;
        g.jumping = 0;
    }
}

static void walk(uint8_t way)
{
    static const uint8_t steps[4] = { 0, 2, 0xFE, 0 }, poses[4] = { 0xFF, 0, 1, 0xFF };
    uint8_t x;

    way &= 3;
    x = g.x + steps[way];
    if (x < 0x10 || x >= g.max_x)
        return;
    if (x >= g.hold_x) {
        g.scroll = 0xFF;
        g.leg += 2;
        if (g.jumping)
            g.x = g.hold_x;
        else {
            g.x = (g.leg & 6) + g.hold_x;
            g.pose = 2;
        }
        return;
    }
    g.x = x;
    if (g.jumping || poses[way] == 0xFF)
        return;
    g.pose = poses[way];
    g.leg = 6;
}

static void knife_at(uint8_t right_x, uint8_t left_x, uint8_t y)
{
    uint8_t left = g.pose & 1;

    g.knife.pose = left;
    g.knife.x = g.x + (left ? left_x : right_x);
    g.knife.y = g.y + y;
}

static void lie_down(void)
{
    uint8_t way = g.keys & 3;

    g.x &= 0xF8;
    g.prone = g.x;
    g.y += 12;
    g.pose = way == 1 || way == 2 ? way + 7 : (g.pose & 1) + 8;
}

static void take_ladder(void)
{
    if (!g.climbing) {
        g.climb_x = g.x;
        g.x = (uint8_t)((g.x & 0xF8) + 4) < g.x ? (g.x + 8) & 0xF8 : g.x & 0xF8;
    }
    g.y &= 0xFC;
    g.pose = g.climbing = (g.y >> 4 & 1) + 6;
    g.jumping = 0;
    g.stabbing = 0;
}

static void in_the_air(void)
{
    g.phase += 4;
    g.y = (uint8_t)(g.jump_y + 0x68 - (uint8_t)(wave[g.phase] << 1)) & 0xFE;
    if (g.stabbing) {
        if (!--g.stabbing && g.pose >= 9)
            g.pose -= 6;
    } else if (!(g.keys_before & K_STAB) && g.keys & K_STAB) {
        g.stabbing = 2;
        knife_at(0x16, 0xF9, 10);
        g.pose = (g.pose & 1) + 10;
        sound_ask(8);
    }
    if (g.jump_keys & 3)
        walk(g.jump_keys);
}

static void player_move(void)
{
    uint8_t k, was;

    if (g.jumping) {
        if (climb(g.ladder, &g.y, 0, 0))
            take_ladder();
        else
            in_the_air();
        return;
    }
    if (g.stabbing) {
        if (--g.stabbing)
            return;
        if (g.prone) {
            if (g.pose < 10)
                return;
            g.pose -= 4;
        } else {
            if (g.pose < 2)
                return;
            g.pose -= 10;
        }
        g.keys &= ~K_STAB;
    }
    if (g.prone) {
        g.y -= 12;
        g.pose -= 8;
        g.prone = 0;
    }
    k = g.keys & 0x1F;
    if (k & K_UP && (k & 0x0C) != 0x0C) {
        if (climb(g.ladder, &g.y, 0xFC, 0)) {
            take_ladder();
            return;
        }
        g.climbing = 0;
        if (g.keys_before & K_UP)
            return;
        g.phase = g.jumping = 0x39;
        g.jump_y = g.land = g.y;
        g.jump_keys = g.keys;
        k = g.keys & 3;
        g.pose = 3 + (k == 1 || k == 2 ? k : (g.pose & 1) + 1);
        sound_ask(1);
        in_the_air();
        return;
    }
    if (k & K_DOWN && (k & 0x0C) != 0x0C) {
        if (g.ladder) {
            if (climb(g.ladder, &g.y, 4, 4)) {
                take_ladder();
                return;
            }
            if (!(k & K_STAB)) {
                was = g.climbing;
                g.climbing = 0;
                if (was)
                    return;
            }
        }
        if (!(k & K_STAB) || g.keys_before & K_STAB) {
            lie_down();
            return;
        }
        g.x &= 0xF8;
        g.prone = g.x;
        g.y += 12;
        g.pose = (g.pose & 1) + 12;
        g.stabbing = 2;
        knife_at(0x1E, 0xF8, 6);
        sound_ask(8);
        return;
    }
    k &= 0x13;                      /* up and down together count as neither */
    if ((k & 3) == 3)
        return;
    if ((g.keys & 0x0F) == 0x0C)
        return;
    if (k & K_STAB) {
        if (g.climbing || g.keys_before & K_STAB)
            return;
        g.pose = (g.pose & 1) + 10;
        g.stabbing = 2;
        knife_at(0x16, 0xF9, 10);
        sound_ask(8);
    } else if (k && !g.climbing)
        walk(k);
}

/* 1: the player has died. */
static uint8_t player_step(void)
{
    if (!g.dying) {
        player_move();
        return 0;
    }
    if (!--g.dying) {
        g.dead = 0xFF;
        return 1;
    }
    if (!(g.passes & 1))
        g.x ^= 4;
    return 0;
}

/* --- the player's gun ------------------------------------------------------*/

static void blast(uint8_t x, uint8_t y, uint8_t t)
{
    foe_t *f = &g.foe[BLAST];

    f->act = F_RUN;
    f->pose = 0x1D;
    f->x = x & 0xF8;
    f->y = y;
    g.blast_t = t;
    sound_ask(9);
}

static void round_over(void)
{
    g.firing = 0;
    if (!--g.gun_n)
        g.gun = 0;
}

static void gun_place(void)
{
    const uint8_t *p;
    uint8_t x = g.x;

    if (!g.gun || g.gun == 3)
        return;
    p = gun_places;                 /* y, then x for each pose. A man who dies has one too, past the table */
    if (g.gun == 2)
        p += 15;
    if (x >= g.hold_x)
        x = g.hold_x;
    g.gun_x = x + p[1 + g.pose];
    g.gun_y = g.y + p[0];
}

/* A flame of 56 pixels, in steps of 8. It starts on a multiple of 8. */
static void flame_start(uint8_t x, uint8_t way)
{
    x = (uint8_t)(x + (way ? 0xD8 : 0x10)) & 0xF8;
    g.flame_way = way;
    g.flame_x = x >= 0xC0 ? 0 : x;
    g.flame_sound = 0x10;
}

static void flame_step(void)
{
    if (g.flame_way) {
        g.flame_x -= 8;
        if (g.flame_x != 0xF8)
            return;
    } else {
        g.flame_x += 8;
        if (g.flame_x != 0xE0)
            return;
    }
    g.flame_way |= 0x80;
}

static void lob_step(void)
{
    uint8_t x = g.round.x, y, low_y, level;
    uint16_t at;

    g.lob_phase += 5;
    y = (uint8_t)(g.lob_y + 0x68 - (uint8_t)(wave[g.lob_phase] << 1)) & 0xFE;
    g.round.y = y;
    low_y = y - 0x10;
    if (x < 0x10) {
        round_over();
        return;
    }
    x += g.lob_dx;
    if (g.scroll)
        x -= 2;
    g.round.x = x;
    at = at_x(x - 8);
    level = levels[g.lob_level];
    if (level >= low_y)
        return;
    ++g.lob_level;
    if (!on_floor(level, at) || g.lob_phase < 0x78)
        return;
    g.lob_hit = 0xFF;
    g.lob_hit_x = (x - 8) & 0xF8;
    g.lob_hit_y = level;
    blast(x - 8, level, 8);
    round_over();
}

static void gun_step(void)
{
    uint8_t way = g.pose & 1;

    switch (g.firing) {
    case 2:
        flame_step();
        return;
    case 4:
        g.round.x += g.round.pose & 1 ? 0xFA : 6;
        if (g.scroll)
            g.round.x -= 2;
        if (g.round.x >= (g.round.pose & 1 ? 0xF0 : 0xF6))
            round_over();
        return;
    case 6:
        lob_step();
        return;
    }
    if (g.keys_before & K_SHOOT || !(g.keys & K_SHOOT) || g.climbing || !g.gun)
        return;
    g.firing = g.gun << 1;
    switch (g.gun) {
    case 1:
        flame_start(g.gun_x, way);
        g.flame_y = g.gun_y - 2;
        break;
    case 2:
        g.round.x = g.gun_x + (way ? 0xF9 : 0x18);
        g.round.y = g.gun_y;
        g.round.pose = way + 2;
        g.gun_x += way ? 2 : 0xFE;
        sound_ask(7);
        break;
    case 3:
        g.round.x = g.x + 8;
        g.round.y = g.lob_y = g.y;
        g.lob_phase = 0x32;
        g.lob_level = g.y < 0x51 ? 0 : g.y < 0x71 ? 1 : 2;
        if (g.prone)
            --g.lob_level;
        g.round.pose = 5;
        g.lob_dx = way ? 0xFC : 4;
        sound_ask(7);
        break;
    }
}

/* --- shots -----------------------------------------------------------------*/

static shot_t *shot_free(void)
{
    uint8_t n;

    for (n = 0; n != N_SHOTS; ++n)
        if (g.shot[n].kind & 0x80 && g.shot[n].kind != 0xFF)
            return &g.shot[n];
    return 0;
}

static void shots_step(void)
{
    shot_t *s = g.shot;
    const uint8_t *p;
    uint8_t n = N_SHOTS;

    do {
        if (!(s->kind & 0x80)) {
            p = &shot_steps[3 * s->kind];   /* across, across while the stage moves, down */
            s->x += p[g.scroll ? 1 : 0];
            if (s->x >= 0xF8)
                s->kind = F_NONE;
            else {
                s->y += p[2];
                if (s->y >= 0xA6)
                    s->kind = F_NONE;
            }
        }
        ++s;
    } while (--n);
}

static void foe_shoots(foe_t *f, uint8_t kind)
{
    shot_t *s = shot_free();

    s->kind = kind;
    s->x = f->x + 8;
    s->y = f->y + 8;
    sound_ask(3);
}

/* --- foes ------------------------------------------------------------------*/

static void chute_away(void)
{
    g.chute_down = 1;
}

static void foe_moves(foe_t *f)
{
    uint8_t way = f->move & M_WAY;

    if (!way)
        return;
    f->x += foe_step[(f->fast << 1) + (way != 1)];
    if (g.scroll)
        f->x -= 2;
}

static void foe_stays(foe_t *f)
{
    if (g.scroll)
        f->x -= 2;
}

static void foe_lands(foe_t *f)
{
    f->move &= ~M_FALL;
    f->t = 1;
    f->y0 = f->y;
}

/* The second half of a pass in the air. */
static void foe_air(foe_t *f)
{
    uint8_t y;

    foe_moves(f);
    y = f->land;
    if ((uint8_t)(f->y + 2) < y)
        return;
    f->land += 0x20;
    if (!on_floor(y, f->at))
        return;
    f->y = f->land - 0x20;
    foe_lands(f);
}

static void foe_falls(foe_t *f)
{
    uint8_t y;

    f->t += 4;
    y = (uint8_t)(f->y0 + 0x68 - (uint8_t)(wave[f->t] << 1)) & 0xFE;
    if (y >= 0x92) {
        foe_lands(f);
        return;
    }
    f->y = y;
    f->at = at_x(f->x);
    foe_air(f);
}

static void foe_off(foe_t *f)
{
    f->y0 = f->land = f->y;
    f->t = 0x79;
    f->move |= M_FALL;
    sound_ask(2);
    foe_air(f);
}

static void foe_steps(foe_t *f)
{
    foe_moves(f);
    if (--f->t)
        return;
    f->t = f->period;
    f->pose ^= 1;
}

static void foe_walks(foe_t *f)
{
    if (on_floor(f->y, f->at))
        foe_steps(f);
    else
        foe_off(f);
}

static void foe_leaves(foe_t *f)
{
    uint8_t c = f->x & 0x80 ? 1 : 2;

    f->move = c;
    f->pose = (uint8_t)((((uint8_t)(f->pose + 2) & 0xF8) >> 1) + c - 2) << 1;
    f->act = F_LEAVE;
    f->fast = 1;
    f->t = 1;
    f->period = 1;
}

static void foe_goes(foe_t *f)
{
    if (f->act == F_CHUTE)
        return;
    f->act = f->act == F_LEAVE ? F_KEPT : F_NONE;
}

static void foe_waits(foe_t *f)
{
    if (!--f->t)
        foe_goes(f);
}

static void do_run(foe_t *f)
{
    uint8_t y;

    f->at = at_x(f->x);
    f->ladder = ladder_at(f->at);
    if (f->move & (M_UP | M_DOWN)) {
        uint8_t down = f->move & M_DOWN;

        if (climb(f->ladder, &f->y, down ? 4 : 0xFC, down ? 4 : 0)) {
            f->pose = 0x22;
            foe_stays(f);
            return;
        }
        if (f->pose == 0x22) {
            f->move = g.x >= f->x ? 1 : 2;
            f->pose = 0x16 + f->move;
        }
        f->move &= ~(M_UP | M_DOWN);
        if (f->move & M_LEAVE) {
            foe_leaves(f);
            return;
        }
    } else {
        if (f->move & M_LEAVE) {
            foe_leaves(f);
            return;
        }
        if (!(g.random2[1] & 0x7F)) {
            f->act = F_AIM;
            f->t = 10;
            f->pose |= 1;
            return;
        }
        y = g.prone ? g.y - 12 : g.y;
        if (y < f->y)
            f->move |= M_UP;
        else if (y != f->y)
            f->move |= M_DOWN;
    }
    foe_walks(f);
}

/* The men with flames at the end of the fourth stage. */
static void do_flame_man(foe_t *f)
{
    uint8_t x = f->x, right;

    if (g.boss_t) {
        flame_step();
        if (!(g.flame_way & 0x80))
            return;
        g.boss_t = 0;
        if (f->pose == 0x23) {
            f->y = FLOOR;
            f->pose = g.stood;
        }
        return;
    }
    foe_steps(f);
    if (--g.spawn)
        return;
    g.spawn = g.dog_every;
    x = f->x;
    right = f->move & 1;
    if (right ? x >= g.x || x >= 0xB0 : x < g.x)
        return;
    flame_start(x & 0xF8, right ? 0 : 1);
    g.flame_y = 0x94;
    if (noise[0] & 1) {
        x &= 0xF8;
        f->x = right ? x : x + 2;
        f->y = 0x9C;
        g.stood = f->pose;
        f->pose = 0x23;
        g.flame_y = 0xA0;
    }
    g.boss_t = g.flame_y;
}

static void do_hop(foe_t *f)
{
    uint8_t x;

    f->at = at_x(f->x);
    f->y = f->y0;
    if (!on_floor(f->y, f->at)) {
        foe_off(f);
        return;
    }
    foe_moves(f);
    f->t = (f->t + 1) & 7;
    if (!f->t) {
        if (f->move & M_LEAVE) {
            foe_leaves(f);
            return;
        }
        f->pose ^= 1;
        sound_ask(4);
    }
    f->y = f->y0 - hop[f->t];
    x = f->x;
    if (g.x >= x || (uint8_t)(g.x + 0x24) < x)
        return;
    f->act = F_KICK;
    f->pose = 0x1C;
    f->x = x - 4;
    f->y = f->y0 - 0x10;
    f->t = 0x10;
    sound_ask(5);
}

static void do_throw(foe_t *f)
{
    if (g.beat == 1 && g.side == f->t) {
        uint8_t left = f->pose & 1;

        g.bomb = left + 1;
        g.bomb_x = f->x + (left ? 0xFE : 0x10);
        g.bomb_y = f->y + 4;
        g.bomb_phase = 0x15;
    }
    f->pose = g.x >= f->x ? 0x1A : 0x1B;
    foe_stays(f);
}

static void do_chute(foe_t *f)
{
    f->x = g.chute_x + 0x0E;
    f->y = g.chute_y + 0x20;
    if (!(g.random2[2] & 0x0F) && shot_free())
        foe_shoots(f, 3);
}

static void foe_acts(foe_t *f)
{
    if (f->move & M_FALL) {
        foe_falls(f);
        return;
    }
    switch (f->act) {
    case F_RUN:
        if (g.kind)
            do_flame_man(f);
        else
            do_run(f);
        break;
    case F_GUNNER:
        f->at = at_x(f->x);
        if (f->move & M_LEAVE)
            foe_leaves(f);
        else
            foe_walks(f);
        break;
    case F_HOPPER:
        do_hop(f);
        break;
    case F_THROWER:
        do_throw(f);
        break;
    case F_CHUTE:
        do_chute(f);
        break;
    case F_AIM:
        foe_stays(f);
        if (!--f->t) {
            f->t = 1;
            if (shot_free()) {
                f->t = 8;
                f->act = F_FIRED;
                foe_shoots(f, (f->pose >> 1 & 1) ^ 1);
            }
        }
        break;
    case F_LEAVE:
    case F_CHIEF:
        f->at = at_x(f->x);
        foe_walks(f);
        break;
    case F_KICK:
        foe_moves(f);
        if (!--f->t) {
            f->act = F_HOPPER;
            f->pose = 0x10;
            f->t = 7;
            f->y = f->y0;
        }
        break;
    case F_DYING:
    case F_DOG_DYING:
        foe_waits(f);
        break;
    case F_FIRED:
        foe_stays(f);
        if (!--f->t) {
            f->t = 1;
            f->act = F_RUN;
        }
        break;
    case F_DOG:
        f->x += 4;
        if (f->x >= 0xE4) {
            foe_goes(f);
            break;
        }
        if (g.x < f->x)
            break;
        if ((g.x < 0x40 ? 0x10 : g.x - 0x40) >= f->x)
            break;
        f->act = F_DOG_JUMP;
        f->t = 0x3A;
        break;
    case F_DOG_BACK:
        if (f->x < 4) {
            f->x -= 4;
            foe_goes(f);
        } else
            f->x -= 4;
        break;
    case F_DOG_JUMP:
        f->x += 4;
        if (f->x >= 0xE4) {
            foe_goes(f);
            break;
        }
        f->t += 3;
        f->y = (uint8_t)(0xD0 - wave[f->t]) & 0xFE;
        if (f->y >= 0x98) {
            f->y = 0x98;
            f->act = F_DOG;
        }
        break;
    }
    if (f->x >= 0xE5 || f->x < 5)
        foe_goes(f);
}

static void foe_dies(foe_t *f)
{
    if (f->act == F_CHIEF) {
        score_add(2, 1);
        g.gun = g.chief_gun;
        g.gun_n = (g.gun == 1 ? 3 : 4) + (g.firing ? 1 : 0);
    } else {
        /* A dog has no points of its own for a grenade: the original adds what comes next. */
        score_add(3, points[2 * f->act]);
        score_add(4, points[2 * f->act + 1]);
        if (f->act == F_CHUTE) {
            g.chute_on = 0;
            chute_away();
        }
    }
    f->act = F_DYING;
    f->t = 4;
    f->x &= 0xF8;
    if (f->y >= 0x92)
        f->y = FLOOR;
    f->pose = (f->move & 3) + 0x11;
    sound_ask(8);
}

static void dog_dies(foe_t *f)
{
    score_add(3, 2);
    f->x += 2;
    f->act = F_DOG_DYING;
    f->t = 4;
    g.sound = 5;
    sound_ask(5);
}

static void foe_hits(foe_t *f)
{
    uint8_t a, n;

    if (g.stabbing) {
        if (f->act >= F_DOG) {
            if (f->act == F_DOG_BACK) {
                if (g.prone && meet(g.knife.x, 8, f->x, 0x18))
                    dog_dies(f);
            } else if (meet(g.knife.x, 8, f->x, 0x18) && meet(g.knife.y + 1, 2, f->y, 0x10))
                dog_dies(f);
        } else if (meet(g.knife.x, 8, f->x, 0x14)
                   && meet((uint8_t)(g.prone ? g.knife.y - 0x10 : g.knife.y) + 1, 2, f->y, 0x10))
            foe_dies(f);
    }
    if (g.lob_hit) {
        a = g.lob_hit_x < 0x20 ? 0 : g.lob_hit_x - 0x20;
        n = ~a;
        if (n >= 0x50)
            n = 0x50;
        if (meet(a, n, f->x, 0x14) && meet(g.lob_hit_y - 8, 0x18, f->y, 0x18))
            foe_dies(f);
    }
    if (g.firing == 2) {
        if (meet(g.flame_x, 0x38, f->x, 0x14) && meet(g.flame_y, 8, f->y, 0x18))
            foe_dies(f);
    } else if (g.firing == 4) {
        if (meet(g.round.x, 10, f->x, 0x14) && meet(g.round.y, 8, f->y, 0x18)) {
            if (f->act >= F_DOG)
                dog_dies(f);
            else
                foe_dies(f);
        }
    }
}

static void foes_step(void)
{
    foe_t *f = g.foe;
    uint8_t n = N_FOES - 1;

    do {
        if (!(f->act & 0x80)) {
            foe_acts(f);
            random_step();
            if (!(f->act & 0x80) && f->act != F_DYING && f->act != F_DOG_DYING)
                foe_hits(f);
        }
        ++f;
    } while (--n);
    g.lob_hit = 0;
    if (!--g.beat) {
        g.beat = 0x24;
        g.side = ~g.side;
    }
}

/* --- who comes next --------------------------------------------------------*/

static foe_t *foe_free(uint8_t from, uint8_t n)
{
    foe_t *f = &g.foe[from];

    for (; n; --n, ++f)
        if (f->act & 0x80 && f->act != F_KEPT)
            return f;
    return 0;
}

/* The runners have the first three places. The first of these is kept for a chief or a man
 * with a parachute that comes soon. */
static foe_t *runner_free(void)
{
    if (g.chute_t || g.chief_t)
        return foe_free(1, 2);
    return foe_free(0, 3);
}

static uint8_t all_gone(void)
{
    uint8_t n;

    for (n = 0; n != N_FOES; ++n)
        if (!(g.foe[n].act & 0x80))
            return 0;
    return 1;
}

/* kind 0 a runner, 1 a gunner, 0xFF a hopper. */
static void foe_starts(foe_t *f, uint8_t kind, uint8_t way, uint8_t x, uint8_t y)
{
    f->x = x;
    f->y = y;
    if (kind & 0x80) {
        f->act = F_HOPPER;
        f->move = 2;
        f->y0 = y;
        f->pose = 0x10;
        f->period = 0;
        f->t = 7;
        return;
    }
    f->move = way;
    f->pose = (kind ? 0x0E : 0x16) + way;
    f->act = kind ? F_GUNNER : F_RUN;
    f->period = (noise[2] & 3) + 1;
    f->t = 1;
}

static void spawn_foe(void)
{
    foe_t *f;
    uint8_t floors = 0, kind, way, x, y;

    if (--g.spawn)
        return;
    g.spawn = g.spawn_every;
    if (on_piece(g.upper, g.left + 1, 1))
        floors |= 8;
    if (on_piece(g.middle, g.left + 1, 1))
        floors |= 4;
    if (on_piece(g.upper, g.right - 1, 4))
        floors |= 2;
    if (on_piece(g.middle, g.right - 1, 4))
        floors |= 1;

    f = runner_free();
    if (f) {
        kind = g.random2[2] & g.spawn_mask ? g.random2[1] & 1 : 0xFF;
    } else {
        f = foe_free(3, 2);
        if (!f)
            return;
        floors = 0;
        kind = g.random2[0] & g.spawn_mask ? 1 : 0xFF;
    }
    if (!(kind & 0x80) && g.random2[0] & 1) {
        floors >>= 2;
        x = 6;
        way = 1;
    } else {
        x = 0xE4;
        way = 2;
    }
    if (g.y < 0x60 && floors & 2)
        y = 0x50;
    else if (g.y < 0x80 && floors & 1)
        y = 0x70;
    else
        y = FLOOR;
    foe_starts(f, kind, way, x, y);
}

/* --- the ends of the stages ------------------------------------------------*/

static void boss_starts(void)
{
    uint8_t n = g.stage & 3;

    g.max_x = 0xD8;
    if (!n)
        g.max_x = 0xA0;
    g.hold_x = g.max_x + 1;
    g.boss = g.hold_x >> 1;
    switch (n) {
    case 0:
        g.truck_x = 0x10;
        g.boss_left = 0x12;
        break;
    case 1:
        g.turn = 0;
        g.dog_waits = 0x1C;
        g.boss_left = 8;
        g.dog_n = 4;
        g.dog_every = 8;
        g.dog_wait = 1;
        break;
    case 2:
        for (n = 0; n != 3; ++n) {
            g.gyro[n].x = 0xC0;
            g.gyro[n].y = n ? 0x10 + (n << 4) : 0x18;
            g.gyro[n].vy = 0xFF;
            g.gyro[n].way = 6;
        }
        g.boss_left = 3;
        break;
    default:
        g.turn = 0;
        g.boss_t = 0;
        g.flame_way = 0xFF;
        g.boss_left = 4;
        g.dog_every = 10;
        break;
    }
}

static void truck_men(void)
{
    foe_t *f;
    uint8_t kind;

    if (!g.truck_there)
        return;
    if (!--g.spawn) {
        g.spawn = g.spawn_every;
        kind = 1;
    } else {
        if (--g.boss_t)
            return;
        g.boss_t = g.boss_every;
        kind = 0xFF;
    }
    f = foe_free(0, 5);
    if (!f)
        return;
    f->fast = noise[1] & 1;
    if (--g.boss_left)
        foe_starts(f, kind, 2, 0xE4, FLOOR);
    else
        g.boss_rest = 0x19;
}

static void dogs(void)
{
    foe_t *f;
    uint8_t x, way;

    if (g.dog_wait) {
        --g.dog_wait;
        return;
    }
    if (--g.spawn)
        return;
    g.spawn = 1;
    f = foe_free(0, 5);
    if (!f)
        return;
    g.spawn = (noise[0] & 7) + g.dog_every;
    way = g.turn ? 2 : 1;
    x = g.turn ? 0xE4 : 8;
    f->act = g.turn ? F_DOG_BACK : F_DOG;
    f->pose = g.turn ? 0x21 : 0x20;
    f->move = way;
    f->fast = 1;
    f->x = x;
    f->y = 0x98;
    if (--g.dog_n) {
        if (g.dog_n != 2)
            return;
        f = foe_free(0, 5);
        if (f)
            foe_starts(f, 1, way, x, FLOOR);
        return;
    }
    g.dog_n = 4;
    g.dog_waits -= 4;
    g.dog_wait = g.dog_waits;
    g.turn = ~g.turn;
    if (!--g.boss_left)
        g.boss_rest = 0x19;
}

static void pull(uint8_t at, uint8_t to, uint8_t *v, uint8_t *way, uint8_t by)
{
    if (at < to ? *way & 2 : *way & 1) {        /* it goes away from the target: slower */
        if (*v >= by) {
            *v -= by;
            return;
        }
        *v = 1;
        *way ^= 3;
        return;
    }
    *v = *v > (uint8_t)~by ? 255 : *v + by;
}

static void gyro_gone(gyro_t *y)
{
    foe_t *f = &g.foe[BLAST];

    f->act = F_RUN;
    f->pose = 0x1D;
    f->x = (y->x + 0x10) & 0xF8;
    f->y = y->y + 4;
    g.blast_t = 0x10;
    if (!--g.boss_left)
        g.boss_rest = 0x19;
    y->way = 0xFF;
    score_add(2, 2);
    sound_ask(9);
}

static void gyro_step(gyro_t *y, uint8_t to_x, uint8_t to_y)
{
    uint8_t wx, wy, v, p;
    shot_t *s;

    if (g.boss_t == 1 && (s = shot_free()) != 0) {
        s->kind = y->way & 1 ? 2 : 3;
        s->x = y->x + 0x1C;
        s->y = y->y + 0x10;
        sound_ask(3);
    }
    if ((g.stabbing && meet(g.knife.x, 8, y->x + 0x18, 8) && meet(g.knife.y + 1, 2, y->y + 8, 0x10))
        || (g.firing == 4 && meet(g.round.x, 10, y->x + 8, 0x30) && meet(g.round.y, 8, y->y + 8, 0x10)))
        gyro_gone(y);

    wx = y->way;
    pull(y->x, to_x, &y->vx, &wx, y->pull);
    wx &= 3;
    wy = y->way >> 2;
    v = y->vy;
    pull(y->y, to_y, &v, &wy, y->pull);
    p = y->y;
    y->fy += v;
    if (y->fy < v)
        p += wy & 1 ? 2 : 0xFE;
    if (p < 0x18) {
        wy ^= 3;
        v = 0xFF;
        p -= 2;
    }
    if (p >= 0x88) {
        wy ^= 3;
        v = 0xFF;
        p -= 2;
    }
    y->y = p;
    y->vy = v;
    y->way = (uint8_t)(wy << 2) + wx;
    y->fx += y->vx;
    if (y->fx >= y->vx)
        return;
    p = y->x + (y->way & 1 ? 2 : 0xFE);
    if (p >= 4 && p < 0xC2)
        y->x = p;
}

static void gyros(void)
{
    uint8_t n, to_x = g.x, to_y = g.y;

    if (!g.boss_left)
        return;
    g.turn = ~g.turn;
    for (n = 0; n != 3; ++n)
        if (!(g.gyro[n].way & 0x80)) {
            gyro_step(&g.gyro[n], to_x, to_y);
            to_x = 0x68;                        /* only the first one follows the player */
            to_y = 0x38;
        }
    if (!--g.boss_t)
        g.boss_t = g.boss_every;
    if (!g.sound)
        sound_ask(6);
}

static void flame_men(void)
{
    if (!(g.foe[0].act & 0x80))
        return;
    g.flame_way |= 0x80;
    g.kind = 0xFF;
    if (!--g.boss_left) {
        g.boss_rest = 0x18;
        return;
    }
    g.turn = ~g.turn;
    foe_starts(&g.foe[0], 0, g.turn ? 2 : 1, g.turn ? 0xE4 : 8, FLOOR);
}

/* 1: the stage is over. */
static uint8_t next_foes(void)
{
    if (!g.boss) {
        spawn_foe();
        return 0;
    }
    if (!(g.boss & 0x80)) {
        if (all_gone())
            g.boss = g.foe[BLAST].act;
        return 0;
    }
    if (g.boss_rest) {
        if (!all_gone())
            return 0;
        g.boss = g.foe[BLAST].act;
        return !--g.boss_rest;
    }
    switch (g.stage & 3) {
    case 0:
        truck_men();
        break;
    case 1:
        dogs();
        break;
    case 2:
        gyros();
        break;
    case 3:
        flame_men();
        break;
    }
    return 0;
}

/* What the end of a stage does in the first half of a pass. */
static void boss_first(void)
{
    if (!(g.boss & 0x80))
        return;
    switch (g.stage & 3) {
    case 0:
        if (!g.sound)
            sound_ask(5);
        if (g.truck_there)
            break;
        if ((uint8_t)(g.truck_x + 8) == 0xE0)
            g.truck_there = 0xFF;
        else
            g.truck_x += 8;
        break;
    case 3:
        if (!(g.flame_way & 0x80))
            maybe_hit(g.x + 11, g.y + 6, g.flame_x, g.flame_y - 8, 0x38, 0x0E);
        break;
    }
}

/* --- things that the stage brings ------------------------------------------*/

static void bring_slot(uint8_t *slots, uint8_t *next)
{
    *next = (*next + 1) & 3;
    if (!*next)
        *next = 1;
    slots[*next - 1] = 0xF0;
}

/* The original subtracts with a borrow that is left from the place before, so a tower or a
 * mine can come one unit late. The result is the borrow for the mines. */
static uint8_t bring_towers(void)
{
    uint8_t n, borrow = 0;
    uint16_t t;

    for (n = 0; n != 4; ++n) {
        t = towers[n] + borrow;
        if (t == g.right) {
            bring_slot(g.tower, &g.tower_next);
            return 0;
        }
        borrow = g.right < t;
    }
    return borrow;
}

static void bring_mines(uint8_t borrow)
{
    if (LOW16(g.mine_list) + borrow != g.right)
        return;
    g.mine_list += 2;
    bring_slot(g.mine, &g.mine_next);
}

/* A man who throws grenades, from the right. If his place is taken, somebody leaves. */
static void thrower_place(void)
{
    foe_t *f = foe_free(3, 2);

    g.thrower_want = 0;
    if (f) {
        f->act = F_KEPT;
    } else {
        f = &g.foe[3];
        if (f->act == F_THROWER)
            ++f;
        f->move |= M_LEAVE;
    }
    g.thrower_foe = (uint8_t)(f - g.foe);
}

static void bring_throwers(void)
{
    foe_t *f;

    if (!g.thrower_t) {
        if (LOW16(g.throwers) != g.right)
            return;
        g.throwers += 2;
        g.thrower_t = g.thrower_want = 0x32;
        thrower_place();
        return;
    }
    if (g.thrower_want)
        thrower_place();
    if (--g.thrower_t)
        return;
    if (g.thrower_want) {
        ++g.thrower_t;
        return;
    }
    f = &g.foe[g.thrower_foe];
    f->act = F_THROWER;
    f->x = 0xE4;
    f->y = FLOOR;
    f->t = g.thrower_side = ~g.thrower_side;
}

static void bomb_step(void)
{
    uint8_t x, y;

    if (!g.bomb)
        return;
    g.bomb_phase += 6;
    y = (uint8_t)(0xB0 - wave[g.bomb_phase]) & 0xFE;
    g.bomb_y = y;
    if (y >= 0xA2) {
        blast(g.bomb_x - 8, FLOOR, 8);
        maybe_hit(g.x + 8, g.y, g.foe[BLAST].x, FLOOR, 0x18, 0x10);
        g.bomb = 0;
        return;
    }
    x = g.bomb_x + (g.bomb == 1 ? 4 : 0xFC);
    if (g.scroll)
        x -= 2;
    if (x < 8)
        g.bomb = 0;
    else
        g.bomb_x = x;
}

static void chute_falls(void)
{
    foe_t *f = &g.foe[0];
    const uint8_t *p;

    if (g.chute_down) {
        g.chute_y += 6;
        if (f->y < 0x8C)
            return;
        f->act = F_HOPPER;
        f->move = 2;
        f->y0 = FLOOR;
        f->t = 7;
        g.chute_on = 0;
        return;
    }
    if (!--g.chute_n) {
        p = &drop[g.chute_at];
        if (*p & 0x80) {
            chute_away();
            return;
        }
        g.chute_n = p[0];
        g.chute_dx = p[1];
        g.chute_dy = p[2];
        g.chute_at += 3;
    }
    g.chute_x += g.chute_dx;
    g.chute_y += g.chute_dy;
}

static void bring_chutes(void)
{
    foe_t *f = &g.foe[0];

    if (g.chute_on & 0x80) {
        chute_falls();
        return;
    }
    if (!g.scroll)
        return;
    if (!g.chute_t) {
        if (LOW16(g.chutes) != g.right)
            return;
        g.chutes += 2;
        g.chute_t = 0x38;
        f->move |= M_LEAVE;
        return;
    }
    if (--g.chute_t)
        return;
    g.chute_x = 0xE0;
    g.chute_y = 0x18;
    f->act = F_CHUTE;
    f->x = 0x50;
    f->y = 0x28;
    f->pose = 0x11;
    g.chute_down = 0;
    g.chute_on = 0xFF;
    g.chute_at = 0;
    g.chute_n = 1;
}

static void bring_chiefs(void)
{
    foe_t *f = &g.foe[0];
    uint8_t v;

    if (!g.chief_t) {
        if (LOW16(g.chiefs) != g.right)
            return;
        v = LOW(g.chiefs + 2);
        g.chiefs += 3;
        g.chief_gun = v & 3;
        g.chief_y = levels[v >> 2];
        g.chief_t = 0x38;
        f->move |= M_LEAVE;
        return;
    }
    if (--g.chief_t)
        return;
    f->act = F_CHIEF;
    f->move = 2;
    f->t = 1;
    f->period = 5;
    f->x = 0xE4;
    f->y = g.chief_y;
    f->pose = 0x1E;
    f->fast = 0;
}

/* The player's gun clears mines. */
static void mines_cleared(void)
{
    uint8_t n, a, w;
    uint8_t *m = g.mine;

    for (n = 3; n; --n, ++m) {
        if (!*m)
            continue;
        w = *m;
        if (g.lob_hit && g.lob_hit_y >= 0x88) {
            a = g.lob_hit_x < 0x20 ? 0 : g.lob_hit_x - 0x20;
            if (meet(w, 0x10, a, (uint8_t)~a < 0x50 ? ~a : 0x50))
                *m = 0;
        }
        if (g.firing == 2 && g.flame_y >= 0x98 && meet(w, 0x10, g.flame_x, 0x38))
            *m = 0;
        if (g.firing == 4 && g.round.y >= 0x98 && meet(w, 0x10, g.round.x, 0x10))
            *m = 0;
    }
}

static void blast_step(void)
{
    if (!g.blast_t)
        return;
    if (!--g.blast_t)
        g.foe[BLAST].act = 0xFF;
    else if (!(g.blast_t & 1))
        g.foe[BLAST].x ^= 4;
}

static void clock_step(void)
{
    uint8_t n;

    if (g.scroll || g.boss)
        g.clock = 0x85;
    else if (!--g.clock) {
        g.boss_every -= 2;
        if (!g.boss_every) {
            g.spawn_mask = g.spawn_mask >> 1 | 1;
            g.boss_every = 1;
        }
        g.clock = 0x42;
    }
    for (n = 0; n != 6 && g.score[n] == g.next_life[n]; ++n)
        ;
    if (n != 6 && g.score[n] < g.next_life[n])
        return;
    digit_add(&g.next_life[1], g.next_life, 7);
    ++g.lives;
}

static void player_hits(void)
{
    uint8_t x = (g.x >= g.hold_x ? g.hold_x : g.x) + 11, y = g.y + 6, n;
    foe_t *f = g.foe;
    shot_t *s = g.shot;

    if (g.prone) {
        x += 8;
        y -= 8;
    }
    for (n = N_FOES - 1; n; --n, ++f)
        if (!(f->act & 0x80) && f->act != F_DYING)
            maybe_hit(x, y, f->x + 4, f->y + 4, 0x10, 0x18);
    for (n = N_SHOTS; n; --n, ++s)
        if (!(s->kind & 0x80))
            maybe_hit(x, y, s->x, s->y - 4, 8, 2);
    if (g.bomb)
        maybe_hit(x, y, g.bomb_x, g.bomb_y, 0x0E, 0x0E);
    if (g.y < 0x8C)
        return;
    for (n = 0; n != 3; ++n)
        if (g.mine[n] && meet(g.x + 8, 8, g.mine[n] + 4, 8))
            hit_player();
}

static void slots_move(uint8_t *p)
{
    uint8_t n = 3;

    do {
        if (*p)
            *p -= 2;
        ++p;
    } while (--n);
}

/* --- a pass ----------------------------------------------------------------*/

uint8_t rules_pass(uint8_t keys)
{
    /* First half: the stage and what it brings. */
    slot[0] = sound_step();
    if (g.scroll) {
        ++g.scrolled;
        if (!(g.stage & 3))
            slots_move(g.tower);
    }
    if (g.firing == 2 && g.flame_way & 0x80)
        round_over();
    if (g.scroll)
        slots_move(g.mine);
    if (!g.dying && g.x >= g.hold_x)
        g.x = g.hold_x;             /* the steps in place are over */
    boss_first();
    if (g.scroll) {
        bring_mines(bring_towers());
        bring_throwers();
    }
    bomb_step();
    bring_chutes();
    if (g.scroll)
        bring_chiefs();
    mines_cleared();

    if (g.sound)
        slot[1] = sound_step();
    else if (g.flame_sound) {
        --g.flame_sound;
        slot[1] = (uint8_t)(((g.flame_sound & 3) ^ 3) + 1) << 1 | 1;
    } else
        slot[1] = g.bomb ? (uint8_t)(g.bomb_y - 0x68) << 2 | 1 : S_NONE;
    if (g.scroll && !(g.scrolled & 7)) {
        if (g.column == g.columns)
            boss_starts();
        else
            ++g.column;
    }

    /* Second half: the player and the foes. */
    g.scroll = 0;
    g.keys_before = g.keys;
    g.keys = keys;
    player_floor();
    if (player_step())
        return E_DEAD;
    if (g.scroll) {
        ++g.right;
        ++g.scrolled;
    }
    foes_step();
    gun_place();
    gun_step();
    shots_step();
    if (next_foes()) {
        return E_CLEARED;
    }
    blast_step();
    clock_step();
    player_hits();
    ++g.passes;
    return E_GO;
}

/* --- games and stages ------------------------------------------------------*/

void rules_new(void)
{
    const uint8_t *p = foe_first;
    uint8_t n;

    memset(&g, 0, sizeof g);
    for (n = 0; n != 5; ++n) {
        g.foe[n].move = p[1];
        g.foe[n].fast = p[2];
        g.foe[n].period = p[5];
        p += 16;
    }
    memset(g.score, '0', sizeof g.score);
    memset(g.next_life, '0', sizeof g.next_life);
    g.next_life[1] = '3';
    g.lives = 3;
    g.boss_every = 0x28;
    g.spawn_mask = 7;
    g.spawn_every = 0x14;
}

void rules_place(void)
{
    uint8_t n;

    g.x = 0x40;
    g.y = FLOOR;
    g.boss_t = g.spawn = 0x19;
    g.pose = 0;
    g.sound = 0;
    g.jumping = g.climbing = g.prone = 0;
    g.firing = 0;
    g.dead = g.dying = 0;
    g.bomb = 0;
    g.chute_on = 0;
    g.boss_rest = 0;
    for (n = 0; n != 3; ++n)
        g.mine[n] = 0;
    for (n = 0; n != N_SHOTS; ++n)
        g.shot[n].kind = F_NONE;
}

void rules_stage(void)
{
    static game_t keep;
    uint16_t p;
    uint8_t n;

    keep = g;
    memset(&g, 0, sizeof g);
    memcpy(g.score, keep.score, sizeof g.score);
    memcpy(g.next_life, keep.next_life, sizeof g.next_life);
    memcpy(g.random2, keep.random2, sizeof g.random2);
    memcpy(g.gyro, keep.gyro, sizeof g.gyro);
    memcpy(g.foe, keep.foe, sizeof g.foe);
    g.stage = keep.stage;
    g.at = keep.at;
    g.ladder = keep.ladder;
    g.columns = keep.columns;
    g.lives = keep.lives;
    g.spawn_every = keep.spawn_every;
    g.spawn_mask = keep.spawn_mask;
    g.boss_every = keep.boss_every;
    g.side = keep.side;
    g.thrower_side = keep.thrower_side;
    g.chute_down = keep.chute_down;

    g.clock = 0xA6;
    g.random2[0] = 0xFF;
    g.max_x = 0xC0;
    g.hold_x = 0x68;
    g.beat = 0x24;
    g.passes = 0;
    g.column = 29;                  /* 28 in view, and the next */
    g.right = 0x70;
    for (n = 0; n != 3; ++n)
        g.gyro[n].pull = LOW(0x5BCF + 6 * n + 5);

    p = LOW16(0x5B37 + 2 * (g.stage & 3));
    g.ladders = LOW16(p);
    g.upper = LOW16(p + 2);
    g.middle = LOW16(p + 4);
    g.throwers = LOW16(p + 6);
    g.chiefs = LOW16(p + 8);
    g.mine_list = LOW16(p + 10);
    g.chutes = LOW16(p + 12);
    for (n = 0; n != N_FOES; ++n)
        g.foe[n].act = F_NONE;
    rules_place();
}

uint8_t rules_lost(void)
{
    uint8_t n;

    if (!--g.lives)
        return 0;
    for (n = 0; n != N_FOES; ++n)
        if (!(g.foe[n].act & 0x80))
            g.foe[n].act = F_NONE;
    if (g.chute_on & 0x80)
        chute_away();
    if (g.boss) {
        if (g.stage & 3)
            boss_starts();
        else
            g.boss_left = 0x12;
        g.boss = 1;
    }
    rules_place();
    return 1;
}

void rules_bonus(void)
{
    ++g.lives;
    g.spawn_mask = g.spawn_mask >> 1 | 1;
    g.spawn_every = g.spawn_every < 8 ? 1 : g.spawn_every - 8;
    g.boss_every = g.boss_every < 10 ? 1 : g.boss_every - 10;
}
