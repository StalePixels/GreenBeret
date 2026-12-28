/* The rules beside the original's own code in a small Z80. Both get the same keys and
 * random numbers, and their state must be equal after each pass.
 *
 *     compare MEMORY STAGE SEED PASSES MODE COLUMNS
 *
 * MODE bits: 1 the player cannot be hit, 2 no scroll key for long, 4 guns come at random,
 * 8 print each pass, 16 lives never end, 32 never down. The exit code is 1 when they differ. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "z80.h"
#include "rules/rules.h"

extern uint8_t immortal;
static u8 R7;
static u8 port_in(u16 p) { (void)p; return 0xFF; }
static void write_r(u8 v) { R7 = v & 128; }
static u8 read_r(void) { return Z.pc >= 0xAA9B && Z.pc < 0xAAF0 ? 0xFF : R7; }

static uint32_t seed;
static u8 rnd(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed >> 9; }

static int differs;
static void eq(const char *name, int theirs, int ours)
{
    if (theirs == ours) return;
    if (++differs < 40) printf("  %s: original %02x, ours %02x\n", name, theirs, ours);
}
#define M8(n, a, v) eq(n, M[a], v)
#define M16(n, a, v) eq(n, M[a] | M[(a) + 1] << 8, v)

static void compare(int all)
{
    char t[40];
    differs = 0;
    M16("at", 0xA007, g.at); M8("ladder", 0xA009, g.ladder);
    M8("x", 0xA00A, g.x); M8("y", 0xA00B, g.y); M8("pose", 0xA00C, g.pose);
    M8("jump_keys", 0xFF9C, g.jump_keys); M8("phase", 0xFF9D, g.phase); M8("jumping", 0xFF9E, g.jumping);
    M8("jump_y", 0xFF9F, g.jump_y); M8("climbing", 0xFFA0, g.climbing); M8("land", 0xFFA1, g.land);
    M8("prone", 0xFFA2, g.prone); M8("climb_x", 0xFFA3, g.climb_x); M8("stabbing", 0xFFA4, g.stabbing);
    M8("keys_before", 0xFFA7, g.keys_before); M8("keys", 0xFFAA, g.keys);
    M8("dying", 0xFFD2, g.dying); M8("leg", 0xFFB4, g.leg);
    if (g.stabbing) { M8("knife x", 0xA100, g.knife.x); M8("knife y", 0xA101, g.knife.y); }
    M8("scroll", 0xFF94, g.scroll); M16("right", 0xFFB1, g.right); M8("scrolled", 0xFFB3, g.scrolled);
    M8("max_x", 0xFFC1, g.max_x); M8("hold_x", 0xFFB8, g.hold_x);
    M16("ladders", 0xA161, g.ladders); M16("upper", 0xA163, g.upper); M16("middle", 0xA165, g.middle);
    M16("chutes", 0xA167, g.chutes); M16("throwers", 0xA169, g.throwers); M16("chiefs", 0xA16B, g.chiefs);
    M16("mines", 0xA16D, g.mine_list);
    for (int n = 0; n < 6; n++) {
        u8 *p = M + 0xA020 + 16 * n; foe_t *f = &g.foe[n];
        #define F(o, v) do { sprintf(t, "foe %d %s", n, #v); eq(t, p[o], f->v); } while (0)
        F(0, act);
        if (f->act & 128) continue;
        F(10, x); F(11, y); F(12, pose);
        if (n == BLAST) continue;
        F(1, move); F(2, fast); F(6, t); F(5, period);
        if (f->act != F_CHUTE && f->act < F_DYING) { F(9, ladder); if (f->act == F_HOPPER || f->act == F_KICK || f->move & M_FALL) { F(3, y0); } if (f->move & M_FALL) F(4, land); }
    }
    for (int n = 0; n < 4; n++) {
        u8 *p = M + 0xA0E4 + 7 * n;
        sprintf(t, "shot %d", n); eq(t, p[0], g.shot[n].kind);
        if (!(p[0] & 128)) { eq("shot x", p[1], g.shot[n].x); eq("shot y", p[2], g.shot[n].y); }
    }
    for (int n = 0; n < 3; n++) { M8("mine", 0xA0D1 + n, g.mine[n]); if (!(g.stage & 3)) M8("tower", 0xA0CE + n, g.tower[n]); }
    M8("boss", 0xFFC2, g.boss); M8("spawn", 0xFFBF, g.spawn); M8("boss_t", 0xFFCA, g.boss_t); M8("boss_left", 0xFFCB, g.boss_left);
    M8("boss_rest", 0xFFCC, g.boss_rest); M8("every", 0xFFE0, g.spawn_every); M8("mask", 0xFFE1, g.spawn_mask); M8("boss_every", 0xFFE2, g.boss_every);
    M16("clock", 0xFFDA, g.clock); M8("beat", 0xFFBB, g.beat); M8("side", 0xB491, g.side); M8("tside", 0xB492, g.thrower_side);
    M8("thrower_t", 0xFFA8, g.thrower_t); M8("thrower_want", 0xFFA9, g.thrower_want); M8("chief_t", 0xFFAC, g.chief_t); M8("chute_t", 0xFFA6, g.chute_t);
    M8("chute_on", 0xFFA5, g.chute_on);
    if (g.chute_on) { M8("chute x", 0xA11E, g.chute_x); M8("chute y", 0xA11F, g.chute_y); }
    M8("bomb", 0xFFB9, g.bomb); if (g.bomb) { M8("bomb x", 0xA10C, g.bomb_x); M8("bomb y", 0xA10D, g.bomb_y); }
    M8("gun", 0xFFB5, g.gun); if (g.gun) M8("gun_n", 0xFFB7, g.gun_n);
    M8("firing", 0xFFB6, g.firing); if ((g.gun == 1 || g.gun == 2) && !g.dying) { M8("gun x", 0xA01A, g.gun_x); M8("gun y", 0xA01B, g.gun_y); }
    if (g.firing == 4 || g.firing == 6) { M8("round x", 0xA106, g.round.x); M8("round y", 0xA107, g.round.y); M8("round pose", 0xA108, g.round.pose); }
    if (g.firing == 2 || (g.kind && g.boss_t)) { M8("flame x", 0xA136, g.flame_x); M8("flame y", 0xA137, g.flame_y); M8("flame way", 0xFFBC, g.flame_way); }
    M8("lob_hit", 0xFFC6, g.lob_hit); M8("blast_t", 0xFFC0, g.blast_t);
    if ((g.stage & 3) == 2 && g.boss) for (int n = 0; n < 3; n++) {
        u8 *p = M + 0x5BCF + 6 * n; gyro_t *y = &g.gyro[n];
        if (n || !g.chute_on) { M8("gyro x", 0xA11E + 6 * n, y->x); M8("gyro y", 0xA11F + 6 * n, y->y); }
        eq("gyro vx", p[0], y->vx); eq("gyro vy", p[1], y->vy); eq("gyro fx", p[2], y->fx); eq("gyro fy", p[3], y->fy); eq("gyro way", p[4], y->way); eq("gyro pull", p[5], y->pull);
    }
    M8("dog_wait", 0xFFCD, g.dog_wait);
    for (int n = 0; n < 6; n++) { M8("score", 0xA149 + n, g.score[n]); M8("next", 0xA14F + n, g.next_life[n]); }
    M8("lives", 0xFFE3, g.lives);
    for (int n = 0; n < 3; n++) M8("random2", 0xFFDC + n, g.random2[n]);
    M8("sound", 0xA13F, g.sound); if (g.sound) M16("sound_at", 0xA140, g.sound_at);
    (void)all;
}

/* Runs the Z80 until its next instruction is at one of the places. */
static int until(const u16 *stop)
{
    for (long n = 0; n < 4000000; n++) {
        for (const u16 *s = stop; *s; s++) if (Z.pc == *s) return *s;
        if (M[Z.pc] == 0x76) { Z.pc++; continue; }
        step1();
    }
    printf("lost at %04x\n", Z.pc); exit(3);
}

