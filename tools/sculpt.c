/*
 * sculpt.c - builds assets/models.bin: the letter monsters, the items and the hand.
 *
 *   cc -O2 -o sculpt tools/sculpt.c tools/creatures.c -lm -lpthread && ./sculpt assets/models.bin
 *
 * Each model is a handful of parts. A part is a list of shapes with materials,
 * joined with a smooth minimum, meshed with surface nets, then given normals,
 * colour, fur length and contact shading read straight from the shape field.
 */
#include <math.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sculpt.h"
#include "../src/glyphs.h"

typedef struct { float x, y, z; } v3;
typedef struct { float r, g, b, gloss, glow, fur; } Mat;
typedef struct { int type, op; float p[9]; float k; Mat m; } Shape;
typedef struct { int role, disp; float cell, amp, freq; v3 pv; Shape s[260]; int n; uint8_t *out; size_t len; } Part;
typedef struct { char name[8]; Part p[16]; int n; } Model;
static unsigned lidc; static float lidh, lidt; static int lidn;
static Model *M; static int nm; static Part *P; static Mat cm; static float ck = .03f; static int cop, cmir;
enum { S_ELL, S_CAP, S_BOX, S_RING };

/* ------------------------------------------------------------------ describing */
void begin(const char *name) { M = realloc(M, sizeof *M * (size_t)(nm + 1)); memset(&M[nm], 0, sizeof *M); snprintf(M[nm].name, 8, "%s", name); nm++; cmir = cop = 0; ck = .03f; lidc = 0; }
void part(int role, float cell, float x, float y, float z) { Model *m = &M[nm - 1]; P = &m->p[m->n++]; P->role = role; P->cell = cell; P->pv = (v3){ x, y, z }; cmir = cop = 0; ck = .03f; }
void disp(int k, float a, float f) { P->disp = k; P->amp = a; P->freq = f; }
void mat(unsigned c, float gl, float glow, float fur) { cm = (Mat){ powf((c >> 16 & 255) / 255.f, 1.25f), powf((c >> 8 & 255) / 255.f, 1.25f), powf((c & 255) / 255.f, 1.25f), gl, glow, fur }; }
void blend(float k) { ck = k; } void mirror(int on) { cmir = on; } void cut(void) { cop = 1; } void paint(void) { cop = 2; } void add(void) { cop = 0; }
static void put(int t, const float *p, int n)
{
    for (int i = 0; i <= cmir; i++) {
        if (P->n >= 260) { fprintf(stderr, "too many shapes in %s\n", M[nm - 1].name); exit(1); }
        Shape *s = &P->s[P->n++]; s->type = t; s->op = cop; s->k = ck; s->m = cm; memcpy(s->p, p, sizeof(float) * (size_t)n);
        if (i) { s->p[0] = -s->p[0]; if (t == S_CAP) s->p[4] = -s->p[4]; if (t == S_BOX) s->p[7] = -s->p[7]; }
    }
}
void ell(float x, float y, float z, float a, float b, float c) { put(S_ELL, (float[]){ x, y, z, a, b, c }, 6); }
void ball(float x, float y, float z, float r) { ell(x, y, z, r, r, r); }
void cap(float x0, float y0, float z0, float r0, float x1, float y1, float z1, float r1) { put(S_CAP, (float[]){ x0, y0, z0, r0, x1, y1, z1, r1 }, 8); }
void box(float x, float y, float z, float a, float b, float c, float r, float rot) { put(S_BOX, (float[]){ x, y, z, a, b, c, r, rot }, 8); }
void ring(float x, float y, float z, float R, float r, float ax) { put(S_RING, (float[]){ x, y, z, R, r, ax }, 6); }
float CX(float c) { return (c - 5.5f) * .075f; }
float RY(float r) { return 1 - r / 7; }
static bool same_run(const char *const *g, int q, int s, int c, int c0, int c1)
{
    if (s > c0 && g[q][s - 1] == '#') return false;
    if (c <= c1 && c < 11 && g[q][c] == '#') return false;
    for (int i = s; i < c; i++) if (g[q][i] != '#') return false;
    return true;
}
void letter(char ch, float depth, float swell, int r0, int r1, int c0, int c1)
{
    const char *const *g = GLYPH[ch - 'A']; float k = ck; ck = .042f;
#define DOT(r, c) ((r) >= r0 && (r) <= r1 && (c) >= c0 && (c) <= c1 && (c) < 11 && g[r][c] == '#')
    for (int r = r0; r <= r1; r++) for (int c = c0, s = -1; c <= c1 + 1; c++) {
        if (DOT(r, c) && s < 0) s = c;
        if (DOT(r, c) || s < 0) continue;
        /* the same run on the rows below makes one straight stroke; a run that shifts stays a step */
        int e = r; bool first = true;
#define SAME(q) same_run(g, q, s, c, c0, c1)
        if (r > r0 && SAME(r - 1)) first = false;
        while (first && e < r1 && SAME(e + 1)) e++;
        if (first) {
            float w = (c - s) * .0375f, d = depth * (1 + swell * sinf(r * 2.1f + s));
            box(CX((s + c) * .5f), RY((r + e + 1) * .5f), 0, w + .006f, (e - r + 1) * .0714f + .012f, d, fminf(.055f, d * .85f), 0);
        }
        /* where the stroke shifts, a web between the two rows keeps it from pinching off */
        if (r < r1 && !SAME(r + 1)) for (int a = s; a < c; a++) if (DOT(r + 1, a)) {
            int z = a; while (z + 1 < c && DOT(r + 1, z + 1)) z++;
            float w = (z - a + 1) * .0375f; box(CX((a + z + 1) * .5f), RY(r + 1), 0, w + .004f, .080f, depth * .96f, fminf(.05f, w), 0); a = z;
        }
        s = -1;
    }
    ck = k;
}
void lid(unsigned rgb, float droop, float tilt) { lidc = rgb; lidh = droop; lidt = tilt; lidn = 0; }
void eye(float x, float y, float z, float r, unsigned iris, float glow, int slit)
{
    part(R_EYE, r * .11f, x, y, z); blend(0);
    mat(glow > 0 ? iris : 0xf6f1e2, .95f, glow, 0); ball(x, y, z, r);
    paint();
    if (glow <= 0) { mat(iris, 1, 0, 0); ball(x, y, z + r, r * .72f); }
    mat(0x050505, 1, 0, 0); if (slit) ell(x, y, z + r, r * .16f, r * .75f, r * .5f); else ball(x, y, z + r, r * .42f);
    mat(0xffffff, 1, .5f, 0); ball(x - r * .30f, y + r * .36f, z + r * .88f, r * .17f);
    add();
    if (lidc) {             /* a heavy lid over the top of it */
        float a = lidt * (lidn++ & 1 ? 1 : -1), h = r * (1.5f - lidh * 2.2f);
        part(R_EXTRA, r * .12f, x, y, z); blend(r * .12f); mat(lidc, .35f, 0, 0); ball(x, y, z - r * .03f, r * 1.17f);
        cut(); box(x + sinf(a) * h, y - cosf(a) * h, z, r * 3, r * 1.5f, r * 3, .001f, a); add();
    }
}
void tooth(float x, float y, float z, float len, float r, float dx, float dy, float dz)
{ float l = sqrtf(dx * dx + dy * dy + dz * dz); cap(x, y, z, r, x + dx / l * len, y + dy / l * len, z + dz / l * len, r * .12f); }

