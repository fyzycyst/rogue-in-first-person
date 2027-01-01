/*
 * world.c - turns snapshots into a place the renderer can draw.
 *
 * Everything here comes from the virtual screen and the message line. Where the
 * screen shows nothing, this knows nothing.
 */
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"

World W;

static const char *MONSTER[26] = { "aquator", "bat", "centaur", "dragon", "emu", "venus flytrap", "griffin", "hobgoblin",
    "ice monster", "jabberwock", "kestrel", "leprechaun", "medusa", "nymph", "orc", "phantom", "quagga", "rattlesnake",
    "snake", "troll", "black unicorn", "vampire", "wraith", "xeroc", "yeti", "zombie" };

static bool is_item(char c) { return c && strchr("*!?:)]=/,$", c); }
static bool is_ground(char c) { return c && strchr(".#+%^", c); }
static bool is_wall(char c) { return c == '|' || c == '-'; }

void world_reset(void)
{
    LogLine keep[MAXLOG]; int n = W.nlog;
    memcpy(keep, W.log, sizeof keep);
    memset(&W, 0, sizeof W);
    memcpy(W.log, keep, sizeof keep); W.nlog = n;
    memset(W.terr, ' ', sizeof W.terr); memset(W.item, ' ', sizeof W.item);
    W.dirty = 1;
}

void log_add(const char *t)
{
    if (W.nlog == MAXLOG) { memmove(W.log, W.log + 1, sizeof W.log[0] * (MAXLOG - 1)); W.nlog--; }
    LogLine *l = &W.log[W.nlog++];
    snprintf(l->text, sizeof l->text, "%s", t);
    l->at = GetTime(); l->turn = W.turn;
}

bool open_at(int y, int x)
{
    if (y < 1 || y >= RF_ROWS - 1 || x < 0 || x >= RF_COLS) return false;
    return is_ground(W.terr[y][x]);
}

int kind_at(int y, int x)
{
    if (y < 1 || y >= RF_ROWS - 1 || x < 0 || x >= RF_COLS) return K_SOLID;
    if (is_ground(W.terr[y][x])) return K_OPEN;
    if (is_wall(W.terr[y][x])) return K_SOLID;
    return W.exam[y][x] ? K_SOLID : K_UNKNOWN;
}

int item_index(char c)
{
    switch (c) {
    case '*': return ITEM_GOLD;   case '!': return ITEM_POTION; case '?': return ITEM_SCROLL; case ':': return ITEM_FOOD;
    case ')': return ITEM_WEAPON; case ']': return ITEM_ARMOR;  case '=': return ITEM_RING;   case '/': return ITEM_STICK;
    case ',': return ITEM_AMULET; case '^': return ITEM_TRAP;   case '%': return ITEM_STAIRS; case '$': return ITEM_MAGIC;
    }
    return -1;
}

/* Ground hidden under a letter or an item is whatever surrounds it. */
static char guess_ground(int y, int x)
{
    int dots = 0, hash = 0;
    if (W.s.lit && y >= W.s.room_y && y < W.s.room_y + W.s.room_h && x >= W.s.room_x && x < W.s.room_x + W.s.room_w) return '.';
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
        int a = y + dy, b = x + dx;
        if (a < 1 || a >= RF_ROWS - 1 || b < 0 || b >= RF_COLS) continue;
        if (W.terr[a][b] == '.' || is_wall(W.terr[a][b])) dots++;
        if (W.terr[a][b] == '#') hash += 2;
    }
    return hash > dots ? '#' : '.';
}

static char row0[RF_COLS + 1];
static const char *top_line(const rf_snap *s)
{
    int n = RF_COLS;
    memcpy(row0, s->scr[0], RF_COLS);
    while (n > 0 && row0[n - 1] == ' ') n--;
    row0[n] = 0;
    char *m = strstr(row0, "--More--");
    if (m) *m = 0;
    n = (int)strlen(row0);
    while (n > 0 && row0[n - 1] == ' ') row0[--n] = 0;
    return row0;
}

static Mob *nearest_mob(int letter, bool adjacent)
{
    Mob *best = NULL; float bd = 1e9f;
    for (int i = 0; i < MAXMOB; i++) {
        Mob *m = &W.mob[i];
        if (!m->alive && m->dying <= 0) continue;
        float d = fmaxf(fabsf(m->x - (float)W.s.hero_x), fabsf(m->y - (float)W.s.hero_y));
        if (adjacent && d > 1.5f) continue;
        if (letter && m->ch != letter) d += 50;
        if (d < bd) { bd = d; best = m; }
    }
    return best;
}

