/* hud.c - both head-up displays, the automap, lists, the prompt and the keymap. */
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "game.h"

Font f_modern, f_tty;
static const Color INK = { 214, 226, 208, 255 }, DIM = { 134, 150, 138, 255 }, AMBER = { 240, 186, 92, 255 }, PHOS = { 110, 255, 150, 255 },
                   PANEL = { 8, 12, 10, 205 }, EDGE = { 62, 84, 70, 255 };

float ui(void) { float a = GetScreenHeight() / 720.f, b = GetScreenWidth() / 1180.f; return fmaxf(.6f, fminf(a, b)); }

static Font load_font(const char *f)
{
    char p[1100];
    snprintf(p, sizeof p, "%sassets/fonts/%s", GetApplicationDirectory(), f);
    if (!FileExists(p)) snprintf(p, sizeof p, "%s../Resources/assets/fonts/%s", GetApplicationDirectory(), f);
    Font o = LoadFontEx(p, 64, NULL, 0);
    GenTextureMipmaps(&o.texture); SetTextureFilter(o.texture, TEXTURE_FILTER_TRILINEAR);
    return o;
}
void hud_init(void) { f_modern = load_font("VT323-Regular.ttf"); f_tty = load_font("Glass_TTY_VT220.ttf"); }

void text(Font f, const char *s, float x, float y, float size, Color c) { DrawTextEx(f, s, (Vector2){ roundf(x), roundf(y) }, size, 0, c); }
float textw(Font f, const char *s, float size) { return MeasureTextEx(f, s, size, 0).x; }
static void shadowed(const char *s, float x, float y, float size, Color c)
{ float d = fmaxf(1, size / 22); text(f_modern, s, x + d, y + d, size, (Color){ 0, 0, 0, (unsigned char)(c.a * .8f) }); text(f_modern, s, x, y, size, c); }
static void panel(float x, float y, float w, float h) { DrawRectangleRec((Rectangle){ x, y, w, h }, PANEL); DrawRectangleLinesEx((Rectangle){ x, y, w, h }, fmaxf(1, ui() * 1.5f), EDGE); }

/* ------------------------------------------------------------------ the terminal */
void tty_grid(int x, int y, int cw, int ch, const uint8_t c[RF_ROWS][RF_COLS], const uint8_t h[RF_ROWS][RF_COLS], int r0, int r1, Color col, bool cursor, float time)
{
    float sz = (float)ch;
    for (int r = r0; r <= r1; r++) for (int k = 0; k < RF_COLS; k++) {
        int px = x + k * cw, py = y + (r - r0) * ch;
        bool inv = h && h[r][k], cur = cursor && W.s.cur_y == r && W.s.cur_x == k && fmodf(time, 1) < .6f;
        if (c[r][k] == ' ' && !inv && !cur) continue;
        if (inv || cur) DrawRectangle(px, py, cw, ch, col);
        char s[2] = { (char)c[r][k], 0 };
        Vector2 m = MeasureTextEx(f_tty, "M", sz, 0);
        float sc = m.x > 0 ? fminf((float)cw / m.x, 1.25f) : 1;
        Color g = col; g.a = 60; Vector2 at = { (float)px, (float)py + (ch - m.y * sc) * .5f }; Color k1 = inv || cur ? BLACK : col;
        if (!(inv || cur)) { DrawTextPro(f_tty, s, (Vector2){ at.x - 1.5f, at.y }, (Vector2){ 0 }, 0, sz * sc, 0, g); DrawTextPro(f_tty, s, (Vector2){ at.x + 2.2f, at.y + 1 }, (Vector2){ 0 }, 0, sz * sc, 0, g); }
        DrawTextPro(f_tty, s, at, (Vector2){ 0 }, 0, sz * sc, 0, k1); DrawTextPro(f_tty, s, (Vector2){ at.x + fmaxf(.7f, cw * .06f), at.y }, (Vector2){ 0 }, 0, sz * sc, 0, k1);
    }
    for (int r = 0; r < (r1 - r0 + 1) * ch; r += 3) DrawRectangle(x, y + r, cw * RF_COLS, 1, (Color){ 0, 0, 0, 38 });
}

static void tty_metrics(int rows, int *cw, int *ch, int *x, int *y)
{
    int w = GetScreenWidth(), h = GetScreenHeight();
    *cw = w / 84; *ch = (int)(*cw * 1.9f);
    if (*ch * (rows + 1) > h) { *ch = h / (rows + 1); *cw = (int)(*ch / 1.9f); }
    *x = (w - *cw * RF_COLS) / 2; *y = (h - *ch * rows) / 2;
}

