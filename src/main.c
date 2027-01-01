/*
 * main.c - Rogue in First Person: the window, both control schemes, menus and sessions.
 *
 * Everything the player does reaches the rules core as ordinary Rogue keystrokes.
 */
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "game.h"

float g_dt; static float g_time;

typedef enum { ST_TITLE, ST_MODE, ST_LOAD, ST_LOADMODE, ST_SCORES, ST_SETTINGS, ST_CREDITS, ST_GALLERY, ST_PLAY, ST_END, ST_AFTER } State;
static State st = ST_TITLE, st_back = ST_TITLE;
static int sel; static bool quit_app;

/* ------------------------------------------------------------------ input, real or scripted */
static struct { bool on; int press[16], np; char ch[64]; int nc, ci; bool down[512]; Vector2 look, mouse; int mb; FILE *f; float wait; bool auto_on; int auto_n; uint32_t rng; } sc;
static int key_queue[16], nkq; static bool eaten;      /* a key acts once per frame */

static void in_begin(void)
{
    nkq = 0; eaten = false;
    if (!sc.on) { int k; while ((k = GetKeyPressed()) && nkq < 16) key_queue[nkq++] = k; }
}
static bool kp(int k) { if (eaten) return false; if (sc.on) { for (int i = 0; i < sc.np; i++) if (sc.press[i] == k) return true; return false; } return IsKeyPressed(k); }
static bool kd(int k) { return sc.on ? sc.down[k] : IsKeyDown(k); }
static int  nextch(void) { if (sc.on) return sc.ci < sc.nc ? (unsigned char)sc.ch[sc.ci++] : 0; return GetCharPressed(); }
static bool mb(int b) { return eaten ? false : sc.on ? (sc.mb >> b & 1) : IsMouseButtonPressed(b); }
static Vector2 mpos(void) { return sc.on ? sc.mouse : GetMousePosition(); }
static bool anykey(void) { return eaten ? false : sc.on ? sc.np || sc.nc || sc.mb : nkq || IsMouseButtonPressed(0); }
static void in_end(void) { sc.np = sc.nc = sc.ci = sc.mb = 0; sc.look = (Vector2){ 0 }; }

/* ------------------------------------------------------------------ the session */
static struct {
    bool on; Mode mode; char id[40]; char name[32]; char history[96]; int reloaded; unsigned seed;
    bool automap, keymap, paused, show_help; int pick;          /* pick: choosing an item from the pack list */
    char pend[64]; int npend;
    rf_snap *fr; int nfr, cfr; rf_snap last; bool waiting;      /* the core is waiting for a key */
    bool hold_block; int last_hp, last_mobs;
    float yaw_to; bool yaw_auto;
    int since_check, recoveries; bool have_check; char bak[600];
    int verb_row; char verb_letter; int nverb; struct { const char *t; char k[4]; } verb[8]; Vector2 verb_at;
    bool auto_saved_level; int save_level; double note_at; char note[96];
    Score fin; int rank; float dying; bool faced;
} S;

static void say(const char *t) { snprintf(S.note, sizeof S.note, "%s", t); S.note_at = GetTime(); }

static void cursor(bool free_)
{
    if (sc.on) return;
    if (free_ && IsCursorHidden()) EnableCursor();
    else if (!free_ && !IsCursorHidden()) DisableCursor();
}

static void check_path(char *o) { snprintf(o, 600, "%s/checkpoint.sav", data_dir); }

static void session_reset(void)
{
    rf_snap *fr = S.fr; int c = S.cfr; memset(&S, 0, sizeof S); S.fr = fr; S.cfr = c; S.save_level = -1; S.last_hp = -1;
    memset(W.log, 0, sizeof W.log); W.nlog = 0; world_reset();
}

static bool begin_core(const char *restore)
{
    char sav[80], jr[700], leaf[80];
    snprintf(sav, sizeof sav, "%s.sav", S.id);
    snprintf(jr, sizeof jr, "%s/journals/last.jrn", data_dir);
    if (restore) { const char *b = strrchr(restore, '/'); snprintf(leaf, sizeof leaf, "%s", b ? b + 1 : restore); }
    S.nfr = 0; S.waiting = false; S.npend = 0; S.pick = 0;
    if (!link_start(S.seed, restore ? leaf : NULL, S.name, sav, jr)) return false;
    S.on = true; sound_enabled = S.mode == MODE_STANDARD; sound_ambience(sound_enabled);
    return true;
}

static void new_game(Mode m, unsigned seed)
{
    time_t t = time(NULL); struct tm *lt = localtime(&t); char p[600];
    session_reset();
    S.mode = m; S.seed = seed ? seed : (unsigned)(t ^ (getpid() * 7919)) & 0x7fffffff;
    snprintf(S.name, sizeof S.name, "%s", cfg.name[0] ? cfg.name : "Rogue");
    snprintf(S.history, sizeof S.history, "%s", m ? "Hardcore" : "Standard");
    for (char c = 'a'; c <= 'z'; c++) {
        snprintf(S.id, sizeof S.id, "rogue-%02d%02d-%02d%02d%c", lt->tm_mon + 1, lt->tm_mday, lt->tm_hour, lt->tm_min, c);
        save_paths(S.id, p, NULL); if (!FileExists(p)) break;
    }
    eye.yaw = S.yaw_to = PI / 2; eye.pitch = 0;
    st = begin_core(NULL) ? ST_PLAY : ST_TITLE; sel = 0;
}

static void load_game(const SaveInfo *s, Mode m)
{
    char sav[600], tmp[600], info[600]; SaveInfo k = *s;
    session_reset();
    S.mode = m; snprintf(S.name, sizeof S.name, "%s", s->name);
    snprintf(S.id, sizeof S.id, "%s", s->id);
    char *a = strstr(S.id, "-auto"); if (a) *a = 0;
    S.reloaded = s->reloaded || !s->clean;      /* going back to a kept save */
    snprintf(S.history, sizeof S.history, "%s", s->history);
    if (m != s->last_mode && strlen(S.history) < sizeof S.history - 12) strcat(S.history, m ? ",Hardcore" : ",Standard");
    save_paths(s->id, sav, info); snprintf(tmp, sizeof tmp, "%s/saves/rogue.save", data_dir);
    unlink(tmp); file_copy(sav, tmp);
    if (m == MODE_HARDCORE) { snprintf(S.bak, sizeof S.bak, "%s", sav); }   /* used up once the game is really running */
    else { k.clean = 0; k.reloaded = S.reloaded; save_write_info(&k); }
    eye.yaw = S.yaw_to = PI / 2; eye.pitch = 0;
    st = begin_core(tmp) ? ST_PLAY : ST_TITLE; sel = 0;
}

static void info_now(SaveInfo *i, int clean, int automatic)
{
    memset(i, 0, sizeof *i);
    snprintf(i->id, sizeof i->id, "%s%s", S.id, automatic ? "-auto" : "");
    snprintf(i->name, sizeof i->name, "%s", S.name); snprintf(i->history, sizeof i->history, "%s", S.history);
    i->level = S.last.level; i->gold = S.last.purse; i->xl = S.last.xl; i->when = (long)time(NULL);
    i->reloaded = S.reloaded; i->clean = clean; i->automatic = automatic;
}

static bool save_now(int clean, int automatic)
{
    SaveInfo i; char p[600];
    if (!S.waiting || S.last.type != RF_WAIT) return false;
    info_now(&i, clean, automatic); save_paths(i.id, p, NULL);
    if (!link_side_save(p)) return false;
    chmod(p, 0600);
    return save_write_info(&i);
}

static void leave_session(void)
{
    link_stop(); S.on = false; S.paused = false; sound_ambience(false); cursor(true); st = ST_TITLE; sel = 0;
}

/* ------------------------------------------------------------------ talking to Rogue */
static const char DIRKEY[8] = { 'k', 'u', 'l', 'n', 'j', 'b', 'h', 'y' };     /* N NE E SE S SW W NW */
static const int DX[8] = { 0, 1, 1, 1, 0, -1, -1, -1 }, DY[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };
static int oct(float yaw) { int o = (int)roundf(yaw / (PI / 4)); return ((o % 8) + 8) % 8; }

static void pend(const char *k) { while (*k && S.npend < 63) S.pend[S.npend++] = *k++; }

