/* render.c - the first-person view: stone, light, letters, and the hand. */
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "rlgl.h"
#include "shaders.h"

Eye eye = { .fov = 66 };
Shader sh_world, sh_flesh, sh_post;
extern Material mat_flesh;

#define H_ROOM 1.5f
#define H_CORR 1.0f

enum { T_FLOOR, T_CEIL, T_WALLH, T_WALLV, T_ROCK, T_CFLOOR, T_CCEIL, T_TRIM, T_DOOR, T_VOID, NTEX };
static Texture2D tex[NTEX];
static const float BUMP[NTEX] = { 1.1f, 1.3f, 1.5f, 1.5f, 1.9f, 1.2f, 1.5f, 1.2f, 1.0f, 0 };

/* ------------------------------------------------------------------ textures */
#define TS 256
static float hashf(int x, int y, int s) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)s * 2147483647u; h = (h ^ (h >> 13)) * 1274126177u; return (float)((h ^ (h >> 16)) & 0xffff) / 65535.f; }
static float noise(float x, float y, int per, int s)
{
    int xi = (int)floorf(x), yi = (int)floorf(y); float fx = x - (float)xi, fy = y - (float)yi;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
#define W_(v) (((v) % per + per) % per)
    float a = hashf(W_(xi), W_(yi), s), b = hashf(W_(xi + 1), W_(yi), s), c = hashf(W_(xi), W_(yi + 1), s), d = hashf(W_(xi + 1), W_(yi + 1), s);
    return Lerp(Lerp(a, b, fx), Lerp(c, d, fx), fy);
}
static float fbm(float u, float v, int per, int s)
{ return .5f * noise(u * per, v * per, per, s) + .3f * noise(u * per * 2, v * per * 2, per * 2, s + 1) + .2f * noise(u * per * 4, v * per * 4, per * 4, s + 2); }

/* distance into a rounded rectangle cell: 1 inside, 0 at the mortar */
static float block(float x, float y, float w, float h, float gap, float round)
{
    float dx = fminf(x, w - x) - gap, dy = fminf(y, h - y) - gap;
    if (dx < 0 || dy < 0) return 0;
    if (dx < round && dy < round) { float r = round - sqrtf((round - dx) * (round - dx) + (round - dy) * (round - dy)); return Clamp(r / 2.2f, 0, 1); }
    return Clamp(fminf(dx, dy) / 2.2f, 0, 1);
}

static Color shade(Vector3 c, float k, float height)
{
    return (Color){ (unsigned char)Clamp(c.x * k * 255, 0, 255), (unsigned char)Clamp(c.y * k * 255, 0, 255), (unsigned char)Clamp(c.z * k * 255, 0, 255), (unsigned char)Clamp(height * 255, 1, 255) };
}