void hud_automap(Mode mode, float time)
{
    int cw, ch, x, y; tty_metrics(RF_ROWS, &cw, &ch, &x, &y);
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){ 2, 6, 4, mode == MODE_HARDCORE ? 255 : 238 });
    tty_grid(x, y, cw, ch, W.s.map, W.s.map_hi, 0, RF_ROWS - 1, PHOS, false, time);
    if (fmodf(time, .9f) < .55f && W.s.hero_y > 0) {
        int px = x + W.s.hero_x * cw, py = y + W.s.hero_y * ch;
        DrawRectangle(px, py, cw, ch, PHOS); text(f_tty, "@", (float)px, (float)py, (float)ch, BLACK);
    }
}

void hud_hardcore(float time)
{
    int w = GetScreenWidth(), h = GetScreenHeight(), cw = w / (RF_COLS + 2), ch = (int)(cw * 2.f), x = (w - cw * RF_COLS) / 2;
    DrawRectangle(0, 0, w, ch + 6, BLACK); DrawRectangle(0, h - ch - 6, w, ch + 6, BLACK);
    DrawRectangle(0, ch + 6, w, 1, (Color){ 30, 90, 50, 255 }); DrawRectangle(0, h - ch - 7, w, 1, (Color){ 30, 90, 50, 255 });
    tty_grid(x, 3, cw, ch, W.s.map, W.s.map_hi, 0, 0, PHOS, W.s.cur_y == 0, time);
    tty_grid(x, h - ch - 3, cw, ch, W.s.map, W.s.map_hi, RF_ROWS - 1, RF_ROWS - 1, PHOS, false, time);
}

/* ------------------------------------------------------------------ lists and help pages */
static bool blank_row(int r) { for (int k = 0; k < RF_COLS; k++) if (W.s.scr[r][k] != ' ') return false; return true; }
static int list_rows(void) { int n = RF_ROWS - 1; while (n > 1 && blank_row(n - 1)) n--; return n; }

int hud_text_row_at(Vector2 m, Mode mode)
{
    if (mode == MODE_HARDCORE) return -1;
    float u = ui(), rh = 27 * u, n = (float)list_rows(), h = rh * n + 70 * u, y = (GetScreenHeight() - h) / 2, w = 860 * u, x = (GetScreenWidth() - w) / 2;
    if (m.x < x || m.x > x + w) return -1;
    int r = (int)floorf((m.y - y - 22 * u) / rh);
    return r >= 0 && r < (int)n && !blank_row(r) ? r : -1;
}

/* Rogue's option page: the line being asked for, or -1 on any other page. */
int hud_options_row(void)
{
    if (memcmp(W.s.scr[0], "Terse output (", 14)) return -1;
    return W.s.cur_y < OPT_ROWS ? W.s.cur_y : OPT_ROWS - 1;
}
static int option_at(int r) { for (int k = 3; k < RF_COLS; k++) if (!memcmp(W.s.scr[r] + k - 3, "\"): ", 4)) return k + 1; return 0; }
bool hud_options_typed(void) { int r = hud_options_row(); return r >= OPT_NAME && W.s.cur_x > option_at(r); }
const char *hud_options_foot(void)
{
    int r = hud_options_row();
    if (hud_options_typed()) return "Enter: keep what you typed. Esc: keep it and close.";
    return r >= OPT_NAME ? "Type a new one, or Enter for the next line. Space: close." :
           r == OPT_NAME - 1 ? "O, S or C: change it. Up, down: other lines. Space: close." : "T or F: change it. Up, down: other lines. Space: close.";
}