static void send(int k)
{
    if (!S.waiting || !lk.running) return;
    if (S.last.wait == RF_W_COMMAND && S.last.type == RF_WAIT && (k == '>' || k == '<' || !S.have_check || ++S.since_check > 30)) {
        char p[600]; check_path(p); S.since_check = 0; S.have_check = link_side_save(p); if (S.have_check) chmod(p, 0600);
    }
    if (S.last.wait == RF_W_COMMAND && k == '!') { say("There is no shell in this dungeon."); return; }
    world_note_key(k, S.last.wait);
    S.waiting = false; link_key(k);
    if (strchr("hjklyubnHJKLYUBN", k) && S.last.wait == RF_W_COMMAND) {
        for (int i = 0; i < 8; i++) if (DIRKEY[i] == tolower(k)) { W.bumpdx = (float)DX[i]; W.bumpdy = (float)DY[i]; }
    }
    /* the answer nearly always comes back within the same frame */
    double t0 = GetTime(); while (lk.running && !(lk.qn && lk.q[lk.qn - 1].type != RF_FRAME) && GetTime() - t0 < .006) { link_poll(); if (!lk.qn) usleep(200); }
}

static void face(int o)      /* turn the camera to one of the eight directions */
{
    float want = o * PI / 4, d = want - eye.yaw; while (d > PI) d -= 2 * PI; while (d < -PI) d += 2 * PI;
    S.yaw_to = eye.yaw + d; S.yaw_auto = true;
}

static bool can_enter(int y, int x) { return open_at(y, x) || (y >= 1 && y < RF_ROWS - 1 && x >= 0 && x < RF_COLS && isupper(W.s.map[y][x])); }

/* The original direction key for a step at this angle. In a corridor, a slightly
 * crooked look still walks the corridor instead of scraping its wall. */
static int step_dir(float yaw)
{
    int o = oct(yaw), hx = S.last.hero_x, hy = S.last.hero_y;
    if (can_enter(hy + DY[o], hx + DX[o]) && (!(o & 1) || (can_enter(hy + DY[o], hx) && can_enter(hy, hx + DX[o])))) return o;
    float best = 41 * DEG2RAD; int bo = o;
    for (int i = 0; i < 8; i++) {
        float a = i * PI / 4 - yaw; while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI;
        if (i == o || !can_enter(hy + DY[i], hx + DX[i])) continue;
        if ((i & 1) && (!can_enter(hy + DY[i], hx) || !can_enter(hy, hx + DX[i]))) continue;
        if (fabsf(a) < best) { best = fabsf(a); bo = i; }
    }
    return bo;
}

static void row0_text(char *o)
{
    memcpy(o, S.last.scr[0], RF_COLS); o[RF_COLS] = 0;
    int n = RF_COLS; while (n > 0 && o[n - 1] == ' ') o[--n] = 0;
}

/* Start a session looking down the longest open line, not at a wall. */
static void face_open(void)
{
    int best = -1, bo = 2;
    for (int i = 0; i < 8; i++) { int o = (i * 2) % 8 + (i > 3), n = 0; while (n < 40 && open_at((int)W.hy + DY[o] * (n + 1), (int)W.hx + DX[o] * (n + 1))) n++; if (n > best) { best = n; bo = o; } }
    eye.yaw = S.yaw_to = bo * PI / 4; S.yaw_auto = false; S.faced = true;
}

static void on_wait(void)       /* a fresh prompt from the core */
{
    const rf_snap *s = &S.last; char top[RF_COLS + 1]; row0_text(top);
    if (S.bak[0]) { char i[600]; unlink(S.bak); snprintf(i, sizeof i, "%.*s.txt", (int)strlen(S.bak) - 4, S.bak); unlink(i); S.bak[0] = 0; }
    if (s->type == RF_FINAL) return;
    if (s->wait == RF_W_COMMAND) {
        if (!S.faced) face_open();
        if (s->hp < S.last_hp) S.hold_block = true;
        int n = 0; for (int i = 0; i < MAXMOB; i++) n += W.mob[i].alive;
        if (n > S.last_mobs) S.hold_block = true;
        S.last_hp = s->hp; S.last_mobs = n;
        if (cfg.first_launch) {
            cfg.first_launch = 0; config_save();
            if (S.mode == MODE_STANDARD) S.keymap = true; else pend("?*");
        }
        if (S.mode == MODE_STANDARD && S.save_level != s->level) {
            if (S.save_level >= 0) { if (save_now(0, 1)) say("Autosaved."); }
            S.save_level = s->level;
        }
    }
}

static void auto_answer(void)   /* replies Standard gives on the player's behalf */
{
    char top[RF_COLS + 1]; const rf_snap *s = &S.last;
    if (!S.waiting || s->type != RF_WAIT) return;
    row0_text(top);
    if (S.mode == MODE_STANDARD) {
        if (s->wait == RF_W_MORE) { send(' '); return; }
        if (s->wait == RF_W_PROMPT && strstr(top, "irection")) { send(DIRKEY[oct(eye.yaw)]); return; }
        if (s->wait == RF_W_PROMPT && !S.npend && strstr(top, "(* for list)") && !S.pick) { S.pick = 1; send('*'); return; }
    }
    if (S.npend && !world_moving()) {
        int k = (unsigned char)S.pend[0]; memmove(S.pend, S.pend + 1, (size_t)--S.npend); send(k);
    }
    if (s->wait == RF_W_COMMAND) S.pick = 0;
}

static void recover(void)
{
    char p[600], tmp[600]; check_path(p); snprintf(tmp, sizeof tmp, "%s/saves/rogue.save", data_dir);
    if (!S.have_check || S.recoveries++ > 4 || !file_copy(p, tmp)) { say("The game stopped and could not be recovered."); leave_session(); return; }
    int nl = W.nlog; LogLine keep[MAXLOG]; memcpy(keep, W.log, sizeof keep);
    world_reset(); memcpy(W.log, keep, sizeof keep); W.nlog = nl;
    if (!begin_core(tmp)) { leave_session(); return; }
    log_add("The dungeon builder of 1985 got stuck. You are back a few moments earlier.");
}

/* With the "overwrite" inventory style Rogue lays a list over part of the map.
 * Standard shows lists in a window of its own, so keep the list and drop the map. */
static void lift_list(rf_snap *q)
{
    int r, k = -1;
    if (!q->overlay || memmem(q->scr[RF_ROWS - 1], RF_COLS, "--Press space", 13)) return;
    for (r = 1; r < RF_ROWS - 1 && k < 0; r++) { uint8_t *p = memmem(q->scr[r], RF_COLS, "--Press space", 13); if (p) k = (int)(p - q->scr[r]); }
    if (k < 1) return;
    for (int y = 0; y < RF_ROWS; y++) {
        int keep = y < r - 1 ? RF_COLS - k : 0;
        memmove(q->scr[y], q->scr[y] + k, (size_t)keep); memset(q->scr[y] + keep, ' ', (size_t)(RF_COLS - keep));
        memmove(q->scr_hi[y], q->scr_hi[y] + k, (size_t)keep); memset(q->scr_hi[y] + keep, 0, (size_t)(RF_COLS - keep));
    }
}

static void pump(void)
{
    float step = S.mode == MODE_STANDARD ? .135f : .045f;
    link_poll();
    for (int i = 0; i < lk.qn; i++) {
        rf_snap *q = &lk.q[i];
        if (q->type == RF_FRAME) {
            if (S.nfr == S.cfr) { S.cfr = S.cfr ? S.cfr * 2 : 64; S.fr = realloc(S.fr, sizeof(rf_snap) * (size_t)S.cfr); }
            S.fr[S.nfr++] = *q; continue;
        }
        int hx = W.have ? W.s.hero_x : -1, hy = W.s.hero_y, turn = W.nlog;
        if (S.mode == MODE_STANDARD) lift_list(q);
        world_turn(S.fr, S.nfr, q, step); S.nfr = 0;
        S.last = *q; S.waiting = true;
        if (q->type == RF_WAIT && !q->overlay && hx == q->hero_x && hy == q->hero_y && (W.bumpdx || W.bumpdy) && W.nlog == turn && !W.swing) W.bump = 1;
        else if (W.bump <= 0) W.bumpdx = W.bumpdy = 0;
        on_wait();
    }
    lk.qn = 0;
    if (S.last.type == RF_FINAL && S.waiting && st == ST_PLAY) {
        if (S.last.end_how == RF_END_KILLED || S.last.end_how == RF_END_KILLED_AMULET) {        /* a moment to see what did it */
            if (S.dying <= 0) S.dying = .001f;
            if (!world_moving()) { if (S.dying <= .001f) sound_play(SND_DEATH, 1, 0); S.dying += g_dt; W.hurt = 1; W.drain = fminf(1, S.dying); W.levelfade = Clamp((S.dying - .8f) / .9f, 0, 1); }
            if (S.dying < 1.8f) return;
        }
        const rf_snap *q = &S.last; Score *f = &S.fin; memset(f, 0, sizeof *f);
        f->gold = q->purse; f->level = q->end_how == RF_END_WON ? q->max_level : q->level; f->how = q->end_how; f->star = S.reloaded; f->when = (long)time(NULL);
        snprintf(f->name, sizeof f->name, "%.31s", S.name); snprintf(f->killer, sizeof f->killer, "%.47s", q->s_killer); snprintf(f->history, sizeof f->history, "%s", S.history);
        W.s = *q; S.rank = scores_add(f); st = ST_END; cursor(true); sound_ambience(false);
        return;
    }
    if (lk.dead && st == ST_PLAY) {
        char p[600]; save_paths(S.id, p, NULL); link_stop();
        if (FileExists(p) && GetFileModTime(p) >= time(NULL) - 5 && S.mode == MODE_HARDCORE) {
            SaveInfo i; info_now(&i, 1, 0); chmod(p, 0600); save_write_info(&i); leave_session(); say("Game saved."); return;
        }
        recover(); return;
    }
    if (lk.running && lk.sent_at > 0 && GetTime() - lk.sent_at > 4 && !sc.on) recover();
}

