/* What the files of bank view share. */
#ifndef INSIDE_H
#define INSIDE_H

#include <stdint.h>

#define PLAY_TOP    32              /* lines of the play field */
#define LAND_TOP    104             /* of the scenery */
#define PLAY_END    175

/* The tilemap: 40 x 32 cells at 0x4000, tiles of 32 bytes from 0x4A00. */
#define TILE_MAP    ((uint8_t *)0x4000)
#define TILE_BASE   ((uint8_t *)0x4A00)
#define TILE_HILLS  160
#define TILE_EMPTY  0               /* transparent */
#define TILE_BLACK  1

#define NR(r, v) ZXN_WRITE_REG(r, v)

/* place.c */
void place_make(uint8_t n);
void place_show(void);
void place_scroll(uint16_t x);      /* pixels from the start of the stage */
void colours_load(uint8_t select, uint8_t page, uint16_t at, uint8_t first, uint16_t n);

/* people.c */
void people_make(void);
void people_state(void);
void people_frame(uint8_t sub);
void people_gone(void);
void people_reset(void);

/* text.c */
void text_start(void);
void text_clear(void);
void text_say(uint16_t at);
void text_digits(uint8_t x, uint8_t y, uint16_t from, const uint8_t *digits);
void text_colour(uint8_t x, uint8_t y, uint8_t n, uint8_t ink);
void text_blank(uint8_t x, uint8_t y, uint8_t n);

#endif
