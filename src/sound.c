/*
 * sound.c - every sound is made here from arithmetic when the game starts; there are no recordings.
 *
 * Each monster cries the sound of its own letter: S hisses, R rattles, M hums, O howls "oh".
 * A voice is a buzz or a hiss pushed through three resonances, the way a throat does it.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"

bool sound_enabled;
#define SR 44100
#define VAR 3
static Sound fx[NSND][VAR], voice[26][2]; static Music amb; static unsigned char *amb_wav; static bool ready;
static uint32_t rs = 1;
static float rnd(void) { rs = rs * 1664525u + 1013904223u; return (float)(rs >> 8) / 8388608.f - 1; }      /* -1..1 */
static float cl(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

/* ------------------------------------------------------------------ building blocks */
typedef struct { float *s; int n; } Buf;
static Buf buf(float sec) { Buf b; b.n = (int)(sec * SR); b.s = calloc((size_t)b.n, sizeof(float)); return b; }
typedef struct { float y1, y2; } Res;
static float res(Res *r, float x, float f, float bw)        /* a two-pole resonance */
{
    float R = expf(-PI * bw / SR), c = 2 * R * cosf(2 * PI * f / SR), g = (1 - R) * sqrtf(1 + R * R - 2 * R * cosf(4 * PI * f / SR));
    float y = g * x + c * r->y1 - R * R * r->y2; r->y2 = r->y1; r->y1 = y; return y;
}
typedef struct { float z; } Lp;
static float lp(Lp *l, float x, float f) { float a = 1 - expf(-2 * PI * f / SR); return l->z += a * (x - l->z); }
static float env(float t, float a, float hold, float rel) { return t < a ? t / a : t < a + hold ? 1 : cl(1 - (t - a - hold) / rel); }

static void norm(Buf b, float peak)
{
    float m = 1e-6f; for (int i = 0; i < b.n; i++) m = fmaxf(m, fabsf(b.s[i]));
    for (int i = 0; i < b.n; i++) { b.s[i] *= peak / m; if (i > b.n - 400) b.s[i] *= (b.n - i) / 400.f; if (i < 60) b.s[i] *= i / 60.f; }
}
static void echo(Buf b, float mix)              /* a small stone room */
{
    static const float D[4] = { .0297f, .0411f, .0673f, .0931f };
    float *o = calloc((size_t)b.n, sizeof(float));
    for (int k = 0; k < 4; k++) { int d = (int)(D[k] * SR); float *y = calloc((size_t)b.n, sizeof(float)); Lp l = { 0 }; for (int i = 0; i < b.n; i++) { y[i] = b.s[i] + (i >= d ? lp(&l, y[i - d], 2600) * (.62f - k * .05f) : 0); o[i] += (y[i] - b.s[i]) * .5f; } free(y); }
    for (int i = 0; i < b.n; i++) b.s[i] += o[i] * mix;
    free(o);
}
static Wave wave(Buf b)
{
    int16_t *d = MemAlloc((unsigned)b.n * 2); for (int i = 0; i < b.n; i++) d[i] = (int16_t)(Clamp(b.s[i], -1, 1) * 32000);
    free(b.s); return (Wave){ (unsigned)b.n, SR, 16, 1, d };
}

/* a pitched or breathy cry: frequencies slide from the first value to the second */
typedef struct { float dur, f0, f1; float a1, a2, a3, b1, b2, b3; float noise, rasp, raspf, vib; float att, rel; int pulses; float gap; } Cry;
static Buf cry(Cry c, float pitch, float room)
{
    int reps = c.pulses > 0 ? c.pulses : 1; float each = c.dur, tot = reps * (each + c.gap) + .55f;
    Buf b = buf(tot); Res r[3] = { 0 }; Lp nl = { 0 }; float ph = 0, jit = 0, gp = 0, hp = 0;
    for (int p = 0; p < reps; p++) {
        int s0 = (int)((p * (each + c.gap)) * SR), n = (int)(each * SR); float lift = 1 + .06f * rnd();
        for (int i = 0; i < n + 1200 && s0 + i < b.n; i++) {
            float t = cl(i / (float)n), sec = i / (float)SR, e = env(sec, c.att, each - c.att - c.rel, c.rel); if (i >= n) e = 0;
            jit += (rnd() - jit) * .002f;
            float f = pitch * lift * (c.f0 + (c.f1 - c.f0) * t) * (1 + c.vib * sinf(2 * PI * 5.6f * sec) + jit * .8f);
            ph += f / SR; ph -= floorf(ph);
            /* the buzz of the cords: a soft opening and a snap shut, taken as a rate of change */
            float g = ph < .46f ? .5f - .5f * cosf(PI * ph / .46f) : ph < .60f ? cosf(PI * .5f * (ph - .46f) / .14f) : 0;
            float glot = (g - gp) * SR / f * .16f; gp = g;
            float src = glot * (1 - c.noise) + (rnd() - lp(&nl, rnd(), 900)) * c.noise * .9f;
            if (c.rasp > 0) src *= 1 - c.rasp * (.5f + .5f * sinf(2 * PI * c.raspf * sec + 2 * jit));
            src *= e;
            float y = res(&r[0], src, Lerp(c.a1, c.b1, t), 70 + c.a1 * .08f) * 3.2f + res(&r[1], src, Lerp(c.a2, c.b2, t), 90 + c.a2 * .06f) * 2.4f + res(&r[2], src, Lerp(c.a3, c.b3, t), 160 + c.a3 * .06f) * 1.6f;
            hp += (y - hp) * .009f; b.s[s0 + i] += tanhf((y - hp) * 2.0f);
        }
    }
    echo(b, room); norm(b, c.noise > .9f || c.f0 > 1500 ? .50f : .85f);
    return b;
}
/*                dur   f0   f1    from vowel           to vowel             hiss  rasp  Hz   vib   att   rel  reps gap */
static const Cry CRY[26] = {
    /* A aaargh   */ { .80f,  92,  70,  760, 1180, 2500,  640, 1050, 2400,  .25f, .55f, 27, .02f, .05f, .30f, 1, 0 },
    /* B b-b-beek */ { .055f, 2600, 3300, 2700, 4200, 6400, 3200, 4800, 7000, .10f, 0, 0, 0, .004f, .02f, 6, .045f },
    /* C caw-neigh*/ { .75f, 330, 190,  620, 1500, 2700,  520, 1200, 2500,  .20f, .45f, 13, .05f, .03f, .30f, 1, 0 },
    /* D draaagh  */ { 1.25f, 58,  40,  420, 900, 2100,   640, 1080, 2300,  .38f, .60f, 19, .01f, .09f, .55f, 1, 0 },
    /* E eee-oomp */ { .17f, 118, 86,   290, 900, 2300,   260, 700, 2100,   .05f, 0, 0, 0, .02f, .08f, 3, .10f },
    /* F fff-snap */ { .34f, 200, 200,  1500, 4200, 7200,  900, 3600, 6900, .97f, .20f, 31, 0, .16f, .03f, 1, 0 },
    /* G graaak   */ { .70f, 240, 420,  640, 1700, 2900,  900, 2100, 3300,  .28f, .50f, 38, .02f, .02f, .30f, 1, 0 },
    /* H hah hah  */ { .15f, 150, 118,  720, 1250, 2500,  640, 1100, 2400,  .45f, .25f, 33, 0, .02f, .07f, 3, .06f },
    /* I iiiih    */ { 1.10f, 640, 610,  320, 2500, 3400,  300, 2700, 3600, .60f, .15f, 7,  .012f, .30f, .60f, 1, 0 },
    /* J j-burble */ { .13f, 135, 185,  360, 1900, 2700,  560, 1150, 2400,  .22f, .55f, 24, 0, .02f, .05f, 6, .025f },
    /* K kee-kee  */ { .085f, 2050, 2350, 2200, 3900, 5600, 2500, 4300, 6000, .18f, .30f, 90, 0, .006f, .03f, 5, .045f },
    /* L la la la */ { .13f, 430, 560,  420, 1300, 2700,  820, 1350, 2800,  .06f, 0, 0, 0, .012f, .05f, 4, .03f },
    /* M mmmm-sss */ { 1.05f, 126, 112,  250, 1050, 2200,  260, 2600, 6200, .30f, .20f, 17, .015f, .10f, .40f, 1, 0 },
    /* N nnn-aah  */ { 1.15f, 520, 680,  280, 1500, 2600,  800, 1300, 2900, .05f, 0, 0, .030f, .15f, .50f, 1, 0 },
    /* O ohhh     */ { .85f, 104, 74,   480, 800, 2300,   420, 700, 2200,   .18f, .55f, 29, .01f, .04f, .30f, 1, 0 },
    /* P pfff     */ { .90f, 260, 210,  500, 1000, 2400,  380, 850, 2200,   .92f, .10f, 4, 0, .35f, .50f, 1, 0 },
    /* Q qua-ha   */ { .16f, 520, 360,  520, 900, 2500,   760, 1500, 2700,  .15f, .30f, 26, 0, .015f, .06f, 4, .05f },
    /* R rrrr     */ { .95f, 60, 60,    3600, 5600, 8200,  4000, 6000, 8600, .97f, .97f, 27, 0, .08f, .20f, 1, 0 },
    /* S sssss    */ { .95f, 200, 200,  4300, 6300, 8800,  4900, 6900, 9200, 1.0f, 0, 0, 0, .12f, .45f, 1, 0 },
    /* T turrgh   */ { 1.00f, 66,  48,  380, 760, 2000,   520, 880, 2100,   .22f, .60f, 21, .01f, .03f, .40f, 1, 0 },
    /* U uuu-hinny*/ { .95f, 300, 150,  340, 760, 2300,   300, 640, 2100,   .22f, .55f, 11, .03f, .03f, .45f, 1, 0 },
    /* V vaaah    */ { .95f, 170, 140,  300, 900, 2300,   760, 1200, 2500,  .55f, .10f, 60, .02f, .20f, .40f, 1, 0 },
    /* W wooo     */ { 1.40f, 330, 240,  310, 700, 2200,   430, 820, 2300,  .42f, .08f, 5, .035f, .40f, .70f, 1, 0 },
    /* X x-x-x    */ { .040f, 380, 260,  1700, 3400, 5600,  1100, 2800, 5000, .75f, 0, 0, 0, .002f, .02f, 9, .038f },
    /* Y yaaarh   */ { .95f, 150, 104,  300, 2100, 2900,  780, 1180, 2500,  .30f, .45f, 23, .02f, .03f, .40f, 1, 0 },
    /* Z zzzuh    */ { 1.20f, 88,  70,  280, 1450, 2500,  440, 900, 2300,   .30f, .35f, 47, .02f, .10f, .55f, 1, 0 },
};

/* ------------------------------------------------------------------ steps, blows, coins */
static void thump(Buf b, float at, float f0, float f1, float dec, float amp)
{ float ph = 0; for (int i = (int)(at * SR); i < b.n; i++) { float t = i / (float)SR - at; ph += (f1 + (f0 - f1) * expf(-t * 34)) / SR; b.s[i] += sinf(2 * PI * ph) * expf(-t / dec) * amp; if (t > dec * 8) break; } }
static void hiss(Buf b, float at, float f, float bw, float att, float dec, float amp)
{ Res r = { 0 }; for (int i = (int)(at * SR); i < b.n; i++) { float t = i / (float)SR - at; b.s[i] += res(&r, rnd(), f, bw) * 6 * (t < att ? t / att : expf(-(t - att) / dec)) * amp; if (t > att + dec * 8) break; } }
static void ding(Buf b, float at, float f, float dec, float amp)
{ static const float P[4] = { 1, 2.76f, 5.4f, 8.93f }; for (int i = (int)(at * SR); i < b.n; i++) { float t = i / (float)SR - at, s = 0; for (int k = 0; k < 4; k++) if (f * P[k] < 16000) s += sinf(2 * PI * f * P[k] * t) * expf(-t / dec * (1 + k * .8f)) / (1 + k); b.s[i] += s * amp * cl(t * 2000); if (t > dec * 7) break; } }

static Buf effect(int s, int v)
{
    Buf b; float q = 1 + .09f * (float)(v - 1), room = .35f;
    switch (s) {
    case SND_STEP: b = buf(.34f); thump(b, 0, 130 * q, 62, .030f, .8f); hiss(b, .004f, 900 * q, 900, .003f, .022f, .5f); hiss(b, .07f, 2300, 1800, .012f, .025f, .10f); room = .5f; break;
    case SND_SWING: b = buf(.35f); hiss(b, 0, 1000 * q, 900, .07f, .05f, .8f); break;
    case SND_MISS: b = buf(.40f); hiss(b, 0, 1500 * q, 1100, .085f, .045f, .8f); hiss(b, .05f, 700 * q, 500, .05f, .05f, .5f); break;
    case SND_HIT: b = buf(.50f); hiss(b, 0, 1800 * q, 2200, .001f, .016f, .9f); thump(b, .003f, 230 * q, 74, .070f, 1.0f); hiss(b, .012f, 520, 500, .004f, .045f, .8f); break;
    case SND_HURT: b = buf(.50f); thump(b, 0, 170 * q, 52, .11f, 1.1f); hiss(b, 0, 420 * q, 420, .003f, .06f, .9f); break;
    case SND_GOLD: b = buf(.95f); for (int i = 0; i < 9; i++) ding(b, .02f + i * .043f + .012f * rnd(), (2300 + 900 * fabsf(rnd())) * q, .075f, .35f); room = .25f; break;
    case SND_PICK: b = buf(.40f); hiss(b, 0, 1200 * q, 1300, .03f, .04f, .5f); thump(b, .05f, 330 * q, 210, .035f, .5f); break;
    case SND_DOOR: { b = buf(1.1f); Res r1 = { 0 }, r2 = { 0 }; float ph = 0, fr = 0;                /* a hinge that wants oil */
        for (int i = 0; i < (int)(.62f * SR); i++) { float t = i / (.62f * SR); fr += (rnd() - fr) * .0008f; ph += (46 + 62 * sinf(t * 2.6f) + fr * 260) * q / SR; float x = 0; if (ph >= 1) { ph -= 1; x = 9; } b.s[i] += (res(&r1, x, (760 + 330 * t) * q, 55) + .7f * res(&r2, x, (1720 + 420 * t) * q, 90)) * sinf(PI * t) * 1.6f; }
        thump(b, .60f, 120, 58, .07f, .9f); hiss(b, .60f, 600, 700, .002f, .03f, .5f); } break;
    case SND_STAIRS: b = buf(1.9f); for (int i = 0; i < 5; i++) { float a = 1 - i * .16f; thump(b, i * .235f, 120 - i * 6, 56, .034f, .9f * a); hiss(b, i * .235f, 800 - i * 60, 800, .003f, .026f, .5f * a); } room = .9f; break;
    case SND_ZAP: { b = buf(.95f); float p1 = 0, p2 = 0; for (int i = 0; i < (int)(.6f * SR); i++) { float t = i / (.6f * SR), f = (1500 * expf(-t * 2.6f) + 160) * q; p1 += f / SR; p2 += f * 1.507f / SR; b.s[i] += (sinf(2 * PI * p1 + 3.2f * sinf(2 * PI * p2)) * .6f + rnd() * .2f) * (1 - t) * (.7f + .3f * sinf(i * .012f)); } room = .6f; } break;
    case SND_DEATH: { b = buf(4.2f); static const float N[4] = { 55, 65.4f, 82.4f, 110 }; for (int i = 0; i < 4; i++) { ding(b, .02f + i * .004f, N[i] * 2, 1.3f / (1 + i * .2f), .5f); thump(b, 0, N[i], N[i] * .98f, .9f, .35f); } hiss(b, 0, 200, 260, .01f, .5f, .5f); room = .9f; } break;
    case SND_KILL: b = buf(.80f); thump(b, 0, 200 * q, 44, .13f, 1.0f); hiss(b, 0, 700 * q, 900, .002f, .07f, .9f); for (int i = 0; i < 7; i++) hiss(b, .06f + i * .045f + .02f * rnd(), 1500 + 900 * rnd(), 700, .002f, .012f, .35f); break;
    default: b = buf(1.5f); ding(b, 0, 392 * q, .35f, .35f); ding(b, .10f, 523.3f * q, .40f, .35f); ding(b, .20f, 784 * q, .50f, .35f); room = .7f; break;      /* SND_LEVEL */
    }
    echo(b, room); norm(b, s == SND_STEP ? .5f : s == SND_LEVEL ? .5f : .85f);
    return b;
}

/* ------------------------------------------------------------------ the air of the place: a half-minute that loops */
static Buf ambience(void)
{
    const float L = 32; Buf b = buf(L + 3); Lp a = { 0 }, c = { 0 }, d = { 0 }; Res r1 = { 0 }, r2 = { 0 };
    for (int i = 0; i < b.n; i++) {
        float t = i / (float)SR, w = 2 * PI / L, n = rnd();
        float low = lp(&a, lp(&c, n, 120), 90) * 9 * (.7f + .3f * sinf(3 * w * t));                                  /* the weight of the rock */
        float wind = (res(&r1, n, 300 + 110 * sinf(2 * w * t + 1), 60) + .6f * res(&r2, n, 520 + 160 * sinf(5 * w * t), 80)) * .95f * (.25f + .75f * powf(.5f + .5f * sinf(3 * w * t + 2), 2));
        float hum = (sinf(2 * PI * 41.25f * t) + .5f * sinf(2 * PI * 61.875f * t + .5f)) * .035f;
        b.s[i] = low + wind + hum + lp(&d, rnd(), 700) * .02f;
    }
    Buf q = buf(L + 3);                                                     /* drips, and something far off */
    for (int i = 0; i < 13; i++) { float at = 1 + (L - 3) * (.5f + .5f * rnd()), f = 900 + 700 * fabsf(rnd()); int s = (int)(at * SR); float ph = 0; for (int k = 0; k < 5200; k++) { float t = k / (float)SR; ph += f * (1 + 3.0f * t) / SR; q.s[s + k] += sinf(2 * PI * ph) * expf(-t * 42) * .22f * cl(k / 90.f) * (.4f + .6f * fabsf(rnd() * .02f + .7f)); } }
    for (int i = 0; i < 3; i++) { float at = 5 + i * 9.5f; ding(q, at, 170 + 40 * rnd(), .5f, .05f); thump(q, at + .02f, 90, 48, .16f, .11f); }
    echo(q, 1.6f); for (int i = 0; i < b.n; i++) b.s[i] += q.s[i]; free(q.s);
    int n = (int)(L * SR), x = 3 * SR; for (int i = 0; i < x; i++) { float t = i / (float)x; b.s[i] = b.s[i] * sqrtf(t) + b.s[n + i] * sqrtf(1 - t); } b.n = n;     /* the end folds into the beginning */
    float m = 1e-6f; for (int i = 0; i < n; i++) m = fmaxf(m, fabsf(b.s[i])); for (int i = 0; i < n; i++) b.s[i] *= .5f / m;
    return b;
}

static unsigned char *wav_bytes(Wave w, int *size)      /* a .wav file in memory, for the looping stream */
{
    uint32_t n = w.frameCount * 2, h[11] = { 0x46464952, 36 + n, 0x45564157, 0x20746d66, 16, 1 | 1 << 16, SR, SR * 2, 2 | 16 << 16, 0x61746164, n };
    unsigned char *o = malloc(44 + n); memcpy(o, h, 44); memcpy(o + 44, w.data, n); *size = (int)(44 + n); return o;
}

void sound_dump(const char *dir)                /* for listening to and measuring outside the game */
{
    char p[600]; static const char *N[NSND] = { "step", "swing", "hit", "miss", "hurt", "gold", "pick", "door", "stairs", "zap", "death", "kill", "level" };
    for (int i = 0; i < NSND; i++) { Wave w = wave(effect(i, 1)); snprintf(p, sizeof p, "%s/fx-%s.wav", dir, N[i]); ExportWave(w, p); UnloadWave(w); }
    for (int i = 0; i < 26; i++) { Wave w = wave(cry(CRY[i], 1, .45f)); snprintf(p, sizeof p, "%s/voice-%c.wav", dir, 'A' + i); ExportWave(w, p); UnloadWave(w); }
    Wave w = wave(ambience()); snprintf(p, sizeof p, "%s/ambience.wav", dir); ExportWave(w, p); UnloadWave(w);
}

void sound_init(void)
{
    InitAudioDevice(); if (!IsAudioDeviceReady()) return;
    for (int i = 0; i < NSND; i++) for (int v = 0; v < VAR; v++) { Wave w = wave(effect(i, v)); fx[i][v] = LoadSoundFromWave(w); UnloadWave(w); }
    for (int i = 0; i < 26; i++) for (int v = 0; v < 2; v++) { Wave w = wave(cry(CRY[i], v ? 1.09f : .96f, .45f)); voice[i][v] = LoadSoundFromWave(w); UnloadWave(w); }
    Wave w = wave(ambience()); int sz = 0; amb_wav = wav_bytes(w, &sz); UnloadWave(w);
    if (amb_wav) { amb = LoadMusicStreamFromMemory(".wav", amb_wav, sz); amb.looping = true; SetMusicVolume(amb, .5f); }
    ready = true;
}
static void play(Sound s, float vol, float pan) { SetSoundVolume(s, Clamp(vol, 0, 1)); SetSoundPan(s, Clamp(pan, -.85f, .85f)); PlaySound(s); }
void sound_play(int s, float vol, float pan) { if (ready && sound_enabled) play(fx[s][GetRandomValue(0, VAR - 1)], vol, pan); }
void sound_voice(char letter, float vol, float pan)
{ if (ready && sound_enabled && letter >= 'A' && letter <= 'Z') { Sound s = voice[letter - 'A'][GetRandomValue(0, 1)]; if (!IsSoundPlaying(s)) play(s, vol, pan); } }
void sound_ambience(bool on)
{ if (!ready || !amb.ctxData) return; if (on && sound_enabled) PlayMusicStream(amb); else StopMusicStream(amb); }

float sound_pan(float x, float y)               /* where a square lies: -1 left .. 1 right of the way he faces */
{ float dx = x - W.hx, dz = y - W.hy, d = hypotf(dx, dz); return d < .1f ? 0 : (dx * cosf(eye.yaw) + dz * sinf(eye.yaw)) / d * .7f; }

void sound_update(void)
{
    if (!ready) return;
    if (amb.ctxData) UpdateMusicStream(amb);
    /* now and then, something he can already see makes a noise */
    static double next; double now = GetTime();
    if (!sound_enabled || !W.have || now < next) return;
    if (next > 0) {
        int pick = -1, n = 0; for (int i = 0; i < MAXMOB; i++) if (W.mob[i].alive && !W.mob[i].spectral && hypotf(W.mob[i].x - W.hx, W.mob[i].y - W.hy) < 9 && GetRandomValue(0, n++) == 0) pick = i;
        if (pick >= 0) { const Mob *m = &W.mob[pick]; float d = hypotf(m->x - W.hx, m->y - W.hy); sound_voice(m->ch, .45f / (1 + d * .25f), sound_pan(m->x, m->y)); }
    }
    next = now + GetRandomValue(7, 16);
}