/* ------------------------------------------------------------------ Standard: what to do with a line of the pack */
static void open_verbs(int row)
{
    char b[RF_COLS + 1]; memcpy(b, S.last.scr[row], RF_COLS); b[RF_COLS] = 0;
    if (!islower((unsigned char)b[0]) || b[1] != ')') return;
    if (S.pick) { S.npend = 0; char k[3] = { ' ', b[0], 0 }; pend(k); return; }
    S.nverb = 0; S.verb_row = row; S.verb_letter = b[0]; S.verb_at = mpos();
#define V(txt, a) do { S.verb[S.nverb].t = txt; snprintf(S.verb[S.nverb++].k, 4, "%s", a); } while (0)
    if (strstr(b, "otion")) { V("Quaff it", "q"); V("Throw it", "t"); V("Name this kind", "c"); }
    else if (strstr(b, "croll")) { V("Read it", "r"); V("Name this kind", "c"); }
    else if (strstr(b, "wand") || strstr(b, "staff")) { V("Zap it ahead", "z"); V("Name this kind", "c"); }
    else if (strstr(b, " ring") && !strstr(b, "ring mail")) { if (strstr(b, "hand)")) V("Take it off", "R"); else V("Put it on", "P"); V("Name this kind", "c"); }
    else if (strstr(b, "mail") || strstr(b, "armor") || strstr(b, "leather")) { if (strstr(b, "being worn")) V("Take it off", "T"); else V("Wear it", "W"); }
    else if (strstr(b, "food") || strstr(b, "ration")) V("Eat it", "e");
    else if (strstr(b, "Amulet")) { }
    else { if (!strstr(b, "weapon in hand")) V("Wield it", "w"); V("Throw it ahead", "t"); if (strstr(b, "slime") || strstr(b, "mold")) V("Eat it", "e"); }
    V("Drop it", "d");
}
static void run_verb(int i)
{
    char k[4] = { ' ', S.verb[i].k[0], 0, 0 };
    if (k[1] != 'T' && k[1] != 'R') k[2] = S.verb_letter;
    S.nverb = 0; S.npend = 0; pend(k);
}

/* ------------------------------------------------------------------ controls */
static void standard_command(void)
{
    bool sh = kd(KEY_LEFT_SHIFT) || kd(KEY_RIGHT_SHIFT), alt = kd(KEY_LEFT_ALT) || kd(KEY_RIGHT_ALT), ctl = kd(KEY_LEFT_CONTROL);
    int rel = -1, c;
    bool w = kd(KEY_W) || kd(KEY_UP), s = kd(KEY_S) || kd(KEY_DOWN), a = kd(KEY_A), d = kd(KEY_D);
    bool press = kp(KEY_W) || kp(KEY_A) || kp(KEY_S) || kp(KEY_D) || kp(KEY_UP) || kp(KEY_DOWN);
    if (!(w || a || s || d)) S.hold_block = false;
    if (kp(KEY_LEFT)) face((oct(S.yaw_auto ? S.yaw_to : eye.yaw) + 7) % 8);
    if (kp(KEY_RIGHT)) face((oct(S.yaw_auto ? S.yaw_to : eye.yaw) + 1) % 8);
    if (alt || ctl) {           /* the originals that WASD displaced, and control keys */
        for (int i = 0; i < nkq; i++) if (key_queue[i] >= KEY_A && key_queue[i] <= KEY_Z) {
            int l = 'a' + key_queue[i] - KEY_A;
            if (ctl) l &= 31; else if (sh) l = toupper(l);
            if (l == 'S') { if (save_now(0, 0)) say("Saved. Play on."); continue; }
            if (world_moving()) world_finish_motion();
            send(l); return;
        }
        while (nextch()) ;
        return;
    }
    if (press && world_moving()) world_finish_motion();
    if ((w || a || s || d) && (press || !S.hold_block)) {
        int f = w - s, r = d - a;
        if (f || r) rel = f > 0 ? (r > 0 ? 1 : r < 0 ? 7 : 0) : f < 0 ? (r > 0 ? 3 : r < 0 ? 5 : 4) : (r > 0 ? 2 : 6);
    }
    if (mb(MOUSE_BUTTON_LEFT)) rel = 0;
    if (rel >= 0 && !world_moving() && S.waiting) {
        float base = S.yaw_auto ? S.yaw_to : eye.yaw;
        int o = step_dir(base + rel * PI / 4), k = DIRKEY[o];
        S.hold_block = S.hold_block && !press;
        send(sh ? toupper(k) : k);
        while (nextch()) ;
        return;
    }
    if (mb(MOUSE_BUTTON_RIGHT)) { S.npend = 0; send('f'); return; }
    if (kp(KEY_ENTER)) { if (S.last.under == '%') send(S.last.amulet ? '<' : '>'); else say("There are no stairs here."); return; }
    while ((c = nextch())) {
        if (strchr("wasdWASD", c)) continue;
        if (c == ' ') c = 's'; else if (c == 'x') c = 'w'; else if (c == 'g') c = 'd'; else if (c == 'v') c = 'W';
        if (c == '?') { S.keymap = true; return; }
        if (c == '`') { cfg.minimap = !cfg.minimap; config_save(); continue; }
        if (c > 126 || c < 32) continue;
        if (world_moving()) world_finish_motion();
        if (strchr("hjklyubnHJKLYUBN", c)) for (int i = 0; i < 8; i++) if (DIRKEY[i] == tolower(c)) face(i);
        send(c); return;
    }
}

static void hardcore_command(void)
{
    int c; bool sh = kd(KEY_LEFT_SHIFT) || kd(KEY_RIGHT_SHIFT), ctl = kd(KEY_LEFT_CONTROL);
    int o = oct(S.yaw_to);
    if (kp(KEY_LEFT)) { face((o + 7) % 8); return; }
    if (kp(KEY_RIGHT)) { face((o + 1) % 8); return; }
    if (kp(KEY_UP)) { send(sh ? toupper(DIRKEY[o]) : DIRKEY[o]); return; }
    if (kp(KEY_DOWN)) { send(DIRKEY[(o + 4) % 8]); return; }
    if (kp(KEY_ESCAPE)) { S.paused = true; sel = 0; eaten = true; return; }
    if (ctl) for (int i = 0; i < nkq; i++) if (key_queue[i] >= KEY_A && key_queue[i] <= KEY_Z) { send((key_queue[i] - KEY_A + 1) & 31); return; }
    if ((c = nextch())) {
        if (c > 126) return;
        if (world_moving()) world_finish_motion();
        if (strchr("hjklyubnHJKLYUBN", c)) for (int i = 0; i < 8; i++) if (DIRKEY[i] == tolower(c)) face(i);
        send(c);
    }
}

static void raw_keys(void)      /* answering a prompt: every key goes to Rogue as typed */
{
    int c;
    if (kp(KEY_ESCAPE)) { send(27); return; }
    if (kp(KEY_ENTER)) { send('\n'); return; }
    if (kp(KEY_BACKSPACE)) { send(0x7f); return; }
    if (!(c = nextch()) || c > 126) return;
    if (c == ' ' && S.mode == MODE_STANDARD && S.last.wait == RF_W_PROMPT) {    /* never mind, unless he is typing a name */
        char top[RF_COLS + 1]; row0_text(top);
        if (!strstr(top, "call it") && !strstr(top, "file name")) c = 27;
    }
    send(c);
}

