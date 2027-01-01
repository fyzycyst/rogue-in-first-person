/*
 * refshim.c - drives the reference build.
 *
 * The reference is Rogue 5.4.5 built by its own ./configure and make against
 * the system's real ncurses. This library is preloaded into it, feeds it keys
 * from a file, fixes the clock, and logs what ncurses believes the terminal is
 * showing each time the game waits for a key.
 */
#define _GNU_SOURCE
#include <curses.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/types.h>

static FILE *keys, *logf_;
static int delayed;

static void boot(void)
{
    if (keys) return;
    keys = fopen(getenv("REF_KEYS"), "rb");
    logf_ = fopen(getenv("REF_LOG"), "wb");
    if (!keys || !logf_) _exit(9);
}
static void dump(void)
{
    int y, x, oy, ox;
    unsigned char row[161];
    boot();
    getyx(curscr, oy, ox);
    for (y = 0; y < 24; y++) {
        for (x = 0; x < 80; x++) {
            chtype c = mvwinch(curscr, y, x);
            row[x] = (unsigned char)(c & A_CHARTEXT);
            row[80 + x] = (c & A_STANDOUT) ? '1' : '0';
        }
        fwrite(row, 1, 160, logf_);
    }
    wmove(curscr, oy, ox);
    fprintf(logf_, "%02d%02d", oy, ox);
    fflush(logf_);
}
time_t time(time_t *t)
{
    static int n; const char *s = getenv(n++ ? "REF_TIME" : "REF_SEED");
    time_t v = (time_t)strtoll(s ? s : "0", NULL, 10);
    if (t) *t = v;
    return v;
}
pid_t getpid(void) { return 0; }
int baudrate(void) { return 38400; }
int halfdelay(int t) { (void)t; delayed = 1; return OK; }
int nocbreak(void) { delayed = 0; return OK; }
unsigned int sleep(unsigned int s) { (void)s; return 0; }
int wgetch(WINDOW *w)
{
    int c;
    if (delayed) return ERR;
    if (is_wintouched(w)) wrefresh(w);
    dump();
    c = fgetc(keys);
    if (c == EOF) { fclose(logf_); _exit(0); }
    return c;
}
int wgetnstr(WINDOW *w, char *s, int n)
{
    if (is_wintouched(w)) wrefresh(w);
    if (n > 0) s[0] = 0;
    dump();
    fclose(logf_);
    _exit(0);
}