/* What the message line says happened decides what gets animated. */
static void act_out(const char *line)
{
    char low[160]; int n = 0;
    for (; line[n] && n < 159; n++) low[n] = (char)tolower((unsigned char)line[n]);
    low[n] = 0;
    char *p = low;
    while (p && *p) {
        char *q = strstr(p, ".  "); if (q) *q = 0;
        while (*p == ' ') p++;
        int who = 0; const char *t = strstr(p, "the ");
        for (int i = 0; t && i < 26; i++) if (strstr(t, MONSTER[i])) who = 'A' + i;
        bool missed = strstr(p, "miss") || strstr(p, "n't hit") || strstr(p, "whizzes");
        if (strstr(p, "defeated")) {
            sound_play(SND_KILL, 1, 0);
        } else if (!strncmp(p, "you ", 4) && (strstr(p, " hit") || strstr(p, "miss") || strstr(p, "injured") || strstr(p, "n't hit")) && t) {
            W.swing = 1; W.swinghit = missed ? 0 : 1;
            Mob *m = nearest_mob(who, true);
            if (m && !missed) m->hurt = 1;
            sound_play(missed ? SND_MISS : SND_HIT, 1, 0);
        } else if (strstr(p, " you") && t && (missed || strstr(p, " hit") || strstr(p, "injured"))) {
            Mob *m = nearest_mob(who, true);
            if (m) { m->attack = 1; sound_voice(m->ch, .8f, sound_pan(m->x, m->y)); }
        } else if (strstr(p, "hits the ") || strstr(p, "hits ")) {
            Mob *m = nearest_mob(who, false); if (m && who) m->hurt = 1;
            sound_play(SND_HIT, .7f, 0);
        } else if (strstr(p, "gold pieces")) sound_play(SND_GOLD, 1, 0);
        else if (strstr(p, "you now have")) sound_play(SND_PICK, 1, 0);
        else if (strstr(p, "welcome to level")) sound_play(SND_LEVEL, 1, 0);
        if (strstr(p, "flame")) snprintf(W.bolt, sizeof W.bolt, "flame");
        else if (strstr(p, "ice")) snprintf(W.bolt, sizeof W.bolt, "ice");
        else if (strstr(p, "bolt") || strstr(p, "lightning")) snprintf(W.bolt, sizeof W.bolt, "bolt");
        p = q ? q + 3 : NULL;
    }
}

void world_note_key(int key, int wait)
{
    /* Rogue wipes the message line when a new command starts, except for these two. */
    if (wait != RF_W_COMMAND || (key != '.' && key != 's')) W.prev0[0] = 0;
}

static void read_message(const rf_snap *s)
{
    if (s->overlay) return;
    const char *t = top_line(s);
    if (!*t) { W.prev0[0] = 0; return; }
    if (!strcmp(t, W.prev0)) return;
    snprintf(W.prev0, sizeof W.prev0, "%s", t);
    if (s->type == RF_WAIT && s->wait == RF_W_PROMPT) return;       /* a question, shown as one */
    size_t n = strlen(t);
    if (n > 1 && (t[n - 1] == '?' || t[n - 1] == ':' || strstr(t, "(* for"))) return;
    if (!strncmp(t, "File name:", 10) || strstr(t, "to call it?")) return;
    log_add(t); act_out(t);
}

