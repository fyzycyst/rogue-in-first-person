/* The stand-in curses library: an in-memory 24 x 80 terminal. */
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "curses.h"

WINDOW *stdscr, *curscr;
int LINES = VT_LINES, COLS = VT_COLS;

static chtype phys[VT_LINES][VT_COLS];  /* what a terminal would be showing */
static int phys_y, phys_x;
static int ended = 1, delayed;

#define BLANK ((chtype)' ')

static void mark(WINDOW *w, int y, int x0, int x1)
{
    if (w->_first[y] < 0 || x0 < w->_first[y]) w->_first[y] = x0;
    if (x1 > w->_last[y]) w->_last[y] = x1;
    /* like ncurses' wsyncup for subwindows, but immediate */
    if (w->_parent) mark(w->_parent, y + w->_pary, x0 + w->_parx, x1 + w->_parx);
}

static WINDOW *alloc_win(int nl, int nc, int by, int bx)
{
    WINDOW *w = calloc(1, sizeof *w);
    if (nl <= 0) nl = VT_LINES - by;
    if (nc <= 0) nc = VT_COLS - bx;
    w->_maxy = nl - 1; w->_maxx = nc - 1;
    w->_begy = by; w->_begx = bx;
    for (int y = 0; y < VT_LINES; y++) w->_first[y] = w->_last[y] = -1;
    return w;
}

WINDOW *newwin(int nl, int nc, int by, int bx)
{
    WINDOW *w = alloc_win(nl, nc, by, bx);
    for (int y = 0; y <= w->_maxy; y++) {
        w->_line[y] = malloc(sizeof(chtype) * (w->_maxx + 1));
        for (int x = 0; x <= w->_maxx; x++) w->_line[y][x] = BLANK;
        mark(w, y, 0, w->_maxx);
    }
    return w;
}

WINDOW *subwin(WINDOW *o, int nl, int nc, int by, int bx)
{
    WINDOW *w = alloc_win(nl, nc, by, bx);
    w->_parent = o; w->_pary = by - o->_begy; w->_parx = bx - o->_begx;
    for (int y = 0; y <= w->_maxy; y++) w->_line[y] = o->_line[y + w->_pary] + w->_parx;
    return w;
}

int delwin(WINDOW *w)
{
    if (!w) return ERR;
    if (w == stdscr || w == curscr) return OK;   /* kept for the last snapshot */
    if (!w->_parent) for (int y = 0; y <= w->_maxy; y++) free(w->_line[y]);
    free(w);
    return OK;
}

int mvwin(WINDOW *w, int y, int x)
{
    if (y < 0 || x < 0 || y + w->_maxy >= VT_LINES || x + w->_maxx >= VT_COLS) return ERR;
    w->_begy = y; w->_begx = x;
    return touchwin(w);
}

WINDOW *initscr(void)
{
    for (int y = 0; y < VT_LINES; y++) for (int x = 0; x < VT_COLS; x++) phys[y][x] = BLANK;
    stdscr = newwin(VT_LINES, VT_COLS, 0, 0);
    curscr = newwin(VT_LINES, VT_COLS, 0, 0);
    for (int y = 0; y < VT_LINES; y++) stdscr->_first[y] = stdscr->_last[y] = -1;
    ended = 0;
    return stdscr;
}
int endwin(void) { ended = 1; return OK; }
int isendwin(void) { return ended; }

int wmove(WINDOW *w, int y, int x)
{
    if (!w || y < 0 || x < 0 || y > w->_maxy || x > w->_maxx) return ERR;
    w->_cury = y; w->_curx = x; w->_hasmoved = 1; w->_wrapped = 0;
    return OK;
}

static int put(WINDOW *w, chtype c)     /* one printable cell, with wrap */
{
    int y = w->_cury, x = w->_curx;
    w->_line[y][x] = c;
    mark(w, y, x, x);
    if (x < w->_maxx) { w->_curx = x + 1; return OK; }
    if (y >= w->_maxy) { w->_wrapped = 1; return ERR; }  /* no scrolling: stay put */
    w->_cury = y + 1; w->_curx = 0;
    return OK;
}