/* ------------------------------------------------------------------ the field */
static float h3(int x, int y, int z) { uint32_t h = (uint32_t)(x * 374761393) + (uint32_t)(y * 668265263) + (uint32_t)(z * 1440662683); h = (h ^ (h >> 13)) * 1274126177u; return (float)((h ^ (h >> 16)) & 0xffff) / 65535.f; }
static float n3(float x, float y, float z)
{
    int a = (int)floorf(x), b = (int)floorf(y), c = (int)floorf(z); float u = x - a, v = y - b, w = z - c; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v); w = w * w * (3 - 2 * w);
#define L(p, q, t) ((p) + ((q) - (p)) * (t))
    return L(L(L(h3(a, b, c), h3(a + 1, b, c), u), L(h3(a, b + 1, c), h3(a + 1, b + 1, c), u), v), L(L(h3(a, b, c + 1), h3(a + 1, b, c + 1), u), L(h3(a, b + 1, c + 1), h3(a + 1, b + 1, c + 1), u), v), w);
}
static float worley(float x, float y, float z, float *edge)
{
    int a = (int)floorf(x), b = (int)floorf(y), c = (int)floorf(z); float d1 = 9, d2 = 9;
    for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) for (int k = -1; k <= 1; k++) {
        float px = a + i + .2f + .6f * h3(a + i, b + j, c + k) - x, py = b + j + .2f + .6f * h3(a + i + 57, b + j, c + k) - y, pz = c + k + .2f + .6f * h3(a + i, b + j + 91, c + k) - z;
        float d = sqrtf(px * px + py * py + pz * pz); if (d < d1) { d2 = d1; d1 = d; } else if (d < d2) d2 = d;
    }
    *edge = d2 - d1; return d1;
}
static float sd(const Shape *s, float x, float y, float z)
{
    const float *p = s->p; x -= p[0]; y -= p[1]; z -= p[2];
    switch (s->type) {
    case S_ELL: {
        float a = x / p[3], b = y / p[4], c = z / p[5], k0 = sqrtf(a * a + b * b + c * c); if (k0 < 1e-5f) return -fminf(p[3], fminf(p[4], p[5]));
        a /= p[3]; b /= p[4]; c /= p[5]; return k0 * (k0 - 1) / sqrtf(a * a + b * b + c * c);
    }
    case S_CAP: {
        float bx = p[4] - p[0], by = p[5] - p[1], bz = p[6] - p[2], l = bx * bx + by * by + bz * bz, h = l > 0 ? (x * bx + y * by + z * bz) / l : 0; h = fmaxf(0, fminf(1, h));
        x -= bx * h; y -= by * h; z -= bz * h; return sqrtf(x * x + y * y + z * z) - (p[3] + (p[7] - p[3]) * h);
    }
    case S_BOX: {
        float r = p[6]; if (p[7] != 0) { float c = cosf(p[7]), q = sinf(p[7]), t = x * c + y * q; y = -x * q + y * c; x = t; }
        float a = fabsf(x) - p[3] + r, b = fabsf(y) - p[4] + r, c = fabsf(z) - p[5] + r, u = fmaxf(a, 0), v = fmaxf(b, 0), w = fmaxf(c, 0);
        return sqrtf(u * u + v * v + w * w) + fminf(fmaxf(a, fmaxf(b, c)), 0) - r;
    }
    default: {
        if (p[5] > .5f) { float t = y; y = z; z = t; }
        float q = sqrtf(x * x + y * y) - p[3]; return sqrtf(q * q + z * z) - p[4];
    }
    }
}
static float field(const Part *q, float x, float y, float z, Mat *m)
{
    float d = 9; Mat a = { .5f, .5f, .5f, 0, 0, 0 };
    for (int i = 0; i < q->n; i++) {
        const Shape *s = &q->s[i]; float e = sd(s, x, y, z);
        if (s->op == 2) {
            if (!m) continue;
            float t = fmaxf(0, fminf(1, .5f - e / (fmaxf(s->k, .002f)))); if (t <= 0) continue;
            float *u = &a.r; const float *v = &s->m.r; for (int j = 0; j < 6; j++) u[j] += (v[j] - u[j]) * t; continue;
        }
        if (s->op == 1) {
            float k = fmaxf(s->k, .001f), h = fmaxf(0, fminf(1, .5f - .5f * (d + e) / k)); d = d + (-e - d) * h + k * h * (1 - h);
            if (m && e < .006f) { float *u = &a.r; const float *v = &s->m.r; float t = fminf(1, (.006f - e) / .008f); for (int j = 0; j < 6; j++) u[j] += (v[j] - u[j]) * t; }
            continue;
        }
        float k = fmaxf(s->k, .0005f), h = fmaxf(0, fminf(1, .5f + .5f * (d - e) / k));
        d = d + (e - d) * h - k * h * (1 - h);
        if (m) { float t = h * h * (3 - 2 * h); float *u = &a.r; const float *v = &s->m.r; for (int j = 0; j < 6; j++) u[j] += (v[j] - u[j]) * t; }
    }
    if (q->disp && fabsf(d) < .08f) {
        float f = q->freq, e, w = 0, tone = 1;
        switch (q->disp) {
        case D_SKIN: w = (n3(x * f, y * f, z * f) - .5f) * 1.2f + (n3(x * f * 2.3f, y * f * 2.3f, z * f * 2.3f) - .5f) * .7f; tone = .86f + .28f * n3(x * f * .6f, y * f * .6f, z * f * .6f + 9); break;
        case D_SCALE: { float c = worley(x * f, y * f, z * f, &e); w = -fminf(e * 2.2f, .9f) + .4f + c * .2f; tone = .72f + .42f * fminf(1, e * 2.4f); } break;
        case D_STONE: worley(x * f, y * f, z * f, &e); w = (n3(x * f * 2, y * f * 2, z * f * 2) - .5f) + (e < .07f ? .6f : 0); tone = (.75f + .4f * n3(x * f * 3, y * f * 3, z * f * 3)) * (e < .07f ? .6f : 1); break;
        case D_ICE: { float c = worley(x * f, y * f * .55f, z * f, &e); w = -c * .9f; tone = .85f + .3f * e; } break;
        case D_BARK: w = (n3(x * f * 2.2f, y * f * .45f, z * f * 2.2f) - .5f) * 1.6f; tone = .7f + .6f * n3(x * f * 2.2f, y * f * .45f, z * f * 2.2f); break;
        case D_CLOTH: w = sinf(x * f * 2.6f + n3(x * f * .5f, y * f * .5f, 3) * 6) * .7f; tone = .82f + .2f * sinf(x * f * 2.6f + n3(x * f * .5f, y * f * .5f, 3) * 6 + 2); break;
        case D_FEATHER: { float r = y * f, i = floorf(r), u = x * f * 1.1f + (((int)i & 1) ? .5f : 0); float v = r - i, a2 = fabsf(u - floorf(u) - .5f); float t = v + a2 * a2 * 1.6f; w = (t - .5f) * .9f; tone = .74f + .34f * (t > 1 ? .4f : t); } break;
        }
        d += w * q->amp;
        if (m) { m->r = 0; a.r *= tone; a.g *= tone; a.b *= tone; }
    }
    if (m) *m = a;
    return d;
}