void hud_text_screen(Mode mode, int hover, const char *foot)
{
    if (mode == MODE_HARDCORE) {
        int cw, ch, x, y; tty_metrics(RF_ROWS, &cw, &ch, &x, &y);
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), BLACK);
        tty_grid(x, y, cw, ch, W.s.scr, W.s.scr_hi, 0, RF_ROWS - 1, PHOS, false, 0);
        return;
    }
    float u = ui(), rh = 27 * u; int n = list_rows();
    float h = rh * n + 70 * u, w = 860 * u, x = (GetScreenWidth() - w) / 2, y = (GetScreenHeight() - h) / 2;
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){ 0, 0, 0, 120 });
    panel(x, y, w, h);
    int opt = hud_options_row(); if (opt >= 0) hover = opt;
    for (int r = 0; r < n; r++) {
        char b[RF_COLS + 1]; memcpy(b, W.s.scr[r], RF_COLS); b[RF_COLS] = 0;
        int e = RF_COLS; while (e > 0 && b[e - 1] == ' ') b[--e] = 0;
        float ry = y + 22 * u + r * rh;
        if (r == hover) DrawRectangleRec((Rectangle){ x + 8 * u, ry, w - 16 * u, rh }, (Color){ 60, 84, 66, 160 });
        bool item = e > 2 && islower((unsigned char)b[0]) && b[1] == ')';
        if (item) { char k[2] = { b[0], 0 }; text(f_modern, k, x + 24 * u, ry, 27 * u, AMBER); text(f_modern, b + 3, x + 56 * u, ry, 27 * u, INK); }
        else if (opt < 0 && e > 41 && b[40] != ' ' && b[39] == ' ') {      /* two-column help */
            char l[42]; memcpy(l, b, 40); l[40] = 0; text(f_modern, l, x + 24 * u, ry, 25 * u, INK); text(f_modern, b + 40, x + w * .5f, ry, 25 * u, INK);
        } else text(f_modern, b, x + 24 * u, ry, 27 * u, INK);
        if (r == opt && fmod(GetTime(), 1) < .55) {
            char l[RF_COLS + 1]; int k = (int)Clamp((float)W.s.cur_x, 0, RF_COLS); memcpy(l, W.s.scr[r], RF_COLS); l[k] = 0;
            DrawRectangle((int)(x + 24 * u + textw(f_modern, l, 27 * u)), (int)(ry + 22 * u), (int)(11 * u), (int)(3 * u), AMBER);
        }
    }
    text(f_modern, foot, x + 24 * u, y + h - 36 * u, 24 * u, DIM);
}

void hud_prompt(const char *t)
{
    float u = ui(), sz = 32 * u, w = textw(f_modern, t, sz) + 48 * u, x = (GetScreenWidth() - w) / 2, y = GetScreenHeight() * .62f;
    panel(x, y, w, 52 * u); text(f_modern, t, x + 24 * u, y + 9 * u, sz, AMBER);
    if (fmod(GetTime(), 1) < .55) DrawRectangle((int)(x + w - 22 * u), (int)(y + 14 * u), (int)(11 * u), (int)(24 * u), AMBER);
}

/* ------------------------------------------------------------------ Standard */
static Color cell_color(char c)
{
    if (isupper((unsigned char)c)) return (Color){ 250, 92, 70, 255 };
    switch (c) {
    case '.': return (Color){ 74, 84, 76, 255 }; case '#': return (Color){ 104, 92, 72, 255 }; case '+': return (Color){ 196, 140, 72, 255 };
    case '|': case '-': return (Color){ 140, 150, 142, 255 }; case '%': return (Color){ 96, 200, 250, 255 }; case '^': return (Color){ 230, 70, 160, 255 };
    case ' ': return BLANK; case '*': return (Color){ 250, 212, 80, 255 };
    }
    return (Color){ 120, 230, 160, 255 };
}

static void minimap(float u)
{
    int c = (int)fmaxf(3, 6 * u), R = 13;       /* a window around the hero, cells twice as tall not needed here */
    int w = c * (R * 2 + 1), x0 = GetScreenWidth() - w - (int)(18 * u), y0 = (int)(18 * u), h = c * 21;
    panel((float)x0 - 4 * u, (float)y0 - 4 * u, w + 8 * u, h + 8 * u);
    for (int j = -10; j <= 10; j++) for (int i = -R; i <= R; i++) {
        int y = W.s.hero_y + j, x = W.s.hero_x + i;
        if (y < 1 || y >= RF_ROWS - 1 || x < 0 || x >= RF_COLS || W.s.map[y][x] == ' ') continue;
        DrawRectangle(x0 + (i + R) * c, y0 + (j + 10) * c, c - 1, c - 1, cell_color((char)W.s.map[y][x]));
    }
    Vector2 p = { x0 + (R + .5f) * c, y0 + 10.5f * c }, d = { sinf(eye.yaw), -cosf(eye.yaw) }, n = { -d.y, d.x }; float s = c * 1.2f;
    DrawTriangle((Vector2){ p.x + d.x * s, p.y + d.y * s }, (Vector2){ p.x - d.x * s * .7f - n.x * s * .7f, p.y - d.y * s * .7f - n.y * s * .7f },
                 (Vector2){ p.x - d.x * s * .7f + n.x * s * .7f, p.y - d.y * s * .7f + n.y * s * .7f }, AMBER);
}

