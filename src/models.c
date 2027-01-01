/* models.c - letter monsters, items and the hand: loading, posing, drawing. */
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "rlgl.h"
#include "glyphs.h"

bool models_blocks;             /* true: stand-in blocks instead of sculpted letters */
Texture2D scene_copy;

/* A model is a few rigid parts, each turning about a pivot. */
enum { R_BODY = 0, R_JAW, R_ARML, R_ARMR, R_TAIL, R_HEAD, R_EYE, R_EXTRA };
typedef struct { Mesh mesh; int role; Vector3 pivot; bool fur; } Part;
typedef struct { Part part[16]; int n; float height; } Model3;
static Model3 blocks[26], sculpt[26], items[NITEMS], hands[12];
static Material mat;
static int U_shell, U_fur, U_emis, U_flash, U_alpha, U_diss, U_style, U_bend;

typedef struct { float *v, *n, *t; unsigned char *c; int nv, cap; } MB;
static void mb_vert(MB *b, Vector3 p, Vector3 n, Color c, float em, float gl)
{
    if (b->nv == b->cap) {
        b->cap = b->cap ? b->cap * 2 : 1024;
        b->v = realloc(b->v, 12 * (size_t)b->cap); b->n = realloc(b->n, 12 * (size_t)b->cap);
        b->t = realloc(b->t, 8 * (size_t)b->cap); b->c = realloc(b->c, 4 * (size_t)b->cap);
    }
    int i = b->nv++;
    b->v[i * 3] = p.x; b->v[i * 3 + 1] = p.y; b->v[i * 3 + 2] = p.z; b->n[i * 3] = n.x; b->n[i * 3 + 1] = n.y; b->n[i * 3 + 2] = n.z;
    b->t[i * 2] = em; b->t[i * 2 + 1] = gl; b->c[i * 4] = c.r; b->c[i * 4 + 1] = c.g; b->c[i * 4 + 2] = c.b; b->c[i * 4 + 3] = 0;
}
static Mesh mb_mesh(MB *b)
{
    Mesh m = { 0 }; m.vertexCount = b->nv; m.triangleCount = b->nv / 3;
    m.vertices = b->v; m.normals = b->n; m.texcoords = b->t; m.colors = b->c; UploadMesh(&m, false);
    memset(b, 0, sizeof *b);
    return m;
}
static void mb_box(MB *b, Vector3 lo, Vector3 hi, Color c, float em, float gl, int skip)
{
    static const float F[6][4][3] = {
        { { 1, 0, 1 }, { 1, 0, 0 }, { 1, 1, 0 }, { 1, 1, 1 } }, { { 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 1 }, { 0, 1, 0 } },
        { { 0, 1, 1 }, { 1, 1, 1 }, { 1, 1, 0 }, { 0, 1, 0 } }, { { 0, 0, 0 }, { 1, 0, 0 }, { 1, 0, 1 }, { 0, 0, 1 } },
        { { 0, 0, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 0, 1, 1 } }, { { 1, 0, 0 }, { 0, 0, 0 }, { 0, 1, 0 }, { 1, 1, 0 } } };
    static const Vector3 N[6] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
    static const int I[6] = { 0, 1, 2, 0, 2, 3 };
    for (int f = 0; f < 6; f++) if (!(skip >> f & 1)) for (int i = 0; i < 6; i++) {
        const float *q = F[f][I[i]];
        mb_vert(b, (Vector3){ Lerp(lo.x, hi.x, q[0]), Lerp(lo.y, hi.y, q[1]), Lerp(lo.z, hi.z, q[2]) }, N[f], c, em, gl);
    }
}

/* The raw terminal dots as blocks: the day-one placeholder. */
static void make_block(int L)
{
    MB b = { 0 }; const float W1 = .075f, H1 = 1 / 7.f;
#define ON(r, c) ((r) >= 0 && (r) < 7 && (c) >= 0 && (c) < 11 && GLYPH[L][r][c] == '#')
    for (int r = 0; r < 7; r++) for (int c = 0; c < 11; c++) if (ON(r, c)) {
        int skip = ON(r, c + 1) | ON(r, c - 1) << 1 | ON(r - 1, c) << 2 | ON(r + 1, c) << 3;
        float k = .8f + .2f * (float)((r * 3 + c * 5) % 4) / 3;
        mb_box(&b, (Vector3){ (c - 5.5f) * W1 + .002f, (6 - r) * H1 + .002f, -.085f }, (Vector3){ (c - 4.5f) * W1 - .002f, (7 - r) * H1 - .002f, .085f },
               (Color){ (unsigned char)(60 * k), (unsigned char)(215 * k), (unsigned char)(120 * k), 255 }, .22f, .3f, skip);
    }
    blocks[L].part[0] = (Part){ mb_mesh(&b), R_BODY, { 0 }, false }; blocks[L].n = 1; blocks[L].height = 1;
}

