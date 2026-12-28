/* The RAM of the game, in 8K pages. src/spooge.h has those of the start-up.
 *
 *   10, 11     bank 5, at 0x4000 to 0x7FFF: the map of the tilemap, then its tiles
 *   18 to 23   Layer 2
 *   32 to 37   code banks rules, view, flow (banks.mk)
 *   48 to 53   the original, 0x4000 to 0xFFFF as its loader leaves it
 *   54 to 75   data/game.bin. Its tiles get the original's bits once, at the start
 *   76 to 79   the poses, 4 patterns of 4 bits each
 *   80         the patterns of the things
 *   81         the stage: 8 numbers of tiles for each column
 *
 * The CPU sees windows of these at 0x0000 and 0x2000, bank 5 at 0x4000, main memory at
 * 0x8000 and a code bank at 0xC000. All files are read before the game starts, so the
 * windows never have to make room for NextZXOS again. */
#ifndef PAGES_H
#define PAGES_H

#define BANK_RULES  16
#define BANK_VIEW   17
#define BANK_FLOW   18

#define PAGE_L2     18
#define PAGE_ORIG   48
#define PAGE_DATA   54
#define PAGE_POSES  76
#define PAGE_THINGS 80
#define PAGE_CELLS  81

#endif