static Texture2D make_tex(int kind)
{
    Image im = GenImageColor(TS, TS, BLACK); Color *px = im.data;
    for (int y = 0; y < TS; y++) for (int x = 0; x < TS; x++) {
        float u = (x + .5f) / TS, v = (y + .5f) / TS, n = fbm(u, v, 6, kind * 11 + 3), f = fbm(u, v, 24, kind * 7 + 5), k = 1, hgt = .5f;
        Vector3 c = { .5f, .5f, .5f };
        switch (kind) {
        case T_FLOOR: {         /* dotted flagstones: Rogue's "." in every slab */
            float b = block((float)x, (float)y, TS, TS, 2.2f, 16), d = hypotf((float)x - TS / 2.f, (float)y - TS / 2.f);
            float dot = Clamp((16 - d) / 2.5f, 0, 1);
            c = (Vector3){ .47f, .43f, .37f }; k = (.55f + .5f * n + .22f * f) * (b * .75f + .25f);
            hgt = b * (.72f + .2f * f) - dot * .45f;
            if (dot > 0) { c = Vector3Lerp(c, (Vector3){ .86f, .70f, .36f }, dot * .75f); k = Lerp(k, .95f, dot * .6f); }
        } break;
        case T_CEIL: c = (Vector3){ .28f, .25f, .23f }; k = .5f + .7f * n; hgt = .3f + .5f * n + .2f * f; break;
        case T_WALLH: {         /* long horizontal courses: the "-" walls */
            int row = y / 32; float ox = (float)((x + (row & 1) * 64) % 128), oy = (float)(y % 32);
            float b = block(ox, oy, 128, 32, 1.5f, 5), tone = .74f + .4f * hashf((x + (row & 1) * 64) % TS / 128, row, 9);
            c = (Vector3){ .52f, .45f, .36f }; k = tone * (.55f + .55f * n + .2f * f) * (.22f + .78f * b); hgt = b * (.65f + .3f * f);
        } break;
        case T_WALLV: {         /* upright bars: the "|" walls */
            int col = x / 32; float ox = (float)(x % 32), oy = (float)((y + (col & 1) * 64) % 128);
            float b = block(ox, oy, 32, 128, 1.5f, 5), tone = .74f + .4f * hashf(col, (y + (col & 1) * 64) % TS / 128, 5);
            c = (Vector3){ .46f, .44f, .40f }; k = tone * (.55f + .55f * n + .2f * f) * (.22f + .78f * b); hgt = b * (.65f + .3f * f);
        } break;
        case T_ROCK: {
            float r = fabsf(fbm(u, v, 5, 77) - .5f) * 2; c = (Vector3){ .42f, .34f, .27f };
            k = .38f + .75f * n + .3f * f - .35f * (r < .12f ? 1 - r / .12f : 0); hgt = .25f + .6f * n + .25f * f;
        } break;
        case T_CFLOOR: {        /* the "#" worn into the corridor floor */
            float gx = fabsf(fmodf((float)x, 85.34f) - 42.67f), gy = fabsf(fmodf((float)y, 85.34f) - 42.67f);
            float g = fmaxf(Clamp((5 - gx) / 3, 0, 1), Clamp((5 - gy) / 3, 0, 1));
            c = (Vector3){ .36f, .30f, .24f }; k = .5f + .6f * n + .25f * f - .3f * g; hgt = .5f + .3f * f - .35f * g;
        } break;
        case T_CCEIL: {         /* crossed beams overhead */
            float w = 20, a = fabsf(fmodf((float)x, 128) - 64), b = fabsf(fmodf((float)y, 128) - 64);
            float ba = Clamp((w - a) / 1.5f, 0, 1), bb = Clamp((w - b) / 1.5f, 0, 1); bool over = ((x / 128 + y / 128) & 1) != 0;
            float grain = ba > 0 && (over || bb <= 0) ? fbm(u * 5, v * .5f, 8, 31) : fbm(u * .5f, v * 5, 8, 33);
            float beam = fmaxf(ba, bb);
            c = beam > 0 ? (Vector3){ .44f, .30f, .18f } : (Vector3){ .10f, .08f, .07f };
            k = beam > 0 ? .55f + .7f * grain : .5f + n * .5f; hgt = beam > 0 ? .8f + .15f * grain - (ba > 0 && bb > 0 ? 0 : .1f) : .1f;
        } break;
        case T_TRIM: {
            float b = block((float)x, (float)(y % 86), TS, 86, 2, 6); c = (Vector3){ .56f, .52f, .45f };
            k = (.6f + .5f * n + .2f * f) * (.3f + .7f * b); hgt = b * (.7f + .25f * f);
        } break;
        case T_DOOR: {          /* planks and an iron cross: the "+" */
            float plank = fabsf(fmodf((float)x, 42.67f) - 21.33f); float gr = fbm(u * 6, v * .7f, 9, 51);
            float seam = Clamp((21.33f - plank) / 2.4f, 0, 1);
            c = (Vector3){ .46f, .29f, .15f }; k = (.5f + .75f * gr) * (.25f + .75f * seam); hgt = .4f * seam + .15f * gr;
            float cx = fabsf((float)x - 128), cy = fabsf((float)y - 116);
            if (cx < 17 || cy < 17) {
                float e = Clamp((17 - fminf(cx, cy)) / 2.5f, 0, 1); c = (Vector3){ .50f, .50f, .54f }; k = (.55f + .4f * f) * (.45f + .55f * e); hgt = .8f + .2f * e;
                float rx = fmodf((float)x, 64) - 32, ry = fmodf((float)y + 12, 64) - 32;
                if (rx * rx + ry * ry < 36) { k *= 1.6f; hgt = 1; }
            }
            if (x < 9 || x > 246 || y < 9 || y > 246) { c = (Vector3){ .35f, .35f, .38f }; k = .6f + .4f * f; hgt = .7f; }
        } break;
        default: k = 0;
        }
        px[y * TS + x] = shade(c, k, hgt);
    }
    Texture2D t = LoadTextureFromImage(im); UnloadImage(im);
    GenTextureMipmaps(&t); SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR); SetTextureWrap(t, TEXTURE_WRAP_REPEAT);
    return t;
}

/* ------------------------------------------------------------------ the dungeon mesh */
typedef struct { float *v, *t, *n; unsigned char *c; int nv, cap; Mesh mesh; } Bucket;
static Bucket bk[NTEX];

static void vert(Bucket *b, float x, float y, float z, float u, float v, Vector3 n, float fade, float ao)
{
    if (b->nv == b->cap) {
        b->cap = b->cap ? b->cap * 2 : 1536;
        b->v = realloc(b->v, sizeof(float) * 3 * (size_t)b->cap); b->t = realloc(b->t, sizeof(float) * 2 * (size_t)b->cap);
        b->n = realloc(b->n, sizeof(float) * 3 * (size_t)b->cap); b->c = realloc(b->c, 4 * (size_t)b->cap);
    }
    int i = b->nv++;
    b->v[i * 3] = x; b->v[i * 3 + 1] = y; b->v[i * 3 + 2] = z; b->t[i * 2] = u; b->t[i * 2 + 1] = v;
    b->n[i * 3] = n.x; b->n[i * 3 + 1] = n.y; b->n[i * 3 + 2] = n.z;
    b->c[i * 4] = (unsigned char)(fade * 255); b->c[i * 4 + 1] = (unsigned char)(ao * 255); b->c[i * 4 + 2] = 0; b->c[i * 4 + 3] = 255;
}

typedef struct { float x, y, z, u, v, f, a; } V;
static void quad(int t, V a, V b, V c, V d, Vector3 n)      /* counter-clockwise from the front */
{
    Bucket *k = &bk[t]; V o[6] = { a, b, c, a, c, d };
    /* split along the diagonal that keeps the shading smooth */
    if (fabsf(a.f * a.a - c.f * c.a) > fabsf(b.f * b.a - d.f * d.a)) { V p[6] = { b, c, d, b, d, a }; memcpy(o, p, sizeof o); }
    for (int i = 0; i < 6; i++) vert(k, o[i].x, o[i].y, o[i].z, o[i].u, o[i].v, n, o[i].f, o[i].a);
}

