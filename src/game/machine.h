/* Main memory: time, sound, keys, and the ways to the banks. */
#ifndef MACHINE_H
#define MACHINE_H

#include <stdint.h>

/* Time counts in 1/300 s, so that 50 and 60 Hz have the same speed. A pass of the rules is
 * 3 frames of 1/50 s. */
#define PASS 18

extern volatile uint16_t ticks;
extern volatile uint8_t frames;

/* For the tests: the keys of a pass, and its result + 1 when it is over. */
extern uint8_t pass_keys, pass_done;

void machine_on(void);
uint16_t ticks_now(void);
void frame_wait(void);
void wait_50ths(uint16_t n);

/* A byte of the original at its own address. */
uint8_t orig(uint16_t a);
uint16_t orig16(uint16_t a);
void orig_put(uint16_t a, uint8_t v);

/* The sound of a pass: slot[1] in its second frame and slot[0] in its third. */
void sound_pass(void);
void sound_frame(uint8_t half);     /* one tone from now to the next frame */
void sound_off(void);

/* Keys. */
#define BY_KEYS     1
#define BY_KEMPSTON 2
extern uint8_t control;
extern uint8_t keys_of[12];         /* row and bits: shoot, stab, up, down, left, right */
uint8_t keys_read(void);
uint8_t key_any(void);
void keys_up(void);
void noise_make(void);

/* What a bank does: src/rules/bank.c and src/view/view.h have the numbers. */
uint8_t rules_do(uint8_t what, uint8_t n);
void view_do(uint8_t what, uint16_t n);
typedef struct {
    uint8_t what;
    uint16_t n;
} request_t;

enum { R_TABLES, R_NEW, R_STAGE, R_PASS, R_LOST, R_BONUS };

#endif
