/* The order of the game: the menu, the stages, and what is between them. The texts are the
 * original's, named here by their addresses. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "rules/rules.h"
#include "game/machine.h"
#include "game/pages.h"
#include "view/view.h"
#include "flow/flow.h"

#define TEXT_AUTHORS   0x805E
#define TEXT_CONTROL   0x80D5
#define TEXT_KEYS      0x814E
#define TEXT_NAMES     0x8181       /* the six keys: what they are now */
#define NAMES          0x8188
#define TEXT_HAPPY     0x81D1
#define TEXT_STAB      0xA195
#define TEXT_OVER      0xA1C1
#define TEXT_RESCUE    0xA236
#define NAME           0xA23D       /* of the stage, in that text */
#define STAGE_NAMES    0xA304       /* 12 characters each */
#define TEXT_CLEAR     0x6488       /* the way, the place and the letters go back */
#define TEXT_PANEL     0xA4E1
#define STAGE_NUMBER   0xA515       /* two digits in that text */
#define BEST           0xA530
#define TEXT_DONE      0x5F0F
#define KEY_NAMES      0x8285       /* 5 for each half row, from the last but one */
#define KEYS_CURSOR    0x82BE
#define KEYS_SINCLAIR  0x82C8

/* --- the menu --------------------------------------------------------------*/

/* A key that is down: its row and bits, and its name. 0: none. */
static uint8_t key_down(uint8_t *k)
{
    uint8_t r = 0xFE, e, b, v;

    for (e = 8; e; --e) {
        v = z80_inp((uint16_t)r << 8 | 0xFE) | 0xE0;
        for (b = 4; b != 0xFF; --b)
            if (!(v & 1 << b)) {
                k[0] = r;
                k[1] = v;
                return orig(KEY_NAMES + 5 * e + b);
            }
        r = r << 1 | 1;
    }
    return 0;
}

static void keys_choose(void)
{
    /* WORKAROUND(z88dk #3217): as in src/view/people.c, a pointer to each array. */
    static const uint8_t place_body[6] = { 2, 3, 4, 5, 1, 0 };   /* up, down, left, right, stab, shoot */
    static const uint8_t *const place = place_body;
    uint8_t n, i, c, k[2], names[6];

    for (;;) {
        view_do(V_MENU, 0);
        for (n = 0; n != 6; ++n)
            orig_put(NAMES + n, '?');
        view_do(V_TEXT, TEXT_KEYS);
        for (n = 0; n != 6; ++n) {
            keys_up();
            do {
                do {
                    frame_wait();
                    c = key_down(k);
                } while (!c);
                for (i = 0; i != n; ++i)
                    if (names[i] == c)
                        c = 0;
            } while (!c);
            names[n] = c;
            orig_put(NAMES + n, c);
            view_do(V_TEXT, TEXT_NAMES);
            keys_of[2 * place[n]] = k[0];
            keys_of[2 * place[n] + 1] = k[1];
        }
        wait_50ths(50);
        keys_up();
        view_do(V_TEXT, TEXT_HAPPY);
        for (;;) {
            if (!(z80_inp(0x7FFE) & 8))
                break;
            if (!(z80_inp(0xDFFE) & 16))
                return;
        }
    }
}

static void menu(void)
{
    uint8_t n;
    uint16_t from;

    view_do(V_MENU, 0);
    view_do(V_TEXT, TEXT_AUTHORS);
    wait_50ths(200);
    view_do(V_MENU, 0);
    view_do(V_TEXT, TEXT_CONTROL);
    keys_up();
    do {
        n = ~z80_inp(0xF7FE) & 0x0F;
        frame_wait();
    } while (!n);
    control = n & 1 ? 1 : n & 2 ? 2 : n & 4 ? 3 : 4;
    if (control == BY_KEYS)
        keys_choose();
    else if (control != BY_KEMPSTON) {
        from = control == 3 ? KEYS_CURSOR : KEYS_SINCLAIR;
        for (n = 0; n != 10; ++n)
            keys_of[n] = orig(from + n);
    }
}

/* --- a game ----------------------------------------------------------------*/

static uint8_t shown_gun, shown_n, shown_lives;

static void panel_step(void)
{
    static uint8_t last_body[6];        /* WORKAROUND(z88dk #3217): a pointer to it */
    static uint8_t *const last = last_body;
    uint8_t n, same = 1;

    for (n = 0; n != 6; ++n)
        if (last[n] != g.score[n]) {
            last[n] = g.score[n];
            same = 0;
        }
    if (!same)
        view_do(V_SCORE, 0);
    n = g.gun_n - (g.firing ? 1 : 0);
    if (g.gun != shown_gun || (g.gun && n != shown_n)) {
        shown_gun = g.gun;
        shown_n = n;
        view_do(V_ROUNDS, 0);
    }
    if (g.lives != shown_lives) {
        shown_lives = g.lives;
        view_do(V_LIVES, shown_lives);
    }
}