/* light reaching the corner where four squares meet: black next to the unknown */
static float corner_fade(int y, int x)
{
    int u = 0;
    for (int a = -1; a <= 0; a++) for (int b = -1; b <= 0; b++) if (kind_at(y + a, x + b) == K_UNKNOWN) u++;
    return u ? 0.f : 1.f;
}
static float corner_ao(int y, int x)
{
    for (int a = -1; a <= 0; a++) for (int b = -1; b <= 0; b++) if (kind_at(y + a, x + b) == K_SOLID) return .55f;
    return 1;
}

static bool wall_char(int y, int x) { return y >= 1 && y < RF_ROWS - 1 && x >= 0 && x < RF_COLS && (W.terr[y][x] == '|' || W.terr[y][x] == '-'); }

/* a vertical face on the edge between cell (y,x) and its neighbour (y+dy,x+dx), facing back into (y,x) */
static void face(int t, int y, int x, int dy, int dx, float y0, float y1, float force)
{
    float cx = (float)x, cz = (float)y;
    float ex = cx + dx * .5f, ez = cz + dy * .5f;       /* centre of the edge */
    float tx = (float)-dy, tz = (float)dx;              /* along the edge, left to right as seen from the cell */
    float ax = ex - tx * .5f, az = ez - tz * .5f, bx = ex + tx * .5f, bz = ez + tz * .5f;
    int aci = (int)floorf(ax + 1), acj = (int)floorf(az + 1), bci = (int)floorf(bx + 1), bcj = (int)floorf(bz + 1);
    float fa = force >= 0 ? force : corner_fade(acj, aci), fb = force >= 0 ? force : corner_fade(bcj, bci);
    float ua = (dx ? az : ax) * .5f + .25f, ub = (dx ? bz : bx) * .5f + .25f, sc = t == T_ROCK || t == T_TRIM ? 1.f : 1 / H_ROOM;
    if (t == T_ROCK) { ua *= 1.4f; ub *= 1.4f; }
    Vector3 n = { (float)-dx, 0, (float)-dy };
    quad(t, (V){ ax, y0, az, ua, (H_ROOM - y0) * sc, fa, 1 }, (V){ bx, y0, bz, ub, (H_ROOM - y0) * sc, fb, 1 },
            (V){ bx, y1, bz, ub, (H_ROOM - y1) * sc, fb, 1 }, (V){ ax, y1, az, ua, (H_ROOM - y1) * sc, fa, 1 }, n);
}

typedef struct { int y, x, dy, dx; } Sconce;
static Sconce sconce[128]; static int nsconce;

static void rebuild(void)
{
    static const int D[4][2] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
    for (int i = 0; i < NTEX; i++) bk[i].nv = 0;
    nsconce = 0;
    for (int y = 1; y < RF_ROWS - 1; y++) for (int x = 0; x < RF_COLS; x++) {
        char c = W.terr[y][x];
        bool door = c == '+', corr = c == '#';
        if (c == '|' || c == '-') {
            for (int i = 0; i < 4; i++) {
                int ny = y + D[i][0], nx = x + D[i][1], k = kind_at(ny, nx);
                if (wall_char(ny, nx)) continue;
                char nc = ny >= 1 && ny < RF_ROWS - 1 && nx >= 0 && nx < RF_COLS ? W.terr[ny][nx] : ' ';
                if (k == K_SOLID && !open_at(ny, nx)) continue;
                int t = nc == '#' ? T_ROCK : nc == '+' ? T_TRIM : D[i][0] ? T_WALLH : T_WALLV;
                float top = nc == '#' || nc == '+' ? H_CORR : H_ROOM;
                if (k == K_UNKNOWN) {
                    /* a remembered wall of a dark room; only its room side matters */
                    if ((c == '-') != (D[i][0] != 0)) continue;
                    face(t, ny, nx, -D[i][0], -D[i][1], 0, top, .8f);
                } else face(t, ny, nx, -D[i][0], -D[i][1], 0, top, nc == '.' ? .5f + .5f * corner_fade(y + (D[i][0] > 0), x + (D[i][1] > 0)) : 1);
                if (nc == '.' && ((x * 7 + y * 13) % 6) == 0 && nsconce < 128 && open_at(ny, nx) &&
                    W.s.lit && ny > W.s.room_y && ny < W.s.room_y + W.s.room_h - 1 && nx > W.s.room_x && nx < W.s.room_x + W.s.room_w - 1)
                    sconce[nsconce++] = (Sconce){ ny, nx, -D[i][0], -D[i][1] };
            }
            continue;
        }
        if (!open_at(y, x)) continue;
        float h = door || corr ? H_CORR : H_ROOM, X = (float)x, Z = (float)y;
        float f00 = corner_fade(y, x), f10 = corner_fade(y, x + 1), f01 = corner_fade(y + 1, x), f11 = corner_fade(y + 1, x + 1);
        float a00 = corner_ao(y, x), a10 = corner_ao(y, x + 1), a01 = corner_ao(y + 1, x), a11 = corner_ao(y + 1, x + 1);
        int tf = corr ? T_CFLOOR : door ? T_TRIM : T_FLOOR, tc = corr ? T_CCEIL : door ? T_TRIM : T_CEIL;
        quad(tf, (V){ X - .5f, 0, Z + .5f, X, Z + 1, f01, a01 }, (V){ X + .5f, 0, Z + .5f, X + 1, Z + 1, f11, a11 },
                 (V){ X + .5f, 0, Z - .5f, X + 1, Z, f10, a10 }, (V){ X - .5f, 0, Z - .5f, X, Z, f00, a00 }, (Vector3){ 0, 1, 0 });
        quad(tc, (V){ X - .5f, h, Z - .5f, X, Z, f00, a00 }, (V){ X + .5f, h, Z - .5f, X + 1, Z, f10, a10 },
                 (V){ X + .5f, h, Z + .5f, X + 1, Z + 1, f11, a11 }, (V){ X - .5f, h, Z + .5f, X, Z + 1, f01, a01 }, (Vector3){ 0, -1, 0 });
        for (int i = 0; i < 4; i++) {
            int ny = y + D[i][0], nx = x + D[i][1], k = kind_at(ny, nx);
            char nc = ny >= 1 && ny < RF_ROWS - 1 && nx >= 0 && nx < RF_COLS ? W.terr[ny][nx] : ' ';
            if (corr || door) {
                if (k == K_SOLID && !wall_char(ny, nx)) face(T_ROCK, y, x, D[i][0], D[i][1], 0, H_CORR, -1);
                else if (k == K_UNKNOWN && corr) face(T_VOID, y, x, D[i][0], D[i][1], 0, H_CORR, 0);
            }
            if (door && nc != '#' && !wall_char(ny, nx)) {
                /* the lintel, seen from the room */
                bool side = wall_char(y, x - 1) || wall_char(y, x + 1) ? D[i][0] != 0 : D[i][1] != 0;
                if (side) face(D[i][0] ? T_WALLH : T_WALLV, ny, nx, -D[i][0], -D[i][1], H_CORR, H_ROOM, k == K_OPEN ? 1 : .5f);
            }
        }
    }
    for (int i = 0; i < NTEX; i++) {
        Bucket *b = &bk[i];
        if (b->mesh.vaoId) { b->mesh.vertices = b->mesh.texcoords = b->mesh.normals = NULL; b->mesh.colors = NULL; UnloadMesh(b->mesh); }
        b->mesh = (Mesh){ 0 };
        if (!b->nv) continue;
        b->mesh.vertexCount = b->nv; b->mesh.triangleCount = b->nv / 3;
        b->mesh.vertices = b->v; b->mesh.texcoords = b->t; b->mesh.normals = b->n; b->mesh.colors = b->c;
        UploadMesh(&b->mesh, false);
    }
    W.dirty = 0;
}

