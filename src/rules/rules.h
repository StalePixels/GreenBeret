/* The rules of the game. They change the state below and never draw. docs/map.md has
 * them in words. A place on the screen is a byte, in pixels of the original's screen.
 *
 * rules.c also compiles on a computer with -DHOST, for test/rules. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* Keys: K_ bits. */
#define K_RIGHT 0x01
#define K_LEFT  0x02
#define K_DOWN  0x04
#define K_UP    0x08
#define K_STAB  0x10
#define K_SHOOT 0x20

/* What a foe does. Bit 7 set: there is none. */
enum {
    F_RUN, F_GUNNER, F_HOPPER, F_THROWER, F_CHUTE, F_AIM, F_LEAVE, F_KICK, F_CHIEF, F_DYING,
    F_FIRED, F_DOG, F_DOG_BACK, F_DOG_JUMP, F_DOG_DYING
};
#define F_NONE 0x80
#define F_KEPT 0xFF                 /* none, but a thrower has the place */

/* `move`: the way it goes, and more. */
#define M_WAY   0x03                /* 1 right, 2 left */
#define M_DOWN  0x04
#define M_UP    0x08
#define M_LEAVE 0x40
#define M_FALL  0x80

typedef struct {
    uint8_t act;
    uint8_t move;
    uint8_t fast;                   /* 0 or 1 */
    uint8_t y0;                     /* where a jump started */
    uint8_t land;                   /* the next floor that it can land on */
    uint8_t period;
    uint8_t t;
    uint16_t at;                    /* place in the stage, in units of 2 pixels */
    uint8_t ladder;                 /* 0, or 1 + its kind */
    uint8_t x, y;
    uint8_t pose;
} foe_t;

#define N_FOES  6                   /* the last one is the blast */
#define BLAST   5
#define N_SHOTS 4

typedef struct { uint8_t kind, x, y; } shot_t;          /* kind bit 7: none */

typedef struct {                    /* an autogyro, at the end of the third stage */
    uint8_t vx, vy, fx, fy, way, pull;
    uint8_t x, y;
} gyro_t;

typedef struct { uint8_t x, y, pose; } small_t;

typedef struct {
    /* the player */
    uint16_t at;
    uint8_t ladder;
    uint8_t x, y, pose;
    uint8_t jump_keys, phase, jumping, jump_y, climbing, land, prone, climb_x, stabbing;
    uint8_t keys, keys_before;
    uint8_t dying, dead;
    uint8_t leg;
    small_t knife;

    /* the stage */
    uint8_t stage;                  /* 0 up. The scenery is that of stage & 3 */
    uint8_t scroll;                 /* 0xFF: the stage moves in this pass */
    uint8_t passes;
    uint16_t right;                 /* the right edge: units of 2 pixels, and 0x70 is the start */
    uint16_t left;                  /* the left edge */
    uint8_t scrolled;               /* pixels, 0 to 255 */
    uint16_t column, columns;       /* the next column of the stage, and how many it has */
    uint8_t max_x, hold_x;          /* the player's limit, and where the stage starts to move */
    uint16_t ladders, upper, middle, chutes, throwers, chiefs, mine_list;   /* places in the tables */

    /* foes */
    foe_t foe[N_FOES];
    shot_t shot[N_SHOTS];
    gyro_t gyro[3];
    uint8_t mine[3], mine_next, tower[3], tower_next;
    uint8_t kind;                   /* 0xFF while the last stage's flame men are there */
    uint8_t spawn, spawn_every, spawn_mask, boss_every, boss_t;
    uint16_t clock;
    uint8_t beat, side;             /* the throwers: which of them throws */
    uint8_t chief_t, chief_gun, chief_y;
    uint8_t thrower_t, thrower_want, thrower_foe, thrower_side;
    uint8_t chute_t, chute_on, chute_down, chute_n, chute_dx, chute_dy, chute_x, chute_y;
    uint16_t chute_at;
    uint8_t bomb, bomb_phase, bomb_x, bomb_y;
    uint8_t blast_t;

    /* the player's gun */
    uint8_t gun, gun_n, firing;     /* 1 flame, 2 rocket, 3 grenade; firing is twice that */
    uint8_t gun_x, gun_y;
    small_t round;
    uint8_t flame_way, flame_x, flame_y;
    uint8_t lob_phase, lob_y, lob_level, lob_dx, lob_hit, lob_hit_x, lob_hit_y;

    /* the end of a stage */
    uint8_t boss;                   /* 1 to 127: when all have gone. Bit 7: now */
    uint8_t boss_left, boss_rest, truck_there, truck_x;
    uint8_t dog_wait, dog_waits, dog_n, dog_every, turn, stood;

    /* score, lives */
    uint8_t score[6], next_life[6]; /* characters */
    uint8_t lives;

    uint8_t random2[3];

    /* sound */
    uint8_t sound;                  /* 0, or the number of the sound that plays */
    uint16_t sound_at;
    uint8_t flame_sound;
} game_t;

extern game_t g;
extern uint8_t noise[3];            /* random bytes, from the program */

/* Tables of the original, copied from the player's file. */
#define LOW_AT   0x5B27
#define LOW_LEN  0x03B2
extern uint8_t low[LOW_LEN];
extern uint8_t wave[256];           /* 0xCAE0: half of a wave */
extern uint8_t drop[16];            /* 0xB463: how a parachute comes down */
extern uint8_t hop[8];              /* 0xBBDD */
extern uint16_t towers[4];          /* 0xB7EA */
extern uint8_t shot_steps[12];
extern uint8_t gun_places[46];      /* 15 for the flame, 15 for the rocket, and what comes next */
extern uint8_t levels[6];           /* the lines of the three floors, and what comes next */
extern uint8_t ladder_ends[8];
extern uint8_t points[30];
extern uint8_t foe_first[80];       /* the five foes as they are before the first game, 16 bytes each */
extern uint8_t foe_step[4];         /* right and left, slow and then fast */
void rules_tables(uint8_t (*read)(uint16_t));       /* `read` gives a byte of the original */

enum { E_GO, E_DEAD, E_CLEARED };

void rules_new(void);               /* a new game */
void rules_stage(void);             /* the start of a stage; set g.columns before */
void rules_place(void);             /* the player at his start, also after a loss */
uint8_t rules_lost(void);           /* after E_DEAD. 0: no life is left */
void rules_bonus(void);             /* after every fourth stage */
uint8_t rules_pass(uint8_t keys);   /* E_ result */

/* The sound of the two parts of a pass. Bits 7 to 1: the length of half a wave. Bit 0: noise. */
#define S_NONE  0
extern uint8_t slot[2];
void sound_ask(uint8_t n);

void score_add(uint8_t digit, uint8_t n);

#endif
