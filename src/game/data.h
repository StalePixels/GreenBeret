/* Written by tools/pack_data.py. Places in data/game.bin: pages of 8K from PAGE_DATA, and offsets. */
#ifndef DATA_H
#define DATA_H

#define DATA_SIZE 173568UL
#define DATA_PAGES 22

#define D_COLOURS_PAGE 0
#define D_COLOURS_AT 0x0000
#define D_SPRITES_PAGE 0
#define D_SPRITES_AT 0x0200
#define D_COUNTRY0_PAGE 0
#define D_COUNTRY0_AT 0x0360
#define D_COUNTRY1_PAGE 1
#define D_COUNTRY1_AT 0x0000
#define D_COUNTRY2_PAGE 1
#define D_COUNTRY2_AT 0x0F02
#define D_COUNTRY3_PAGE 2
#define D_COUNTRY3_AT 0x0000
#define D_FIGURES_PAGE 3
#define D_FIGURES_AT 0x0000
#define D_OBJECTS_PAGE 7
#define D_OBJECTS_AT 0x0000
#define D_MAP0_PAGE 8
#define D_MAP0_AT 0x0000
#define D_TILES0_PAGE 9
#define D_TILES0_AT 0x0000
#define D_MAP1_PAGE 11
#define D_MAP1_AT 0x0000
#define D_TILES1_PAGE 12
#define D_TILES1_AT 0x0000
#define D_MAP2_PAGE 14
#define D_MAP2_AT 0x0000
#define D_TILES2_PAGE 15
#define D_TILES2_AT 0x0000
#define D_MAP3_PAGE 17
#define D_MAP3_AT 0x0000
#define D_TILES3_PAGE 18
#define D_TILES3_AT 0x0000
#define D_MAP4_PAGE 20
#define D_MAP4_AT 0x0000
#define D_TILES4_PAGE 21
#define D_TILES4_AT 0x0000

#define N_POSES 52
#define T_GYRO 0
#define T_CHUTE 1
#define T_TRUCK 2
#define T_FLAME_RIGHT 3
#define T_FLAME_LEFT 4
#define T_NOSE 5
#define T_MINE_1 6
#define T_MINE_2 7
#define T_KNIFE_RIGHT 8
#define T_KNIFE_LEFT 9
#define T_ROCKET_RIGHT 10
#define T_ROCKET_LEFT 11
#define T_BOMB 12
#define T_GRENADE 13
#define T_SHOT 14
#define N_THINGS 15
#define THING_TILES 49

#endif