/* ------------------------------------------------------------------ meshing */
static void bounds(const Part *q, v3 *lo, v3 *hi)
{
    *lo = (v3){ 9, 9, 9 }; *hi = (v3){ -9, -9, -9 };
    for (int i = 0; i < q->n; i++) if (q->s[i].op == 0) {
        const Shape *s = &q->s[i]; const float *p = s->p; float a[2][3], r[2]; int n = 1; memcpy(a[0], p, 12); r[0] = 0;
        float e[3] = { 0 };
        if (s->type == S_ELL) memcpy(e, p + 3, 12);
        else if (s->type == S_CAP) { n = 2; memcpy(a[1], p + 4, 12); r[0] = p[3]; r[1] = p[7]; }
        else if (s->type == S_BOX) { float c = fabsf(cosf(p[7])), q2 = fabsf(sinf(p[7])); e[0] = p[3] * c + p[4] * q2; e[1] = p[3] * q2 + p[4] * c; e[2] = p[5]; }
        else { e[0] = p[3] + p[4]; e[1] = p[5] > .5f ? p[4] : e[0]; e[2] = p[5] > .5f ? e[0] : p[4]; }
        for (int k = 0; k < n; k++) {
            float g = r[k] + s->k * .3f + q->amp + q->cell * 2;
            lo->x = fminf(lo->x, a[k][0] - e[0] - g); hi->x = fmaxf(hi->x, a[k][0] + e[0] + g); lo->y = fminf(lo->y, a[k][1] - e[1] - g); hi->y = fmaxf(hi->y, a[k][1] + e[1] + g);
            lo->z = fminf(lo->z, a[k][2] - e[2] - g); hi->z = fmaxf(hi->z, a[k][2] + e[2] + g);
        }
    }
}
static void put16(uint8_t **p, int v) { int16_t s = (int16_t)(v < -32767 ? -32767 : v > 32767 ? 32767 : v); memcpy(*p, &s, 2); *p += 2; }
static uint8_t u8(float v) { return (uint8_t)(v <= 0 ? 0 : v >= 1 ? 255 : v * 255 + .5f); }