/* models.bin, written by tools/sculpt: a flat list of named models. */
static Model3 *slot(const char *name)
{
    if (!strncmp(name, "mon", 3)) return &sculpt[name[3] - 'A'];
    if (!strncmp(name, "item", 4)) return &items[atoi(name + 4) % NITEMS];
    if (!strncmp(name, "hand", 4)) return &hands[atoi(name + 4) % 12];
    return NULL;
}
static bool load_bin(const char *path)
{
    int len = 0; unsigned char *d = LoadFileData(path, &len), *p = d; if (!d) return false;
    int32_t h[2]; memcpy(h, p, 8); p += 8;
    if (h[0] != 0x314d4652) { UnloadFileData(d); return false; }
    for (int i = 0; i < h[1]; i++) {
        char name[8]; int32_t np; float ht; memcpy(name, p, 8); memcpy(&np, p + 8, 4); memcpy(&ht, p + 12, 4); p += 16;
        Model3 *m = slot(name);
        for (int k = 0; k < np; k++) {
            int32_t hd[4]; float pv[3]; memcpy(hd, p, 16); memcpy(pv, p + 16, 12); p += 28;
            int nv = hd[1], ni = hd[2]; Mesh q = { 0 };
            q.vertexCount = nv; q.triangleCount = ni / 3;
            q.vertices = MemAlloc((unsigned)nv * 12); q.normals = MemAlloc((unsigned)nv * 12); q.texcoords = MemAlloc((unsigned)nv * 8);
            q.colors = MemAlloc((unsigned)nv * 4); q.indices = MemAlloc((unsigned)ni * 2);
            /* 16-bit positions over [-2,2], signed bytes for normals, bytes for the rest */
            for (int v = 0; v < nv; v++, p += 16) {
                int16_t c[3]; int8_t n[3]; memcpy(c, p, 6); memcpy(n, p + 6, 3);
                for (int a = 0; a < 3; a++) { q.vertices[v * 3 + a] = c[a] / 16000.f; q.normals[v * 3 + a] = n[a] / 127.f; }
                q.texcoords[v * 2] = p[9] / 255.f; q.texcoords[v * 2 + 1] = p[10] / 255.f;
                memcpy(&q.colors[v * 4], p + 11, 4);
            }
            memcpy(q.indices, p, (size_t)ni * 2); p += ni * 2; if (ni & 1) p += 2;
            if (m && m->n < 16) { UploadMesh(&q, false); m->part[m->n++] = (Part){ q, hd[0], { pv[0], pv[1], pv[2] }, hd[3] != 0 }; m->height = ht; }
            else UnloadMesh(q);
        }
    }
    UnloadFileData(d);
    return true;
}

static void stand_in_items(void)
{
    /* plain shapes until models.bin has the sculpted ones */
    for (int i = 0; i < NITEMS; i++) if (!items[i].n) {
        MB b = { 0 }; Color c[NITEMS] = { GOLD, PURPLE, BEIGE, BROWN, LIGHTGRAY, GRAY, YELLOW, DARKBROWN, GOLD, MAROON, SKYBLUE, MAGENTA };
        mb_box(&b, (Vector3){ -.12f, 0, -.12f }, (Vector3){ .12f, .24f, .12f }, c[i], .1f, .4f, 0);
        items[i].part[0] = (Part){ mb_mesh(&b), R_BODY, { 0 }, false }; items[i].n = 1; items[i].height = .25f;
    }
    for (int i = 0; i < 12; i++) if (!hands[i].n) {
        MB b = { 0 };
        mb_box(&b, (Vector3){ -.05f, -.3f, -.05f }, (Vector3){ .05f, .05f, .05f }, BROWN, 0, .2f, 0);
        mb_box(&b, (Vector3){ -.015f, .05f, -.015f }, (Vector3){ .015f, .5f, .015f }, LIGHTGRAY, 0, .8f, 0);
        hands[i].part[0] = (Part){ mb_mesh(&b), R_BODY, { 0 }, false }; hands[i].n = 1;
    }
}