static void feed(void) { for (int n = 0; n < 3; n++) M[0xFF8B + n] = noise[n] = rnd(); }

static uint8_t byte_of(uint16_t a) { return M[a]; }

int main(int n, char **v)
{
    FILE *f = fopen(v[1], "rb"); fread(M, 1, 65536, f); fclose(f);
    int stage = atoi(v[2]), passes = atoi(v[4]), mode = atoi(v[5]), cleared = 0, deaths = 0, over = 0, boss = 0, guns = 0;
    static u8 seen[16]; (void)n;
    seed = atoi(v[3]) * 2654435761u + 77;
    rules_tables(byte_of);
    M[0xA6DA] = 0xC9;                       /* the keys come from here */
    Z.sp = 0xFFFF; Z.pc = 0x8000;
    until((u16[]){ 0x80B7, 0 });
    Z.pc = 0xA18B; M[0xFFAA] = 0x10;
    until((u16[]){ 0xA1BB, 0 });            /* after the values of a new game */
    rules_new();
    M[0xFFDF] = g.stage = stage;
    for (int s = 0; s < (stage >> 2); s++) { rules_bonus(); M[0xFFE3] = g.lives; M[0xFFE0] = g.spawn_every; M[0xFFE1] = g.spawn_mask; M[0xFFE2] = g.boss_every; }
    int columns[4]; sscanf(v[6], "%d,%d,%d,%d", columns, columns + 1, columns + 2, columns + 3);
    u8 keys = 0; int hold = 0;
    for (int pass = 0; pass < passes;) {
        g.columns = columns[g.stage & 3];
        until((u16[]){ 0xA37E, 0 });
        rules_stage();
        #define ALIGN() (g.random2[1] = M[0xFFDD], g.random2[2] = M[0xFFDE])
        ALIGN();
        compare(1);
        if (differs) { printf("start of stage %d\n", g.stage); return 1; }
        for (;;) {
            if (pass++ >= passes) goto done;
            if (!hold--) {
                u8 r = rnd(); hold = rnd() % 24;
                keys = r < 100 ? 1 : r < 120 ? 2 : r < 140 ? 8 : r < 170 ? 9 : r < 185 ? 4 : r < 195 ? 5 : r < 205 ? 10 : r < 215 ? 8 : rnd() & 15;
                if (mode & 2 && keys & 1) keys ^= 3;
                if (g.ladder && rnd() & 1) keys = rnd() & 1 ? 8 : 4, hold = 12;
            }
            if (mode & 32) keys &= ~4;
            u8 k = keys; if (rnd() < 50) k |= 0x10; if (rnd() < 60) k |= 0x20;
            M[0xFFAA] = g.keys; 
            if (mode & 4 && !g.dying && !g.gun && !g.firing && rnd() < 10) { g.gun = M[0xFFB5] = 1 + rnd() % 3; g.gun_n = M[0xFFB7] = 3; }
            if (mode & 1) { M[0xC318] = 0xC9; immortal = 1; }
            /* the first half reads what is there, the second gets new ones */
            until((u16[]){ 0xA40E, 0 });
            feed();
            int at = until((u16[]){ 0xA6DA, 0 });
            M[0xFFAA] = k; (void)at;
            seen[g.foe[0].act & 15]++;
            int r = rules_pass(k), e = until((u16[]){ 0xA37E, 0xA28E, 0 });
            if (M[0xFF9E] && M[0xA00B] >= 0x94) { puts("equal: until the original falls through the ground"); return 0; }
            int o = e == 0xA37E ? E_GO : M[0xFFD1] ? E_DEAD : E_CLEARED;
            if (mode & 8) printf("%d x%02x y%02x pose%02x keys%02x right%x boss%02x\n", pass, g.x, g.y, g.pose, k, g.right, g.boss);
            compare(0); eq("result", o, r);
            if (differs) { printf("pass %d stage %d right %x x %02x y %02x keys %02x boss %02x\n", pass, g.stage, g.right, g.x, g.y, k, g.boss); return 1; }
            if (g.boss & 128) boss++;
            if (g.firing) guns++;
            if (r == E_GO) continue;
            if (r == E_CLEARED) { cleared++; ++g.stage; if (!(g.stage & 3)) rules_bonus(); break; }
            deaths++;
            if (mode & 16) M[0xFFE3] = g.lives = 4;
            if (!rules_lost()) { over++; goto done; }
            until((u16[]){ 0xA37E, 0 });
            compare(0); feed();
            if (differs) { printf("after a loss, pass %d\n", pass); return 1; }
        }
    }
done:
    printf("equal: stage now %d, right %x, cleared %d, deaths %d, over %d, boss passes %d, gun passes %d\n", g.stage, g.right, cleared, deaths, over, boss, guns);
    return 0;
}
