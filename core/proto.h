/*
 * proto.h - what the rules core tells a front end, and how.
 *
 * The core is its own small process. The front end writes one Rogue keystroke
 * at a time to the core's stdin and reads snapshots from the core's stdout.
 * Nothing here depends on raylib, so another front end can use it as is.
 *
 * A snapshot holds only what the hero could know: the screen Rogue drew, the
 * status numbers Rogue prints, and the hero's own condition. Hidden doors,
 * unseen traps, disguised xerocs and invisible monsters are not in it.
 */
#ifndef RFPS_PROTO_H
#define RFPS_PROTO_H
#include <stdint.h>

#define RF_ROWS 24
#define RF_COLS 80
#define RF_MAGIC 0x52465031u    /* "RFP1" */

enum { RF_FRAME = 1,            /* Rogue refreshed the screen mid-turn */
       RF_WAIT  = 2,            /* Rogue wants a key */
       RF_FINAL = 3 };          /* the game is over; any key ends the core */

enum { RF_W_COMMAND = 0,        /* the main prompt: a clean turn boundary */
       RF_W_MORE    = 1,        /* a --More-- */
       RF_W_PROMPT  = 2,        /* a question on the message line */
       RF_W_SCREEN  = 3 };      /* a full-screen list or help page */

enum { RF_BLIND = 1, RF_CONFUSED = 2, RF_HALLU = 4, RF_LEVIT = 8, RF_HASTE = 16,
       RF_HELD = 32, RF_STUCK = 64 /* asleep, frozen or trapped */ };

enum { RF_END_KILLED = 0, RF_END_QUIT = 1, RF_END_WON = 2, RF_END_KILLED_AMULET = 3 };

typedef struct { uint32_t id; int16_t y, x; } rf_mon;
#define RF_MAXMON 64

typedef struct {
    uint32_t magic, seq;
    int32_t type, wait;
    int32_t overlay;                    /* scr is a list or help page, not the map */
    int32_t hero_y, hero_x, under;      /* under: what the hero stands on */
    int32_t cur_y, cur_x;
    int32_t level, max_level, purse, hp, maxhp, str, maxstr, arm, xl, xp, hungry;
    int32_t flags, amulet;
    int32_t lit, room_y, room_x, room_h, room_w;    /* the lit room he is in */
    int32_t in_passage;
    int32_t weapon, armor;              /* class of wielded weapon / worn armor, -1 none */
    int32_t end_how;
    int32_t nmon;
    rf_mon mon[RF_MAXMON];
    char s_weapon[80], s_armor[80], s_ringl[80], s_ringr[80];
    char s_killer[80];
    char save_path[512];
    uint8_t map[RF_ROWS][RF_COLS];      /* the dungeon screen */
    uint8_t map_hi[RF_ROWS][RF_COLS];   /* 1 = standout */
    uint8_t scr[RF_ROWS][RF_COLS];      /* what a terminal would show right now */
    uint8_t scr_hi[RF_ROWS][RF_COLS];
} rf_snap;

/* A key byte of RF_ESCAPE starts a front-end request instead of a keystroke:
 *   RF_ESCAPE 'S' <uint16 len> <path>    write a save there and play on
 *   RF_ESCAPE RF_ESCAPE                  not used by Rogue, ignored       */
#define RF_ESCAPE 0xff
#endif