/* Rogue's option page is a form, not a list: it asks for each line in turn and only
 * Esc leaves it, for a last "--Press space to continue--". */
static bool options_form(const rf_snap *s) { return hud_options_row() >= 0 && !memmem(s->scr[RF_ROWS - 1], RF_COLS, "--Press space", 13); }

static void leave_page(void)    /* Standard: whatever the page is, close it */
{
    if (S.pick) { S.npend = 0; pend(" \033"); S.pick = 2; }
    else if (options_form(&S.last)) pend("\033 ");
    else send(' ');
}

static void options_input(void)
{
    int row = hud_options_row(), c; bool typed = hud_options_typed();
    if (mb(0) && hud_text_row_at(mpos(), S.mode) < 0) { leave_page(); return; }
    if (kp(KEY_ESCAPE)) { leave_page(); return; }
    if (kp(KEY_ENTER) || kp(KEY_DOWN)) { if (row == OPT_ROWS - 1) pend("\n "); else send('\n'); return; }
    if (kp(KEY_UP)) { if (!typed && row > 0) send('-'); return; }
    if (kp(KEY_BACKSPACE)) { send(0x7f); return; }
    if (!(c = nextch()) || c > 126) return;
    if (c == ' ' && !typed) { while (nextch()) ; leave_page(); }    /* once a name is being typed, a space is part of it */
    else send(c);
}

static void play_input(void)
{
    const rf_snap *s = &S.last; bool std = S.mode == MODE_STANDARD;
    if (S.keymap) { cursor(true); if (anykey()) { S.keymap = false; while (nextch()) ; } return; }
    if (S.paused) return;
    if (S.automap) {
        if (kp(KEY_TAB) || kp(KEY_ESCAPE) || mb(0) || (kp(KEY_SPACE) && (std || (S.waiting && s->type == RF_WAIT && s->wait == RF_W_COMMAND)))) { S.automap = false; while (nextch()) ; return; }
        if (std) return;        /* Hardcore can play from the map */
    } else if (kp(KEY_TAB)) { S.automap = true; return; }
    if (kp(KEY_F1)) { if (std) S.keymap = true; else pend("?*"); return; }
    if (!S.waiting) return;
    if (std && s->type == RF_WAIT && (s->overlay || s->wait == RF_W_SCREEN)) {
        cursor(true);
        if (S.npend) return;
        if (options_form(s)) { options_input(); return; }
        if (S.nverb) {
            float u = ui(); Vector2 m = mpos(); int hit = -1;
            for (int i = 0; i < S.nverb; i++) if (CheckCollisionPointRec(m, (Rectangle){ S.verb_at.x, S.verb_at.y + i * 38 * u, 240 * u, 38 * u })) hit = i;
            for (int i = 0; i < S.nverb; i++) if (kp(KEY_ONE + i)) { run_verb(i); return; }
            if (mb(0)) { if (hit >= 0) run_verb(hit); else S.nverb = 0; }
            if (kp(KEY_ESCAPE) || kp(KEY_SPACE)) S.nverb = 0;
            while (nextch()) ;
            return;
        }
        if (mb(0)) { int r = hud_text_row_at(mpos(), S.mode); if (r >= 0 && islower(s->scr[r][0]) && s->scr[r][1] == ')') open_verbs(r); else leave_page(); return; }
        if (kp(KEY_ESCAPE) || kp(KEY_SPACE) || kp(KEY_ENTER)) { while (nextch()) ; leave_page(); return; }
        int c = nextch();
        if (c >= 'a' && c <= 'z') {
            for (int r = 0; r < RF_ROWS; r++) if (s->scr[r][0] == c && s->scr[r][1] == ')') { S.verb_row = r; open_verbs(r); if (S.nverb) S.verb_at = (Vector2){ GetScreenWidth() * .5f, GetScreenHeight() * .3f }; return; }
        }
        return;
    }
    S.nverb = 0;
    cursor(!std);
    if (std) {
        Vector2 d = sc.on ? sc.look : GetMouseDelta();
        if (d.x || d.y) { S.yaw_auto = false; eye.yaw += d.x * .0026f * cfg.sens; eye.pitch = Clamp(eye.pitch - d.y * .0026f * cfg.sens * (cfg.invert ? -1 : 1), -1.15f, 1.15f); S.yaw_to = eye.yaw; }
        if (kp(KEY_F2)) { cfg.minimap = !cfg.minimap; config_save(); }
        if (kp(KEY_F5) && s->wait == RF_W_COMMAND) { if (save_now(0, 0)) say("Saved. Play on."); return; }
    }
    if (s->type != RF_WAIT) return;
    if (s->wait == RF_W_COMMAND) {
        if (std && kp(KEY_ESCAPE)) { S.paused = true; sel = 0; eaten = true; return; }
        if (S.npend) return;
        if (std) standard_command(); else hardcore_command();
    } else if (!(std && s->wait == RF_W_MORE)) raw_keys();
}

/* ------------------------------------------------------------------ menus */
static const Color INK = { 214, 226, 208, 255 }, DIMC = { 134, 150, 138, 255 }, AMB = { 240, 186, 92, 255 };

/* Returns the chosen line, or -1. */
static int menu(const char *const *it, int n, float x, float y, float size, const bool *off)
{
    float u = ui(), h = size * u * 1.18f; int got = -1; Vector2 m = mpos(); static Vector2 lastm;
    bool moved = m.x != lastm.x || m.y != lastm.y; lastm = m;
    if (kp(KEY_DOWN)) do sel = (sel + 1) % n; while (off && off[sel]);
    if (kp(KEY_UP)) do sel = (sel + n - 1) % n; while (off && off[sel]);
    if (sel >= n) sel = 0;
    for (int i = 0; i < n; i++) {
        float w = textw(f_modern, it[i], size * u); bool over = CheckCollisionPointRec(m, (Rectangle){ x - 30 * u, y + i * h, w + 60 * u, h });
        bool o = off && off[i];
        if (over && moved && !o) sel = i;
        if (over && mb(0) && !o) got = i;
        Color c = o ? (Color){ 74, 84, 76, 255 } : i == sel ? AMB : INK;
        text(f_modern, it[i], x + 2 * u, y + i * h + 2 * u, size * u, (Color){ 0, 0, 0, 200 });
        text(f_modern, it[i], x, y + i * h, size * u, c);
        if (i == sel && !o) text(f_modern, ">", x - 26 * u, y + i * h, size * u, AMB);
    }
    if (kp(KEY_ENTER) && !(off && off[sel])) got = sel;
    if (got >= 0) sel = 0;
    return got;
}
static void heading(const char *t) { float u = ui(); text(f_modern, t, 90 * u, 60 * u, 64 * u, AMB); }
static void backdrop(unsigned char a) { DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){ 3, 6, 5, a }); }
static bool back_on(bool space)     /* space: it closes the screen too; not where he is typing */
{
    float u = ui(), y = GetScreenHeight() - 60 * u; bool over = CheckCollisionPointRec(mpos(), (Rectangle){ 80 * u, y, 260 * u, 40 * u });
    text(f_modern, space ? "Esc or Space: back" : "Esc: back", 90 * u, y, 30 * u, over ? AMB : DIMC);
    return kp(KEY_ESCAPE) || (space && kp(KEY_SPACE)) || (over && mb(0));
}
static bool back(void) { return back_on(true); }