/* ------------------------------------------------------------------ lights */
static Vector3 lpos[8]; static float lrad[8]; static Vector3 lcol[8]; static int nl;
static void add_light(Vector3 p, float r, Vector3 c)
{
    if (nl < 8) { lpos[nl] = p; lrad[nl] = r; lcol[nl++] = c; return; }
    int far = 0; float fd = 0, d = Vector3Distance(p, eye.pos);
    for (int i = 0; i < 8; i++) { float e = Vector3Distance(lpos[i], eye.pos); if (e > fd) { fd = e; far = i; } }
    if (d < fd) { lpos[far] = p; lrad[far] = r; lcol[far] = c; }
}

static void set_f(Shader s, const char *n, float v) { SetShaderValue(s, GetShaderLocation(s, n), &v, SHADER_UNIFORM_FLOAT); }
static void set_v3(Shader s, const char *n, Vector3 v) { SetShaderValue(s, GetShaderLocation(s, n), &v, SHADER_UNIFORM_VEC3); }

static void push_lights(Shader s, float time, float dark)
{
    float l4[32], c3[24];
    for (int i = 0; i < nl; i++) {
        l4[i * 4] = lpos[i].x; l4[i * 4 + 1] = lpos[i].y; l4[i * 4 + 2] = lpos[i].z; l4[i * 4 + 3] = lrad[i];
        c3[i * 3] = lcol[i].x; c3[i * 3 + 1] = lcol[i].y; c3[i * 3 + 2] = lcol[i].z;
    }
    SetShaderValue(s, GetShaderLocation(s, "uNL"), &nl, SHADER_UNIFORM_INT);
    if (nl) { SetShaderValueV(s, GetShaderLocation(s, "uL"), l4, SHADER_UNIFORM_VEC4, nl); SetShaderValueV(s, GetShaderLocation(s, "uLC"), c3, SHADER_UNIFORM_VEC3, nl); }
    set_v3(s, "uEye", eye.pos);
    float fl = 1 + .07f * sinf(time * 11) + .05f * sinf(time * 17.3f + 1);
    Vector3 r = { cosf(eye.yaw), 0, sinf(eye.yaw) };
    set_v3(s, "uTorch", (Vector3){ eye.pos.x - r.x * .22f, eye.pos.y + .06f, eye.pos.z - r.z * .22f });
    set_v3(s, "uTorchCol", Vector3Scale((Vector3){ 1.95f, 1.30f, .74f }, fl));
    float room[4] = { (float)W.s.room_x + .4f, (float)W.s.room_y + .4f, (float)(W.s.room_x + W.s.room_w) - 1.4f, (float)(W.s.room_y + W.s.room_h) - 1.4f };
    static float last[4]; if (W.s.lit) memcpy(last, room, sizeof last);
    SetShaderValue(s, GetShaderLocation(s, "uRoom"), last, SHADER_UNIFORM_VEC4);
    set_f(s, "uGlow", W.glow); set_f(s, "uTime", time); set_f(s, "uDark", dark);
    set_f(s, "uHue", W.s.flags & RF_HALLU ? fmodf(time * .13f, 1) + .001f : 0);
}