static void mesh(Part *q)
{
    v3 lo, hi; bounds(q, &lo, &hi); float c = q->cell; int nx, ny, nz;
    for (;;) {
        nx = (int)((hi.x - lo.x) / c) + 2; ny = (int)((hi.y - lo.y) / c) + 2; nz = (int)((hi.z - lo.z) / c) + 2;
        size_t N = (size_t)nx * ny * nz; float *f = malloc(sizeof(float) * N); int *id = malloc(sizeof(int) * N);
        for (int k = 0; k < nz; k++) for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) f[(k * ny + j) * nx + i] = field(q, lo.x + i * c, lo.y + j * c, lo.z + k * c, NULL);
#define F(i, j, k) f[((k) * ny + (j)) * nx + (i)]
#define ID(i, j, k) id[((k) * ny + (j)) * nx + (i)]
        int nv = 0, cap_ = 4096, ni = 0, icap = 16384; v3 *v = malloc(sizeof(v3) * (size_t)cap_); uint16_t *ix = malloc(2 * (size_t)icap);
        for (int k = 0; k < nz - 1; k++) for (int j = 0; j < ny - 1; j++) for (int i = 0; i < nx - 1; i++) {
            float s[8]; int mask = 0; for (int e = 0; e < 8; e++) { s[e] = F(i + (e & 1), j + (e >> 1 & 1), k + (e >> 2)); if (s[e] < 0) mask |= 1 << e; }
            ID(i, j, k) = -1; if (mask == 0 || mask == 255) continue;
            v3 a = { 0 }; int n = 0;
            for (int e = 0; e < 8; e++) for (int b = 0; b < 3; b++) { int g = e | 1 << b; if (g == e || (s[e] < 0) == (s[g] < 0)) continue;
                float t = s[e] / (s[e] - s[g]); a.x += (e & 1) + (b == 0 ? t : 0); a.y += (e >> 1 & 1) + (b == 1 ? t : 0); a.z += (e >> 2) + (b == 2 ? t : 0); n++; }
            if (nv == cap_) v = realloc(v, sizeof(v3) * (size_t)(cap_ *= 2));
            v[nv] = (v3){ lo.x + (i + a.x / n) * c, lo.y + (j + a.y / n) * c, lo.z + (k + a.z / n) * c }; ID(i, j, k) = nv++;
        }
        if (nv > 65000) { free(f); free(id); free(v); free(ix); c *= 1.15f; continue; }
#define QUAD(a, b, d, e, flip) do { int A = a, B_ = b, C_ = d, D_ = e; if (A < 0 || B_ < 0 || C_ < 0 || D_ < 0) break; if (ni + 6 > icap) ix = realloc(ix, 2 * (size_t)(icap *= 2)); \
            if (flip) { int t = B_; B_ = D_; D_ = t; } ix[ni++] = (uint16_t)A; ix[ni++] = (uint16_t)B_; ix[ni++] = (uint16_t)C_; ix[ni++] = (uint16_t)A; ix[ni++] = (uint16_t)C_; ix[ni++] = (uint16_t)D_; } while (0)
        for (int k = 1; k < nz - 1; k++) for (int j = 1; j < ny - 1; j++) for (int i = 1; i < nx - 1; i++) {
            float o = F(i, j, k);
            if ((o < 0) != (F(i + 1, j, k) < 0)) QUAD(ID(i, j - 1, k - 1), ID(i, j, k - 1), ID(i, j, k), ID(i, j - 1, k), o >= 0);
            if ((o < 0) != (F(i, j + 1, k) < 0)) QUAD(ID(i - 1, j, k - 1), ID(i - 1, j, k), ID(i, j, k), ID(i, j, k - 1), o >= 0);
            if ((o < 0) != (F(i, j, k + 1) < 0)) QUAD(ID(i - 1, j - 1, k), ID(i, j - 1, k), ID(i, j, k), ID(i - 1, j, k), o >= 0);
        }
        q->len = 28 + (size_t)nv * 16 + (size_t)ni * 2 + (ni & 1 ? 2 : 0); q->out = calloc(1, q->len); uint8_t *w = q->out;
        int fur = 0; for (int i = 0; i < q->n; i++) if (q->s[i].m.fur > 0) fur = 1;
        int32_t hd[4] = { q->role, nv, ni, fur }; memcpy(w, hd, 16); memcpy(w + 16, &q->pv, 12); w += 28;
        for (int i = 0; i < nv; i++) {
            v3 p = v[i], n = { 0 }; float e = c * .35f, d = 0; Mat m;
            for (int it = 0; it < 4; it++) {
                d = field(q, p.x, p.y, p.z, NULL);
                n = (v3){ field(q, p.x + e, p.y, p.z, NULL) - field(q, p.x - e, p.y, p.z, NULL), field(q, p.x, p.y + e, p.z, NULL) - field(q, p.x, p.y - e, p.z, NULL), field(q, p.x, p.y, p.z + e, NULL) - field(q, p.x, p.y, p.z - e, NULL) };
                float l = sqrtf(n.x * n.x + n.y * n.y + n.z * n.z); if (l < 1e-7f) { n = (v3){ 0, 1, 0 }; break; } n.x /= l; n.y /= l; n.z /= l;
                float st = fmaxf(-c * .5f, fminf(c * .5f, d / fmaxf(.5f, l / (2 * e)))); if (it < 3) { p.x -= n.x * st; p.y -= n.y * st; p.z -= n.z * st; }
            }
            field(q, p.x, p.y, p.z, &m);
            float ao = 0, wt = 1, tot = 0; for (int a = 1; a <= 4; a++) { float r = .018f * a * a * .6f; ao += wt * fmaxf(0, fminf(1, field(q, p.x + n.x * r, p.y + n.y * r, p.z + n.z * r, NULL) / r)); tot += wt; wt *= .8f; }
            ao = .32f + .68f * ao / tot; if (m.glow > .3f) ao = 1;
            put16(&w, (int)lrintf(p.x * 16000)); put16(&w, (int)lrintf(p.y * 16000)); put16(&w, (int)lrintf(p.z * 16000));
            *w++ = (uint8_t)(int8_t)(n.x * 127); *w++ = (uint8_t)(int8_t)(n.y * 127); *w++ = (uint8_t)(int8_t)(n.z * 127);
            *w++ = u8(m.glow); *w++ = u8(m.gloss); *w++ = u8(m.r * ao); *w++ = u8(m.g * ao); *w++ = u8(m.b * ao); *w++ = u8(m.fur * 8); w++;
        }
        memcpy(w, ix, (size_t)ni * 2); free(f); free(id); free(v); free(ix); return;
    }
}
static int next_job; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static void *worker(void *a)
{
    (void)a;
    for (;;) {
        pthread_mutex_lock(&mu); int j = next_job++; pthread_mutex_unlock(&mu);
        for (int i = 0; i < nm; i++) { if (j < M[i].n) { mesh(&M[i].p[j]); j = -1; break; } j -= M[i].n; }
        if (j >= 0) return NULL;
    }
}
int main(int argc, char **argv)
{
    models();
    pthread_t t[8]; for (int i = 0; i < 8; i++) pthread_create(&t[i], NULL, worker, NULL);
    for (int i = 0; i < 8; i++) pthread_join(t[i], NULL);
    FILE *f = fopen(argc > 1 ? argv[1] : "models.bin", "wb"); int32_t h[2] = { 0x314d4652, nm }; fwrite(h, 4, 2, f); size_t tot = 0;
    for (int i = 0; i < nm; i++) {
        int32_t np = M[i].n; float ht = 1; fwrite(M[i].name, 1, 8, f); fwrite(&np, 4, 1, f); fwrite(&ht, 4, 1, f); int nv = 0;
        for (int k = 0; k < np; k++) { fwrite(M[i].p[k].out, 1, M[i].p[k].len, f); tot += M[i].p[k].len; int32_t v; memcpy(&v, M[i].p[k].out + 4, 4); nv += v; }
        printf("%s %d parts %d points\n", M[i].name, np, nv);
    }
    fclose(f); printf("%.1f MB\n", tot / 1e6); return 0;
}
