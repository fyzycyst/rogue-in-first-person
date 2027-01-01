/*
 * observer.c - watches Rogue from the outside.
 *
 * Every time Rogue refreshes its terminal or asks for a key, this takes a
 * snapshot and sends it to the front end. It reads Rogue's globals; it never
 * changes them.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <curses.h>
#include "proto.h"
#include "rogue.h"

#undef time
#undef getpid
time_t time(time_t *);          /* declared under their new names above */
pid_t getpid(void);

static int out_fd = 1, in_fd = 0;
static uint32_t seq;
static rf_snap snap;
static int have_seed; static unsigned the_seed; static time_t fixed_time;

int rogue_main(int argc, char **argv);

/* Rogue's dungeon number is time() + getpid(). Seeding is just choosing both. */
time_t vt_time(time_t *t)
{
    static int first = 1;
    time_t v = fixed_time ? fixed_time : time(NULL);
    if (first && have_seed) v = (time_t)the_seed;
    first = 0;
    if (t) *t = v;
    return v;
}
pid_t vt_getpid(void) { return have_seed ? 0 : getpid(); }

static void send_all(const void *p, size_t n)
{
    const char *c = p;
    while (n) {
        ssize_t k = write(out_fd, c, n);
        if (k < 0 && errno == EINTR) continue;
        if (k <= 0) _exit(3);           /* front end went away */
        c += k; n -= (size_t)k;
    }
}
static int read_byte(void)
{
    unsigned char c; ssize_t k;
    do k = read(in_fd, &c, 1); while (k < 0 && errno == EINTR);
    if (k <= 0) _exit(3);
    return c;
}

static void item_name(char *dst, const THING *o)
{
    char keep[MAXSTR];
    dst[0] = 0;
    if (!o || !strchr("!?:)]=/,", o->o_type)) return;
    memcpy(keep, prbuf, MAXSTR);        /* inv_name() builds in prbuf */
    snprintf(dst, 80, "%.79s", inv_name(o, FALSE));
    memcpy(prbuf, keep, MAXSTR);
}

static void put_screen(uint8_t c[RF_ROWS][RF_COLS], uint8_t h[RF_ROWS][RF_COLS],
                       const chtype s[VT_LINES][VT_COLS])
{
    for (int y = 0; y < RF_ROWS; y++) for (int x = 0; x < RF_COLS; x++) {
        c[y][x] = (uint8_t)(s[y][x] & A_CHARTEXT);
        h[y][x] = (s[y][x] & A_STANDOUT) != 0;
    }
}

static int find_text(const uint8_t s[RF_ROWS][RF_COLS], int y, const char *t)
{
    char b[RF_COLS + 1];
    memcpy(b, s[y], RF_COLS); b[RF_COLS] = 0;
    return strstr(b, t) != NULL;
}

static void observe(int type, int is_main, const chtype scr[VT_LINES][VT_COLS], int cy, int cx)
{
    struct room *rp = proom;
    int y = hero.y, x = hero.x;

    snap.magic = RF_MAGIC; snap.seq = ++seq; snap.type = type;
    put_screen(snap.scr, snap.scr_hi, scr);
    snap.overlay = !is_main;
    if (is_main) { memcpy(snap.map, snap.scr, sizeof snap.map); memcpy(snap.map_hi, snap.scr_hi, sizeof snap.map_hi); }
    snap.cur_y = cy; snap.cur_x = cx;
    snap.hero_y = y; snap.hero_x = x;
    snap.level = level; snap.max_level = max_level; snap.purse = purse;
    snap.hp = pstats.s_hpt; snap.maxhp = max_hp;
    snap.str = pstats.s_str; snap.maxstr = max_stats.s_str;
    snap.arm = 10 - (cur_armor != NULL ? cur_armor->o_arm : pstats.s_arm);
    snap.xl = pstats.s_lvl; snap.xp = pstats.s_exp; snap.hungry = hungry_state;
    snap.amulet = amulet;
    snap.flags = (on(player, ISBLIND) ? RF_BLIND : 0) | (on(player, ISHUH) ? RF_CONFUSED : 0)
        | (on(player, ISHALU) ? RF_HALLU : 0) | (on(player, ISLEVIT) ? RF_LEVIT : 0)
        | (on(player, ISHASTE) ? RF_HASTE : 0) | (on(player, ISHELD) ? RF_HELD : 0)
        | (no_command || no_move ? RF_STUCK : 0);

    snap.under = ' '; snap.lit = snap.in_passage = 0;
    if (y > 0 && x >= 0 && y < NUMLINES && x < NUMCOLS && rp != NULL) {
        /* A hidden trap or door still reads as plain floor or wall here. */
        snap.under = chat(y, x);
        snap.in_passage = (rp->r_flags & ISGONE) != 0 || (flat(y, x) & F_PASS) != 0;
        if (!(rp->r_flags & (ISDARK | ISGONE)) && !on(player, ISBLIND)) {
            snap.lit = 1;
            snap.room_y = rp->r_pos.y; snap.room_x = rp->r_pos.x;
            snap.room_h = rp->r_max.y; snap.room_w = rp->r_max.x;
        }
    }

    /* Identity only, so a letter can glide from square to square, and only for
     * monsters whose letter is on the screen where they stand. */
    snap.nmon = 0;
    if (is_main) for (THING *tp = mlist; tp != NULL && snap.nmon < RF_MAXMON; tp = next(tp)) {
        int my = tp->t_pos.y, mx = tp->t_pos.x;
        if (my < 1 || my >= RF_ROWS - 1 || mx < 0 || mx >= RF_COLS) continue;
        if (!isupper(snap.map[my][mx])) continue;
        rf_mon *m = &snap.mon[snap.nmon++];
        m->id = (uint32_t)((uintptr_t)tp >> 4) * 2654435761u;
        m->y = (int16_t)my; m->x = (int16_t)mx;
    }

    if (type != RF_FRAME) {
        item_name(snap.s_weapon, cur_weapon); item_name(snap.s_armor, cur_armor);
        item_name(snap.s_ringl, cur_ring[LEFT]); item_name(snap.s_ringr, cur_ring[RIGHT]);
        snap.weapon = cur_weapon ? (cur_weapon->o_type == WEAPON ? cur_weapon->o_which : 100) : -1;
        snap.armor = cur_armor ? cur_armor->o_which : -1;
        snprintf(snap.save_path, sizeof snap.save_path, "%s", file_name);
    }
}