static void compass(float u)
{
    static const char *N[8] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" };
    float cx = GetScreenWidth() / 2.f, y = 14 * u, half = 150 * u;
    DrawRectangleGradientH((int)(cx - half), (int)y, (int)half, (int)(30 * u), BLANK, (Color){ 0, 0, 0, 150 });
    DrawRectangleGradientH((int)cx, (int)y, (int)half, (int)(30 * u), (Color){ 0, 0, 0, 150 }, BLANK);
    int near = 0; float best = 9;
    for (int i = 0; i < 8; i++) {
        float a = i * PI / 4 - eye.yaw; while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI;
        if (fabsf(a) < best) { best = fabsf(a); near = i; }
    }
    for (int i = 0; i < 8; i++) {
        float a = i * PI / 4 - eye.yaw; while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI;
        if (fabsf(a) > 1.35f) continue;
        float s = (i == near ? 30 : 23) * u, x = cx + a / 1.35f * half; Color c = i == near ? AMBER : DIM; c.a = (unsigned char)(255 * (1 - fabsf(a) / 1.5f));
        text(f_modern, N[i], x - textw(f_modern, N[i], s) / 2, y + (30 * u - s) / 2 + u, s, c);
    }
    DrawTriangle((Vector2){ cx, y + 31 * u }, (Vector2){ cx - 5 * u, y + 39 * u }, (Vector2){ cx + 5 * u, y + 39 * u }, AMBER);
}

static void tail_after(char *o, size_t n, const char *s)        /* "A +1,+1 mace (weapon in hand)" -> "+1,+1 mace" */
{
    if (!strncmp(s, "A ", 2)) s += 2; else if (!strncmp(s, "An ", 3)) s += 3;
    snprintf(o, n, "%s", s);
    static const char *CUT[] = { " (weapon in hand)", " (being worn)", " (on left hand)", " (on right hand)" };
    for (int i = 0; i < 4; i++) { char *p = strstr(o, CUT[i]); if (p) *p = 0; }
}