static void scr_title(void)
{
    float u = ui(); render_title(g_time);
    DrawRectangleGradientV(0, GetScreenHeight() / 2, GetScreenWidth(), GetScreenHeight() / 2, BLANK, (Color){ 0, 0, 0, 235 });
    const char *t = "in first person"; text(f_modern, t, (GetScreenWidth() - textw(f_modern, t, 40 * u)) / 2, GetScreenHeight() * .635f, 40 * u, INK);
    SaveInfo si[1]; bool off[7] = { false, saves_list(si, 1) == 0 };
    static const char *I[] = { "New game", "Continue", "Top ten", "Monsters", "Keys", "Settings", "Quit" };
    float x = 0, y = GetScreenHeight() * .775f, h = 38 * u; int got = -1; Vector2 m = mpos();
    float tw = 0; for (int i = 0; i < 7; i++) tw += textw(f_modern, I[i], 38 * u) + 40 * u;
    x = (GetScreenWidth() - tw + 40 * u) / 2;
    if (kp(KEY_RIGHT) || kp(KEY_DOWN)) do sel = (sel + 1) % 7; while (off[sel]);
    if (kp(KEY_LEFT) || kp(KEY_UP)) do sel = (sel + 6) % 7; while (off[sel]);
    static Vector2 lm; bool mv = lm.x != m.x || lm.y != m.y; lm = m;
    for (int i = 0; i < 7; i++) {
        float w = textw(f_modern, I[i], 38 * u); bool over = CheckCollisionPointRec(m, (Rectangle){ x - 12 * u, y - 6 * u, w + 24 * u, h + 12 * u });
        if (over && mv && !off[i]) sel = i;
        if (over && mb(0) && !off[i]) got = i;
        text(f_modern, I[i], x, y, 38 * u, off[i] ? (Color){ 74, 84, 76, 255 } : i == sel ? AMB : INK);
        if (i == sel) DrawRectangle((int)x, (int)(y + h + 2 * u), (int)w, (int)(3 * u), AMB);
        x += w + 40 * u;
    }
    if (kp(KEY_ENTER) && !off[sel]) got = sel;
    const char *c = "Rogue 5.4.5 by Michael Toy, Ken Arnold and Glenn Wichman. The rules are theirs, unchanged. C: credits";
    text(f_modern, c, (GetScreenWidth() - textw(f_modern, c, 22 * u)) / 2, GetScreenHeight() - 44 * u, 22 * u, DIMC);
    if (kp(KEY_C)) { st = ST_CREDITS; return; }
    if (got < 0) return;
    sel = 0;
    switch (got) {
    case 0: st = ST_MODE; break; case 1: st = ST_LOAD; break; case 2: st = ST_SCORES; S.rank = -1; break;
    case 3: st = ST_GALLERY; break;
    case 4: S.keymap = true; break; case 5: st = ST_SETTINGS; st_back = ST_TITLE; break; case 6: quit_app = true; break;
    }
}

static void mode_text(float x, float y, int which)
{
    static const char *A[2][6] = {
        { "Mouse and WASD, smooth steps, sound.", "A modern display, with a compass and a small map.", "Messages scroll by on their own.", "Save and keep playing, and an autosave on every new level.",
          "Go back to a save if you like; the score then gets a *.", "" },
        { "The game as it shipped, seen from inside it.", "Original keys: h j k l y u b n, and every command letter.", "Arrow keys turn you and step ahead.", "The original status line, --More-- and all. Silent.",
          "Saving ends the session. Loading uses up the save.", "Death is death." } };
    float u = ui(); for (int i = 0; i < 6; i++) text(f_modern, A[which][i], x, y + i * 32 * u, 28 * u, i ? INK : AMB);
}

static void scr_mode(void)
{
    float u = ui(); render_title(g_time); backdrop(170); heading("New game");
    static const char *I[] = { "Standard", "Hardcore Rogue" }; int c;
    while ((c = nextch())) { size_t n = strlen(cfg.name); if (n < 20 && c >= 32 && c < 127 && c != ',' && c != '=') { cfg.name[n] = (char)c; cfg.name[n + 1] = 0; } }
    if (kp(KEY_BACKSPACE) && cfg.name[0]) cfg.name[strlen(cfg.name) - 1] = 0;
    text(f_modern, "Your name", 90 * u, 160 * u, 26 * u, DIMC);
    text(f_modern, cfg.name, 90 * u, 188 * u, 42 * u, INK);
    if (fmodf(g_time, 1) < .55f) DrawRectangle((int)(92 * u + textw(f_modern, cfg.name, 42 * u)), (int)(194 * u), (int)(14 * u), (int)(32 * u), AMB);
    int g = menu(I, 2, 120 * u, 290 * u, 52, NULL);
    mode_text(520 * u, 290 * u, sel);
    text(f_modern, "Type to change the name. Up, down and Enter to choose.", 90 * u, 480 * u, 26 * u, DIMC);
    if (g >= 0) { config_save(); new_game((Mode)g, 0); return; }
    if (back_on(false)) { st = ST_TITLE; sel = 0; }
}

static SaveInfo list[24]; static int nlist, chosen;
static void scr_load(void)
{
    float u = ui(); render_title(g_time); backdrop(190); heading("Continue");
    static char b[24][160]; const char *I[24]; nlist = saves_list(list, 12);
    if (!nlist) { text(f_modern, "No saved games.", 90 * u, 180 * u, 34 * u, INK); if (back()) { st = ST_TITLE; sel = 0; } return; }
    for (int i = 0; i < nlist; i++) {
        char d[32]; time_t t = list[i].when; strftime(d, sizeof d, "%b %d, %H:%M", localtime(&t));
        snprintf(b[i], sizeof b[i], "%s, depth %d, %d gold   %s   %s%s%s", list[i].name, list[i].level, list[i].gold, d, list[i].last_mode ? "Hardcore" : "Standard",
                 list[i].automatic ? ", autosave" : "", list[i].reloaded ? "  *" : "");
        I[i] = b[i];
    }
    int g = menu(I, nlist, 120 * u, 160 * u, 34, NULL);
    const char *n = list[sel < nlist ? sel : 0].clean ? "Picks up where you left off." : "You have played past this save, so going back to it puts a * after the score.";
    text(f_modern, n, 90 * u, GetScreenHeight() - 110 * u, 28 * u, DIMC);
    if (g >= 0) { chosen = g; st = ST_LOADMODE; sel = list[g].last_mode; return; }
    if (back()) { st = ST_TITLE; sel = 0; }
}

static void scr_loadmode(void)
{
    float u = ui(); render_title(g_time); backdrop(190); heading("Play it as");
    static const char *I[] = { "Standard", "Hardcore Rogue" };
    int g = menu(I, 2, 120 * u, 200 * u, 52, NULL); mode_text(520 * u, 200 * u, sel);
    if (sel == 1 && list[chosen].last_mode == MODE_STANDARD) text(f_modern, "Hardcore's save rules apply from here on.", 90 * u, 420 * u, 28 * u, AMB);
    if (g >= 0) { load_game(&list[chosen], (Mode)g); return; }
    if (back()) { st = ST_LOAD; sel = 0; }
}

static void scr_scores(void)
{
    static const char *HOW[] = { "killed", "quit", "a total winner", "killed with the Amulet" };
    float u = ui(); render_title(g_time); backdrop(205); heading("Top ten");
    Score t[10]; int n = scores_load(t, 10); bool star = false;
    if (!n) text(f_modern, "Nobody yet. Bring back some gold.", 90 * u, 180 * u, 34 * u, INK);
    for (int i = 0; i < n; i++) {
        char b[220], g[24]; float y = (150 + i * 42) * u; Color c = i == S.rank ? AMB : INK;
        snprintf(b, sizeof b, "%d", i + 1); text(f_modern, b, 90 * u, y, 34 * u, DIMC);
        snprintf(g, sizeof g, "%d%s", t[i].gold, t[i].star ? "*" : ""); text(f_modern, g, 150 * u, y, 34 * u, c);
        const char *k = t[i].killer; bool by = t[i].how == 0 || t[i].how == 3;
        bool art = strcmp(k, "hypothermia") && strcmp(k, "starvation");
        snprintf(b, sizeof b, "%s: %s on level %d%s%s%s", t[i].name, HOW[t[i].how & 3], t[i].level, by ? " by " : "", by && art ? (strchr("aeiou", k[0]) ? "an " : "a ") : "", by ? k : "");
        text(f_modern, b, 280 * u, y, 34 * u, c); if (t[i].star) star = true;
    }
    if (star) text(f_modern, "* went back to a saved game along the way", 90 * u, GetScreenHeight() - 104 * u, 27 * u, DIMC);
    if (back() || kp(KEY_ENTER)) { st = S.rank >= 0 || st_back == ST_AFTER ? ST_AFTER : ST_TITLE; st_back = ST_TITLE; sel = 0; S.rank = -1; }
}