void vt_on_refresh(int is_main, const chtype scr[VT_LINES][VT_COLS], int cy, int cx)
{
    observe(RF_FRAME, is_main, scr, cy, cx);
    send_all(&snap, sizeof snap);
}

/* "Save and keep playing": a copy of this process writes the save and exits
 * through Rogue's own code while the game itself never stops. */
static void side_save(void)
{
    char path[MAXSTR]; unsigned n = (unsigned)read_byte(); n |= (unsigned)read_byte() << 8;
    unsigned i;
    for (i = 0; i < n; i++) { int c = read_byte(); if (i < sizeof path - 1) path[i] = (char)c; }
    path[i < sizeof path ? i : sizeof path - 1] = 0;
    fflush(NULL);
    pid_t p = fork();
    if (p == 0) { strcpy(file_name, path); auto_save(0); _exit(1); }
    if (p > 0) while (waitpid(p, NULL, 0) < 0 && errno == EINTR) ;
}

int vt_on_getch(int is_main, const chtype scr[VT_LINES][VT_COLS], int cy, int cx)
{
    observe(RF_WAIT, is_main, scr, cy, cx);
    if (find_text(snap.scr, 0, "--More--")) snap.wait = RF_W_MORE;
    else if (!is_main || find_text(snap.scr, RF_ROWS - 1, "--Press space")) snap.wait = RF_W_SCREEN;
    else if (cy == hero.y && cx == hero.x) snap.wait = RF_W_COMMAND;
    else snap.wait = RF_W_PROMPT;
    for (;;) {
        send_all(&snap, sizeof snap);
        int c = read_byte();
        if (c != RF_ESCAPE) return c;
        if (read_byte() == 'S') side_save();
        snap.seq = ++seq;
    }
}

void vt_on_final(const chtype scr[VT_LINES][VT_COLS], int cy, int cx)
{
    char row[RF_COLS + 1], *s, *e;
    observe(RF_FINAL, 1, scr, cy, cx);
    snap.end_how = RF_END_KILLED;
    if (find_text(snap.scr, RF_ROWS - 2, "You quit with")) snap.end_how = RF_END_QUIT;
    else if (find_text(snap.scr, 0, "Worth  Item")) snap.end_how = RF_END_WON;
    else if (amulet) snap.end_how = RF_END_KILLED_AMULET;
    snap.s_killer[0] = 0;
    if (snap.end_how == RF_END_KILLED || snap.end_how == RF_END_KILLED_AMULET) {
        /* the name on the tombstone, between its two sides */
        memcpy(row, snap.scr[17], RF_COLS); row[RF_COLS] = 0;
        if ((s = strchr(row, '|')) && (e = strchr(s + 1, '|'))) {
            *e = 0; s++;
            while (*s == ' ') s++;
            while (e > s && e[-1] == ' ') *--e = 0;
            snprintf(snap.s_killer, sizeof snap.s_killer, "%.79s", s);
        } else {
            memcpy(row, snap.scr[RF_ROWS - 2], RF_COLS); row[RF_COLS] = 0;
            if ((s = strstr(row, "Killed by "))) {
                s += 10; if (!strncmp(s, "an ", 3)) s += 3; else if (!strncmp(s, "a ", 2)) s += 2;
                if ((e = strstr(s, " with "))) *e = 0;
                snprintf(snap.s_killer, sizeof snap.s_killer, "%.79s", s);
            }
        }
    }
    send_all(&snap, sizeof snap);
    (void)read_byte();
    _exit(0);
}

/*
 * rogue-core [--dir D] [--seed N] [--time T] [--restore FILE]
 * Name, save path and options arrive the way Rogue always took them, in ROGUEOPTS.
 */
int main(int argc, char **argv)
{
    char *av[3] = { "rogue", NULL, NULL };
    int ac = 1, fd;
    for (int i = 1; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "--seed")) { have_seed = 1; the_seed = (unsigned)strtoul(argv[i + 1], NULL, 10); }
        else if (!strcmp(argv[i], "--time")) fixed_time = (time_t)strtoll(argv[i + 1], NULL, 10);
        else if (!strcmp(argv[i], "--dir")) { if (chdir(argv[i + 1])) return 2; }
        else if (!strcmp(argv[i], "--restore")) { av[1] = argv[i + 1]; ac = 2; }
    }
    if ((out_fd = dup(1)) < 0 || (in_fd = dup(0)) < 0) return 2;
    if ((fd = open("/dev/null", O_RDWR)) >= 0) { dup2(fd, 0); dup2(fd, 1); if (fd > 1) close(fd); }
    return rogue_main(ac, av);
}