void hud_standard(float time)
{
    const rf_snap *s = &W.s; float u = ui(); int H = GetScreenHeight(), Wd = GetScreenWidth(); char b[128];
    compass(u);
    if (cfg.minimap) minimap(u);

    /* messages: newest at the bottom, fading with age */
    float y = H - 150 * u; int shown = 0;
    for (int i = W.nlog - 1; i >= 0 && shown < 6; i--, shown++) {
        float age = (float)(GetTime() - W.log[i].at); int old = W.turn - W.log[i].turn;
        float a = old <= 1 ? 1 : Clamp(1 - (age - 5) / 5, 0, 1) * (old < 12 ? .75f : .5f);
        if (a <= 0) break;
        shadowed(W.log[i].text, 24 * u, y, 28 * u, (Color){ INK.r, INK.g, old <= 1 ? INK.b : 190, (unsigned char)(255 * a) }); y -= 28 * u;
    }

    /* the bottom strip */
    float by = H - 108 * u;
    DrawRectangleGradientV(0, (int)(by - 14 * u), Wd, (int)(122 * u), BLANK, (Color){ 0, 0, 0, 225 });
    float bw = 300 * u, k = s->maxhp > 0 ? Clamp((float)s->hp / s->maxhp, 0, 1) : 0;
    Color hc = k > .5f ? (Color){ 196, 58, 48, 255 } : k > .25f ? (Color){ 226, 96, 36, 255 } : (Color){ 255, 60, 40, (unsigned char)(190 + 65 * sinf(time * 7)) };
    float hx = 24 * u, hy = by + 22 * u;
    DrawRectangleRec((Rectangle){ hx, hy, bw, 28 * u }, (Color){ 30, 12, 12, 230 });
    DrawRectangleRec((Rectangle){ hx, hy, bw * k, 28 * u }, hc);
    DrawRectangleRec((Rectangle){ hx, hy, bw * k, 8 * u }, (Color){ 255, 255, 255, 34 });
    DrawRectangleLinesEx((Rectangle){ hx, hy, bw, 28 * u }, fmaxf(1, u * 1.5f), (Color){ 120, 90, 80, 255 });
    snprintf(b, sizeof b, "%d / %d", s->hp, s->maxhp);
    shadowed(b, hx + (bw - textw(f_modern, b, 28 * u)) / 2, hy, 28 * u, WHITE);

    static const char *HUNG[] = { "Fed", "Hungry", "Weak", "Fainting" };
    static const Color HC[] = { { 134, 150, 138, 255 }, { 240, 186, 92, 255 }, { 240, 120, 60, 255 }, { 255, 70, 50, 255 } };
    int hs = s->hungry & 3;
    struct { const char *l; char v[32]; Color c; } st[6] = {
        { "Depth", "", INK }, { "Gold", "", { 250, 212, 80, 255 } }, { "Strength", "", INK }, { "Armor", "", INK }, { "Exp", "", INK }, { "Food", "", HC[hs] } };
    snprintf(st[0].v, 32, "%d", s->level); snprintf(st[1].v, 32, "%d", s->purse);
    if (s->str < s->maxstr) { snprintf(st[2].v, 32, "%d (%d)", s->str, s->maxstr); st[2].c = AMBER; } else snprintf(st[2].v, 32, "%d", s->str);
    snprintf(st[3].v, 32, "%d", s->arm); snprintf(st[4].v, 32, "%d / %d", s->xl, s->xp); snprintf(st[5].v, 32, "%s", HUNG[hs]);
    float x = hx + bw + 34 * u;
    for (int i = 0; i < 6; i++) {
        text(f_modern, st[i].l, x, by + 14 * u, 20 * u, DIM); text(f_modern, st[i].v, x, by + 29 * u, 30 * u, st[i].c);
        x += fmaxf(textw(f_modern, st[i].l, 20 * u), textw(f_modern, st[i].v, 30 * u)) + 28 * u;
    }
    /* what he is using */
    char w1[80], a1[80], r1[80], r2[80], line[400];
    tail_after(w1, 80, s->s_weapon); tail_after(a1, 80, s->s_armor); tail_after(r1, 80, s->s_ringl); tail_after(r2, 80, s->s_ringr);
    snprintf(line, sizeof line, "%s   |   %s%s%s%s%s", w1[0] ? w1 : "Bare hands", a1[0] ? a1 : "No armor", r1[0] ? "   |   " : "", r1, r2[0] ? "   |   " : "", r2);
    float ls = 23 * u; while (textw(f_modern, line, ls) > Wd - 48 * u && ls > 10) ls -= 1;
    text(f_modern, line, hx, by + 66 * u, ls, (Color){ 176, 190, 172, 255 });

    /* conditions the hero can feel */
    static const struct { int f; const char *t; Color c; } FL[] = { { RF_BLIND, "Blind", { 170, 150, 210, 255 } }, { RF_CONFUSED, "Confused", { 226, 150, 226, 255 } },
        { RF_HALLU, "Hallucinating", { 120, 240, 220, 255 } }, { RF_LEVIT, "Floating", { 150, 200, 255, 255 } }, { RF_HASTE, "Quick", { 250, 230, 120, 255 } },
        { RF_HELD, "Held", { 110, 220, 90, 255 } }, { RF_STUCK, "Can't move", { 255, 120, 90, 255 } } };
    float fx = Wd - 24 * u;
    for (int i = 0; i < 7; i++) if (s->flags & FL[i].f) { float tw = textw(f_modern, FL[i].t, 28 * u); fx -= tw; shadowed(FL[i].t, fx, by + 62 * u, 28 * u, FL[i].c); fx -= 20 * u; }
    if (s->amulet) shadowed("You carry the Amulet of Yendor. Climb.", Wd - textw(f_modern, "You carry the Amulet of Yendor. Climb.", 24 * u) - 24 * u, by - 8 * u, 24 * u, AMBER);
}

