/* The way into bank view. */
#include <stdint.h>
#include <arch/zxn.h>

#include "copper/copper.h"
#include "rules/rules.h"
#include "game/machine.h"
#include "view/view.h"
#include "view/inside.h"

static uint16_t old_x, new_x;       /* of the scenery, in pixels */
static uint8_t last_frame;

static void clips_open(void)
{
    NR(0x1C, 0x0F);
    NR(0x18, 0);
    NR(0x18, 255);
    NR(0x18, 0);
    NR(0x18, 191);
    NR(0x1B, 0);
    NR(0x1B, 159);
    NR(0x1B, 0);
    NR(0x1B, 255);
}

static void dark(void)
{
    sp_copper_mode(SP_COPPER_STOP);
    people_gone();
    NR(0x15, 0x40);
    NR(0x69, 0);
    NR(0x2F, 0);
    NR(0x30, 0);
    NR(0x16, 0);
    text_clear();
}

static void rounds(void)
{
    static const uint16_t icons[3] = { 0xB9DF, 0xB9E1, 0xB9E3 };
    uint8_t n;

    text_blank(2, 22, 16);
    text_blank(2, 23, 16);
    if (!g.gun)
        return;
    text_say(orig16(icons[g.gun - 1]));
    for (n = g.gun_n; n < 3; ++n) {
        text_blank(2 + (n << 2), 22, 4);
        text_blank(2 + (n << 2), 23, 4);
    }
}

void *view_run(void *request)
{
    const request_t *q = request;
    uint8_t n = (uint8_t)q->n, k;

    switch (q->what) {
    case V_DARK:
        dark();
        break;
    case V_MENU:                    /* the texts are in front of the picture */
        text_start();
        text_clear();
        clips_open();
        NR(0x15, 0x55);
        break;
    case V_STAGE:
        dark();
        text_start();
        people_reset();
        place_make(n);
        break;
    case V_SHOW:
        old_x = new_x = 0;
        place_show();
        break;
    case V_STATE:
        old_x = new_x;
        new_x = (g.right - 0x70) << 1;
        people_state();
        break;
    case V_FRAME:
        people_frame(n);
        place_scroll(n >= PASS ? new_x : old_x + (uint8_t)((uint8_t)(new_x - old_x) * n / PASS));
        ++pictures;
        k = frames - last_frame;
        last_frame = frames;
        if (k > 1 && k < 25)        /* more is a pause */
            late += k - 1;
        break;
    case V_STILL:
        people_gone();
        break;
    case V_TEXT:
        text_say(q->n);
        break;
    case V_SCORE:
        text_digits(8, 0, 0, g.score);
        break;
    case V_BEST:
        text_digits(24, 0, 0xA530, 0);
        break;
    case V_LIVES:
        text_say(0xA5C5);
        if (n > 7)                  /* the room up to the best score */
            n = 7;
        while (n--)
            text_say(0xA5D2);
        text_say(0xA5E3);
        break;
    case V_ROUNDS:
        rounds();
        break;
    case V_INTRO:
        text_colour(7, 4, 20, n & 1 ? 6 : 2);
        text_colour(10, 9, 12, n & 7);
        break;
    case V_POSES:
        people_make();
        break;
    }
    return 0;
}