static void scr_settings(void)
{
    float u = ui(); char b[8][80]; const char *I[8];
    if (st_back == ST_TITLE) { render_title(g_time); backdrop(200); } else backdrop(215);
    heading("Settings");
    snprintf(b[0], 80, "Mouse speed      %.1f", cfg.sens); snprintf(b[1], 80, "Mouse up/down    %s", cfg.invert ? "inverted" : "normal");
    snprintf(b[2], 80, "Field of view    %.0f", cfg.fov); snprintf(b[3], 80, "Sound            %.0f%%", cfg.volume * 100);
    snprintf(b[4], 80, "Picture          %s", cfg.crisp ? "sharp" : "chunky pixels"); snprintf(b[5], 80, "Small map        %s", cfg.minimap ? "shown" : "hidden");
    snprintf(b[6], 80, "Full screen      %s", cfg.fullscreen ? "on" : "off");
    for (int i = 0; i < 7; i++) I[i] = b[i];
    int g = menu(I, 7, 120 * u, 170 * u, 40, NULL), d = 0; if (g >= 0) { sel = g; d = 1; }
    if (kp(KEY_LEFT)) d = -1;
    if (kp(KEY_RIGHT)) d = 1;
    if (d) {
        switch (sel) {
        case 0: cfg.sens = Clamp(cfg.sens + d * .1f, .2f, 3); if (g >= 0 && cfg.sens >= 3) cfg.sens = .2f; break; case 1: cfg.invert = !cfg.invert; break;
        case 2: cfg.fov += d * 2; if (cfg.fov > 90) cfg.fov = g >= 0 ? 50 : 90; if (cfg.fov < 50) cfg.fov = 50; break;
        case 3: cfg.volume += d * .1f; if (cfg.volume > 1.01f) cfg.volume = g >= 0 ? 0 : 1; if (cfg.volume < 0) cfg.volume = 0; SetMasterVolume(cfg.volume); break;
        case 4: cfg.crisp = !cfg.crisp; break; case 5: cfg.minimap = !cfg.minimap; break; case 6: cfg.fullscreen = !cfg.fullscreen; ToggleBorderlessWindowed(); break;
        }
        config_save();
    }
    text(f_modern, "Left and right to change.", 90 * u, 520 * u, 27 * u, DIMC);
    if (back()) { st = st_back == ST_PLAY ? ST_PLAY : ST_TITLE; sel = 0; }
}

static void scr_credits(void)
{
    float u = ui(); render_title(g_time); backdrop(215); heading("Credits");
    static const char *L[] = { "Rogue: Exploring the Dungeons of Doom", "Copyright 1980-1983, 1985, 1999 Michael Toy, Ken Arnold and Glenn Wichman. All rights reserved.",
        "Portions copyright 1999, 2000, 2005 Nicholas J. Kisseberth, and 1994 David Burren.", "", "Used under their BSD-style license, which ships with the game in the licenses folder,",
        "together with those of raylib (Ramon Santamaria), VT323 (Peter Hull) and Glass TTY VT220 (Viacheslav Slavinsky).", "",
        "The authors of Rogue have not endorsed this version. The rules code is the 5.4.5 source, unmodified." };
    float sz = 28 * u; for (int i = 0; i < 8; i++) { float w = textw(f_modern, L[i], 28 * u), m = GetScreenWidth() - 130 * u; if (w > m) sz = fminf(sz, 28 * u * m / w); }
    for (int i = 0; i < 8; i++) text(f_modern, L[i], 90 * u, (170 + i * 38) * u, sz, i ? INK : AMB);
    if (back()) { st = ST_TITLE; sel = 0; }
}

static void scr_pause(void)
{
    float u = ui(); backdrop(180); cursor(true); bool std = S.mode == MODE_STANDARD;
    heading(std ? "Paused" : "Hardcore Rogue");
    static const char *A[] = { "Back to the dungeon", "Save and keep playing", "Save and quit", "Keys", "Settings", "Leave without saving" };
    static const char *B[] = { "Back to the dungeon", "Save (ends the session)", "Rogue's own help list", "Settings", "Leave without saving (the game is lost)" };
    int g = menu(std ? A : B, std ? 6 : 5, 120 * u, 180 * u, 44, NULL);
    if (kp(KEY_ESCAPE) || kp(KEY_SPACE)) g = 0;
    if (g < 0) return;
    eaten = true;
    if (!std) g = (int[]){ 0, 7, 8, 4, 5 }[g];
    S.paused = false;
    switch (g) {
    case 1: say(save_now(0, 0) ? "Saved. Play on." : "Could not save just now."); break;
    case 2: if (save_now(1, 0)) { leave_session(); say("Game saved."); } else say("Could not save just now."); break;
    case 3: S.keymap = true; break; case 4: st = ST_SETTINGS; st_back = ST_PLAY; break; case 5: leave_session(); break;
    case 7: pend("Sy"); break; case 8: pend("?*"); break;
    }
}

static void scr_play(void)
{
    bool std = S.mode == MODE_STANDARD;
    pump(); if (st != ST_PLAY) return;
    if (S.dying <= 0) { play_input(); auto_answer(); link_poll(); if (lk.qn) pump(); }
    if (st != ST_PLAY) return;
    world_update(g_dt);
    const rf_snap *s = S.dying > 0 ? &W.s : &S.last;
    /* the eye */
    if (S.yaw_auto) { float d = S.yaw_to - eye.yaw, r = std ? 9 : 26; if (fabsf(d) < .004f) { eye.yaw = S.yaw_to; S.yaw_auto = false; } else eye.yaw += d * fminf(1, r * g_dt); }
    static float lift; float up = W.s.flags & RF_LEVIT ? .24f + .03f * sinf(g_time * 1.3f) : 0; lift += (up - lift) * fminf(1, 3 * g_dt);
    if (!std) eye.pitch = 0;
    float bob = world_moving() && std ? fabsf(sinf(g_time * 11)) * .018f : 0, b = W.bump > 0 ? sinf(W.bump * PI) * .10f : 0;
    eye.pos = (Vector3){ W.hx + W.bumpdx * b, .60f + bob + lift, W.hy + W.bumpdy * b };
    float sy = eye.yaw, sp = eye.pitch;
    if (W.s.flags & RF_CONFUSED) { eye.yaw += .10f * sinf(g_time * 1.9f) + .04f * sinf(g_time * 4.3f); eye.pitch += .06f * sinf(g_time * 1.4f); }
    if (W.hurt > 0) eye.pitch += .03f * W.hurt * sinf(g_time * 60);
    eye.fov = cfg.fov + (W.s.flags & RF_HASTE ? 6 : 0);
    int o = W.have && s->type == RF_WAIT ? step_dir(sy) : 0, tx = s->hero_x + DX[o], ty = s->hero_y + DY[o];
    if (W.have) render_scene(g_time, std && !world_moving() && s->wait == RF_W_COMMAND && !(s->flags & RF_BLIND) && can_enter(ty, tx), ty, tx); else ClearBackground(BLACK);
    eye.yaw = sy; eye.pitch = sp;
    if (!W.have) return;

    if (std) hud_standard(g_time); else hud_hardcore(g_time);
    char top[RF_COLS + 1]; row0_text(top);
    if (std && s->type == RF_WAIT && s->wait == RF_W_COMMAND && s->under == '%' && !world_moving() && !S.automap && S.dying <= 0) {
        float u = ui(); const char *t = s->amulet ? "Enter: climb the stairs    >: go down" : "Enter: take the stairs down";
        text(f_modern, t, (GetScreenWidth() - textw(f_modern, t, 32 * u)) / 2, GetScreenHeight() * .62f, 32 * u, (Color){ 160, 214, 240, 255 });
    }
    if (S.automap) hud_automap(S.mode, g_time);
    if (std && S.waiting && s->wait == RF_W_PROMPT && !strstr(top, "irection") && !s->overlay && !S.npend) hud_prompt(top);
    if (s->overlay || (s->wait == RF_W_SCREEN && s->type == RF_WAIT)) {
        int hov = S.nverb ? S.verb_row : hud_text_row_at(mpos(), S.mode);
        bool items = islower(s->scr[0][0]) && s->scr[0][1] == ')';
        hud_text_screen(S.mode, items ? hov : -1, S.pick ? "Click a line or press its letter. Space: never mind." : hud_options_row() >= 0 ? hud_options_foot() : items ? "Click a line, or press its letter, to use it. Space: close." : "Space: close.");
        if (S.nverb) {
            float u = ui(); Vector2 m = mpos();
            for (int i = 0; i < S.nverb; i++) {
                Rectangle r = { S.verb_at.x, S.verb_at.y + i * 38 * u, 240 * u, 38 * u }; bool ov = CheckCollisionPointRec(m, r); char t[48]; snprintf(t, sizeof t, "%d  %s", i + 1, S.verb[i].t);
                DrawRectangleRec(r, ov ? (Color){ 84, 104, 70, 255 } : (Color){ 24, 34, 28, 255 }); DrawRectangleLinesEx(r, 1, (Color){ 92, 120, 100, 255 }); text(f_modern, t, r.x + 12 * u, r.y + 5 * u, 27 * u, INK);
            }
        }
    }
    if (S.keymap && S.dying <= 0) hud_keymap();
    if (S.paused && S.dying <= 0) scr_pause();
}