/* ------------------------------------------------------------------ the keymap, drawn as a keyboard */
void hud_keymap(void)
{
    enum { N_, MV, FT, IT, SR, IN };
    static const Color G[6] = { { 40, 50, 44, 255 }, { 70, 132, 200, 255 }, { 200, 74, 58, 255 }, { 176, 128, 48, 255 }, { 72, 156, 96, 255 }, { 134, 100, 180, 255 } };
    static const struct { const char *k, *t; int g; float w; } R[4][14] = {
        { { "Esc", "menu", IN, 1.3f }, { "`", "minimap", IN, 1 }, { "1-9", "repeat", N_, 1.6f }, { "F5", "save", IN, 1 }, { "?", "this", IN, 1 }, { "/", "what is", IN, 1 }, { "^", "trap?", IN, 1 }, { ",", "pick up", IT, 1 }, { ".", "rest", SR, 1 }, { ">", "down", SR, 1 }, { "<", "up", SR, 1 }, { 0 } },
        { { "Tab", "map", IN, 1.5f }, { "Q", "quaff", IT, 1 }, { "W", "forward", MV, 1 }, { "E", "eat", IT, 1 }, { "R", "read", IT, 1 }, { "T", "throw", FT, 1 }, { "Y", "NW", MV, 1 }, { "U", "NE", MV, 1 }, { "I", "pack", IN, 1 }, { "O", "options", IN, 1 }, { "P", "ring on", IT, 1 }, { 0 } },
        { { "", "", N_, 1.8f }, { "A", "left", MV, 1 }, { "S", "back", MV, 1 }, { "D", "right", MV, 1 }, { "F", "fight", FT, 1 }, { "G", "drop", IT, 1 }, { "H", "west", MV, 1 }, { "J", "south", MV, 1 }, { "K", "north", MV, 1 }, { "L", "east", MV, 1 }, { "Enter", "stairs", SR, 1.7f }, { 0 } },
        { { "Shift", "run", MV, 2.2f }, { "Z", "zap", FT, 1 }, { "X", "wield", IT, 1 }, { "C", "name it", IT, 1 }, { "V", "wear", IT, 1 }, { "B", "SW", MV, 1 }, { "N", "SE", MV, 1 }, { "M", "step on", MV, 1 }, { "Space", "search", SR, 3.4f }, { 0 } } };
    float u = ui(), key = 82 * u, gap = 6 * u, W0 = GetScreenWidth(), H0 = GetScreenHeight();
    DrawRectangle(0, 0, (int)W0, (int)H0, (Color){ 2, 4, 3, 222 });
    float total = 0; for (int i = 0; R[1][i].k; i++) total += R[1][i].w * key + gap;
    float x0 = (W0 - total) / 2, y = 84 * u;
    text(f_modern, "Keys", x0, 26 * u, 48 * u, AMBER);
    static const char *L[6] = { "", "move", "fight and throw", "use items", "search and stairs", "look things up" };
    float lx = x0 + 120 * u; for (int i = 1; i < 6; i++) { DrawRectangleRec((Rectangle){ lx, 42 * u, 18 * u, 18 * u }, G[i]); text(f_modern, L[i], lx + 26 * u, 37 * u, 25 * u, INK); lx += textw(f_modern, L[i], 25 * u) + 56 * u; }
    for (int r = 0; r < 4; r++, y += key * .92f + gap) {
        float x = x0;
        for (int i = 0; R[r][i].k; i++) {
            float w = R[r][i].w * key; Rectangle q = { x, y, w, key * .92f }; x += w + gap;
            if (!R[r][i].k[0]) continue;
            Color c = G[R[r][i].g];
            DrawRectangleRounded(q, .16f, 4, (Color){ (unsigned char)(c.r * .42f), (unsigned char)(c.g * .42f), (unsigned char)(c.b * .42f), 255 });
            DrawRectangleRoundedLinesEx(q, .16f, 4, fmaxf(1, 1.5f * u), c);
            text(f_modern, R[r][i].k, q.x + 8 * u, q.y + 2 * u, 36 * u, WHITE);
            float ts = 22 * u; while (textw(f_modern, R[r][i].t, ts) > w - 10 * u) ts -= 1;
            text(f_modern, R[r][i].t, q.x + 8 * u, q.y + 44 * u, ts, INK);
        }
    }
    y += 12 * u;
    static const char *T[] = {
        "Mouse: look.   Left click: step or strike ahead.   Right click: keep fighting.   Shift with a step: run.",
        "Your step goes to the nearest of eight directions, shown by the mark on the floor. Looking around never costs a turn.",
        "Walk into a monster to hit it, walk over things to pick them up. Click a line in your pack to use it.",
        "Every original Rogue key still works. Hold Option for the ones WASD took: Option+W wield, Option+Shift+W wear,",
        "Option+S search, Option+D drop, Option+A again, Option+Shift+D discoveries. Shift+T takes armor off, Shift+R a ring.",
        "Shift+Q gives up. Press any key to close this. Press ? to bring it back." };
    float tw = 0, sz = 25 * u; for (int i = 0; i < 6; i++) tw = fmaxf(tw, textw(f_modern, T[i], sz));
    if (tw > W0 - 40 * u) { sz *= (W0 - 40 * u) / tw; tw = W0 - 40 * u; }
    float xt = fminf(x0, (W0 - tw) / 2);
    for (int i = 0; i < 6; i++, y += 29 * u) text(f_modern, T[i], xt, y, sz, i < 3 ? INK : i == 5 ? AMBER : DIM);
}
