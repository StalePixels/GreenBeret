/* Plays a log of test/next/play.lua again in the rules on this computer. Compile with -fpack-struct, so that the state
 * has the same bytes as on the Next.
 *
 *     replay MEMORY LOG STAGE COLUMNS */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rules/rules.h"

extern uint8_t immortal;
static uint8_t M[65536];

static uint8_t byte_of(uint16_t a) { return M[a]; }

int main(int n, char **v)
{
    int columns[4], pass = 0, deaths = 0, stages = 0, bad = 0;
    static char line[4096];
    FILE *f;

    if (n == 2 && !strcmp(v[1], "size")) {
#define AT(x) (int)offsetof(game_t, x)
        printf("size=%d at_stage=%d at_lives=%d at_dying=%d at_pose=%d at_right=%d at_column=%d at_scrolled=%d at_boss=%d at_gun=%d at_act=%d at_act2=%d at_rest=%d\n",
            (int)sizeof(game_t), AT(stage), AT(lives), AT(dying), AT(pose), AT(right), AT(column), AT(scrolled), AT(boss), AT(gun), AT(foe), AT(foe[1]), AT(boss_rest));
        return 0;
    }
    f = fopen(v[1], "rb");
    fread(M, 1, 65536, f);
    fclose(f);
    rules_tables(byte_of);
    sscanf(v[4], "%d,%d,%d,%d", columns, columns + 1, columns + 2, columns + 3);
    rules_new();
    g.stage = atoi(v[3]);
    g.lives = 200;                  /* as the probe sets it */
    g.columns = columns[g.stage & 3];
    rules_stage();
    f = fopen(v[2], "r");
    while (fgets(line, sizeof line, f)) {
        unsigned a, b, c, keys, r, x;
        const uint8_t *p = (const uint8_t *)&g;
        char *s = line + 13;
        int ours;

        if (strlen(line) < 14 + 2 * sizeof g)       /* the run ended in this line */
            break;
        sscanf(line, "%2x%2x%2x %2x %2x", &a, &b, &c, &keys, &r);
        noise[0] = a, noise[1] = b, noise[2] = c;
        ours = rules_pass(keys);
        pass++;
        if (ours + 1 != (int)r) {
            printf("pass %d: the result is %d there and %d here\n", pass, r - 1, ours);
            return 1;
        }
        for (size_t i = 0; i < sizeof g; i++, s += 2) {
            sscanf(s, "%2x", &x);
            if (x != p[i] && bad++ < 8)
                printf("pass %d: byte %d of the state is %02x there and %02x here\n", pass, (int)i, x, p[i]);
        }
        if (bad)
            return 1;
        if (ours == E_CLEARED) {
            stages++;
            ++g.stage;
            if (!(g.stage & 3))
                rules_bonus();
            g.columns = columns[g.stage & 3];
            rules_stage();
        } else if (ours == E_DEAD) {
            deaths++;
            if (!rules_lost())
                break;
        }
    }
    printf("%d passes, %d losses, %d stages ended, right edge %x\n", pass, deaths, stages, g.right);
    return pass < 100;
}
