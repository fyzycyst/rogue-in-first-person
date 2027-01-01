/*
 * curses.h - the stand-in terminal for Rogue in First Person.
 *
 * Rogue 5.4.5 is compiled, unmodified, against this header instead of the
 * system curses. It provides exactly the calls Rogue makes and keeps an
 * in-memory 24 x 80 screen, because Rogue reads the screen back to learn what
 * the hero has already seen. Behaviour follows ncurses, and tests/ compares it
 * with a real ncurses build of the same source.
 */
#ifndef RFPS_CURSES_H
#define RFPS_CURSES_H

#include <stdio.h>
#include <stdarg.h>

typedef unsigned int chtype;

#define VT_LINES 24
#define VT_COLS  80

typedef struct vt_window {
    int _cury, _curx;                   /* cursor (Rogue pokes these) */
    int _maxy, _maxx;                   /* size - 1, as in ncurses */
    int _begy, _begx;
    chtype _attrs;
    int _clear;                         /* clearok() */
    int _leave;                         /* leaveok() */
    int _hasmoved, _wrapped;
    struct vt_window *_parent;
    int _pary, _parx;
    chtype *_line[VT_LINES];
    int _first[VT_LINES], _last[VT_LINES];  /* changed range, -1 = none */
} WINDOW;

extern WINDOW *stdscr, *curscr;
extern int LINES, COLS;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#define ERR (-1)
#define OK  0

#define A_CHARTEXT 0x000000ffu
#define A_STANDOUT 0x00010000u

#define KEY_DOWN      0402
#define KEY_UP        0403
#define KEY_LEFT      0404
#define KEY_RIGHT     0405
#define KEY_HOME      0406
#define KEY_BACKSPACE 0407
#define KEY_NPAGE     0522
#define KEY_PPAGE     0523
#define KEY_LL        0533
#define KEY_A1        0534
#define KEY_A3        0535
#define KEY_B2        0536
#define KEY_C1        0537
#define KEY_C3        0540
#define KEY_END       0550

/* Rogue asks terminfo whether the terminal can clear to end of line. */
#define clr_eol "\033[K"

WINDOW *initscr(void);
int endwin(void);
int isendwin(void);
WINDOW *newwin(int nl, int nc, int by, int bx);
WINDOW *subwin(WINDOW *o, int nl, int nc, int by, int bx);
int delwin(WINDOW *w);
int mvwin(WINDOW *w, int y, int x);

int wmove(WINDOW *w, int y, int x);
int waddch(WINDOW *w, chtype c);
int waddstr(WINDOW *w, const char *s);
int wprintw(WINDOW *w, const char *fmt, ...);
int mvwprintw(WINDOW *w, int y, int x, const char *fmt, ...);
int printw(const char *fmt, ...);
int mvprintw(int y, int x, const char *fmt, ...);
chtype winch(WINDOW *w);
int werase(WINDOW *w);
int wclear(WINDOW *w);
int wclrtoeol(WINDOW *w);
int wstandout(WINDOW *w);
int wstandend(WINDOW *w);
int wrefresh(WINDOW *w);
int touchwin(WINDOW *w);
int overwrite(const WINDOW *s, WINDOW *d);
int box(WINDOW *w, chtype v, chtype h);
int clearok(WINDOW *w, int f);
int leaveok(WINDOW *w, int f);
int idlok(WINDOW *w, int f);
int keypad(WINDOW *w, int f);
int mvcur(int oy, int ox, int ny, int nx);
int wgetch(WINDOW *w);
int wgetnstr(WINDOW *w, char *s, int n);
int raw(void), noraw(void), echo(void), noecho(void);
int cbreak(void), nocbreak(void), halfdelay(int t);
int flushinp(void);
int baudrate(void);
char erasechar(void), killchar(void);
const char *unctrl(chtype c);

#define getyx(w,y,x)       ((y) = (w)->_cury, (x) = (w)->_curx)
#define getmaxx(w)         ((w)->_maxx + 1)
#define getmaxy(w)         ((w)->_maxy + 1)
#define move(y,x)          wmove(stdscr,(y),(x))
#define addch(c)           waddch(stdscr,(c))
#define addstr(s)          waddstr(stdscr,(s))
#define inch()             winch(stdscr)
#define erase()            werase(stdscr)
#define clear()            wclear(stdscr)
#define clrtoeol()         wclrtoeol(stdscr)
#define standout()         wstandout(stdscr)
#define standend()         wstandend(stdscr)
#define refresh()          wrefresh(stdscr)
#define mvwaddch(w,y,x,c)  (wmove((w),(y),(x)) == ERR ? ERR : waddch((w),(c)))
#define mvwaddstr(w,y,x,s) (wmove((w),(y),(x)) == ERR ? ERR : waddstr((w),(s)))
#define mvaddch(y,x,c)     mvwaddch(stdscr,(y),(x),(c))
#define mvaddstr(y,x,s)    mvwaddstr(stdscr,(y),(x),(s))
#define mvwinch(w,y,x)     (wmove((w),(y),(x)) == ERR ? (chtype)ERR : winch(w))
#define mvinch(y,x)        mvwinch(stdscr,(y),(x))

/* Hooks the core process provides (core/observer.c). */
void vt_on_refresh(int is_main, const chtype scr[VT_LINES][VT_COLS], int cy, int cx);
int  vt_on_getch(int is_main, const chtype scr[VT_LINES][VT_COLS], int cy, int cx);
void vt_on_final(const chtype scr[VT_LINES][VT_COLS], int cy, int cx);

#endif
