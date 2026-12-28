#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "rules/rules.h"
#include "game/machine.h"
#include "game/pages.h"

volatile uint16_t ticks;
volatile uint8_t frames;
uint16_t pictures, late;
uint8_t pass_keys, pass_done;
static uint8_t frame_ticks;

/* --- the speaker -----------------------------------------------------------
 *
 * The original holds the speaker in a loop while it waits for the interrupt: half a wave
 * is 27 c + 19 T-states of 3.5 MHz. Its first frame of a pass is silent, and in the other
 * two the sound starts when the work is done. CTC channel 0 does the same here. */

void wave_isr(void);                /* wave.asm */
extern volatile uint8_t wave_count, wave_low, wave_high, wave_wait, wave_noise, wave_step;
void wave_start(void);
void wave_stop(void);

static volatile uint8_t next_sound, part = 3, now[2];

/* half: c of the wave. wait: tenths of a frame before it starts. */
static void tone(uint8_t half, uint8_t noisy, uint8_t wait)
{
    uint16_t t;
    uint8_t n = 1;

    if (noisy) {                    /* noise: random low halves, in steps of 10 */
        wave_noise = 1;
        wave_step = 135;
        wave_low = 1;
        wave_high = half / 10 + 1;
    } else {
        t = (uint16_t)half * 27 / 2 + 9;    /* 16 T-states of 28 MHz each */
        while (t > 255) {
            t -= t >> 1;
            n <<= 1;
        }
        wave_noise = 0;
        wave_step = (uint8_t)t;
        wave_low = wave_high = n;
    }
    wave_wait = wait;
    wave_start();
}

static void frame(void)
{
    uint8_t p = part;

    ++frames;
    ticks += frame_ticks;
    wave_stop();
    if (next_sound) {
        tone(next_sound, 0, 0);
        next_sound = 0;
        return;
    }
    if (p < 3) {
        part = p + 1;
        if (p && now[p - 1])
            tone(now[p - 1] >> 1, now[p - 1] & 1, p == 1 ? 4 : 2);
    }
}

void sound_pass(void)
{
    now[0] = slot[1];
    now[1] = slot[0];
    part = 0;
}

void sound_frame(uint8_t half)
{
    next_sound = half;
}

void sound_off(void)
{
    next_sound = 0;
    part = 3;
}

/* --- time ------------------------------------------------------------------*/

static uint8_t vectors[63];         /* 32 of them, on a multiple of 32 */

void machine_on(void)
{
    uint8_t *v = (uint8_t *)(((uint16_t)vectors + 31) & 0xFFE0);

    frame_ticks = 6;
    sp_irq_im2_on(v, frame);
    intrinsic_di();
    *(uint16_t *)(v + 6) = (uint16_t)wave_isr;  /* CTC channel 0 */
    if (sp_video_is_60hz())
        frame_ticks = 5;
    intrinsic_ei();
}

void frame_wait(void)
{
    uint8_t n = frames;

    while (n == frames)
        ;
}

uint16_t ticks_now(void)
{
    uint16_t t;

    do
        t = ticks;
    while (t != ticks);
    return t;
}

void wait_50ths(uint16_t n)
{
    uint16_t t = ticks_now();

    while (n--) {
        t += 6;
        while ((int16_t)(ticks_now() - t) < 0)
            ;
    }
}

/* --- the original ----------------------------------------------------------*/

uint8_t orig(uint16_t a)
{
    ZXN_WRITE_MMU0(PAGE_ORIG - 2 + (uint8_t)(a >> 13));
    return *(const volatile uint8_t *)(a & 0x1FFF);
}

uint16_t orig16(uint16_t a)
{
    uint8_t v = orig(a);

    return v | (uint16_t)orig(a + 1) << 8;
}

void orig_put(uint16_t a, uint8_t v)
{
    ZXN_WRITE_MMU0(PAGE_ORIG - 2 + (uint8_t)(a >> 13));
    *(volatile uint8_t *)(a & 0x1FFF) = v;
}

/* --- keys ------------------------------------------------------------------*/

uint8_t control = BY_KEYS;
uint8_t keys_of[12];

static uint8_t row(uint8_t r)
{
    return z80_inp((uint16_t)r << 8 | 0xFE) | 0xE0;
}

uint8_t key_any(void)
{
    return row(0) != 0xFF;
}

void keys_up(void)
{
    do
        frame_wait();
    while (key_any());
}

uint8_t keys_read(void)
{
    static const uint8_t rows[6] = { 0xFE, 0xFD, 0xFB, 0xDF, 0xBF, 0x7F };
    uint8_t r = 0, n = 6;
    const uint8_t *k = keys_of;

    if (control == BY_KEMPSTON)
        r = z80_inp(0x1F) & 0x1F;
    else {
        if (control != BY_KEYS)
            n = 5;
        do {
            r <<= 1;
            if ((uint8_t)(row(k[0]) | k[1]) == k[1])
                r |= 1;
            k += 2;
        } while (--n);
        if (control == BY_KEYS)
            return r;
    }
    for (n = 0; n != 6; ++n)        /* with a joystick, any key that is no digit shoots */
        if (row(rows[n]) != 0xFF)
            return r | K_SHOOT;
    return r;
}

/* In place of the numbers that the original makes while it waits. */
void noise_make(void)
{
    static uint32_t seed = 0x2D35A6C1;

    seed ^= ZXN_READ_REG(0x1F);     /* the video line */
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    if (!seed)
        seed = 1;
    noise[0] = (uint8_t)seed;
    noise[1] = (uint8_t)(seed >> 8);
    noise[2] = (uint8_t)(seed >> 16);
}

/* --- the ways to the banks -------------------------------------------------*/

void *rules_run(void *request);
void *view_run(void *request);

uint8_t rules_do(uint8_t what, uint8_t n)
{
    static request_t q;

    q.what = what;
    q.n = n;
    return (uint8_t)(uint16_t)sp_far16_ptr(rules_run, &q, SP_BANK16(BANK_RULES));
}

void view_do(uint8_t what, uint16_t n)
{
    static request_t q;

    q.what = what;
    q.n = n;
    sp_far16_ptr(view_run, &q, SP_BANK16(BANK_VIEW));
}