void models_init(void)
{
    char p[1100];
    mat = LoadMaterialDefault(); mat.shader = sh_flesh;
    U_shell = GetShaderLocation(sh_flesh, "uShell"); U_fur = GetShaderLocation(sh_flesh, "uFur"); U_emis = GetShaderLocation(sh_flesh, "uEmis");
    U_flash = GetShaderLocation(sh_flesh, "uFlash"); U_alpha = GetShaderLocation(sh_flesh, "uAlpha"); U_diss = GetShaderLocation(sh_flesh, "uDissolve");
    U_style = GetShaderLocation(sh_flesh, "uStyle"); U_bend = GetShaderLocation(sh_flesh, "uBend");
    for (int i = 0; i < 26; i++) make_block(i);
    snprintf(p, sizeof p, "%sassets/models.bin", GetApplicationDirectory());
    if (!FileExists(p)) snprintf(p, sizeof p, "%s../Resources/assets/models.bin", GetApplicationDirectory());
    if (FileExists(p)) load_bin(p);
    stand_in_items();
}

static void uf(int loc, float v) { SetShaderValue(sh_flesh, loc, &v, SHADER_UNIFORM_FLOAT); }

static void draw(const Model3 *m, const Matrix *pose, Matrix world, bool fur)
{
    uf(U_shell, 0);
    for (int i = 0; i < m->n; i++) DrawMesh(m->part[i].mesh, mat, MatrixMultiply(pose[i], world));
    if (!fur) return;
    for (int i = 0; i < m->n; i++) if (m->part[i].fur) for (int s = 1; s <= 14; s++) {
        uf(U_shell, (float)s / 14); DrawMesh(m->part[i].mesh, mat, MatrixMultiply(pose[i], world));
    }
    uf(U_shell, 0);
}

static Matrix about(Vector3 pv, Matrix r)
{ return MatrixMultiply(MatrixTranslate(-pv.x, -pv.y, -pv.z), MatrixMultiply(r, MatrixTranslate(pv.x, pv.y, pv.z))); }

/*            A    B    C    D    E    F    G    H    I    J    K    L    M    N    O    P    Q    R    S    T    U    V    W    X    Y    Z */
static const float SIZE[26] = {
             .82f,.46f,.92f,1.02f,.72f,.80f,.98f,.66f,.86f,1.0f,.52f,.52f,.92f,.74f,.76f,.90f,.84f,.60f,.44f,.99f,.90f,.92f,.90f,.80f,.94f,.84f };
/* how each one holds itself: hover height, bob, sway, speed */
static void habit(char ch, float *hover, float *bob, float *sway, float *spd)
{
    *hover = 0; *bob = .012f; *sway = .03f; *spd = 2.2f;
    switch (ch) {
    case 'B': *hover = .42f; *bob = .10f; *spd = 7; *sway = .16f; break;
    case 'K': *hover = .38f; *bob = .06f; *spd = 6; *sway = .08f; break;
    case 'G': *hover = .03f; *bob = .02f; break;
    case 'P': *hover = .05f; *bob = .04f; *sway = .06f; *spd = 1.4f; break;
    case 'W': *hover = .08f; *bob = .05f; *sway = .08f; *spd = 1.5f; break;
    case 'S': *sway = .09f; *spd = 3; break;
    case 'R': *sway = .05f; *spd = 3; break;
    case 'N': *bob = .05f; *sway = .10f; *spd = 3.4f; break;
    case 'L': *bob = .04f; *spd = 4; break;
    case 'Z': *sway = .11f; *spd = 1.2f; break;
    case 'T': *sway = .035f; *spd = 1.3f; break;
    case 'F': *sway = .05f; *spd = 1.1f; break;
    case 'I': *sway = 0; *bob = 0; break;
    case 'X': *sway = .06f; *spd = 9; *bob = .01f; break;
    }
}

float model_size(char ch)
{ float h, b, w, p; habit(ch, &h, &b, &w, &p); return SIZE[ch - 'A'] * 1.1f + h; }