int waddch(WINDOW *w, chtype ch)
{
    int c = ch & A_CHARTEXT;
    chtype at = (ch & ~A_CHARTEXT) | w->_attrs;
    if (c == '\n') {
        wclrtoeol(w);
        if (w->_cury >= w->_maxy) return ERR;
        w->_cury++; w->_curx = 0;
        return OK;
    }
    if (c == '\r') { w->_curx = 0; return OK; }
    if (c == '\b') { if (w->_curx > 0) w->_curx--; return OK; }
    if (c == '\t') {
        int n = 8 - w->_curx % 8, r = OK;
        while (n-- > 0 && r == OK) r = put(w, ' ' | at);
        return r;
    }
    if (c < 32 || c == 127) {
        put(w, '^' | at);
        return put(w, (chtype)(c == 127 ? '?' : c + '@') | at);
    }
    return put(w, (chtype)c | at);
}

int waddstr(WINDOW *w, const char *s)
{
    for (; *s; s++) if (waddch(w, (unsigned char)*s) == ERR) return ERR;
    return OK;
}

static int vw(WINDOW *w, const char *fmt, va_list a)
{
    char b[4096];
    vsnprintf(b, sizeof b, fmt, a);
    return waddstr(w, b);
}
#define VW(win) va_list a; int r; va_start(a, fmt); r = vw(win, fmt, a); va_end(a); return r
int wprintw(WINDOW *w, const char *fmt, ...) { VW(w); }
int printw(const char *fmt, ...) { VW(stdscr); }
int mvprintw(int y, int x, const char *fmt, ...) { if (wmove(stdscr, y, x) == ERR) return ERR; VW(stdscr); }
int mvwprintw(WINDOW *w, int y, int x, const char *fmt, ...) { if (wmove(w, y, x) == ERR) return ERR; VW(w); }

chtype winch(WINDOW *w) { return w->_line[w->_cury][w->_curx]; }

int werase(WINDOW *w)
{
    for (int y = 0; y <= w->_maxy; y++) {
        for (int x = 0; x <= w->_maxx; x++) w->_line[y][x] = BLANK;
        mark(w, y, 0, w->_maxx);
    }
    w->_cury = w->_curx = 0; w->_wrapped = 0;
    return OK;
}
int wclear(WINDOW *w) { werase(w); w->_clear = 1; return OK; }

int wclrtoeol(WINDOW *w)
{
    int y = w->_cury;
    if (w->_wrapped) return ERR;         /* past the last cell: nothing to clear */
    for (int x = w->_curx; x <= w->_maxx; x++) w->_line[y][x] = BLANK;
    mark(w, y, w->_curx, w->_maxx);
    return OK;
}

int wstandout(WINDOW *w) { w->_attrs |= A_STANDOUT; return OK; }
int wstandend(WINDOW *w) { w->_attrs = 0; return OK; }

int touchwin(WINDOW *w)
{
    for (int y = 0; y <= w->_maxy; y++) { w->_first[y] = 0; w->_last[y] = w->_maxx; }
    return OK;
}

int overwrite(const WINDOW *s, WINDOW *d)
{
    for (int y = 0; y <= d->_maxy; y++) for (int x = 0; x <= d->_maxx; x++) {
        int sy = y + d->_begy - s->_begy, sx = x + d->_begx - s->_begx;
        if (sy < 0 || sx < 0 || sy > s->_maxy || sx > s->_maxx) continue;
        if (d->_line[y][x] != s->_line[sy][sx]) { d->_line[y][x] = s->_line[sy][sx]; mark(d, y, x, x); }
    }
    return OK;
}