static void scr_end(void)       /* the tombstone, exactly as the terminal showed it */
{
    hud_text_screen(MODE_HARDCORE, -1, "");
    if (anykey() || kp(KEY_ENTER)) { link_stop(); S.on = false; st = ST_SCORES; st_back = ST_AFTER; sel = 0; }
}

static void scr_after(void)
{
    float u = ui(); render_title(g_time); backdrop(190); heading(S.fin.how == RF_END_WON ? "You made it out" : "The end");
    SaveInfo l[24]; int n = saves_list(l, 24), k = -1;
    if (S.mode == MODE_STANDARD) for (int i = 0; i < n && k < 0; i++) if (!strncmp(l[i].id, S.id, strlen(S.id))) k = i;
    static char r[120]; const char *I[3]; int c = 0, a[3];
    if (k >= 0) { snprintf(r, sizeof r, "Go back to the last save (depth %d, %d gold)", l[k].level, l[k].gold); I[c] = r; a[c++] = 0; }
    I[c] = "New game"; a[c++] = 1; I[c] = "Title"; a[c++] = 2;
    int g = menu(I, c, 120 * u, 200 * u, 44, NULL);
    if (k >= 0) text(f_modern, "The next score from that game gets a *.", 90 * u, 400 * u, 27 * u, DIMC);
    if (g < 0) { if (kp(KEY_ESCAPE) || kp(KEY_SPACE)) { st = ST_TITLE; sel = 0; } return; }
    if (a[g] == 0) { l[k].clean = 0; load_game(&l[k], MODE_STANDARD); } else st = a[g] == 1 ? ST_MODE : ST_TITLE;
}

/* ------------------------------------------------------------------ the bestiary */
static struct { int i; float yaw, vel, attack; } gal;
static void scr_gallery(void)
{
    static const char *NAME[] = { "aquator", "bat", "centaur", "dragon", "emu", "venus flytrap", "griffin", "hobgoblin", "ice monster", "jabberwock", "kestrel", "leprechaun", "medusa",
        "nymph", "orc", "phantom", "quagga", "rattlesnake", "snake", "troll", "black unicorn", "vampire", "wraith", "xeroc", "yeti", "zombie",
        "gold", "potion", "scroll", "food", "weapon", "armor", "ring", "wand or staff", "the Amulet of Yendor", "trap", "staircase", "magic item (seen by detection)" };
    static const char SYM[] = "*!?:)]=/,^%$";
    int n = 26 + NITEMS, c; float u = ui();
    cursor(true);
    if (kp(KEY_ESCAPE)) { st = ST_TITLE; return; }
    if (kp(KEY_RIGHT) || kp(KEY_DOWN)) { gal.i = (gal.i + 1) % n; gal.yaw = 0; }
    if (kp(KEY_LEFT) || kp(KEY_UP)) { gal.i = (gal.i + n - 1) % n; gal.yaw = 0; }
    if (kp(KEY_SPACE) || kp(KEY_ENTER)) { gal.attack = 1; if (gal.i < 26) { sound_enabled = true; sound_voice((char)('A' + gal.i), .9f, 0); } }
    while ((c = nextch())) if (isalpha(c)) { gal.i = toupper(c) - 'A'; gal.yaw = 0; }
    if (!sc.on) { if (IsMouseButtonDown(0)) gal.vel = GetMouseDelta().x * .9f; else if (fabsf(gal.vel) < .35f) gal.vel = .35f; else gal.vel *= .94f; gal.yaw += gal.vel * g_dt; }
    gal.attack = fmaxf(0, gal.attack - g_dt * 2.2f);
    render_gallery(gal.i, gal.yaw, gal.attack, g_time);
    char b[8] = { gal.i < 26 ? (char)('A' + gal.i) : SYM[gal.i - 26], 0 };
    text(f_tty, b, 60 * u, 40 * u, 150 * u, (Color){ 240, 186, 92, 255 }); text(f_modern, NAME[gal.i], 60 * u, 190 * u, 46 * u, (Color){ 230, 224, 210, 255 });
    text(f_modern, "Type a letter or use the arrows. Drag to turn. Space to see and hear it attack. Esc to go back.", 60 * u, (float)GetScreenHeight() - 60 * u, 26 * u, (Color){ 170, 164, 150, 255 });
}

/* ------------------------------------------------------------------ scripts, for tests and pictures */
static int keycode(const char *n)
{
    static const struct { const char *n; int k; } K[] = { { "ENTER", KEY_ENTER }, { "ESC", KEY_ESCAPE }, { "TAB", KEY_TAB }, { "UP", KEY_UP }, { "DOWN", KEY_DOWN }, { "LEFT", KEY_LEFT }, { "RIGHT", KEY_RIGHT }, { "F1", KEY_F1 }, { "F5", KEY_F5 }, { "SPACE", KEY_SPACE }, { "SHIFT", KEY_LEFT_SHIFT }, { "BACKSPACE", KEY_BACKSPACE } };
    for (size_t i = 0; i < sizeof K / sizeof *K; i++) if (!strcmp(K[i].n, n)) return K[i].k;
    return isalpha((unsigned char)n[0]) ? toupper((unsigned char)n[0]) : n[0];
}
static bool settled(void) { return st != ST_PLAY || (S.waiting && !world_moving() && !S.npend && !(S.mode == MODE_STANDARD && S.last.wait == RF_W_MORE)); }