void model_monster(char ch, Vector3 pos, float yaw, const Mob *m, float time, float alpha)
{
    int L = ch - 'A'; if (L < 0 || L > 25) return;
    bool block = models_blocks || !sculpt[L].n; const Model3 *md = block ? &blocks[L] : &sculpt[L];
    if (ch == 'P' && !m->spectral && !block && alpha < 1.5f) return;    /* the phantom has its own pass */
    float hover, bob, sway, spd, t = time + m->phase, s = SIZE[L];
    habit(ch, &hover, &bob, &sway, &spd);
    float atk = m->attack > 0 ? sinf((1 - m->attack) * PI) : 0;         /* 0..1..0 */
    float walk = m->dur > 0 && m->t < m->dur ? sinf(m->t / m->dur * PI) : 0;
    float y = hover + bob * (.5f + .5f * sinf(t * spd));
    if (!hover) y += walk * .05f * (ch == 'N' || ch == 'L' ? 2 : 1);
    Matrix pose[16]; for (int i = 0; i < 16; i++) pose[i] = MatrixIdentity();
    for (int i = 0; i < md->n; i++) {
        const Part *p = &md->part[i]; float a = 0;
        switch (p->role) {
        case R_JAW: a = .10f + .07f * sinf(t * 1.7f) + atk * .75f; pose[i] = about(p->pivot, MatrixRotateX(a)); break;
        case R_ARML: case R_ARMR: {
            float d = p->role == R_ARML ? 1.f : -1.f;
            if (ch == 'B' || ch == 'K' || ch == 'G') { a = sinf(t * (ch == 'B' ? 16 : ch == 'K' ? 13 : 5)) * (ch == 'G' ? .3f : .65f); pose[i] = about(p->pivot, MatrixRotateY(d * a)); }
            else pose[i] = about(p->pivot, MatrixMultiply(MatrixRotateX(-atk * 1.1f - .10f * sinf(t * 2 + d)), MatrixRotateZ(d * (.07f * sinf(t * 1.6f) + walk * .2f))));
        } break;
        case R_TAIL: a = .22f * sinf(t * (ch == 'R' ? 24 : 2.6f)); pose[i] = about(p->pivot, MatrixRotateY(a)); break;
        case R_HEAD: pose[i] = about(p->pivot, MatrixMultiply(MatrixRotateX(.05f * sinf(t * 1.9f) + atk * .35f), MatrixRotateY(.12f * sinf(t * .9f)))); break;
        case R_EYE: pose[i] = about(p->pivot, MatrixMultiply(MatrixRotateX(.18f * sinf(t * .7f)), MatrixRotateY(.3f * sinf(t * 1.1f + sinf(t * .4f) * 3)))); break;
        }
    }
    float squash = 1 + .015f * sinf(t * 2) - m->hurt * .10f + atk * .06f;
    if (m->dying > 0) { squash *= .25f + .75f * m->dying; }
    Matrix w = MatrixScale(s / sqrtf(squash), s * squash, s / sqrtf(squash));
    float lean = atk * .38f - m->hurt * .30f;
    w = MatrixMultiply(w, MatrixRotateX(lean));
    if (ch == 'B') w = MatrixMultiply(w, MatrixRotateZ(.25f * sinf(t * 2.3f)));
    w = MatrixMultiply(w, MatrixRotateY(yaw));
    float fx = sinf(yaw), fz = cosf(yaw), lunge = atk * .22f - m->hurt * .08f;
    if (ch == 'B') { pos.x += .10f * sinf(t * 1.9f); pos.z += .10f * cosf(t * 1.4f); }
    w = MatrixMultiply(w, MatrixTranslate(pos.x + fx * lunge, y, pos.z + fz * lunge));
    float bend[4] = { sway * sinf(t * spd * .5f), atk * .10f, ch == 'W' || ch == 'P' ? .05f : .008f, ch == 'S' ? .05f : ch == 'W' || ch == 'P' ? .035f : 0 };
    SetShaderValue(sh_flesh, U_bend, bend, SHADER_UNIFORM_VEC4);
    int style = m->spectral ? 1 : ch == 'P' && alpha > 1.5f ? 2 : 0;
    SetShaderValue(sh_flesh, U_style, &style, SHADER_UNIFORM_INT);
    uf(U_fur, 1); uf(U_emis, atk * .8f + .15f * sinf(t * 3)); uf(U_flash, m->hurt); uf(U_alpha, 1);
    uf(U_diss, m->dying > 0 ? (1 - m->dying) * 1.05f : m->appear > .02f ? m->appear * .8f : 0);
    if (style == 2) mat.maps[MATERIAL_MAP_SPECULAR].texture = scene_copy;
    draw(md, pose, w, !block && style == 0);
    style = 0; SetShaderValue(sh_flesh, U_style, &style, SHADER_UNIFORM_INT); uf(U_diss, 0); uf(U_flash, 0);
}