int box(WINDOW *w, chtype v, chtype h)
{
    int my = w->_maxy, mx = w->_maxx;
    for (int x = 0; x <= mx; x++) { w->_line[0][x] = w->_line[my][x] = h; }
    for (int y = 0; y <= my; y++) { w->_line[y][0] = w->_line[y][mx] = v; mark(w, y, 0, mx); }
    return OK;
}

/* Copy the changed cells of w to the terminal, exactly the cells ncurses would. */
static void sync(WINDOW *w)
{
    if (w == curscr) return;
    if (w->_clear || curscr->_clear) {
        if (w->_clear) {
            for (int y = 0; y < VT_LINES; y++) for (int x = 0; x < VT_COLS; x++)
                if (w->_maxy + 1 >= VT_LINES && w->_maxx + 1 >= VT_COLS) phys[y][x] = BLANK;
            touchwin(w);
        }
        w->_clear = 0; curscr->_clear = 0;
    }
    for (int y = 0; y <= w->_maxy; y++) {
        if (w->_first[y] >= 0)
            for (int x = w->_first[y]; x <= w->_last[y]; x++) {
                int py = y + w->_begy, px = x + w->_begx;
                if (py < VT_LINES && px < VT_COLS) phys[py][px] = w->_line[y][x];
            }
        w->_first[y] = w->_last[y] = -1;
    }
    w->_hasmoved = 0;
    if (!w->_leave) { phys_y = w->_cury + w->_begy; phys_x = w->_curx + w->_begx; }
    curscr->_cury = phys_y; curscr->_curx = phys_x;
}

int wrefresh(WINDOW *w)
{
    sync(w);
    if (w != curscr) vt_on_refresh(w == stdscr, (const chtype (*)[VT_COLS])phys, phys_y, phys_x);
    return OK;
}

int clearok(WINDOW *w, int f) { w->_clear = f; return OK; }
int leaveok(WINDOW *w, int f) { w->_leave = f; return OK; }
int idlok(WINDOW *w, int f) { (void)w; (void)f; return OK; }
int keypad(WINDOW *w, int f) { (void)w; (void)f; return OK; }
int mvcur(int a, int b, int c, int d) { (void)a; (void)b; (void)c; (void)d; return OK; }
int raw(void) { delayed = 0; return OK; }
int noraw(void) { return OK; }
int echo(void) { return OK; }
int noecho(void) { return OK; }
int cbreak(void) { return OK; }
int nocbreak(void) { delayed = 0; return OK; }
int halfdelay(int t) { (void)t; delayed = 1; return OK; }
int flushinp(void) { return OK; }        /* the front end sends one key per wait */
int baudrate(void) { return 38400; }
char erasechar(void) { return 0x7f; }
char killchar(void) { return 0x15; }

const char *unctrl(chtype c)
{
    static char b[4];
    int ch = c & A_CHARTEXT;
    if (ch < 32) { b[0] = '^'; b[1] = (char)(ch + '@'); b[2] = 0; }
    else if (ch == 127) strcpy(b, "^?");
    else { b[0] = (char)ch; b[1] = 0; }
    return b;
}

static int touched(WINDOW *w)
{
    for (int y = 0; y <= w->_maxy; y++) if (w->_first[y] >= 0) return 1;
    return 0;
}

int wgetch(WINDOW *w)
{
    /* The front end always sends whole keys, so the wait after a bare ESC times out. */
    if (delayed) return ERR;
    if (touched(w) || w->_hasmoved) sync(w);
    return vt_on_getch(w == stdscr, (const chtype (*)[VT_COLS])phys, phys_y, phys_x);
}

/* Rogue calls this once, for "[Press return to continue]" at the end of a game. */
int wgetnstr(WINDOW *w, char *s, int n)
{
    if (touched(w) || w->_hasmoved) sync(w);
    if (n > 0) s[0] = 0;
    vt_on_final((const chtype (*)[VT_COLS])phys, phys_y, phys_x);
    return OK;
}