/* ------------------------------------------------------------------ targets */
static RenderTexture2D rt, rt2; static int rtw, rth;
static Texture2D glowtex;

void view_rect(int *x, int *y, int *w, int *h) { *x = 0; *y = 0; *w = GetScreenWidth(); *h = GetScreenHeight(); }

static void need_targets(int w, int h)
{
    int ih = cfg.crisp ? h : (h >= 1000 ? h / 3 : h / 2);
    if (ih < 200) ih = h;
    int iw = (int)((float)w * (float)ih / (float)h);
    if (iw == rtw && ih == rth) return;
    if (rt.id) { UnloadRenderTexture(rt); UnloadRenderTexture(rt2); }
    rt = LoadRenderTexture(iw, ih); rt2 = LoadRenderTexture(iw, ih); rtw = iw; rth = ih;
    SetTextureFilter(rt.texture, cfg.crisp ? TEXTURE_FILTER_BILINEAR : TEXTURE_FILTER_POINT);
    SetTextureFilter(rt2.texture, TEXTURE_FILTER_BILINEAR);
}

void render_init(void)
{
    sh_world = LoadShaderFromMemory(VS_WORLD, FS_WORLD);
    sh_flesh = LoadShaderFromMemory(VS_FLESH, FS_FLESH);
    sh_post = LoadShaderFromMemory(NULL, FS_POST);
    for (int i = 0; i < NTEX; i++) tex[i] = make_tex(i);
    Image g = GenImageGradientRadial(64, 64, 0, WHITE, BLACK); glowtex = LoadTextureFromImage(g); UnloadImage(g);
    models_init();
}

/* ------------------------------------------------------------------ drawing */
static Material mat_world; static Mesh doormesh; static float dooropen[RF_ROWS][RF_COLS];

static void glow_sprite(Vector3 p, float size, Color c, Camera3D cam)
{ DrawBillboard(cam, glowtex, p, size, c); }

static void flame(Vector3 p, float s, float time, Camera3D cam)
{
    for (int i = 0; i < 5; i++) {
        float k = fmodf(time * 1.6f + i * .2f + p.x * .37f + p.z * .71f, 1), w = s * (1 - k) * .55f;
        Vector3 q = { p.x + sinf(time * 7 + i * 2 + p.x) * .012f * s * 5 * k, p.y + k * s * .75f, p.z + cosf(time * 6 + i) * .01f * s * 5 * k };
        glow_sprite(q, w, (Color){ 255, (unsigned char)(170 - 110 * k), (unsigned char)(60 - 55 * k), 255 }, cam);
    }
}

static int door_side(int y, int x, int ay, int ax)      /* which way the room lies */
{
    char p = W.terr[y + ay][Clamp(x + ax, 0, RF_COLS - 1) == x + ax ? x + ax : x], q = W.terr[y - ay][x - ax >= 0 ? x - ax : x];
    if (p != ' ' && p != '#' && p != '+') return 1;
    if (q != ' ' && q != '#' && q != '+') return -1;
    return p == '#' ? -1 : 1;
}

static void draw_doors(float dt)
{
    if (!doormesh.vaoId) doormesh = GenMeshCube(.94f, .98f, .07f);
    for (int y = 1; y < RF_ROWS - 1; y++) for (int x = 0; x < RF_COLS; x++) {
        float *o = &dooropen[y][x];
        if (W.terr[y][x] != '+') { *o = 0; continue; }
        bool want = fmaxf(fabsf(W.hx - x), fabsf(W.hy - y)) < 1.3f;
        for (int i = 0; i < MAXMOB; i++) if (W.mob[i].alive && fmaxf(fabsf(W.mob[i].x - x), fabsf(W.mob[i].y - y)) < .9f) want = true;
        if (want && *o <= 0 && W.turn > 1) sound_play(SND_DOOR, .5f, 0);
        *o = Clamp(*o + (want ? 5 : -2.5f) * dt, 0, 1);
        bool across = wall_char(y, x - 1) || wall_char(y, x + 1);       /* set in a "-" wall */
        /* flush with the room side of the wall; opening folds it back against the jamb */
        int ay = across ? 1 : 0, ax = !ay, rs = door_side(y, x, ay, ax);
        float sw = (*o * *o * (3 - 2 * *o)) * 1.545f, ang = across ? sw * rs : PI / 2 + sw * rs;
        Vector3 hinge = across ? (Vector3){ x - .47f, 0, y + rs * .45f } : (Vector3){ x + rs * .45f, 0, y + .47f };
        Matrix m = MatrixMultiply(MatrixTranslate(.47f, .49f, 0), MatrixMultiply(MatrixRotateY(ang), MatrixTranslate(hinge.x, 0, hinge.z)));
        mat_world.maps[MATERIAL_MAP_DIFFUSE].texture = tex[T_DOOR];
        set_f(sh_world, "uBump", BUMP[T_DOOR]);
        DrawMesh(doormesh, mat_world, m);
    }
}

static Camera3D camera(void)
{
    Vector3 d = { sinf(eye.yaw) * cosf(eye.pitch), sinf(eye.pitch), -cosf(eye.yaw) * cosf(eye.pitch) };
    return (Camera3D){ eye.pos, Vector3Add(eye.pos, d), { 0, 1, 0 }, eye.fov, CAMERA_PERSPECTIVE };
}