void model_item(int it, Vector3 pos, float spin, float time, float scale)
{
    const Model3 *md = &items[it]; Matrix pose[16]; for (int i = 0; i < 16; i++) pose[i] = MatrixIdentity();
    float z[4] = { 0 }; int st = 0;
    bool fixed = it == ITEM_STAIRS || it == ITEM_TRAP || it == ITEM_GOLD;
    float y = fixed ? 0 : pos.y + .05f + .025f * sinf(time * 1.8f + spin);
    if (it == ITEM_STAIRS && W.have) spin = atan2f(eye.pos.x - pos.x, eye.pos.z - pos.z);
    else if (it == ITEM_TRAP && W.have) spin = 0;
    else if (it == ITEM_GOLD && pos.y <= 0) spin = pos.x * 1.7f + pos.z;
    if (it == ITEM_GOLD && pos.y > 0) y = pos.y;
    SetShaderValue(sh_flesh, U_bend, z, SHADER_UNIFORM_VEC4); SetShaderValue(sh_flesh, U_style, &st, SHADER_UNIFORM_INT);
    uf(U_fur, 0); uf(U_emis, .25f * sinf(time * 2.2f)); uf(U_flash, 0); uf(U_alpha, 1); uf(U_diss, 0);
    draw(md, pose, MatrixMultiply(MatrixScale(scale, scale, scale), MatrixMultiply(MatrixRotateY(spin), MatrixTranslate(pos.x, y, pos.z))), false);
}

void model_hand(int weapon, float time)
{
    int i = weapon >= 0 && weapon < 9 ? weapon : weapon == 100 ? 10 : 9;
    const Model3 *md = &hands[i]; Matrix pose[16]; for (int k = 0; k < 16; k++) pose[k] = MatrixIdentity();
    float z[4] = { 0 }; int st = 0, nl0 = 1;
    Vector3 e = { 0, 0, 0 }, t = { -.35f, .32f, .10f }, tc = Vector3Scale((Vector3){ 2.0f, 1.55f, 1.08f }, W.glow > .5f ? 1.35f : 1.05f);
    SetShaderValue(sh_flesh, GetShaderLocation(sh_flesh, "uEye"), &e, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh_flesh, GetShaderLocation(sh_flesh, "uTorch"), &t, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh_flesh, GetShaderLocation(sh_flesh, "uTorchCol"), &tc, SHADER_UNIFORM_VEC3);
    float l4[4] = { .6f, .5f, -.1f, 3 }, lc[3] = { .5f, .55f, .8f };
    SetShaderValueV(sh_flesh, GetShaderLocation(sh_flesh, "uL"), l4, SHADER_UNIFORM_VEC4, 1);
    SetShaderValueV(sh_flesh, GetShaderLocation(sh_flesh, "uLC"), lc, SHADER_UNIFORM_VEC3, 1);
    SetShaderValue(sh_flesh, GetShaderLocation(sh_flesh, "uNL"), &nl0, SHADER_UNIFORM_INT);
    uf(GetShaderLocation(sh_flesh, "uGlow"), 0);
    SetShaderValue(sh_flesh, U_bend, z, SHADER_UNIFORM_VEC4); SetShaderValue(sh_flesh, U_style, &st, SHADER_UNIFORM_INT);
    uf(U_fur, 0); uf(U_emis, 0); uf(U_flash, 0); uf(U_alpha, 1); uf(U_diss, 0);
    float s = W.swing > 0 ? 1 - W.swing : 1, arc = W.swing > 0 ? sinf(powf(s, .6f) * PI) : 0;
    float mv = world_moving() ? 1.f : .25f, b = sinf(time * (world_moving() ? 9 : 1.6f));
    bool bow = i == 2;
    float sc = i == 0 ? .82f : i == 8 || i == 5 ? .80f : .92f;
    Matrix m = MatrixMultiply(MatrixScale(sc, sc, sc), MatrixMultiply(MatrixRotateZ(bow ? .12f : .30f + arc * .55f), MatrixRotateX(-.42f - arc * 1.15f)));
    m = MatrixMultiply(m, MatrixRotateY(.32f + arc * .75f));
    m = MatrixMultiply(m, MatrixTranslate(.335f - arc * .28f + b * .006f * mv, -.185f + fabsf(b) * .010f * mv + arc * .10f, -.52f - arc * .16f));
    draw(md, pose, m, false);
}
