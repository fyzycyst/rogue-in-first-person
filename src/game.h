/* game.h - shared state of the first-person front end. */
#ifndef GAME_H
#define GAME_H
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "raylib.h"
#include "raymath.h"
#include "../core/proto.h"

#define GAME_NAME "Rogue in First Person"
#define GAME_VERSION "1.1"

typedef enum { MODE_STANDARD = 0, MODE_HARDCORE = 1 } Mode;

extern float g_dt;               /* seconds this frame (fixed when scripted) */

/* ---------- link.c: the rules core as a child process ---------- */
typedef struct {
    bool running, dead;             /* dead: the core exited or was stopped */
    int  pid, to, from;
    double sent_at;                 /* time the last key went out, 0 if none pending */
    rf_snap *q; int qn, qcap;       /* snapshots received, not yet consumed */
    uint8_t part[sizeof(rf_snap)]; size_t partn;
    FILE *journal;                  /* every key sent, so a session can be replayed */
} Link;
extern Link lk;
bool link_start(unsigned seed, const char *restore, const char *name, const char *savepath, const char *journal);
void link_poll(void);
void link_key(int k);
bool link_side_save(const char *path);  /* save and keep playing */
void link_stop(void);

/* ---------- saves.c ---------- */
typedef struct {
    char id[40];            /* file stem */
    char name[32];
    int  level, gold, xl;
    long when;
    char history[96];       /* modes played, oldest first: "Standard,Hardcore" */
    int  reloaded;          /* went back to a kept save at least once */
    int  clean;             /* the session ended at this save */
    int  automatic;
    Mode last_mode;
    char path[600];
} SaveInfo;
typedef struct {
    int gold, level, how, star; long when; char name[32], killer[48], history[96];
} Score;
typedef struct {
    float sens, fov, volume; int invert, minimap, crisp, fullscreen, first_launch; char name[24];
} Config;
extern Config cfg;
extern char data_dir[512];
void saves_init(const char *dir_override);
void config_load(void); void config_save(void);
int  saves_list(SaveInfo *out, int max);
bool save_write_info(const SaveInfo *s);
void save_delete(const SaveInfo *s);
void save_paths(const char *id, char *sav, char *info);
bool file_copy(const char *a, const char *b);
int  scores_load(Score *out, int max);
int  scores_add(const Score *s);        /* returns rank 0..9, or -1 */

/* ---------- world.c: what the hero knows, as a place ---------- */
enum { K_UNKNOWN = 0, K_OPEN, K_SOLID };        /* what a cell is, as far as he knows */
typedef struct {
    uint32_t id; char ch; bool alive, spectral, seen;
    float x, y, px, py;             /* where it is going, where it was */
    float t, dur;                   /* glide */
    float yaw, phase;
    float attack, hurt, dying, appear;
    int last_turn;
} Mob;
#define MAXMOB 80
typedef struct { char ch; float x, y; bool on, bolt; } Fly;
typedef struct { char text[128]; double at; int turn; } LogLine;
#define MAXLOG 200
typedef struct {
    rf_snap s;                      /* last complete snapshot */
    bool have;
    int  turn;
    char terr[RF_ROWS][RF_COLS];    /* remembered ground: . # + % ^ | - or space */
    char item[RF_ROWS][RF_COLS];
    uint8_t exam[RF_ROWS][RF_COLS]; /* the hero has stood next to it */
    int level;
    Mob mob[MAXMOB];
    LogLine log[MAXLOG]; int nlog;
    char prev0[RF_COLS + 1];
    /* hero motion */
    float hx, hy;                   /* drawn position */
    int   pathx[256], pathy[256], npath; float ppos, pspeed;
    /* playback of things in flight */
    Fly  fly[96][8]; int nfly; float flyt;
    float glow;                     /* 0 dark .. 1 standing in a lit room */
    float swing, swinghit, hurt, drain, bump, bumpdx, bumpdy, quake;
    float levelfade;
    int   dirty;                    /* the dungeon mesh needs rebuilding */
    char  bolt[24];
} World;
extern World W;
void world_reset(void);
void world_turn(const rf_snap *frames, int n, const rf_snap *final, float step_time);
void world_note_key(int key, int wait);
void world_update(float dt);
bool world_moving(void);
void world_finish_motion(void);
int  kind_at(int y, int x);
bool open_at(int y, int x);
void log_add(const char *t);

/* ---------- models.c ---------- */
enum { ITEM_GOLD, ITEM_POTION, ITEM_SCROLL, ITEM_FOOD, ITEM_WEAPON, ITEM_ARMOR, ITEM_RING, ITEM_STICK,
       ITEM_AMULET, ITEM_TRAP, ITEM_STAIRS, ITEM_MAGIC, NITEMS };
int  item_index(char c);
void models_init(void);
void model_monster(char ch, Vector3 pos, float yaw, const Mob *m, float time, float alpha);
float model_size(char ch);      /* height to frame it by, hover included */
void model_item(int it, Vector3 pos, float spin, float time, float scale);
void model_hand(int weapon, float time);
extern bool models_blocks; extern Texture2D scene_copy;

/* ---------- render.c ---------- */
typedef struct { Vector3 pos; float yaw, pitch, fov; } Eye;
extern Eye eye;
extern Shader sh_world, sh_flesh;
void render_init(void);
void render_scene(float time, bool target_mark, int ty, int tx);     /* draws the 3D view to the window */
void render_title(float time);
void render_gallery(int i, float yaw, float attack, float time);
void view_rect(int *x, int *y, int *w, int *h);

/* ---------- hud.c ---------- */
extern Font f_modern, f_tty;
void hud_init(void);
void hud_standard(float time);
void hud_hardcore(float time);
void hud_automap(Mode mode, float time);
void hud_text_screen(Mode mode, int hover_row, const char *foot);
int  hud_text_row_at(Vector2 m, Mode mode);
enum { OPT_ROWS = 10, OPT_NAME = 7 };   /* Rogue's option page: ten lines, the last three typed text */
int  hud_options_row(void);
bool hud_options_typed(void);
const char *hud_options_foot(void);
void hud_prompt(const char *text);
void hud_keymap(void);
void tty_grid(int x, int y, int cw, int ch, const uint8_t c[RF_ROWS][RF_COLS], const uint8_t h[RF_ROWS][RF_COLS], int r0, int r1, Color col, bool cursor, float time);
void text(Font f, const char *s, float x, float y, float size, Color c);
float textw(Font f, const char *s, float size);
float ui(void);     /* UI scale */

/* ---------- sound.c ---------- */
enum { SND_STEP, SND_SWING, SND_HIT, SND_MISS, SND_HURT, SND_GOLD, SND_PICK, SND_DOOR, SND_STAIRS, SND_ZAP, SND_DEATH, SND_KILL, SND_LEVEL, NSND };
void sound_init(void);
void sound_play(int s, float vol, float pan);
void sound_voice(char letter, float vol, float pan);
void sound_ambience(bool on);
void sound_update(void);
void sound_dump(const char *dir);
float sound_pan(float x, float y);
extern bool sound_enabled;
#endif