static void mob_draw_all(float time, bool spectral)
{
    for (int i = 0; i < MAXMOB; i++) {
        Mob *m = &W.mob[i];
        if ((!m->alive && m->dying <= 0) || m->spectral != spectral) continue;
        float k = m->dur > 0 ? Clamp(m->t / m->dur, 0, 1) : 1; k = k * k * (3 - 2 * k);
        Vector3 p = { Lerp(m->px, m->x, k), 0, Lerp(m->py, m->y, k) };
        model_monster(m->ch, p, m->yaw, m, time, 1);
    }
}

static void finish(float time, float fade)
{
    int x, y, w, h; view_rect(&x, &y, &w, &h);
    float res[2] = { (float)rtw, (float)rth };
    SetShaderValue(sh_post, GetShaderLocation(sh_post, "uRes"), res, SHADER_UNIFORM_VEC2);
    set_f(sh_post, "uTime", time); set_f(sh_post, "uHurt", W.hurt); set_f(sh_post, "uDrain", W.drain * .85f);
    set_f(sh_post, "uBlind", W.s.flags & RF_BLIND ? 1 : 0); set_f(sh_post, "uFade", fade);
    set_f(sh_post, "uHallu", W.s.flags & RF_HALLU ? 1 : 0); set_f(sh_post, "uCrisp", (float)cfg.crisp);
    BeginShaderMode(sh_post);
    DrawTexturePro(rt.texture, (Rectangle){ 0, 0, (float)rtw, -(float)rth }, (Rectangle){ (float)x, (float)y, (float)w, (float)h }, (Vector2){ 0 }, 0, WHITE);
    EndShaderMode();
}

static Color bolt_color(void)
{
    if (!strcmp(W.bolt, "flame")) return (Color){ 255, 120, 30, 255 };
    if (!strcmp(W.bolt, "ice")) return (Color){ 120, 190, 255, 255 };
    return (Color){ 170, 160, 255, 255 };
}

