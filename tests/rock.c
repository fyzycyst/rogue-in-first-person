/* Reads snapshots on stdin (tests/rock.py plays the games) and counts squares that the
 * first-person view draws as rock although Rogue shows, or has shown, open ground there. */
#include <stdio.h>
#include <string.h>
#include "../src/world.c"
void sound_play(int s, float v, float p) { (void)s; (void)v; (void)p; }
void sound_voice(char c, float v, float p) { (void)c; (void)v; (void)p; }
float sound_pan(float x, float y) { (void)x; (void)y; return 0; }
double GetTime(void) { return 0; }
static rf_snap fr[4096], s;
int main(void)
{
    static unsigned char ground[RF_ROWS][RF_COLS], rock[RF_ROWS][RF_COLS]; int n = 0, level = -1; long before = 0, after = 0, turns = 0;
    world_reset();
    while (fread(&s, sizeof s, 1, stdin) == 1) {
        if (s.type == RF_FRAME) { if (n < 4096) fr[n++] = s; continue; }
        if (s.type != RF_WAIT) break;
        world_turn(fr, n, &s, .1f); n = 0; world_finish_motion(); turns++;
        if (s.overlay) continue;
        if (s.level != level) { level = s.level; memset(ground, 0, sizeof ground); memset(rock, 0, sizeof rock); }
        for (int y = 1; y < RF_ROWS - 1; y++) for (int x = 0; x < RF_COLS; x++) {
            bool g = is_ground((char)s.map[y][x]), r = kind_at(y, x) == K_SOLID && !is_wall(W.terr[y][x]);
            if (g) { if (rock[y][x] == 1) { after++; rock[y][x] = 2; } ground[y][x] = 1; }     /* drawn as rock, then turned out open */
            if (r && ground[y][x]) { if (rock[y][x] != 3) before++; rock[y][x] = 3; }           /* known open, now drawn as rock */
            else if (r && !rock[y][x]) rock[y][x] = 1;
        }
    }
    printf("%ld %ld %ld\n", turns, before, after);
}