/* Fold one screen into what is remembered. airborne[] marks cells holding something in flight. */
static void absorb(const rf_snap *s, const uint8_t air[RF_ROWS][RF_COLS])
{
    for (int y = 1; y < RF_ROWS - 1; y++) for (int x = 0; x < RF_COLS; x++) {
        char c = (char)s->map[y][x], *t = &W.terr[y][x], *it = &W.item[y][x], was = *t, had = *it;
        if (air && air[y][x]) continue;
        if (c == ' ') {
            /* Dark floor behind the hero: Rogue wipes it from the screen, so it goes. */
            if (*t == '.') { *t = ' '; W.exam[y][x] = 0; }     /* and it is not rock */
            *it = ' ';
        } else if (is_ground(c) || is_wall(c)) { *t = c; *it = ' '; }
        else if (is_item(c)) { *it = c; if (!is_ground(*t)) *t = guess_ground(y, x); }
        else if (c == '@') {
            *it = ' ';
            if (is_ground((char)s->under)) *t = (char)s->under;
            else if (is_item((char)s->under)) { *it = (char)s->under; if (!is_ground(*t)) *t = guess_ground(y, x); }
            else if (!is_ground(*t)) *t = guess_ground(y, x);
        } else if (isupper((unsigned char)c)) {
            *it = ' ';
            if (!is_ground(*t) && !s->map_hi[y][x]) *t = guess_ground(y, x);
        }
        if (*t != was || *it != had) W.dirty = 1;
    }
    if (!(s->flags & RF_BLIND))
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
            int y = s->hero_y + dy, x = s->hero_x + dx;
            if (y < 1 || y >= RF_ROWS - 1 || x < 0 || x >= RF_COLS || W.exam[y][x]) continue;
            char at = W.terr[s->hero_y][s->hero_x];
            /* In a doorway Rogue shows no floor cornerwise, so a blank corner is rock only on the corridor side. */
            bool corner = at == '+' && dy && dx && W.terr[s->hero_y + dy][s->hero_x] != '#' && W.terr[s->hero_y][s->hero_x + dx] != '#';
            if (!corner && !(at == '.' && !s->lit && !is_wall(W.terr[y][x]))) {
                W.exam[y][x] = 1; W.dirty = 1;
            }
        }
}

/* On a new level or after a restore there is no record of where he walked. A
 * corridor square with ways on that do not touch each other has been walked, so
 * its blank sides are rock. A door says nothing by itself: it shows from inside a
 * lit room before anyone has gone through, and what lies beyond is not known. */
static void guess_examined(void)
{
    for (int y = 1; y < RF_ROWS - 1; y++) for (int x = 0; x < RF_COLS; x++) {
        if (W.terr[y][x] != '#') continue;
        int oy[8], ox[8], n = 0; bool walked = false;
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) if ((dy || dx) && open_at(y + dy, x + dx)) {
            for (int i = 0; i < n; i++) if (abs(oy[i] - dy) > 1 || abs(ox[i] - dx) > 1) walked = true;
            oy[n] = dy; ox[n++] = dx;
        }
        if (walked) for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++)
            if (y + dy >= 1 && y + dy < RF_ROWS - 1 && x + dx >= 0 && x + dx < RF_COLS) W.exam[y + dy][x + dx] = 1;
    }
}

static void place_mobs(const rf_snap *s, float dur)
{
    for (int i = 0; i < MAXMOB; i++) W.mob[i].seen = false;
    for (int y = 1; y < RF_ROWS - 1; y++) for (int x = 0; x < RF_COLS; x++) {
        char c = (char)s->map[y][x];
        if (!isupper((unsigned char)c)) continue;
        uint32_t id = 0x80000000u | (uint32_t)(y * 100 + x);
        for (int k = 0; k < s->nmon; k++) if (s->mon[k].y == y && s->mon[k].x == x) id = s->mon[k].id;
        Mob *m = NULL, *spare = NULL;
        for (int i = 0; i < MAXMOB; i++) {
            if (W.mob[i].alive && W.mob[i].id == id) m = &W.mob[i];
            else if (!W.mob[i].alive && W.mob[i].dying <= 0) spare = &W.mob[i];
        }
        if (!m) {
            if (!(m = spare)) continue;
            memset(m, 0, sizeof *m);
            m->id = id; m->px = m->x = (float)x; m->py = m->y = (float)y; m->appear = 1; m->alive = true;
            m->phase = (float)((id * 7919u) % 628) / 100.f;
            m->yaw = atan2f((float)(s->hero_x - x), (float)(s->hero_y - y));
            float d = hypotf((float)(x - s->hero_x), (float)(y - s->hero_y));
            if (!s->map_hi[y][x] && W.turn > 0) sound_voice(c, 1.f / (1 + d * .15f), sound_pan((float)x, (float)y));
        }
        m->ch = c; m->spectral = s->map_hi[y][x]; m->seen = true; m->last_turn = W.turn;
        if ((int)m->x != x || (int)m->y != y) {
            float k = m->dur > 0 ? Clamp(m->t / m->dur, 0, 1) : 1;
            m->px = Lerp(m->px, m->x, k); m->py = Lerp(m->py, m->y, k);
            m->x = (float)x; m->y = (float)y; m->t = 0; m->dur = dur;
            if (hypotf(m->x - m->px, m->y - m->py) > 4.5f) { m->px = m->x; m->py = m->y; m->appear = 1; }
        }
    }
    for (int i = 0; i < MAXMOB; i++) {
        Mob *m = &W.mob[i];
        if (m->alive && !m->seen) {
            m->alive = false;
            /* If the message line says he was beaten, let him fall where he stood. */
            float d = fmaxf(fabsf(m->x - (float)s->hero_x), fabsf(m->y - (float)s->hero_y));
            bool said = false;
            for (int k = W.nlog - 1; k >= 0 && k >= W.nlog - 4; k--)
                if (W.log[k].turn == W.turn && (strstr(W.log[k].text, "efeated"))) said = true;
            m->dying = said && d < 9 ? 1 : 0;
        }
    }
}