void render_scene(float time, bool mark, int ty, int tx)
{
    int vx, vy, vw, vh; float dt = g_dt;
    view_rect(&vx, &vy, &vw, &vh); need_targets(vw, vh);
    if (W.dirty) rebuild();
    if (!mat_world.shader.id) { mat_world = LoadMaterialDefault(); mat_world.shader = sh_world; }

    nl = 0;
    for (int i = 0; i < nsconce; i++) {
        Sconce *s = &sconce[i]; float f = 1 + .12f * sinf(time * 9 + i * 1.7f);
        if (W.glow > .05f) add_light((Vector3){ s->x + s->dx * .34f, .95f, s->y + s->dy * .34f }, 3.4f, Vector3Scale((Vector3){ 1.5f, .82f, .34f }, f * W.glow));
    }
    for (int y = 1; y < RF_ROWS - 1; y++) for (int x = 0; x < RF_COLS; x++)
        if (W.terr[y][x] == '%') add_light((Vector3){ (float)x, .5f, (float)y }, 2.4f, (Vector3){ .30f, .62f, .85f });
    Fly *fl = W.nfly && (int)W.flyt < W.nfly ? W.fly[(int)W.flyt] : NULL;
    if (fl) for (int i = 0; i < 8; i++) if (fl[i].on && fl[i].bolt) {
        Color b = bolt_color(); add_light((Vector3){ fl[i].x, .6f, fl[i].y }, 3, (Vector3){ b.r / 110.f, b.g / 110.f, b.b / 110.f });
    }
    push_lights(sh_world, time, 0); push_lights(sh_flesh, time, 0);
    float res[2] = { (float)rtw, (float)rth };
    SetShaderValue(sh_flesh, GetShaderLocation(sh_flesh, "uRes"), res, SHADER_UNIFORM_VEC2);

    Camera3D cam = camera();
    rlSetClipPlanes(.03, 90);
    BeginTextureMode(rt); ClearBackground(BLACK); BeginMode3D(cam);
    set_f(sh_world, "uWet", .12f);
    for (int i = 0; i < NTEX; i++) if (bk[i].nv) {
        mat_world.maps[MATERIAL_MAP_DIFFUSE].texture = tex[i]; set_f(sh_world, "uBump", BUMP[i]);
        DrawMesh(bk[i].mesh, mat_world, MatrixIdentity());
    }
    draw_doors(dt); bool under_stairs = false;
    for (int y = 1; y < RF_ROWS - 1; y++) for (int x = 0; x < RF_COLS; x++) {
        int it = item_index(W.item[y][x]);
        if (it < 0) it = item_index(W.terr[y][x]);
        if (it < 0) continue;
        bool here = (int)roundf(W.hx) == x && (int)roundf(W.hy) == y;
        if (here && it != ITEM_TRAP) { under_stairs = it == ITEM_STAIRS; continue; }
        model_item(it, (Vector3){ (float)x, 0, (float)y }, time * .7f + (float)(x * 3 + y), time, 1);
    }
    if (fl) for (int i = 0; i < 8; i++) if (fl[i].on) {
        int it = item_index(fl[i].ch);
        if (!fl[i].bolt && it >= 0) model_item(it, (Vector3){ fl[i].x, .45f, fl[i].y }, time * 14, time, .7f);
    }
    mob_draw_all(time, false);
    EndMode3D(); EndTextureMode();

    /* the phantom bends what is behind it, so it needs a copy of the view so far */
    BeginTextureMode(rt2); ClearBackground(BLACK);
    DrawTextureRec(rt.texture, (Rectangle){ 0, 0, (float)rtw, -(float)rth }, (Vector2){ 0, 0 }, WHITE); EndTextureMode();
    BeginTextureMode(rt); BeginMode3D(cam);
    for (int i = 0; i < MAXMOB; i++) {
        Mob *m = &W.mob[i];
        if ((!m->alive && m->dying <= 0) || m->spectral || m->ch != 'P') continue;
        float k = m->dur > 0 ? Clamp(m->t / m->dur, 0, 1) : 1;
        extern Texture2D scene_copy; scene_copy = rt2.texture;
        model_monster('P', (Vector3){ Lerp(m->px, m->x, k), 0, Lerp(m->py, m->y, k) }, m->yaw, m, time, 2);
    }
    rlDrawRenderBatchActive();
    rlDisableDepthMask(); BeginBlendMode(BLEND_ADDITIVE);
    if (W.glow > .02f) for (int i = 0; i < nsconce; i++) {
        Sconce *s = &sconce[i]; Vector3 p = { s->x + s->dx * .40f, .86f, s->y + s->dy * .40f };
        flame(p, .3f, time, cam);
        Vector3 q = Vector3Add(p, Vector3Scale(Vector3Normalize(Vector3Subtract(eye.pos, p)), .34f)); glow_sprite((Vector3){ q.x, q.y + .06f, q.z }, .62f * W.glow, (Color){ 90, 45, 14, 255 }, cam);
    }
    if (fl) for (int i = 0; i < 8; i++) if (fl[i].on && fl[i].bolt) {
        Color c = bolt_color(); Vector3 p = { fl[i].x, .55f, fl[i].y };
        glow_sprite(p, .9f, c, cam); glow_sprite(p, .45f, (Color){ 255, 255, 240, 255 }, cam);
        for (int k = 0; k < 6; k++) glow_sprite((Vector3){ p.x + sinf(time * 31 + k * 2.1f) * .3f, p.y + cosf(time * 27 + k) * .22f, p.z + cosf(time * 23 + k * 1.3f) * .3f }, .16f, c, cam);
    }
    EndBlendMode(); rlEnableDepthMask();
    if (under_stairs) {     /* standing on them: a ring of light round his feet */
        BeginBlendMode(BLEND_ADDITIVE); rlDisableDepthMask(); rlPushMatrix(); rlTranslatef(roundf(W.hx), .008f, roundf(W.hy));
        for (int k = 0; k < 3; k++) { float a = .30f - .08f * k + .05f * sinf(time * 2 + k), r = .42f + .22f * k; Color c = { (unsigned char)(90 * a), (unsigned char)(190 * a), (unsigned char)(255 * a), 255 }; for (int i = 0; i < 32; i++) { rlPushMatrix(); rlRotatef(i * 11.25f, 0, 1, 0); DrawCubeV((Vector3){ 0, 0, r }, (Vector3){ r * .20f, .002f, .05f }, c); rlPopMatrix(); } }
        rlPopMatrix(); rlDrawRenderBatchActive(); EndBlendMode(); rlEnableDepthMask();
    }
    if (mark) {     /* where a step would take him */
        float a = .16f + .05f * sinf(time * 4); Color c = { (unsigned char)(255 * a), (unsigned char)(200 * a), (unsigned char)(110 * a), 255 };
        BeginBlendMode(BLEND_ADDITIVE); rlDisableDepthMask();
        rlPushMatrix(); rlTranslatef((float)tx, .006f, (float)ty);
        for (int i = 0; i < 4; i++) { rlRotatef(90, 0, 1, 0); for (int s = -1; s <= 1; s += 2) DrawCubeV((Vector3){ s * .33f, 0, .42f }, (Vector3){ .16f, .002f, .022f }, c); }
        rlPopMatrix(); rlDrawRenderBatchActive(); EndBlendMode(); rlEnableDepthMask();
    }
    rlDrawRenderBatchActive(); rlDisableDepthTest(); BeginBlendMode(BLEND_ADDITIVE);
    mob_draw_all(time, true);
    rlDrawRenderBatchActive(); EndBlendMode(); rlEnableDepthTest();
    EndMode3D();

    if (!(W.s.flags & RF_BLIND)) {      /* the hand, over everything, with its own depth */
        Camera3D hc = { { 0, 0, 0 }, { 0, 0, -1 }, { 0, 1, 0 }, 58, CAMERA_PERSPECTIVE };
        BeginTextureMode(rt2); ClearBackground(BLANK); BeginMode3D(hc); model_hand(W.s.weapon, time); EndMode3D(); EndTextureMode();
        BeginTextureMode(rt); DrawTextureRec(rt2.texture, (Rectangle){ 0, 0, (float)rtw, -(float)rth }, (Vector2){ 0, 0 }, WHITE);
    }
    EndTextureMode();
    finish(time, Clamp(W.levelfade, 0, 1));
}

static Mesh plane;
static void need_plane(void)
{
    if (!plane.vaoId) {
        plane = GenMeshPlane(16, 16, 1, 1); plane.colors = MemAlloc(plane.vertexCount * 4);
        for (int i = 0; i < plane.vertexCount * 4; i++) plane.colors[i] = 255;
        for (int i = 0; i < plane.vertexCount * 2; i++) plane.texcoords[i] *= 16;
        UnloadMesh((Mesh){ 0 }); rlUnloadVertexArray(plane.vaoId); plane.vaoId = 0; UploadMesh(&plane, false);
    }
}