static bool script_step(void)       /* false when the script is over */
{
    char line[256], a[128], b[128]; static char typing[256]; static int ti; static int frames;
    if (frames > 0) { frames--; return true; }
    static uint8_t *raw; static int nraw, iraw;
    if (raw && iraw < nraw) {       /* a recorded run of keystrokes, played as fast as it goes */
        world_finish_motion(); while (iraw < nraw && S.waiting && lk.running) { S.npend = 0; send(raw[iraw++]); pump(); world_finish_motion(); }
        return true;
    }
    if (typing[ti]) { if (settled()) { sc.ch[sc.nc++] = typing[ti++]; } return true; }
    if (sc.auto_on) {               /* a player who mashes plausible keys */
        if (!settled()) return true;
        if (sc.auto_n-- <= 0 || st != ST_PLAY) { sc.auto_on = false; memset(sc.down, 0, sizeof sc.down); return true; }
        sc.rng = sc.rng * 1664525u + 1013904223u; uint32_t r = sc.rng >> 8; memset(sc.down, 0, sizeof sc.down);
        bool std = S.mode == MODE_STANDARD;
        if (S.last.overlay || S.last.wait != RF_W_COMMAND) {
            if (S.nverb) { sc.press[sc.np++] = KEY_ONE; return true; }
            const char *p = std ? "aabbccddeefgh" : "a b c d efgh \033nj"; int k = p[r % strlen(p)];
            if (r % 11 == 0) sc.press[sc.np++] = KEY_ESCAPE; else if (k == ' ') { sc.press[sc.np++] = KEY_SPACE; sc.ch[sc.nc++] = ' '; } else if (k != 27) sc.ch[sc.nc++] = (char)k; else sc.press[sc.np++] = KEY_ESCAPE;
            return true;
        }
        if (std) {
            sc.look.x = (float)((int)(r % 900) - 450);
            const char *p = "WWWWWWWWWWAADSqrewtzix  >Ph"; int k = p[(r >> 5) % strlen(p)];
            if (strchr("WADS", k)) { sc.press[sc.np++] = k; sc.down[k] = true; if (r % 5 == 0) sc.down[KEY_LEFT_SHIFT] = true; } else sc.ch[sc.nc++] = (char)k;
        } else { const char *p = "hjklyubnhjklHJKLsssqrewtziTWPRf>>,.aD"; sc.ch[sc.nc++] = p[(r >> 5) % strlen(p)]; }
        return true;
    }
    if (!sc.f || !fgets(line, sizeof line, sc.f)) return false;
    line[strcspn(line, "\n")] = 0; a[0] = b[0] = 0;
    if (sscanf(line, "%127s %127[^\n]", a, b) < 1 || a[0] == '#') return true;
    if (!strcmp(a, "new")) { unsigned sd = 1; char m[32] = "standard"; sscanf(b, "%31s %u", m, &sd); new_game(!strcmp(m, "hardcore"), sd); frames = 4; }
    else if (!strcmp(a, "keys")) { snprintf(typing, sizeof typing, "%s", b); ti = 0; }
    else if (!strcmp(a, "rawfile")) { raw = LoadFileData(b, &nraw); iraw = 0; }
    else if (!strcmp(a, "mode")) { S.mode = !strcmp(b, "hardcore"); S.save_level = S.last.level; }
    else if (!strcmp(a, "press")) { sc.press[sc.np++] = keycode(b); }
    else if (!strcmp(a, "space")) { sc.press[sc.np++] = KEY_SPACE; sc.ch[sc.nc++] = ' '; }
    else if (!strcmp(a, "step")) { int k = keycode(b); sc.press[sc.np++] = k; sc.down[k] = true; frames = 8; }
    else if (!strcmp(a, "up")) memset(sc.down, 0, sizeof sc.down);
    else if (!strcmp(a, "hold")) sc.down[keycode(b)] = true;
    else if (!strcmp(a, "look")) { float y = 0, p = 0; sscanf(b, "%f %f", &y, &p); eye.yaw = S.yaw_to = y * DEG2RAD; eye.pitch = p * DEG2RAD; S.yaw_auto = false; }
    else if (!strcmp(a, "dress")) { for (int i = 0; i < MAXMOB; i++) W.mob[i].ch = b[0]; }         /* pictures only: show another letter in the same place */
    else if (!strcmp(a, "attack")) { for (int i = 0; i < MAXMOB; i++) W.mob[i].attack = (float)atof(b); }
    else if (!strcmp(a, "facemob")) { float bd = 1e9f; for (int i = 0; i < MAXMOB; i++) { const Mob *m = &W.mob[i]; float d = hypotf(m->x - W.hx, m->y - W.hy); if (m->alive && !m->spectral && d < bd) { bd = d; eye.yaw = S.yaw_to = atan2f(m->x - W.hx, -(m->y - W.hy)); S.yaw_auto = false; printf("%c at %.1f\n", m->ch, d); } } }
    else if (!strcmp(a, "mouse")) { sscanf(b, "%f %f", &sc.mouse.x, &sc.mouse.y); }
    else if (!strcmp(a, "click")) { sc.mb = 1; }
    else if (!strcmp(a, "frames")) frames = atoi(b);
    else if (!strcmp(a, "settle")) frames = settled() ? 0 : 1;
    else if (!strcmp(a, "auto")) { unsigned sd = 1; int n = 100; sscanf(b, "%d %u", &n, &sd); sc.auto_on = true; sc.auto_n = n; sc.rng = sd * 2654435761u + 12345; }
    else if (!strcmp(a, "state")) st = (State)atoi(b);
    else if (!strcmp(a, "gallery")) { st = ST_GALLERY; gal.attack = 0; sscanf(b, "%d %f %f", &gal.i, &gal.yaw, &gal.attack); }
    else if (!strcmp(a, "blocks")) models_blocks = atoi(b) != 0;
    else if (!strcmp(a, "set")) { char k[32]; float v; if (sscanf(b, "%31s %f", k, &v) == 2) { if (!strcmp(k, "minimap")) cfg.minimap = (int)v; if (!strcmp(k, "crisp")) cfg.crisp = (int)v; if (!strcmp(k, "first_launch")) cfg.first_launch = (int)v; if (!strcmp(k, "fov")) cfg.fov = v; } }
    else if (!strcmp(a, "shot")) { snprintf(sc.ch + 32, 32, "%s", ""); extern char shot_path[]; snprintf(shot_path, 200, "%s", b); }
    else if (!strcmp(a, "dump")) { FILE *f = fopen(b, "wb"); if (f) { for (int y = 0; y < 24; y++) { for (int x = 0; x < 80; x++) fputc(S.last.scr[y][x], f); for (int x = 0; x < 80; x++) fputc('0' + S.last.scr_hi[y][x], f); } fprintf(f, "%02d%02d", S.last.cur_y, S.last.cur_x); fclose(f); } }
    else if (!strcmp(a, "print")) printf("%s: state %d turn %d level %d hp %d wait %d mode %d star %d map %.0f,%.0f yaw %.2f\n", b, st, W.turn, S.last.level, S.last.hp, S.last.wait, S.mode, S.reloaded, W.hx, W.hy, eye.yaw);
    else if (!strcmp(a, "where")) {     /* which screen is up: tests/screens.py */
        char t[RF_COLS + 1]; row0_text(t);
        printf("@%s|%d|%s|%s\n", b, st, st != ST_PLAY ? S.keymap ? "keymap" : "menu" : S.keymap ? "keymap" : S.paused ? "paused" : S.automap ? "automap" : S.nverb ? "verbs" :
               S.last.type != RF_WAIT ? "final" : S.last.overlay || S.last.wait == RF_W_SCREEN ? "page" : S.last.wait == RF_W_MORE ? "more" : S.last.wait == RF_W_PROMPT ? "prompt" : "command", t); fflush(stdout);
    }
    else if (!strcmp(a, "quit")) return false;
    return true;
}
char shot_path[200];

int main(int argc, char **argv)
{
    int w = 1280, h = 800; const char *dir = NULL, *script = NULL; bool audio = false;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--script") && i + 1 < argc) script = argv[++i];
        else if (!strcmp(argv[i], "--data") && i + 1 < argc) dir = argv[++i];
        else if (!strcmp(argv[i], "--size") && i + 1 < argc) sscanf(argv[++i], "%dx%d", &w, &h);
        else if (!strcmp(argv[i], "--sound")) audio = true;        /* with a script: sound too */
        else if (!strcmp(argv[i], "--dump-sounds") && i + 1 < argc) { sound_dump(argv[i + 1]); return 0; }
        else if (!strcmp(argv[i], "--version")) { puts(GAME_NAME " " GAME_VERSION); return 0; }
    }
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | (script ? 0 : FLAG_VSYNC_HINT));
    InitWindow(w, h, GAME_NAME); SetWindowMinSize(800, 500); SetExitKey(0);
    if (!script) SetTargetFPS(120);
    saves_init(dir); config_load();
    if (script) { sc.on = true; sc.f = fopen(script, "r"); sc.mouse = (Vector2){ -1, -1 }; cfg.first_launch = 0; } if (!script || audio) { sound_init(); SetMasterVolume(cfg.volume); }
    render_init(); hud_init();
    if (cfg.fullscreen && !script) ToggleBorderlessWindowed();
    S.rank = -1;
    while (!quit_app) {
        if (!script && WindowShouldClose()) break;
        if (script) { char *p = shot_path; p[0] = 0; if (!script_step()) break; }
        g_dt = script ? 1 / 30.f : Clamp(GetFrameTime(), .0001f, .1f); g_time += g_dt;
        in_begin();
        BeginDrawing(); ClearBackground(BLACK);
        if (S.keymap && st == ST_TITLE) { render_title(g_time); hud_keymap(); if (anykey()) { S.keymap = false; while (nextch()) ; } }
        else switch (st) {
            case ST_TITLE: cursor(true); scr_title(); break; case ST_MODE: scr_mode(); break; case ST_LOAD: scr_load(); break; case ST_LOADMODE: scr_loadmode(); break;
            case ST_SCORES: scr_scores(); break; case ST_SETTINGS: scr_settings(); break; case ST_CREDITS: scr_credits(); break;
            case ST_GALLERY: scr_gallery(); break;
            case ST_PLAY: scr_play(); break; case ST_END: scr_end(); break; case ST_AFTER: scr_after(); break;
        }
        if (S.note[0] && GetTime() - S.note_at < 3) { float u = ui(); text(f_modern, S.note, (GetScreenWidth() - textw(f_modern, S.note, 32 * u)) / 2, 70 * u, 32 * u, (Color){ 240, 186, 92, 255 }); }
        EndDrawing();
        sound_update();
        in_end();
        if (script && shot_path[0]) { Image im = LoadImageFromScreen(); ExportImage(im, shot_path); UnloadImage(im); }
    }
    /* Closing the window hangs up the phone line: keep the game, as Rogue did. */
    if (st == ST_PLAY && S.waiting && S.last.type == RF_WAIT && !script) save_now(1, 0);
    link_stop(); config_save(); CloseWindow();
    return 0;
}