void world_turn(const rf_snap *fr, int n, const rf_snap *fin, float step)
{
    const rf_snap old = W.s; bool first = !W.have;
    if (fin->type == RF_FINAL) {        /* play out the blow that ended it, from the last screen that still showed the dungeon */
        int k = n - 1; while (k >= 0 && (fr[k].overlay || memcmp(fr[k].scr[RF_ROWS - 1], "Level:", 6))) k--;
        if (k >= 0 && W.have && fr[k].level == W.level) { rf_snap last = fr[k]; last.type = RF_WAIT; last.wait = RF_W_COMMAND; world_turn(fr, k, &last, step); }
        W.s.hp = fin->hp < 0 ? 0 : fin->hp; W.s.overlay = 0; W.s.wait = RF_W_COMMAND; W.s.type = RF_WAIT; W.have = true;
        return;
    }
    if (fin->overlay) {     /* a list is up: the dungeon has not moved */
        for (int i = 0; i < n; i++) read_message(&fr[i]);
        W.s = *fin;
        return;
    }
    W.turn++; W.bolt[0] = 0;
    if (first || fin->level != W.level) {
        int t = W.turn; float h = W.hurt;
        world_reset(); W.turn = t; W.hurt = h; W.levelfade = 1;
        if (!first) sound_play(SND_STAIRS, 1, 0);
    }
    bool newlevel = W.level != fin->level;
    W.level = fin->level; W.have = true; W.s = *fin;

    /* messages in order */
    for (int i = 0; i < n; i++) read_message(&fr[i]);
    read_message(fin);

    /* things in flight: on screen in a frame, but neither before nor after */
    static uint8_t air[RF_ROWS][RF_COLS];
    W.nfly = 0; W.flyt = 0;
    int start = 0;
    for (int i = 0; i < n; i++) if (fr[i].level != fin->level || fr[i].overlay) start = i + 1;
    for (int i = start; i < n && !newlevel; i++) {
        int k = 0;
        memset(air, 0, sizeof air);
        if (W.nfly < 96) for (int j = 0; j < 8; j++) W.fly[W.nfly][j].on = false;
        for (int y = 1; y < RF_ROWS - 1; y++) for (int x = 0; x < RF_COLS; x++) {
            char c = (char)fr[i].map[y][x];
            if (c == (char)old.map[y][x] || c == (char)fin->map[y][x] || c == '@' || c == ' ' || isupper((unsigned char)c)) continue;
            if (!is_item(c) && !strchr("|-\\/", c)) continue;
            air[y][x] = 1;
            if (W.nfly < 96 && k < 8) W.fly[W.nfly][k++] = (Fly){ c, (float)x, (float)y, true, c == '|' || c == '-' || c == '\\' || (c == '/' && W.bolt[0]) };
        }
        if (k) { W.nfly++; if (W.nfly == 1) sound_play(SND_ZAP, .7f, 0); }
        absorb(&fr[i], air);
    }
    absorb(fin, NULL);
    if (first || newlevel) if (fin->type == RF_WAIT) guess_examined();

    /* the hero's path */
    float fx = W.hx, fy = W.hy;
    W.npath = 0; W.ppos = 0;
    int lx = first || newlevel ? fin->hero_x : old.hero_x, ly = first || newlevel ? fin->hero_y : old.hero_y;
    bool jumped = first || newlevel;
    for (int i = start; i <= n; i++) {
        const rf_snap *s = i < n ? &fr[i] : fin;
        if (s->hero_x == lx && s->hero_y == ly) continue;
        if (abs(s->hero_x - lx) > 1 || abs(s->hero_y - ly) > 1) { jumped = true; W.npath = 0; }
        else if (W.npath < 256) { W.pathx[W.npath] = s->hero_x; W.pathy[W.npath++] = s->hero_y; }
        lx = s->hero_x; ly = s->hero_y;
    }
    if (jumped && !W.npath) { W.hx = (float)fin->hero_x; W.hy = (float)fin->hero_y; if (!first && !newlevel) W.levelfade = .7f; }
    else if (jumped) { W.hx = (float)fin->hero_x; W.hy = (float)fin->hero_y; W.npath = 0; W.levelfade = .7f; }
    else { W.hx = fx; W.hy = fy; }
    /* caught mid-stride by the next message: still finish the step */
    if (!jumped) {
        float ex = W.npath ? (float)W.pathx[W.npath - 1] : W.hx, ey = W.npath ? (float)W.pathy[W.npath - 1] : W.hy;
        if ((ex != (float)fin->hero_x || ey != (float)fin->hero_y) && W.npath < 256) { W.pathx[W.npath] = fin->hero_x; W.pathy[W.npath++] = fin->hero_y; }
    }
    W.pspeed = step > 0 ? 1 / step : 1e6f;
    if (W.npath > 2) W.pspeed *= 2.2f;
    if (W.npath) sound_play(SND_STEP, .5f, 0);

    place_mobs(fin, step > 0 ? step * 1.15f : 0);
    if (!first && !newlevel) {
        if (fin->hp < old.hp) { W.hurt = fmaxf(W.hurt, .35f + .65f * fminf(1, (float)(old.hp - fin->hp) * 3 / (float)(fin->maxhp + 1))); sound_play(SND_HURT, .8f, 0); }
        if (fin->xl < old.xl) W.drain = 1;
    }
}