void render_title(float time)
{
    int vx, vy, vw, vh; view_rect(&vx, &vy, &vw, &vh); need_targets(vw, vh);
    if (!mat_world.shader.id) { mat_world = LoadMaterialDefault(); mat_world.shader = sh_world; }
    need_plane(); World keep = W; memset(&W.s, 0, sizeof W.s); W.glow = 0; W.hurt = W.drain = 0;
    float mx = (GetMousePosition().x / (float)vw - .5f), sway = sinf(time * .23f) * .10f + mx * .12f;
    eye.pos = (Vector3){ sway * 3, 1.0f, 4.3f }; eye.yaw = -sway * .8f; eye.pitch = -.16f; eye.fov = 42;
    nl = 0;
    add_light((Vector3){ sinf(time * .5f) * 1.2f, 1.9f, 1.9f }, 9, (Vector3){ 7.5f, 5.2f, 3.0f });
    add_light((Vector3){ -2.6f, .9f, .6f }, 5, (Vector3){ 1.0f, 1.5f, 3.2f });
    add_light((Vector3){ 2.7f, .8f, .6f }, 5, (Vector3){ 3.4f, 1.1f, .6f });
    push_lights(sh_world, time, 0); push_lights(sh_flesh, time, 0);
    Camera3D cam = camera(); rlSetClipPlanes(.03, 90);
    BeginTextureMode(rt); ClearBackground(BLACK); BeginMode3D(cam);
    mat_world.maps[MATERIAL_MAP_DIFFUSE].texture = tex[T_FLOOR]; set_f(sh_world, "uBump", BUMP[T_FLOOR]); set_f(sh_world, "uWet", .3f);
    DrawMesh(plane, mat_world, MatrixIdentity());
    const char *t = "ROGUE"; static Mob m[5];
    for (int i = 0; i < 5; i++) {
        m[i].ch = t[i]; m[i].alive = true; m[i].phase = i * 1.3f; m[i].dur = 1; m[i].t = 1;
        m[i].attack = fmaxf(0, 1 - fabsf(fmodf(time * .35f + i * .9f, 5.5f) - 1) * 2.2f);
        float x = (i - 2) * .92f;
        model_monster(t[i], (Vector3){ x, 0, -fabsf(i - 2.f) * -.12f }, atan2f(eye.pos.x - x, 4.3f) * .7f, &m[i], time, 1);
    }
    EndMode3D(); EndTextureMode();
    finish(time, 0);
    W = keep;
}

/* One creature or thing on a stone floor, to look at from all sides. */
void render_gallery(int i, float yaw, float attack, float time)
{
    int vx, vy, vw, vh; view_rect(&vx, &vy, &vw, &vh); need_targets(vw, vh); need_plane();
    if (!mat_world.shader.id) { mat_world = LoadMaterialDefault(); mat_world.shader = sh_world; }
    World keep = W; memset(&W.s, 0, sizeof W.s); W.glow = 0; W.hurt = W.drain = 0;
    bool thing = i >= 26;
    float sz = thing ? .45f : model_size((char)('A' + i));
    eye.pos = (Vector3){ 0, thing ? .55f : .30f + sz * .55f, thing ? 1.25f : .55f + sz * 1.85f }; eye.yaw = 0; eye.pitch = thing ? -.28f : -.08f; eye.fov = 42;
    nl = 0;
    add_light((Vector3){ -1.3f, 1.7f, 1.5f }, 6, (Vector3){ 2.7f, 1.9f, 1.15f });
    add_light((Vector3){ 1.7f, .7f, -.9f }, 5, (Vector3){ .5f, .8f, 1.7f });
    add_light((Vector3){ -1.6f, .5f, -1.0f }, 5, (Vector3){ 1.3f, .5f, .25f });
    push_lights(sh_world, time, 0); push_lights(sh_flesh, time, 0);
    float res[2] = { (float)rtw, (float)rth }; SetShaderValue(sh_flesh, GetShaderLocation(sh_flesh, "uRes"), res, SHADER_UNIFORM_VEC2);
    Camera3D cam = camera(); rlSetClipPlanes(.03, 90);
    static Mob m; m.alive = true; m.dur = 1; m.t = 1; m.attack = attack; m.ch = (char)('A' + i);
    BeginTextureMode(rt); ClearBackground(BLACK); BeginMode3D(cam);
    mat_world.maps[MATERIAL_MAP_DIFFUSE].texture = tex[T_FLOOR]; set_f(sh_world, "uBump", BUMP[T_FLOOR]); set_f(sh_world, "uWet", .3f);
    DrawMesh(plane, mat_world, MatrixIdentity());
    if (thing) model_item(i - 26, (Vector3){ 0, .001f, 0 }, yaw, time, 1);
    else if (i != 'P' - 'A') model_monster(m.ch, (Vector3){ 0 }, yaw, &m, time, 1);
    EndMode3D(); EndTextureMode();
    if (i == 'P' - 'A') {
        BeginTextureMode(rt2); ClearBackground(BLACK); DrawTextureRec(rt.texture, (Rectangle){ 0, 0, (float)rtw, -(float)rth }, (Vector2){ 0, 0 }, WHITE); EndTextureMode();
        BeginTextureMode(rt); BeginMode3D(cam); scene_copy = rt2.texture; model_monster('P', (Vector3){ 0 }, yaw, &m, time, 2); EndMode3D(); EndTextureMode();
    }
    finish(time, 0);
    W = keep;
}