/* The captives at the wall, with a siren. */
static void intro(void)
{
    uint8_t n, e, flash = 0;
    uint16_t from = STAGE_NAMES + 12 * (g.stage & 3);

    for (n = 0; n != 12; ++n)
        orig_put(NAME + n, orig(from + n));
    view_do(V_STAGE, 4);
    view_do(V_TEXT, TEXT_CLEAR);
    view_do(V_TEXT, TEXT_RESCUE);
    view_do(V_SHOW, 0);
    for (n = 3; n; --n) {
        for (e = 0xFE; e >= 0x64; e -= 10) {
            sound_frame(e);
            view_do(V_INTRO, flash++);
            wait_50ths(1);
        }
        for (e = 50; e; --e) {
            sound_frame(0x64);
            view_do(V_INTRO, flash++);
            wait_50ths(1);
        }
        for (e = 0x64; e < 0xFA; e += 6) {
            sound_frame(e);
            view_do(V_INTRO, flash++);
            wait_50ths(1);
        }
    }
    sound_off();
}

/* Until something ends it: an E_ result. */
static uint8_t play(void)
{
    uint16_t start = ticks_now(), t;
    uint8_t r = E_GO;

    view_do(V_STATE, 0);
    for (;;) {
        t = ticks_now() - start;
        if (t >= PASS) {
            start += t >= 4 * PASS ? t : PASS;      /* after a long stop, do not run after the time */
            noise_make();
            pass_keys = keys_read();
            r = rules_do(R_PASS, pass_keys);
            pass_done = r + 1;
            if (r != E_GO)
                return r;
            sound_pass();
            view_do(V_STATE, 0);
            panel_step();
            t = ticks_now() - start;
        }
        view_do(V_FRAME, t > PASS ? PASS : (uint8_t)t);
    }
}

static void stage(void)
{
    intro();
    view_do(V_STAGE, g.stage & 3);
    rules_do(R_STAGE, 0);
    view_do(V_TEXT, TEXT_CLEAR);
    view_do(V_TEXT, TEXT_PANEL);
    view_do(V_BEST, 0);
    view_do(V_LIVES, g.lives);
    view_do(V_SCORE, 0);
    shown_lives = g.lives;
    shown_gun = 0;
    view_do(V_SHOW, 0);
}

static void number_up(void)
{
    uint8_t v = orig(STAGE_NUMBER + 1) + 1;

    if (v == '9' + 1) {
        v = '0';
        orig_put(STAGE_NUMBER, orig(STAGE_NUMBER) + 1);
    }
    orig_put(STAGE_NUMBER + 1, v);
}

static void game(void)
{
    uint8_t r;

    rules_do(R_NEW, 0);
    orig_put(STAGE_NUMBER, '0');
    orig_put(STAGE_NUMBER + 1, '1');
    for (;;) {
        stage();
        for (;;) {
            r = play();
            sound_off();
            if (r == E_CLEARED)
                break;
            if (!rules_do(R_LOST, 0))
                return;
            shown_lives = g.lives;
            view_do(V_LIVES, g.lives);
            view_do(V_ROUNDS, 0);
            wait_50ths(100);
        }
        ++g.stage;
        if (!(g.stage & 3)) {
            wait_50ths(100);
            rules_do(R_BONUS, 0);
            view_do(V_DARK, 0);
            view_do(V_TEXT, TEXT_CLEAR);
            view_do(V_TEXT, TEXT_DONE);
            wait_50ths(256);
            view_do(V_DARK, 0);
            wait_50ths(256);
        }
        number_up();
    }
}

static void best(void)
{
    uint8_t n;

    for (n = 0; n != 6; ++n)
        if (g.score[n] != orig(BEST + n))
            break;
    if (n != 6 && g.score[n] < orig(BEST + n))
        return;
    for (n = 0; n != 6; ++n)
        orig_put(BEST + n, g.score[n]);
    view_do(V_BEST, 0);
}

void *flow_run(void)
{
    if (!load_all()) {
        ZXN_NEXTREG(0x4A, 0xE0);            /* the card failed after the start: a red screen */
        ZXN_NEXTREG(0x69, 0);
        ZXN_NEXTREG(0x68, 0x80);
        for (;;)
            ;
    }
    view_do(V_POSES, 0);
    rules_do(R_TABLES, 0);
    machine_on();
    menu();
    view_do(V_DARK, 0);
    for (;;) {
        view_do(V_TEXT, TEXT_CLEAR);
        view_do(V_TEXT, TEXT_STAB);
        do
            frame_wait();
        while (!(keys_read() & K_STAB));
        game();
        view_do(V_TEXT, TEXT_CLEAR);
        view_do(V_TEXT, TEXT_OVER);
        best();
        keys_up();
    }
}