bool world_moving(void) { return W.ppos < (float)W.npath || W.flyt < (float)W.nfly; }

void world_finish_motion(void)
{
    if (W.npath) { W.hx = (float)W.pathx[W.npath - 1]; W.hy = (float)W.pathy[W.npath - 1]; }
    W.npath = 0; W.ppos = 0; W.nfly = 0; W.flyt = 0;
    for (int i = 0; i < MAXMOB; i++) { W.mob[i].t = W.mob[i].dur; }
}

static float ease_down(float v, float rate, float dt) { return v > 0 ? fmaxf(0, v - rate * dt) : 0; }

void world_update(float dt)
{
    if (W.npath) {
        float left = W.pspeed * dt;
        /* walk along the path at constant speed */
        while (left > 0 && W.ppos < (float)W.npath) {
            int i = (int)W.ppos; float tx = (float)W.pathx[i], ty = (float)W.pathy[i];
            float dx = tx - W.hx, dy = ty - W.hy, d = fmaxf(fabsf(dx), fabsf(dy));
            if (d <= left) { W.hx = tx; W.hy = ty; left -= d; W.ppos = (float)(i + 1); }
            else { W.hx += dx / d * left; W.hy += dy / d * left; left = 0; }
        }
        if (W.ppos >= (float)W.npath) { W.npath = 0; W.ppos = 0; }
    }
    if (W.nfly) { W.flyt += dt * 20; if (W.flyt >= (float)W.nfly) { W.nfly = 0; W.flyt = 0; } }
    for (int i = 0; i < MAXMOB; i++) {
        Mob *m = &W.mob[i];
        if (!m->alive && m->dying <= 0) continue;
        m->t += dt;
        m->attack = ease_down(m->attack, 3.2f, dt); m->hurt = ease_down(m->hurt, 4, dt);
        m->appear = ease_down(m->appear, 3, dt); m->dying = ease_down(m->dying, 1.6f, dt);
        float k = m->dur > 0 ? Clamp(m->t / m->dur, 0, 1) : 1;
        float want = atan2f(W.hx - Lerp(m->px, m->x, k), W.hy - Lerp(m->py, m->y, k)), d = want - m->yaw;
        while (d > PI) d -= 2 * PI;
        while (d < -PI) d += 2 * PI;
        m->yaw += d * fminf(1, dt * 7);
    }
    float tg = W.s.lit ? 1.f : 0.f;
    W.glow += (tg - W.glow) * fminf(1, dt * 6);
    W.swing = ease_down(W.swing, 3.6f, dt); W.hurt = ease_down(W.hurt, 1.8f, dt); W.drain = ease_down(W.drain, .4f, dt);
    W.bump = ease_down(W.bump, 6, dt); W.levelfade = ease_down(W.levelfade, 1.6f, dt); W.quake = ease_down(W.quake, 3, dt);
}
