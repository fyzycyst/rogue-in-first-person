/*
 * creatures.c - the 26 letter monsters, the items, and the hero's hand.
 *
 * Every monster starts from its own DEC capital: each run of terminal dots
 * becomes a rounded slab, so the stair-step of the screen survives as ridges.
 * Then the creature is modelled onto the letter, facing +z.
 */
#include <math.h>
#include <stdio.h>
#include "sculpt.h"

#define BODY .0125f
#define FINE .0065f
#define C CX
#define R RY

static void teeth_row(float x0, float x1, float y, float z, int n, float len, float r, float dy, float bow)
{
    for (int i = 0; i < n; i++) {
        float t = n > 1 ? i / (float)(n - 1) : .5f, u = t * 2 - 1;
        tooth(x0 + (x1 - x0) * t, y, z - bow * u * u, len * (.75f + .5f * ((i * 7) % 5) / 4.f), r, .10f * u, dy, .12f);
    }
}

static void A_aquator(void)
{
    begin("monA"); part(R_BODY, BODY, 0, 0, 0); disp(D_STONE, .007f, 9);
    mat(0x64808a, .85f, 0, 0); letter('A', .115f, .10f, 0, 6, 0, 10);
    blend(.05f); ell(0, .93f, .02f, .135f, .10f, .12f);                     /* domed brow */
    mat(0x4c6a74, .9f, 0, 0); mirror(1);
    ell(.30f, .03f, .05f, .10f, .05f, .13f); cap(.30f, .03f, .12f, .03f, .33f, .015f, .20f, .015f); cap(.26f, .03f, .12f, .03f, .25f, .015f, .20f, .015f);
    mirror(0); mat(0x35505a, .95f, 0, 0); blend(.03f);
    cut(); ell(0, .335f, .13f, .17f, .062f, .10f); add();                   /* the crossbar is the mouth */
    mat(0x74939c, .9f, 0, 0); blend(.03f); cap(-.17f, .41f, .10f, .030f, .17f, .41f, .10f, .030f); cap(-.17f, .262f, .10f, .028f, .17f, .262f, .10f, .028f);
    paint(); blend(.05f); mat(0xb2561e, .7f, 0, 0);                          /* rust sweat */
    ell(-.10f, .24f, .10f, .035f, .09f, .10f); ell(.08f, .25f, .10f, .03f, .07f, .10f); ell(.15f, .33f, .12f, .03f, .06f, .08f); ell(-.27f, .16f, .10f, .035f, .13f, .08f); ell(.27f, .20f, .10f, .03f, .11f, .08f);
    ell(0, .335f, .06f, .15f, .05f, .07f); add();
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xc4621f, .95f, .06f, 0);
    float dx[] = { -.13f, -.055f, .03f, .10f }, dl[] = { .13f, .07f, .16f, .09f };
    for (int i = 0; i < 4; i++) { cap(dx[i], .255f, .105f, .013f, dx[i], .255f - dl[i], .100f, .006f); ball(dx[i], .245f - dl[i], .100f, .014f); }
    mat(0xd8cfb0, .6f, 0, 0); teeth_row(-.14f, .14f, .385f, .10f, 8, .055f, .013f, -1, .01f); teeth_row(-.12f, .12f, .285f, .10f, 7, .045f, .012f, 1, .01f);
    lid(0x4c6a74, .34f, .30f); eye(-.062f, .80f, .115f, .050f, 0x9fb23a, 0, 1); eye(.062f, .80f, .115f, .050f, 0x9fb23a, 0, 1);
}

static void B_bat(void)
{
    begin("monB"); part(R_BODY, BODY, 0, 0, 0); disp(D_SKIN, .004f, 20);
    mat(0x5a3c34, .1f, 0, .030f); letter('B', .10f, .1f, 0, 6, 0, 3); blend(.06f); ell(C(2.3f), .72f, .04f, .115f, .16f, .12f);
    mat(0x5a3c34, .1f, 0, 0); cap(C(1.5f), .92f, 0, .045f, C(.8f), 1.12f, .02f, .012f); cap(C(3.2f), .92f, 0, .045f, C(3.9f), 1.12f, .02f, .012f);
    paint(); blend(.03f); mat(0xb06a60, .3f, 0, 0); ell(C(1.1f), 1.02f, .05f, .022f, .06f, .03f); ell(C(3.6f), 1.02f, .05f, .022f, .06f, .03f); ell(C(2.3f), .665f, .15f, .06f, .05f, .05f); add();
    mat(0x3a1512, .8f, 0, 0); blend(.01f); cut(); ell(C(2.3f), .615f, .155f, .05f, .022f, .05f); add();
    for (int w = 0; w < 2; w++) {                                           /* the two bowls are the wings */
        float y1 = w ? R(3.1f) : R(0), y0 = w ? R(7) : R(3.9f), ym = (y0 + y1) / 2, x0 = C(3), x1 = C(9.3f);
        part(w ? R_ARMR : R_ARML, BODY, x0, ym, 0); disp(D_CLOTH, .004f, 16); blend(.02f);
        mat(0x8a5044, .35f, 0, 0); box((x0 + x1) / 2, ym, 0, (x1 - x0) / 2, (y1 - y0) / 2 - .03f, .016f, .015f, 0);
        mat(0x4a2c26, .3f, 0, 0); letter('B', .055f, 0, w ? 3 : 0, w ? 6 : 3, 3, 9);
        cap(x0, ym, .02f, .02f, x1 - .04f, y1 - .06f, .03f, .012f); cap(x0, ym, .02f, .02f, x1 - .01f, ym, .03f, .012f); cap(x0, ym, .02f, .02f, x1 - .06f, y0 + .06f, .03f, .012f);
        mat(0xd8cdb4, .6f, 0, 0); blend(.01f); tooth(x1 - .05f, w ? y0 + .05f : y1 - .05f, .02f, .10f, .018f, .8f, w ? -.6f : .6f, .2f);
    }
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xf0e8d0, .8f, 0, 0); tooth(C(1.9f), .625f, .15f, .05f, .011f, 0, -1, .1f); tooth(C(2.7f), .625f, .15f, .05f, .011f, 0, -1, .1f);
    eye(C(1.65f), .775f, .135f, .036f, 0xff4a20, .75f, 1); eye(C(2.95f), .775f, .135f, .036f, 0xff4a20, .75f, 1);
}

static void C_centaur(void)
{
    begin("monC"); part(R_BODY, BODY, 0, 0, 0); disp(D_SKIN, .003f, 16);
    mat(0x8e5a32, .2f, 0, .010f); letter('C', .125f, .08f, 0, 6, 0, 9); blend(.07f); ell(C(2.0f), .50f, 0, .12f, .24f, .15f);
    mat(0x8e5a32, .2f, 0, 0); cap(C(7.5f), .15f, .06f, .055f, C(8.7f), .06f, .10f, .042f); cap(C(6.2f), .08f, -.05f, .05f, C(7.4f), .02f, -.05f, .04f);
    mat(0x2a211c, .7f, 0, 0); blend(.012f); cap(C(8.7f), .05f, .10f, .05f, C(8.9f), .005f, .11f, .056f); cap(C(3.3f), .05f, .08f, .055f, C(3.3f), -.01f, .09f, .062f); cap(C(5.0f), .04f, -.07f, .05f, C(5.0f), -.01f, -.07f, .055f);
    paint(); blend(.08f); mat(0xe2cfae, .2f, 0, .010f); ell(C(4.6f), .10f, .12f, .14f, .06f, .08f); add();
    /* the archer, rising from the upper end of the letter */
    part(R_HEAD, .0095f, C(7.6f), .84f, 0); disp(D_SKIN, .002f, 20); blend(.035f);
    mat(0xc98d62, .25f, 0, 0); ell(C(7.7f), .97f, .02f, .080f, .115f, .065f); ell(C(7.7f), 1.17f, .04f, .058f, .072f, .060f); cap(C(7.7f), 1.06f, .02f, .03f, C(7.7f), 1.13f, .03f, .03f); ell(C(7.7f), 1.155f, .10f, .014f, .018f, .02f);
    mat(0x4a2a16, .2f, 0, .030f); ell(C(7.7f), 1.215f, .005f, .066f, .055f, .062f); ell(C(7.7f), 1.10f, .085f, .034f, .030f, .024f); cap(C(7.3f), 1.18f, -.05f, .03f, C(7.1f), .98f, -.08f, .02f);
    mat(0xc98d62, .25f, 0, 0); blend(.03f); cap(C(8.6f), 1.05f, .03f, .034f, C(10.3f), 1.0f, .16f, .026f); cap(C(6.8f), 1.05f, .03f, .034f, C(7.4f), .93f, .15f, .028f); ball(C(10.4f), 1.0f, .17f, .032f);
    mat(0x5c3a1c, .4f, 0, 0); blend(.01f); cap(C(6.7f), .90f, .10f, .014f, C(8.7f), 1.05f, .10f, .014f);
    part(R_EXTRA, FINE, 0, 0, 0); mat(0x7a4a20, .5f, 0, 0); blend(.012f);
    cap(C(10.4f), 1.0f, .185f, .017f, C(10.1f), 1.17f, .165f, .013f); cap(C(10.1f), 1.17f, .165f, .013f, C(9.2f), 1.29f, .15f, .009f); cap(C(10.4f), 1.0f, .185f, .017f, C(10.1f), .83f, .165f, .013f); cap(C(10.1f), .83f, .165f, .013f, C(9.2f), .71f, .15f, .009f);
    mat(0xe8e0c8, .3f, 0, 0); cap(C(9.2f), 1.29f, .15f, .005f, C(7.4f), .95f, .18f, .005f); cap(C(9.2f), .71f, .15f, .005f, C(7.4f), .95f, .18f, .005f); mat(0xb08a50, .3f, 0, 0); cap(C(7.4f), .95f, .18f, .007f, C(11.3f), 1.0f, .20f, .007f);
    mat(0xc8ccd2, .95f, 0, 0); tooth(C(11.2f), 1.0f, .20f, .06f, .018f, 1, .02f, 0);
    part(R_TAIL, BODY, C(1.2f), .72f, -.05f); mat(0x3a2414, .15f, 0, .045f); blend(.04f); cap(C(1.3f), .74f, -.05f, .04f, C(.1f), .62f, -.09f, .045f); cap(C(.1f), .62f, -.09f, .045f, C(-.2f), .34f, -.10f, .022f);
    eye(C(7.35f), 1.18f, .088f, .019f, 0x3a2a10, 0, 0); eye(C(8.05f), 1.18f, .088f, .019f, 0x3a2a10, 0, 0);
}

static void D_dragon(void)
{
    begin("monD"); part(R_BODY, BODY, 0, 0, 0); disp(D_SCALE, .009f, 15);
    mat(0xa8321f, .55f, 0, 0); letter('D', .15f, .05f, 0, 6, 0, 9); blend(.06f); ell(C(8.0f), .5f, .02f, .09f, .27f, .17f); ell(C(5.6f), .93f, .05f, .16f, .075f, .15f);
    mat(0x8c2618, .55f, 0, 0); ell(C(3.0f), .02f, .10f, .12f, .05f, .14f); ell(C(6.6f), .02f, .10f, .12f, .05f, .14f);
    paint(); blend(.05f); mat(0xe0a850, .4f, 0, 0); ell(C(8.6f), .46f, .16f, .055f, .25f, .10f); add();
    mat(0x3a0c08, .3f, 0, 0); cut(); blend(.02f); ell(C(5.0f), .5f, .12f, .165f, .24f, .10f); add();          /* the hollow of the letter is the maw */
    mat(0x6b1a10, .5f, 0, 0); blend(.04f); cap(C(6.7f), .975f, .02f, .05f, C(8.2f), 1.16f, -.05f, .016f); cap(C(4.4f), .985f, .02f, .05f, C(3.4f), 1.19f, -.05f, .016f);  /* horns */
    mat(0xa8321f, .5f, 0, 0); blend(.03f); cap(C(4.2f), .885f, .15f, .032f, C(5.2f), .85f, .17f, .026f); cap(C(7.0f), .885f, .15f, .032f, C(6.0f), .85f, .17f, .026f);
    ell(C(5.6f), .785f, .175f, .075f, .035f, .055f); mat(0x200705, .3f, 0, 0); cut(); blend(.006f); ball(C(5.15f), .795f, .225f, .013f); ball(C(6.05f), .795f, .225f, .013f); add();
    part(R_EXTRA, .010f, 0, 0, 0); mat(0x3a0a08, .6f, .05f, 0); blend(.03f); box(C(5.0f), .5f, -.095f, .20f, .30f, .030f, .03f, 0);
    mat(0x8a2018, .7f, .10f, 0); mirror(0); ell(C(5.0f), .765f, .035f, .17f, .035f, .07f); ell(C(5.0f), .225f, .035f, .17f, .035f, .07f); ell(C(2.95f), .5f, .035f, .032f, .24f, .06f); ell(C(7.0f), .5f, .035f, .032f, .24f, .06f);
    part(R_TAIL, .0085f, C(5.0f), .26f, 0); blend(.03f); mat(0xff5a10, .2f, 1, 0); cap(C(5.0f), .30f, -.02f, .090f, C(5.05f), .62f, .0f, .004f); cap(C(4.1f), .29f, -.02f, .050f, C(3.8f), .50f, .0f, .004f); cap(C(5.9f), .29f, -.02f, .050f, C(6.3f), .54f, .0f, .004f); cap(C(4.6f), .29f, .02f, .045f, C(4.5f), .57f, .02f, .004f);
    mat(0xffc040, .2f, 1, 0); blend(.02f); cap(C(5.0f), .28f, .035f, .062f, C(5.1f), .47f, .045f, .004f); cap(C(4.3f), .28f, .03f, .032f, C(4.2f), .40f, .04f, .004f); cap(C(5.8f), .28f, .03f, .032f, C(5.9f), .42f, .04f, .004f);
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xf0e4c4, .7f, 0, 0); blend(.004f);
    for (int i = 0; i < 6; i++) { float x = C(3.3f) + i * .052f; tooth(x, .735f - .02f * fabsf(i - 2.5f) / 2, .12f, i == 1 || i == 4 ? .13f : .07f, .018f, 0, -1, .12f); if (i > 0 && i < 5) tooth(x, .265f, .12f, .065f, .016f, 0, 1, .12f); }
    for (int i = 0; i < 3; i++) { tooth(C(3.05f), .62f - i * .10f, .12f, .06f, .015f, 1, 0, .12f); tooth(C(6.95f), .62f - i * .10f, .12f, .06f, .015f, -1, 0, .12f); }
    for (int i = 0; i < 3; i++) { tooth(C(2.0f) + i * .06f, .015f, .20f, .07f, .018f, 0, -.15f, 1); tooth(C(5.9f) + i * .06f, .015f, .20f, .07f, .018f, 0, -.15f, 1); }
    part(R_TAIL, .010f, C(1), .5f, 0); mat(0x5c150d, .5f, 0, 0); blend(.012f);
    for (int i = 0; i < 7; i++) { float y = .95f - i * .148f, s = 1 - .35f * fabsf(i - 2.5f) / 3; cap(C(1.3f), y, 0, .050f * s, C(-.3f) - .03f * s, y + .055f, 0, .008f); }
    lid(0x8c2618, .30f, .38f); eye(C(4.35f), .90f, .165f, .044f, 0xffb020, .85f, 1); eye(C(6.85f), .90f, .165f, .044f, 0xffb020, .85f, 1);
}

static void E_emu(void)
{
    begin("monE"); part(R_BODY, BODY, 0, 0, 0); disp(D_FEATHER, .009f, 17);
    mat(0x7a5a3e, .05f, 0, .034f); letter('E', .12f, .12f, 0, 6, 0, 10); blend(.08f); ell(C(3.0f), .52f, 0, .15f, .30f, .15f);
    paint(); blend(.12f); mat(0x4a3322, .05f, 0, .034f); ell(C(2.0f), .5f, -.1f, .10f, .6f, .14f); mat(0xb8a078, .05f, 0, .030f); ell(C(3.4f), .46f, .15f, .10f, .26f, .08f); mat(0x35261a, .05f, 0, .034f); for (int i = 0; i < 3; i++) ell(C(7.6f), R(.5f + 3 * i), .05f, .07f, .06f, .14f); add();
    part(R_HEAD, .0095f, C(7.8f), .93f, .03f); disp(D_SKIN, .002f, 24); blend(.035f);
    mat(0x6f8fa8, .25f, 0, 0); cap(C(7.8f), .90f, .03f, .050f, C(8.3f), 1.10f, .07f, .038f); mat(0x584031, .1f, 0, .022f); ell(C(8.4f), 1.18f, .085f, .078f, .070f, .080f);
    for (int i = 0; i < 5; i++) cap(C(8.4f), 1.20f, .06f, .012f, C(7.3f + i * .5f), 1.32f - fabsf(i - 2.f) * .012f, .03f, .004f);
    part(R_JAW, FINE, C(8.4f), 1.15f, .11f); mat(0xd9a23a, .6f, 0, 0); blend(.01f); cap(C(8.4f), 1.142f, .13f, .032f, C(8.45f), 1.112f, .250f, .010f);
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xe8b446, .6f, 0, 0); blend(.012f); cap(C(8.4f), 1.168f, .13f, .040f, C(8.45f), 1.128f, .280f, .010f);
    for (int s = -1; s <= 1; s += 2) { float x = C(4.9f) + s * .14f; mat(0x9c7a4a, .4f, 0, 0); cap(x, .06f, .02f, .034f, x, -.01f, .10f, .026f); for (int k = -1; k <= 1; k++) cap(x, -.01f, .10f, .024f, x + k * .055f, -.005f, .24f, .010f); }
    part(R_TAIL, BODY, C(1.8f), .55f, -.05f); disp(D_FEATHER, .008f, 17); mat(0x3e2b1e, .05f, 0, .045f); blend(.05f); cap(C(1.9f), .60f, -.06f, .06f, C(.2f), .42f, -.12f, .045f); cap(C(1.8f), .45f, -.06f, .05f, C(.2f), .26f, -.12f, .035f);
    lid(0x4a3426, .30f, -.12f); eye(C(7.85f), 1.205f, .135f, .036f, 0xe06a10, 0, 0); eye(C(8.95f), 1.205f, .135f, .036f, 0xe06a10, 0, 0);
}

static void trap(float x, float y, float w, float tilt, int seed)          /* a venus trap: two lobes with lashes, open to the front */
{
    for (int h = 0; h < 2; h++) {
        float s = h ? -1 : 1; part(h ? R_EXTRA : R_JAW, .0095f, x, y, -.01f); blend(.02f); disp(D_SKIN, .002f, 26);
        mat(0x5f9a34, .4f, 0, 0); ell(x + tilt * .02f, y + s * .066f, .075f, w, .040f, .125f);
        mat(0xc2324a, .75f, .05f, 0); paint(); blend(.02f); ell(x, y + s * .030f, .085f, w * .84f, .036f, .105f); add();
        cut(); blend(.01f); mat(0xc2324a, .75f, .05f, 0); ell(x, y + s * .018f, .09f, w * .80f, .034f, .100f); add();
        mat(0xdfe8a0, .4f, 0, 0); blend(.006f);
        for (int i = 0; i < 9; i++) { float a = (i / 8.f - .5f) * 2.6f; float px = x + sinf(a) * w * .93f, pz = .075f + cosf(a) * .118f; cap(px, y + s * .055f, pz, .009f, px + sinf(a) * .025f, y - s * .035f, pz + .045f * cosf(a) + .01f, .003f); }
    }
    (void)seed;
}
static void F_flytrap(void)
{
    begin("monF"); part(R_BODY, BODY, 0, 0, 0); disp(D_BARK, .006f, 12);
    mat(0x4c8030, .3f, 0, 0); letter('F', .085f, .1f, 0, 6, 0, 5); blend(.05f); letter('F', .055f, 0, 0, 0, 5, 9); letter('F', .055f, 0, 3, 3, 5, 9);
    mat(0x6a5030, .1f, 0, 0); blend(.05f);                                  /* rooted */
    for (int i = 0; i < 8; i++) { float a = i * .785f + .3f; cap(C(3.5f) + cosf(a) * .04f, .10f, sinf(a) * .04f, .035f, C(3.5f) + cosf(a) * (.20f + .06f * (i % 3)), -.02f, sinf(a) * .19f, .010f); }
    mat(0x74b040, .35f, 0, 0); blend(.03f); for (int i = 0; i < 3; i++) { float y = .30f - i * .09f, d = i & 1 ? 1 : -1; ell(C(3.5f) + d * .13f, y, .07f, .085f, .020f, .05f); }
    trap(C(7.2f), R(.5f), .165f, 1, 1); trap(C(7.0f), R(3.5f), .140f, 1, 2);
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xe8f0a0, .9f, .25f, 0); for (int i = 0; i < 6; i++) ball(C(6.2f + (i % 3) * .9f), i < 3 ? R(.72f) : R(3.70f), .10f, .010f);
}

static void G_griffin(void)
{
    begin("monG"); part(R_BODY, BODY, 0, 0, 0); disp(D_SKIN, .003f, 16);
    mat(0xb58a42, .15f, 0, .020f); letter('G', .125f, .1f, 1, 6, 0, 10); blend(.08f); ell(C(5.4f), .10f, .02f, .25f, .11f, .15f); ell(C(8.2f), .27f, .03f, .10f, .15f, .14f);
    mat(0xb58a42, .15f, 0, .012f); cap(C(3.4f), .06f, .08f, .06f, C(3.4f), .02f, .17f, .05f); cap(C(7.6f), .06f, .08f, .06f, C(7.6f), .02f, .17f, .05f);
    disp(D_SKIN, .003f, 16); mat(0xe6dcc4, .1f, 0, .028f); blend(.06f); letter('G', .12f, .1f, 0, 1, 3, 9); ell(C(3.4f), .80f, .02f, .10f, .12f, .13f);
    part(R_HEAD, .0095f, C(7), .87f, .05f); disp(D_FEATHER, .005f, 26); mat(0xf2ead6, .1f, 0, .018f); blend(.04f); ell(C(7.4f), .90f, .10f, .105f, .100f, .105f);
    for (int i = 0; i < 5; i++) cap(C(7.4f), .96f, .06f, .022f, C(5.9f + i * .75f), 1.09f - fabsf(i - 2.f) * .02f, -.03f, .005f);
    mat(0xf2ead6, .1f, 0, 0); cap(C(6.55f), .955f, .165f, .020f, C(7.2f), .935f, .20f, .014f); cap(C(8.25f), .955f, .165f, .020f, C(7.6f), .935f, .20f, .014f);
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xe9a92c, .7f, 0, 0); blend(.02f); cap(C(7.4f), .885f, .185f, .036f, C(7.4f), .870f, .265f, .024f); cap(C(7.4f), .870f, .265f, .024f, C(7.4f), .795f, .285f, .005f);
    mat(0x2a2018, .7f, 0, 0); blend(.004f); for (int f = 0; f < 2; f++) for (int i = -1; i <= 1; i++) tooth(C(f ? 7.6f : 3.4f) + i * .035f, .02f, .20f, .055f, .014f, 0, -.35f, 1);
    part(R_JAW, FINE, C(7.4f), .86f, .17f); mat(0xc98c20, .6f, 0, 0); cap(C(7.4f), .845f, .18f, .024f, C(7.4f), .825f, .245f, .010f);
    for (int w = 0; w < 2; w++) {
        float s = w ? 1 : -1; part(w ? R_ARMR : R_ARML, .0115f, s * .20f, .66f, -.08f); blend(.03f); disp(D_FEATHER, .007f, 18);
        mat(0xa67c3a, .1f, 0, 0); cap(s * .20f, .66f, -.09f, .05f, s * .46f, .95f, -.15f, .028f); mat(0xe6dcc4, .1f, 0, 0);
        for (int i = 0; i < 6; i++) { float t = i / 5.f; cap(s * (.22f + .24f * t), .70f + .25f * t, -.11f - .03f * t, .032f, s * (.34f + .26f * t), .42f + .24f * t, -.16f, .012f); }
    }
    part(R_TAIL, .0115f, C(1.6f), .30f, -.06f); mat(0xb58a42, .15f, 0, .012f); cap(C(1.6f), .30f, -.08f, .026f, C(.0f), .20f, -.14f, .018f); mat(0x6a4a20, .1f, 0, .05f); ell(C(-.3f), .19f, -.15f, .045f, .035f, .035f);
    lid(0xe0d6be, .25f, .45f); eye(C(6.75f), .915f, .180f, .029f, 0xf0a010, 0, 0); eye(C(8.05f), .915f, .180f, .029f, 0xf0a010, 0, 0);
}

static void H_hobgoblin(void)
{
    begin("monH"); part(R_BODY, BODY, 0, 0, 0); disp(D_SKIN, .006f, 14);
    mat(0xa5762f, .3f, 0, 0); letter('H', .135f, .12f, 0, 6, 0, 10); blend(.07f); box(0, R(3.4f), .02f, .22f, .135f, .125f, .08f, 0);    /* a wide face across the bar */
    mirror(1); ell(.265f, .03f, .06f, .115f, .055f, .16f); ell(.265f, .93f, 0, .085f, .07f, .11f);
    mat(0xb58440, .3f, 0, 0); blend(.03f); cap(.32f, .80f, 0, .06f, .49f, .93f, -.03f, .010f); mirror(0);                               /* ears */
    paint(); blend(.03f); mat(0xc87a5a, .3f, 0, 0); mirror(1); cap(.36f, .82f, .05f, .022f, .46f, .90f, .02f, .008f); mirror(0); mat(0x7c5420, .3f, 0, 0); ell(0, .70f, .13f, .25f, .04f, .06f); add();
    mat(0x3c1210, .7f, 0, 0); cut(); blend(.02f); ell(0, .475f, .155f, .185f, .062f, .085f); add();                                      /* the tusked grin */
    mat(0xb5803a, .35f, 0, 0); blend(.03f); cap(-.19f, .525f, .13f, .030f, .19f, .525f, .13f, .030f); cap(-.17f, .415f, .135f, .034f, .17f, .415f, .135f, .034f); ell(0, .600f, .155f, .058f, .045f, .06f);
    mat(0x8a5e24, .3f, 0, 0); blend(.025f); mirror(1); cap(.045f, .725f, .155f, .020f, .15f, .755f, .13f, .026f); mirror(0);
    mat(0x4a3018, .1f, 0, 0); blend(.01f); box(0, .335f, .02f, .235f, .030f, .145f, .02f, 0); mat(0xc8a848, .9f, 0, 0); box(0, .335f, .165f, .045f, .038f, .018f, .01f, 0); mat(0x4a3018, .1f, 0, 0); cut(); box(0, .335f, .185f, .026f, .02f, .02f, .005f, 0); add();
    part(R_JAW, FINE, 0, .43f, .10f); mat(0xf2e6c4, .7f, 0, 0); blend(.004f); mirror(1); tooth(.115f, .425f, .165f, .135f, .025f, .18f, 1, .18f); tooth(.055f, .43f, .172f, .055f, .016f, 0, 1, .1f); tooth(.015f, .43f, .174f, .045f, .014f, 0, 1, .1f); mirror(0);
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xf2e6c4, .7f, 0, 0); mirror(1); for (int i = 0; i < 4; i++) tooth(.022f + i * .042f, .512f, .165f - i * .006f, .045f, .014f, 0, -1, .1f); mat(0x3a2c1c, .6f, 0, 0); for (int i = 0; i < 3; i++) tooth(.225f + i * .042f, .02f, .20f, .05f, .016f, 0, -.3f, 1); mirror(0);
    lid(0x8a5e24, .34f, .32f); eye(-.095f, .665f, .135f, .050f, 0xc83a18, 0, 0); eye(.095f, .665f, .135f, .050f, 0xc83a18, 0, 0);
}

static void I_ice(void)
{
    begin("monI"); part(R_BODY, BODY, 0, 0, 0); disp(D_ICE, .016f, 11);
    mat(0x7fc4ee, 1, .13f, 0); letter('I', .115f, .06f, 0, 6, 0, 10); blend(.04f); box(0, .5f, 0, .125f, .42f, .12f, .05f, 0);
    mat(0x9adcff, 1, .18f, 0); blend(.012f);
    for (int i = 0; i < 9; i++) { float x = -.24f + i * .06f, z = ((i * 5) % 3 - 1) * .055f; if (fabsf(x) > .10f) cap(x, .90f, z, .030f, x * 1.02f, .90f - .11f - .05f * ((i * 7) % 4), z, .004f); }      /* icicle serifs */
    for (int i = 0; i < 10; i++) { float a = i * .628f, r = .20f + .05f * (i % 2); cap(cosf(a) * r * .8f, .04f, sinf(a) * r * .55f, .045f, cosf(a) * r * 1.25f, .13f + .10f * ((i * 3) % 4) / 3, sinf(a) * r * .85f, .006f); }
    for (int i = 0; i < 5; i++) cap(-.13f + i * .065f, .97f, 0, .035f, -.17f + i * .085f, 1.08f + .05f * ((i * 2) % 3), -.02f, .004f);
    mat(0x16486c, .9f, .02f, 0); cut(); blend(.015f); mirror(1); ell(.052f, .69f, .135f, .036f, .048f, .05f); mirror(0); ell(0, .52f, .14f, .080f, .055f, .05f); add();
    mat(0xa8e0ff, 1, .16f, 0); blend(.01f); mirror(1); cap(.018f, .765f, .125f, .014f, .115f, .735f, .12f, .020f); mirror(0);
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xdcf4ff, 1, .22f, 0); blend(.003f);
    for (int i = 0; i < 6; i++) { float x = -.060f + i * .024f; tooth(x, .568f - fabsf(x) * .2f, .125f, .055f, .012f, 0, -1, .05f); if (i && i < 5) tooth(x, .475f + fabsf(x) * .2f, .125f, .040f, .011f, 0, 1, .05f); }
    mat(0x9fe8ff, 1, 1, 0); mirror(1); ball(.052f, .69f, .100f, .017f); mirror(0);
}

static void J_jabberwock(void)
{
    begin("monJ"); part(R_BODY, BODY, 0, 0, 0); disp(D_SCALE, .007f, 17);
    mat(0x6b5470, .4f, 0, 0); letter('J', .115f, .1f, 0, 6, 4, 10); letter('J', .10f, .1f, 5, 6, 0, 4); blend(.07f); ell(C(6.5f), .42f, .03f, .115f, .20f, .13f);
    paint(); blend(.05f); mat(0xb59a80, .3f, 0, 0); ell(C(6.5f), .42f, .16f, .065f, .24f, .06f); add();
    mat(0x5a4460, .4f, 0, 0); blend(.03f); cap(C(5.6f), .60f, .08f, .034f, C(4.2f), .50f, .20f, .024f); cap(C(7.4f), .60f, .08f, .034f, C(8.9f), .52f, .20f, .024f);
    part(R_HEAD, .0095f, C(6.4f), .88f, .03f); disp(D_SKIN, .003f, 22); mat(0x7a6280, .35f, 0, 0); blend(.045f);
    cap(C(6.5f), .86f, .02f, .06f, C(6.4f), .99f, .06f, .055f); ell(C(6.4f), 1.07f, .09f, .100f, .080f, .095f); ell(C(6.4f), 1.030f, .185f, .072f, .042f, .065f);
    mat(0x54405a, .4f, 0, 0); blend(.02f); mirror(0); for (int s = -1; s <= 1; s += 2) { cap(C(6.4f) + s * .05f, 1.13f, .08f, .014f, C(6.4f) + s * .15f, 1.29f, .10f, .007f); ball(C(6.4f) + s * .155f, 1.295f, .10f, .020f); cap(C(6.4f) + s * .085f, 1.08f, .05f, .03f, C(6.4f) + s * .21f, 1.12f, .0f, .006f); cap(C(6.4f) + s * .035f, .995f, .22f, .010f, C(6.4f) + s * .13f, .93f, .25f, .003f); }
    mat(0x1e141e, .6f, 0, 0); cut(); blend(.004f); ball(C(6.05f), 1.05f, .245f, .010f); ball(C(6.75f), 1.05f, .245f, .010f); add();
    part(R_JAW, FINE, C(6.4f), 1.0f, .12f); mat(0x6a5270, .35f, 0, 0); blend(.02f); cap(C(6.4f), .985f, .13f, .040f, C(6.4f), .970f, .215f, .028f);
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xf4ecd0, .7f, 0, 0); blend(.004f); box(C(6.15f), .982f, .225f, .016f, .030f, .009f, .006f, 0); box(C(6.65f), .982f, .225f, .016f, .030f, .009f, .006f, 0);     /* the jaws that bite */
    mat(0xe8dcc0, .7f, 0, 0); for (int i = -1; i <= 1; i++) { tooth(C(4.2f) + i * .022f, .50f, .21f, .10f, .013f, i * .3f - .1f, -.5f, 1); tooth(C(8.9f) + i * .022f, .52f, .21f, .10f, .013f, i * .3f + .1f, -.5f, 1); }                                  /* the claws that catch */
    for (int w = 0; w < 2; w++) { float s = w ? 1 : -1, x = C(6.5f) + s * .07f; part(w ? R_ARMR : R_ARML, .0115f, x, .68f, -.08f); blend(.02f); disp(D_CLOTH, .003f, 20); mat(0x8a5a70, .3f, 0, 0);
        for (int i = 0; i < 4; i++) { float a = .9f - i * .42f; cap(x, .68f, -.09f, .020f, x + s * cosf(a) * .30f, .68f + sinf(a) * .30f, -.14f, .007f); }
        ell(x + s * .13f, .72f, -.12f, .13f, .12f, .012f); }
    part(R_TAIL, BODY, C(2.6f), .22f, 0); disp(D_SCALE, .005f, 20); mat(0x5a4460, .4f, 0, 0); blend(.04f); cap(C(2.2f), .10f, 0, .075f, C(1.9f), .33f, .02f, .060f); cap(C(1.9f), .33f, .02f, .060f, C(.9f), .52f, .06f, .038f); cap(C(.9f), .52f, .06f, .038f, C(1.6f), .68f, .10f, .020f); mat(0xc8503a, .4f, 0, 0); cap(C(1.6f), .68f, .10f, .030f, C(2.5f), .75f, .13f, .003f);
    lid(0x54405a, .26f, .34f); eye(C(5.75f), 1.105f, .155f, .036f, 0xff6a10, 1, 1); eye(C(7.05f), 1.105f, .155f, .036f, 0xff6a10, 1, 1);           /* with eyes of flame */
}

static void K_kestrel(void)
{
    begin("monK"); part(R_BODY, BODY, 0, 0, 0); disp(D_FEATHER, .007f, 20);
    mat(0x9c6038, .1f, 0, .012f); letter('K', .105f, .1f, 0, 6, 0, 3); blend(.07f); ell(C(2.6f), .56f, .02f, .115f, .22f, .125f);
    mat(0x6a7c90, .1f, 0, .012f); ell(C(2.6f), .84f, .04f, .110f, .105f, .115f); paint(); blend(.05f); mat(0xe8d8b8, .1f, 0, .012f); ell(C(2.6f), .52f, .14f, .08f, .20f, .06f); ell(C(2.6f), .78f, .15f, .09f, .05f, .05f); mat(0x2a2220, .1f, 0, 0); for (int i = 0; i < 7; i++) ell(C(1.9f + (i % 3) * .75f), .62f - i * .05f, .14f, .013f, .020f, .04f); mirror(0); ell(C(1.45f), .77f, .13f, .018f, .055f, .05f); ell(C(3.75f), .77f, .13f, .018f, .055f, .05f); add();
    mat(0x5a4030, .1f, 0, 0); blend(.02f); cap(C(2.6f), .10f, -.03f, .06f, C(2.6f), -.05f, -.08f, .035f);
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xe0b040, .6f, 0, 0); blend(.012f); cap(C(2.6f), .825f, .145f, .026f, C(2.6f), .815f, .195f, .018f); mat(0x2c2c34, .8f, 0, 0); cap(C(2.6f), .815f, .195f, .018f, C(2.6f), .768f, .212f, .003f);
    mat(0xe0b040, .5f, 0, 0); for (int s = -1; s <= 1; s += 2) for (int i = -1; i <= 1; i++) cap(C(2.6f) + s * .055f, .28f, .10f, .013f, C(2.6f) + s * .055f + i * .028f, .235f, .17f, .005f);
    for (int w = 0; w < 2; w++) {                                           /* the diagonals beat */
        float x0 = C(3.4f), y0 = R(3.5f), s = w ? -1 : 1; part(w ? R_ARMR : R_ARML, BODY, x0, y0, 0); disp(D_FEATHER, .007f, 20);
        mat(0x8a5230, .1f, 0, 0); if (w) letter('K', .06f, 0, 4, 6, 3, 9); else letter('K', .06f, 0, 0, 3, 3, 9); blend(.025f); cap(x0, y0, 0, .055f, C(9), y0 + s * .42f, 0, .030f);
        mat(0xc9a27a, .1f, 0, 0); for (int i = 0; i < 6; i++) { float t = .30f + i * .145f, px = x0 + (C(9) - x0) * t, py = y0 + s * .42f * t; cap(px, py, -.02f, .038f, px + .10f + .03f * i, py - .20f + .022f * i + (w ? .06f : 0), -.05f, .012f); }
    }
    lid(0x4a5a6c, .24f, .42f); eye(C(1.95f), .865f, .128f, .036f, 0x1a0c04, 0, 0); eye(C(3.25f), .865f, .128f, .036f, 0x1a0c04, 0, 0);
}

static void L_leprechaun(void)
{
    begin("monL"); part(R_BODY, BODY, 0, 0, 0); disp(D_SKIN, .003f, 18);
    mat(0x3c2a1e, .75f, 0, 0); letter('L', .125f, .04f, 3, 6, 0, 11); blend(.07f); ell(C(8.6f), .12f, .02f, .16f, .105f, .14f); cap(C(9.6f), .13f, .02f, .07f, C(10.9f), .30f, .02f, .025f); ball(C(10.9f), .32f, .02f, .035f);     /* a buckled boot */
    mat(0x241812, .5f, 0, 0); blend(.012f); box(C(6.0f), .012f, .02f, .33f, .026f, .145f, .02f, 0); box(C(2.6f), .02f, .02f, .07f, .05f, .14f, .02f, 0);
    mat(0x2c8a3c, .2f, 0, .012f); blend(.02f); box(C(3.5f), .50f, 0, .135f, .035f, .135f, .03f, 0);
    mat(0xd99a72, .25f, 0, 0); blend(.03f); ell(C(3.5f), .70f, .02f, .125f, .15f, .125f); ell(C(3.5f), .68f, .155f, .030f, .032f, .035f); mirror(0); ell(C(1.7f), .70f, 0, .035f, .05f, .02f); ell(C(5.3f), .70f, 0, .035f, .05f, .02f);
    mat(0xc24e18, .1f, 0, .040f); blend(.03f); ell(C(3.5f), .585f, .06f, .135f, .085f, .10f); cap(C(1.95f), .72f, .02f, .035f, C(2.0f), .58f, .05f, .05f); cap(C(5.05f), .72f, .02f, .035f, C(5.0f), .58f, .05f, .05f);
    mat(0xc24e18, .1f, 0, 0); cap(C(2.35f), .79f, .13f, .014f, C(3.15f), .80f, .145f, .014f); cap(C(3.85f), .80f, .145f, .014f, C(4.65f), .79f, .13f, .014f);
    mat(0x4a1210, .6f, 0, 0); cut(); blend(.01f); ell(C(3.5f), .625f, .165f, .055f, .020f, .035f); add();
    mat(0x2f9440, .2f, 0, 0); blend(.012f); ell(C(3.5f), .835f, 0, .205f, .022f, .175f); box(C(3.5f), .925f, 0, .115f, .095f, .105f, .03f, 0); mat(0x1c2a1c, .4f, 0, 0); box(C(3.5f), .868f, 0, .120f, .024f, .110f, .01f, 0);
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xf0c040, 1, .10f, 0); blend(.003f); box(C(3.5f), .868f, .112f, .034f, .032f, .010f, .005f, 0); box(C(7.6f), .235f, .125f, .058f, .050f, .014f, .008f, 0); cut(); box(C(3.5f), .868f, .12f, .020f, .018f, .03f, .003f, 0); box(C(7.6f), .235f, .135f, .036f, .030f, .03f, .004f, 0); add();
    for (int i = 0; i < 5; i++) ell(C(2.0f + i * 1.9f), -.002f + .008f * (i % 2), .19f + .03f * ((i * 2) % 3), .026f, .008f, .026f);          /* a trail of coins */
    mat(0xf4ecd8, .6f, 0, 0); box(C(3.5f), .630f, .150f, .034f, .008f, .010f, .003f, 0);
    lid(0xc98a62, .22f, .10f); eye(C(2.75f), .745f, .128f, .034f, 0x2a9a3a, 0, 0); eye(C(4.25f), .745f, .128f, .034f, 0x2a9a3a, 0, 0);
}

static void snakehead(float x, float y, float z, float dx, float s, unsigned c)
{
    mat(c, .55f, 0, 0); blend(.03f); ell(x + dx * .04f * s, y, z + .05f * s, .060f * s, .042f * s, .075f * s);
    mat(0xf0d020, .9f, .5f, 0); blend(.002f); for (int k = -1; k <= 1; k += 2) ball(x + dx * .04f * s + k * .035f * s, y + .022f * s, z + .085f * s, .013f * s);
    mat(0xd02030, .4f, 0, 0); cap(x + dx * .04f * s, y - .008f * s, z + .12f * s, .005f, x + dx * .05f * s, y - .02f * s, z + .175f * s, .003f);
}
static void M_medusa(void)
{
    begin("monM"); part(R_BODY, BODY, 0, 0, 0); disp(D_SCALE, .006f, 18);
    mat(0x4f8a70, .5f, 0, 0); letter('M', .125f, .08f, 0, 6, 0, 10); blend(.06f); ell(0, .60f, .03f, .17f, .15f, .13f);
    mirror(1); ell(.30f, .03f, .05f, .095f, .05f, .13f); mirror(0);
    paint(); blend(.05f); mat(0xb9c890, .4f, 0, 0); ell(0, .42f, .14f, .10f, .12f, .06f); add();
    mat(0x2c5444, .5f, 0, 0); blend(.02f); ring(0, .625f, .125f, .090f, .024f, 0); cap(-.055f, .425f, .125f, .013f, .055f, .425f, .125f, .013f);                 /* lids and set lips */
    for (int w = 0; w < 2; w++) { float s = w ? 1 : -1, x = s * .30f; part(w ? R_ARMR : R_ARML, .0105f, x, .93f, 0); disp(D_SCALE, .004f, 24); mat(0x4f8a70, .5f, 0, 0); blend(.04f); cap(x, .90f, 0, .060f, x + s * .03f, 1.06f, .02f, .048f); cap(x + s * .03f, 1.06f, .02f, .048f, x + s * .01f, 1.16f, .08f, .042f); snakehead(x + s * .01f, 1.17f, .09f, 0, 1.15f, 0x5c9a78); }
    part(R_HEAD, .0095f, 0, .82f, 0); disp(D_SCALE, .003f, 28);             /* smaller snakes between the peaks */
    for (int i = 0; i < 5; i++) { float a = (i - 2) * .42f, x = sinf(a) * .17f, l = i & 1 ? .22f : .33f; unsigned c = i & 1 ? 0x7aa850 : 0x3f7a66; mat(c, .5f, 0, 0); blend(.03f); cap(x * .6f, .72f, .04f, .036f, x, .80f, .06f, .030f); cap(x, .80f, .06f, .030f, x * 1.5f + (i & 1 ? .03f : -.02f), .78f + l, .06f, .022f); snakehead(x * 1.5f + (i & 1 ? .03f : -.02f), .79f + l, .07f, 0, .62f, c); }
    lid(0x2c5444, .20f, 0); eye(0, .625f, .105f, .082f, 0xe8e040, .55f, 1);                          /* the eye to avoid */
}

static void N_nymph(void)
{
    begin("monN"); part(R_BODY, BODY, 0, 0, 0); disp(D_CLOTH, .004f, 9);
    mat(0x74b8a8, .3f, 0, 0); letter('N', .105f, .08f, 0, 6, 0, 10); blend(.06f); ell(C(2.0f), .05f, .02f, .10f, .055f, .13f); ell(C(8.9f), .05f, .02f, .10f, .055f, .13f);
    paint(); blend(.10f); mat(0xc7e6b4, .3f, 0, 0); ell(0, .5f, .12f, .22f, .20f, .08f); mat(0x5a94b8, .3f, 0, 0); ell(C(9), .3f, 0, .12f, .34f, .2f); add();
    part(R_HEAD, .0095f, C(2.2f), .80f, .02f); disp(D_NONE, 0, 1); mat(0xf0c8a8, .3f, 0, 0); blend(.03f); ell(C(2.4f), .83f, .07f, .110f, .125f, .100f); ell(C(2.4f), .815f, .172f, .012f, .016f, .014f);
    mat(0xe08a90, .3f, 0, 0); paint(); blend(.03f); ell(C(1.55f), .79f, .15f, .024f, .018f, .03f); ell(C(3.25f), .79f, .15f, .024f, .018f, .03f); blend(.006f); mat(0xc03a50, .6f, 0, 0); ell(C(2.4f), .765f, .165f, .028f, .011f, .03f); mat(0x4a2a20, .2f, 0, 0); ell(C(1.95f), .868f, .165f, .022f, .004f, .03f); ell(C(2.85f), .868f, .165f, .022f, .004f, .03f); add();
    mat(0x3f8a58, .2f, 0, .035f); blend(.04f); ell(C(2.4f), .905f, .03f, .130f, .085f, .115f); cap(C(1.0f), .90f, 0, .05f, C(.5f), .62f, .02f, .03f); cap(C(3.7f), .90f, 0, .045f, C(4.2f), .72f, .06f, .028f);
    part(R_EXTRA, FINE, 0, 0, 0); blend(.006f); mat(0xf4a0c0, .3f, .05f, 0); for (int i = 0; i < 5; i++) { float a = i * 1.257f; ell(C(3.6f) + cosf(a) * .026f, .955f + sinf(a) * .026f, .125f, .018f, .018f, .010f); } mat(0xf8e060, .4f, .1f, 0); ball(C(3.6f), .955f, .133f, .012f);
    for (int w = 0; w < 2; w++) {                                           /* ribbons */
        float x = w ? C(9.0f) : C(1.6f), y = w ? .86f : .52f, s = w ? 1 : -1; part(w ? R_TAIL : R_ARML, .0085f, x, y, 0); mat(w ? 0xf07aa0 : 0xf2d060, .5f, .10f, 0); blend(.014f);
        float px = x, py = y, pz = .02f; for (int i = 1; i <= 22; i++) { float t = i / 22.f, qx = x + s * (.05f + .24f * t + .055f * sinf(t * 11)), qy = y + (w ? .16f : .06f) * sinf(t * 3.1f) - t * t * (w ? .42f : .40f), qz = .02f + .10f * t + .06f * cosf(t * 11); for (int k = 0; k < 3; k++) cap(px, py + k * .017f, pz, .010f, qx, qy + k * .017f, qz, .010f); px = qx; py = qy; pz = qz; }
    }
    lid(0xe8b890, .22f, -.12f); eye(C(1.95f), .843f, .158f, .028f, 0x3aa0a0, 0, 0); eye(C(2.85f), .843f, .158f, .028f, 0x3aa0a0, 0, 0);
}

static void O_orc(void)
{
    begin("monO"); part(R_BODY, BODY, 0, 0, 0); disp(D_SKIN, .006f, 14);
    mat(0x6f8240, .3f, 0, 0); letter('O', .150f, .05f, 0, 6, 0, 10); blend(.07f); ring(0, .5f, .0f, .30f, .085f, 0); mirror(1); ell(.29f, .45f, 0, .09f, .22f, .15f); ell(.17f, .02f, .09f, .10f, .045f, .13f); mirror(0); ell(0, .92f, .02f, .20f, .09f, .15f);
    mat(0x1c0402, 0, 0, 0); blend(.004f); ell(0, .5f, -.10f, .27f, .34f, .035f);                                     /* back of the throat */
    mat(0x9a4a44, .7f, 0, 0); blend(.02f); ring(0, .5f, .10f, .235f, .030f, 0);
    mat(0x5c6e34, .3f, 0, 0); blend(.03f); mirror(1); cap(.045f, .905f, .165f, .026f, .165f, .945f, .135f, .030f); cap(.26f, .86f, 0, .05f, .42f, .97f, -.03f, .010f); mirror(0); ell(0, .835f, .165f, .060f, .036f, .045f); mat(0x2a200c, .3f, 0, 0); cut(); blend(.004f); ball(-.024f, .835f, .205f, .011f); ball(.024f, .835f, .205f, .011f); add();
    mat(0xb03a40, .85f, 0, 0); blend(.03f); ell(0, .315f, .03f, .13f, .055f, .11f);                                   /* tongue */
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xefe2bc, .7f, 0, 0); blend(.004f);
    for (int i = 0; i < 15; i++) { float a = i * .4189f + .21f, r = .228f, x = cosf(a) * r, y = .5f + sinf(a) * r * 1.22f; if (y < .33f && fabsf(x) > .09f) continue; tooth(x, y, .115f, .062f + .02f * (i % 3), .018f, -cosf(a), -sinf(a) * 1.1f, .10f); }
    mirror(1); tooth(.135f, .275f, .135f, .24f, .034f, .12f, 1, .28f); mirror(0);                                  /* tusks */
    for (int w = 0; w < 2; w++) { float s = w ? 1 : -1; part(w ? R_ARMR : R_ARML, .0095f, s * .34f, .42f, .05f); disp(D_SKIN, .003f, 20); mat(0x7a8c48, .3f, 0, 0); blend(.03f); cap(s * .36f, .46f, .04f, .060f, s * .33f, .26f, .19f, .045f); ell(s * .31f, .23f, .22f, .060f, .052f, .050f); blend(.012f); for (int i = 0; i < 4; i++) cap(s * (.355f - i * .034f), .235f, .255f, .022f, s * (.345f - i * .032f), .185f, .285f, .018f); mat(0xf0c23a, 1, .10f, 0); blend(.003f); for (int i = 0; i < 4; i++) ell(s * (.335f - i * .028f), .172f + .012f * (i & 1), .262f + .012f * (i % 3), .027f, .010f, .027f); }
    lid(0x5c6e34, .36f, .34f); eye(-.092f, .885f, .150f, .040f, 0xd09010, 0, 0); eye(.092f, .885f, .150f, .040f, 0xd09010, 0, 0);
}

static void P_phantom(void)
{
    begin("monP"); part(R_BODY, BODY, 0, 0, 0); disp(D_CLOTH, .006f, 9);
    mat(0xa8c0d8, .6f, .08f, 0); letter('P', .115f, .1f, 0, 5, 0, 10); blend(.08f); ell(C(5.5f), R(1.5f), .0f, .26f, .19f, .12f);
    blend(.03f); for (int i = 0; i < 6; i++) cap(C(1.0f + i * .42f), .20f, (i % 3 - 1) * .04f, .050f, C(.8f + i * .5f), .02f + .05f * (i % 3), (i % 2) * .06f - .03f, .006f);
    mat(0x0a1420, .2f, 0, 0); cut(); blend(.02f); ell(C(4.1f), R(1.25f), .12f, .040f, .060f, .07f); ell(C(6.9f), R(1.25f), .12f, .040f, .060f, .07f); ell(C(5.5f), R(2.45f), .12f, .045f, .075f, .06f); add();
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xe0f4ff, 1, 1, 0); ball(C(4.1f), R(1.25f), .075f, .014f); ball(C(6.9f), R(1.25f), .075f, .014f);
}

static void Q_quagga(void)
{
    begin("monQ"); part(R_BODY, BODY, 0, 0, 0); disp(D_SKIN, .003f, 16);
    mat(0xa87a50, .2f, 0, .010f); letter('Q', .135f, .06f, 0, 6, 0, 10); blend(.07f); ring(0, .5f, 0, .29f, .085f, 0);
    paint(); blend(.10f); mat(0xe8d8b8, .2f, 0, .010f); ell(0, .08f, .05f, .34f, .10f, .20f); blend(.018f); mat(0x3a2416, .2f, 0, .010f);                  /* striped only at the front */
    for (int i = 0; i < 9; i++) { float a = 1.35f + i * .30f; float x = cosf(a) * .32f, y = .5f + sinf(a) * .40f; box(x, y, 0, .15f, .017f + .004f * (i & 1), .3f, .01f, a); } add();
    mat(0xa87a50, .2f, 0, 0); blend(.04f); for (int s = -1; s <= 1; s += 2) { cap(s * .15f + .02f, .06f, .06f, .045f, s * .16f + .02f, .0f, .08f, .034f); mat(0x201814, .6f, 0, 0); blend(.008f); cap(s * .16f + .02f, .0f, .08f, .040f, s * .16f + .02f, -.025f, .085f, .044f); mat(0xa87a50, .2f, 0, 0); blend(.04f); }
    mat(0x2c1c12, .1f, 0, .060f); blend(.03f); for (int i = 0; i < 6; i++) { float a = 1.25f + i * .28f; ball(cosf(a) * .36f, .5f + sinf(a) * .47f, -.01f, .036f); }             /* mane */
    part(R_HEAD, .0095f, -.18f, .82f, .06f); disp(D_NONE, 0, 1); mat(0xa87a50, .2f, 0, .006f); blend(.05f); ell(-.16f, .84f, .12f, .085f, .105f, .095f); cap(-.16f, .82f, .15f, .070f, -.15f, .70f, .24f, .052f); cap(-.225f, .92f, .08f, .030f, -.265f, 1.05f, .07f, .008f); cap(-.095f, .92f, .08f, .030f, -.055f, 1.05f, .07f, .008f);
    paint(); blend(.012f); mat(0x3a2416, .2f, 0, .006f); for (int i = 0; i < 4; i++) box(-.158f, .93f - i * .045f, .2f, .075f - i * .008f, .008f, .2f, .005f, .0f); blend(.04f); mat(0x4a3428, .4f, 0, 0); ell(-.148f, .675f, .275f, .055f, .042f, .05f); add(); mat(0x140c08, .3f, 0, 0); cut(); blend(.004f); ball(-.172f, .69f, .292f, .010f); ball(-.124f, .69f, .292f, .010f); add();
    mat(0x2c1c12, .1f, 0, .040f); blend(.02f); ell(-.16f, .95f, .08f, .025f, .05f, .05f);
    part(R_TAIL, BODY, C(7.5f), .10f, 0); mat(0xa87a50, .2f, 0, .008f); blend(.03f); cap(C(7.0f), .13f, .02f, .050f, C(8.7f), -.0f, .04f, .036f); mat(0x2c1c12, .1f, 0, .06f); cap(C(8.6f), .01f, .04f, .036f, C(10.4f), -.02f, .07f, .022f);
    lid(0x8a6240, .24f, .0f); eye(-.226f, .865f, .175f, .032f, 0x2a1608, 0, 0); eye(-.094f, .865f, .175f, .032f, 0x2a1608, 0, 0);
}

static void R_rattlesnake(void)
{
    begin("monR"); part(R_BODY, BODY, 0, 0, 0); disp(D_SCALE, .005f, 22);
    mat(0xb09258, .45f, 0, 0); letter('R', .105f, .10f, 0, 6, 0, 10); blend(.05f); cap(C(2.0f), .05f, .02f, .085f, C(2.0f), .92f, .0f, .078f); ring(C(5.0f), R(1.8f), 0, .22f, .070f, 0);
    paint(); blend(.014f); mat(0x5a3a20, .45f, 0, 0); for (int i = 0; i < 8; i++) box(C(2.0f), .08f + i * .122f, .1f, .040f, .040f, .2f, .004f, .785f); for (int i = 0; i < 6; i++) { float a = 1.5f - i * .62f; box(C(5.4f) + cosf(a) * .25f, R(1.8f) + sinf(a) * .20f, .1f, .036f, .036f, .2f, .004f, .785f); } mat(0xe6dcae, .4f, 0, 0); for (int i = 0; i < 8; i++) box(C(2.0f), .08f + i * .122f, .1f, .014f, .014f, .2f, .003f, .785f); add();
    part(R_HEAD, .0085f, C(2.4f), .90f, .04f); disp(D_SCALE, .003f, 30); mat(0xb09258, .5f, 0, 0); blend(.04f); cap(C(2.3f), .92f, .02f, .070f, C(2.8f), .98f, .12f, .060f); ell(C(3.0f), .985f, .185f, .095f, .050f, .105f); mat(0x8a6a38, .5f, 0, 0); blend(.015f); cap(C(2.2f), 1.020f, .19f, .020f, C(2.5f), 1.010f, .26f, .014f); cap(C(3.8f), 1.020f, .19f, .020f, C(3.5f), 1.010f, .26f, .014f);
    part(R_JAW, .0075f, C(3.0f), .955f, .12f); mat(0xd8c898, .4f, 0, 0); blend(.02f); ell(C(3.0f), .930f, .185f, .072f, .022f, .085f); mat(0xc05058, .7f, 0, 0); paint(); blend(.01f); ell(C(3.0f), .955f, .19f, .06f, .018f, .08f); add();
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xf6f0dc, .8f, 0, 0); blend(.003f); tooth(C(2.55f), .965f, .255f, .070f, .011f, 0, -1, -.12f); tooth(C(3.45f), .965f, .255f, .070f, .011f, 0, -1, -.12f); mat(0xc02030, .4f, 0, 0); cap(C(3.0f), .948f, .26f, .007f, C(3.0f), .93f, .36f, .005f); cap(C(3.0f), .93f, .36f, .005f, C(3.35f), .925f, .40f, .003f); cap(C(3.0f), .93f, .36f, .005f, C(2.65f), .925f, .40f, .003f);
    part(R_TAIL, .0085f, C(8.6f), .12f, 0); mat(0xb09258, .45f, 0, 0); blend(.02f); cap(C(8.6f), .10f, 0, .050f, C(9.3f), .12f, .06f, .036f); mat(0xd6b878, .5f, 0, 0); blend(.004f); for (int i = 0; i < 6; i++) ell(C(9.5f) + i * .012f, .145f + i * .036f, .075f + i * .010f, .036f - i * .004f, .021f, .034f - i * .004f);
    lid(0x8a6a38, .26f, .40f); eye(C(2.25f), 1.018f, .225f, .022f, 0xf0b020, .5f, 1); eye(C(3.75f), 1.018f, .225f, .022f, 0xf0b020, .5f, 1);
}

static void S_snake(void)
{
    begin("monS"); part(R_BODY, BODY, 0, 0, 0); disp(D_SCALE, .005f, 22);
    mat(0x4c9a3a, .5f, 0, 0); letter('S', .110f, .10f, 0, 6, 0, 10);
    paint(); blend(.03f); mat(0xd8d88a, .4f, 0, 0); for (int i = 0; i < 7; i++) if (i != 1 && i != 4) ell(0, R(i + .5f) - .035f, .115f, .22f, .018f, .05f); mat(0x2c6a28, .5f, 0, 0); for (int i = 0; i < 5; i++) ell(-.24f + i * .12f, R(3.15f), .06f, .025f, .035f, .10f); for (int i = 0; i < 4; i++) ell(-.18f + i * .12f, R(6.15f), .06f, .025f, .035f, .10f); add();
    part(R_HEAD, .0085f, C(8.8f), .84f, .02f); disp(D_SCALE, .003f, 30); mat(0x5cae44, .5f, 0, 0); blend(.05f); cap(C(8.3f), .90f, .02f, .080f, C(8.9f), .88f, .10f, .070f); ell(C(8.9f), .885f, .185f, .110f, .070f, .120f);
    part(R_JAW, .0075f, C(8.9f), .85f, .12f); mat(0xd8d88a, .4f, 0, 0); blend(.02f); ell(C(8.9f), .825f, .185f, .088f, .026f, .100f); mat(0xc8505a, .7f, 0, 0); paint(); blend(.01f); ell(C(8.9f), .855f, .19f, .07f, .020f, .09f); add();
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xf6f0dc, .8f, 0, 0); blend(.003f); tooth(C(8.35f), .850f, .265f, .055f, .010f, 0, -1, 0); tooth(C(9.45f), .850f, .265f, .055f, .010f, 0, -1, 0); mat(0xd02838, .4f, 0, 0); cap(C(8.9f), .845f, .26f, .007f, C(8.9f), .82f, .37f, .005f); cap(C(8.9f), .82f, .37f, .005f, C(9.3f), .815f, .41f, .003f); cap(C(8.9f), .82f, .37f, .005f, C(8.5f), .815f, .41f, .003f);
    part(R_TAIL, .0095f, C(2), .16f, 0); disp(D_SCALE, .004f, 24); mat(0x4c9a3a, .5f, 0, 0); blend(.03f); cap(C(2.2f), .13f, 0, .075f, C(1.0f), .19f, .06f, .045f); cap(C(1.0f), .19f, .06f, .045f, C(.4f), .30f, .13f, .006f);
    lid(0x3c7a30, .22f, .25f); eye(C(8.0f), .930f, .225f, .036f, 0xf0c020, 0, 1); eye(C(9.8f), .930f, .225f, .036f, 0xf0c020, 0, 1);
}

static void T_troll(void)
{
    begin("monT"); part(R_BODY, BODY, 0, 0, 0); disp(D_SKIN, .008f, 12);
    mat(0x6f8a52, .25f, 0, 0); letter('T', .165f, .06f, 0, 6, 0, 10); blend(.09f); ell(0, .885f, .04f, .22f, .115f, .165f); ell(0, .52f, .01f, .150f, .20f, .165f); ell(0, .20f, .01f, .150f, .17f, .16f);
    mirror(1); ell(.30f, .925f, 0, .115f, .095f, .135f); ell(.115f, .03f, .08f, .115f, .055f, .16f); mirror(0);
    paint(); blend(.10f); mat(0x9aa86c, .25f, 0, 0); ell(0, .46f, .17f, .10f, .24f, .06f); add();
    mat(0x2c1310, .5f, 0, 0); cut(); blend(.025f); ell(0, .775f, .185f, .135f, .042f, .07f); add();
    mat(0x7a955a, .3f, 0, 0); blend(.03f); cap(-.13f, .735f, .165f, .030f, .13f, .735f, .165f, .030f); ell(0, .858f, .205f, .048f, .042f, .050f);
    mat(0x546c3a, .25f, 0, 0); blend(.03f); mirror(1); cap(.025f, .945f, .195f, .032f, .175f, .965f, .155f, .036f); mirror(0);
    mat(0x5a7340, .2f, 0, 0); blend(.012f); float w[][2] = { { -.06f, .60f }, { .08f, .54f }, { -.09f, .44f }, { .04f, .38f }, { .10f, .30f }, { -.05f, .26f }, { -.10f, .17f }, { .06f, .14f }, { -.30f, .955f }, { .34f, .90f }, { -.24f, .885f }, { .26f, .98f } }; for (int i = 0; i < 12; i++) ball(w[i][0], w[i][1], i > 7 ? .13f : .165f, .015f + .006f * (i % 3));
    mat(0x3c4a24, .05f, 0, .055f); blend(.03f); for (int i = 0; i < 5; i++) ell(-.12f + i * .06f, .985f, -.02f, .045f, .025f, .06f);
    for (int k = 0; k < 2; k++) { float s = k ? 1 : -1; part(k ? R_ARMR : R_ARML, .0110f, s * .34f, .90f, 0); disp(D_SKIN, .006f, 14); mat(0x678049, .25f, 0, 0); blend(.05f); cap(s * .37f, .90f, .02f, .080f, s * .42f, .66f, .07f, .062f); ell(s * .42f, .585f, .09f, .085f, .080f, .080f); blend(.02f); for (int i = 0; i < 4; i++) cap(s * (.355f + i * .044f), .565f, .145f, .030f, s * (.355f + i * .044f), .505f, .165f, .024f); mat(0x2e2a1c, .5f, 0, 0); blend(.004f); for (int i = 0; i < 4; i++) tooth(s * (.355f + i * .044f), .495f, .178f, .045f, .015f, 0, -1, .3f); }
    part(R_JAW, FINE, 0, .74f, .12f); mat(0xece0bc, .65f, 0, 0); blend(.004f); mirror(1); tooth(.082f, .745f, .195f, .120f, .026f, .10f, 1, .15f); tooth(.030f, .748f, .200f, .045f, .017f, 0, 1, .1f); mirror(0);
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xece0bc, .65f, 0, 0); mirror(1); tooth(.025f, .808f, .195f, .040f, .015f, 0, -1, .1f); tooth(.062f, .805f, .190f, .034f, .014f, 0, -1, .1f); mat(0x2e2a1c, .5f, 0, 0); for (int i = 0; i < 3; i++) tooth(.065f + i * .050f, .025f, .225f, .055f, .020f, 0, -.3f, 1); mirror(0);
    lid(0x546c3a, .36f, .20f); eye(-.092f, .895f, .180f, .048f, 0xd8a818, 0, 0); eye(.092f, .895f, .180f, .048f, 0xd8a818, 0, 0);
}

static void U_unicorn(void)
{
    begin("monU"); part(R_BODY, BODY, 0, 0, 0); disp(D_SKIN, .002f, 10);
    mat(0x2a2a3c, 1, 0, 0); letter('U', .130f, .03f, 0, 6, 0, 10); blend(.08f); ell(0, .16f, .03f, .26f, .135f, .15f); mirror(1); cap(.30f, .20f, 0, .085f, .30f, .90f, 0, .070f); mirror(0);
    blend(.06f); cap(0, .12f, .06f, .115f, 0, .46f, .10f, .085f); ell(0, .50f, .13f, .125f, .115f, .095f); cap(0, .48f, .17f, .080f, 0, .405f, .245f, .056f); mat(0x40405a, 1, 0, 0); ell(0, .400f, .255f, .058f, .046f, .042f); mat(0x08080c, .5f, 0, 0); cut(); blend(.005f); ell(-.024f, .410f, .296f, .010f, .014f, .012f); ell(.024f, .410f, .296f, .010f, .014f, .012f); add();
    mat(0x2a2a3c, 1, 0, 0); blend(.02f); mirror(1); cap(.090f, .59f, .10f, .034f, .135f, .73f, .09f, .006f); ell(.27f, .02f, .06f, .09f, .05f, .12f); mirror(0); mat(0x101018, .9f, 0, 0); blend(.01f); mirror(1); box(.27f, .005f, .08f, .09f, .022f, .12f, .02f, 0); mirror(0);
    mat(0x4a2c78, .4f, .03f, .055f); blend(.03f); for (int i = 0; i < 8; i++) { float t = i / 7.f; ell(-.385f, .22f + t * .66f, -.03f, .035f, .055f, .05f); ell(.385f, .22f + t * .66f, -.03f, .035f, .055f, .05f); } ell(0, .60f, .05f, .05f, .045f, .06f); ell(0, .50f, .0f, .05f, .10f, .05f);
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xf0dca0, .95f, .16f, 0); for (int s = -1; s <= 1; s += 2) { blend(.004f); cap(s * .30f, .93f, .02f, .036f, s * .33f, 1.30f, .05f, .004f); mat(0xc89c48, .95f, .10f, 0); for (int i = 0; i < 7; i++) { float t = i / 7.f; ring(s * (.30f + .03f * t), .96f + t * .34f, .02f + .03f * t, .034f * (1 - t) + .003f, .007f, 1); } mat(0xf0dca0, .95f, .16f, 0); }      /* a horn on each tip */
    lid(0x2a2a3c, .28f, .40f); eye(-.085f, .525f, .195f, .036f, 0xff3040, .9f, 1); eye(.085f, .525f, .195f, .036f, 0xff3040, .9f, 1);
}

static void V_vampire(void)
{
    begin("monV"); part(R_BODY, BODY, 0, 0, 0); disp(D_CLOTH, .004f, 12);
    mat(0x1c1822, .55f, 0, 0); letter('V', .135f, .04f, 0, 6, 0, 10); blend(.05f); mirror(1); cap(.345f, .95f, -.02f, .050f, .40f, 1.10f, -.05f, .012f); cap(.25f, .93f, -.02f, .050f, .22f, 1.02f, -.05f, .012f); mirror(0); ell(0, .03f, .03f, .12f, .045f, .12f);
    paint(); blend(.02f); mat(0xb01828, .7f, .04f, 0); mirror(1); box(.262f, .72f, .08f, .020f, .36f, .14f, .01f, -.36f); mirror(0); add();                                  /* red lining */
    part(R_HEAD, .0095f, 0, .5f, .03f); disp(D_NONE, 0, 1); mat(0xd8d4d0, .35f, 0, 0); blend(.05f); ell(0, .62f, .02f, .150f, .195f, .125f); cap(0, .52f, .06f, .095f, 0, .33f, .10f, .040f); ell(0, .575f, .150f, .020f, .045f, .035f); mirror(1); cap(.145f, .62f, 0, .025f, .195f, .73f, -.03f, .006f); mirror(0);
    mat(0x0e0c14, .9f, 0, 0); blend(.02f); ell(0, .770f, -.015f, .152f, .080f, .125f); cap(0, .765f, .100f, .034f, 0, .695f, .135f, .008f);                                      /* widow's peak */
    mat(0x1a1420, .5f, 0, 0); blend(.008f); mirror(1); cap(.030f, .672f, .140f, .012f, .108f, .705f, .108f, .010f); mirror(0); paint(); blend(.03f); mat(0x8a6a80, .3f, 0, 0); mirror(1); ell(.062f, .625f, .13f, .040f, .035f, .04f); mirror(0); add();
    mat(0x4a0810, .7f, 0, 0); cut(); blend(.01f); ell(0, .450f, .165f, .062f, .024f, .05f); add();
    part(R_JAW, FINE, 0, .46f, .08f); mat(0xc8c4c0, .35f, 0, 0); blend(.02f); cap(-.035f, .408f, .135f, .018f, .035f, .408f, .135f, .018f);
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xfaf6ea, .9f, .04f, 0); blend(.003f); mirror(1); tooth(.036f, .468f, .155f, .085f, .013f, 0, -1, .08f); tooth(.012f, .466f, .162f, .022f, .009f, 0, -1, 0); mirror(0); mat(0xc82030, .95f, .15f, 0); ball(0, .215f, .150f, .030f); mat(0xe0b84a, .95f, 0, 0); ring(0, .215f, .145f, .034f, .008f, 0);
    lid(0x8a6a80, .24f, .36f); eye(-.060f, .628f, .118f, .030f, 0xff2018, .85f, 1); eye(.060f, .628f, .118f, .030f, 0xff2018, .85f, 1);
}

static void W_wraith(void)
{
    begin("monW"); part(R_BODY, BODY, 0, 0, 0); disp(D_CLOTH, .010f, 8);
    mat(0x7f9cc8, .2f, .16f, 0); letter('W', .100f, .15f, 0, 6, 0, 3); letter('W', .100f, .15f, 0, 6, 7, 10); letter('W', .100f, .15f, 3, 6, 3, 7); blend(.08f); ell(0, .50f, .03f, .15f, .20f, .12f); mirror(1); cap(.30f, .90f, 0, .075f, .27f, .35f, 0, .075f); mirror(0);
    blend(.03f); for (int i = 0; i < 9; i++) { float x = -.24f + i * .06f; cap(x, .14f, (i % 3 - 1) * .045f, .045f, x * 1.15f + .02f * ((i * 5) % 3 - 1), -.02f + .05f * ((i * 7) % 4) / 3, (i % 2) * .07f - .035f, .005f); } mirror(1); for (int i = 0; i < 3; i++) cap(.34f, .80f - i * .18f, -.02f, .035f, .42f + .02f * i, .64f - i * .18f, -.05f, .004f); mirror(0);
    paint(); blend(.12f); mat(0x4a5870, .2f, .02f, 0); ell(0, .05f, 0, .4f, .16f, .2f); add();
    part(R_HEAD, .0095f, 0, .60f, .02f); disp(D_CLOTH, .005f, 12); mat(0x9cb8e0, .2f, .20f, 0); blend(.05f); ell(0, .72f, .05f, .130f, .150f, .110f); mat(0x04060a, .1f, 0, 0); cut(); blend(.02f); ell(0, .69f, .165f, .088f, .110f, .075f); add();
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xa8e8ff, 1, 1, 0); blend(.01f); mirror(1); ell(.038f, .725f, .105f, .017f, .012f, .012f); mirror(0); mat(0x3a4a60, .3f, .05f, 0); for (int i = 0; i < 5; i++) cap(-.03f + i * .015f, .665f, .10f, .003f, -.032f + i * .016f, .620f, .105f, .003f);
    for (int k = 0; k < 2; k++) { float s = k ? 1 : -1; part(k ? R_ARMR : R_ARML, .0085f, s * .22f, .62f, .04f); mat(0x7f9cc8, .2f, .16f, 0); blend(.03f); cap(s * .24f, .66f, .04f, .055f, s * .20f, .50f, .20f, .036f); mat(0xc8d4e4, .3f, .10f, 0); blend(.008f); for (int i = 0; i < 4; i++) { float x = s * (.225f - i * .026f); cap(x, .49f, .22f, .011f, x, .455f, .27f, .009f); cap(x, .455f, .27f, .009f, x - s * .004f, .395f, .295f, .003f); } }
}

static void X_xeroc(void)
{
    begin("monX"); part(R_BODY, BODY, 0, 0, 0); disp(D_SKIN, .004f, 16);
    mat(0x7a4a96, .7f, 0, 0); letter('X', .100f, .1f, 0, 6, 0, 10); blend(.05f); ell(0, .5f, .02f, .155f, .135f, .13f);
    mat(0xc08a3c, .6f, 0, 0); blend(.02f); mirror(1); float jy[] = { .93f, .78f, .66f, .34f, .22f, .07f }, jx[] = { .31f, .25f, .16f, .16f, .25f, .31f }; for (int i = 0; i < 6; i++) ball(jx[i], jy[i], .02f, .085f - .012f * (i % 2)); mirror(0);  /* too many joints */
    mat(0x5c3474, .7f, 0, 0); blend(.02f); mirror(1); cap(.33f, .94f, .02f, .045f, .43f, 1.02f, .10f, .010f); cap(.33f, .94f, .02f, .045f, .28f, 1.06f, .10f, .010f); cap(.33f, .05f, .02f, .045f, .42f, -.02f, .12f, .010f); cap(.33f, .05f, .02f, .045f, .29f, -.02f, .14f, .010f); mirror(0);
    mat(0x30102c, .8f, 0, 0); cut(); blend(.015f); ell(0, .475f, .155f, .092f, .048f, .06f); add();
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xf4eccc, .8f, 0, 0); blend(.003f); teeth_row(-.075f, .075f, .513f, .135f, 7, .045f, .011f, -1, .01f); teeth_row(-.065f, .065f, .435f, .135f, 6, .038f, .010f, 1, .01f);
    eye(0, .585f, .125f, .044f, 0x40d0c0, 0, 0); eye(-.095f, .565f, .110f, .028f, 0xe0b020, 0, 0); eye(.095f, .565f, .110f, .028f, 0xe0b020, 0, 0); eye(-.25f, .78f, .085f, .025f, 0xd04040, 0, 0); eye(.25f, .78f, .085f, .025f, 0xd04040, 0, 0); eye(-.25f, .22f, .085f, .025f, 0x40d0c0, 0, 0); eye(.25f, .22f, .085f, .025f, 0xe0b020, 0, 0);
}

static void Y_yeti(void)
{
    begin("monY"); part(R_BODY, BODY, 0, 0, 0); disp(D_SKIN, .004f, 14);
    mat(0xe8ecf0, .1f, 0, .062f); letter('Y', .140f, .08f, 0, 6, 0, 10); blend(.08f); ell(0, .50f, .02f, .165f, .155f, .155f); ell(0, .22f, .01f, .145f, .20f, .15f); mirror(1); cap(.12f, .62f, 0, .095f, .30f, .92f, 0, .080f); mirror(0);
    mat(0x86a0b4, .25f, 0, 0); blend(.03f); ell(0, .555f, .135f, .132f, .118f, .062f); mat(0x9ab4c6, .3f, 0, 0); ell(0, .545f, .198f, .042f, .030f, .026f); cap(-.06f, .455f, .165f, .030f, .06f, .455f, .165f, .030f); mirror(1); ell(.095f, .02f, .10f, .085f, .040f, .13f); ell(.315f, .98f, .03f, .065f, .058f, .055f); mirror(0);
    mat(0x1c1c2c, .6f, 0, 0); cut(); blend(.01f); ell(0, .492f, .196f, .082f, .028f, .04f); add();
    mat(0xf4f8fc, .1f, 0, .040f); blend(.02f); mirror(1); cap(.026f, .645f, .185f, .020f, .118f, .640f, .155f, .024f); mirror(0);
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xf6f0dc, .7f, 0, 0); blend(.003f); mirror(1); tooth(.055f, .512f, .205f, .070f, .015f, 0, -1, .1f); tooth(.018f, .514f, .210f, .030f, .010f, 0, -1, .1f); tooth(.034f, .468f, .205f, .050f, .013f, 0, 1, .1f); mat(0x2c3444, .8f, 0, 0); for (int i = 0; i < 4; i++) { tooth(.270f + i * .030f, 1.015f, .055f, .085f, .015f, (i - 1.5f) * .22f, 1, .35f); } for (int i = 0; i < 3; i++) tooth(.055f + i * .040f, .015f, .215f, .050f, .014f, 0, -.2f, 1); mirror(0);
    lid(0x6c8698, .30f, .22f); eye(-.058f, .592f, .172f, .036f, 0x2060e0, 0, 0); eye(.058f, .592f, .172f, .036f, 0x2050d0, 0, 0);
}

static void Z_zombie(void)
{
    begin("monZ"); part(R_BODY, BODY, 0, 0, 0); disp(D_SKIN, .007f, 13);
    mat(0x82906a, .3f, 0, 0); letter('Z', .125f, .10f, 0, 6, 0, 10); blend(.06f); ell(C(5.4f), .92f, .03f, .19f, .085f, .135f); cap(C(8.0f), .80f, 0, .075f, C(3.2f), .20f, 0, .080f); ell(C(3.6f), .03f, .08f, .10f, .05f, .14f); ell(C(8.2f), .03f, .06f, .10f, .05f, .14f);
    paint(); blend(.05f); mat(0x7a4a50, .3f, 0, 0); ell(C(7.2f), .66f, .10f, .07f, .06f, .06f); ell(C(3.0f), .13f, .1f, .08f, .05f, .06f); ell(C(3.0f), .97f, .1f, .07f, .04f, .06f); add();
    mat(0x4a5068, .05f, 0, 0); blend(.012f); cap(C(6.6f), .56f, 0, .098f, C(4.4f), .30f, 0, .104f); mat(0x3a4058, .05f, 0, 0); for (int i = 0; i < 4; i++) cap(C(4.6f) - i * .035f, .27f - .01f * i, .06f, .026f, C(4.4f) - i * .040f, .19f - .02f * (i % 2), .09f, .005f);                   /* rags */
    mat(0x2c1414, .5f, 0, 0); cut(); blend(.012f); ell(C(5.4f), .845f, .150f, .115f, .030f, .055f); ell(C(7.55f), .70f, .085f, .030f, .040f, .04f); add();
    part(R_EXTRA, FINE, 0, 0, 0); mat(0xd8cfa4, .5f, 0, 0); blend(.003f); float tx[] = { -.09f, -.05f, .01f, .045f, .09f }; for (int i = 0; i < 5; i++) box(C(5.4f) + tx[i], i & 1 ? .868f : .828f, .148f, .012f, .019f, .010f, .005f, .1f * (i - 2)); for (int i = 0; i < 3; i++) cap(C(7.2f), .725f - i * .022f, .072f, .007f, C(7.9f), .715f - i * .022f, .078f, .007f);
    mat(0x1e1a18, .3f, 0, 0);                                                /* stitched at the joints */
    float st[][5] = { { 2.0f, .99f, 2.6f, .86f, .13f }, { 8.6f, .84f, 7.6f, .775f, .10f }, { 3.6f, .275f, 2.4f, .205f, .105f }, { 6.8f, .14f, 6.6f, .0f, .13f } };
    for (int k = 0; k < 4; k++) { float *q = st[k], x0 = C(q[0]), x1 = C(q[2]), dx = x1 - x0, dy = q[3] - q[1], l = sqrtf(dx * dx + dy * dy); cap(x0, q[1], q[4] + .004f, .006f, x1, q[3], q[4] + .004f, .006f); for (int i = 0; i < 5; i++) { float t = (i + .5f) / 5, cx = x0 + dx * t, cy = q[1] + dy * t; cap(cx - dy / l * .022f, cy + dx / l * .022f, q[4], .006f, cx + dy / l * .022f, cy - dx / l * .022f, q[4], .006f); } }
    mat(0xb8a89a, .5f, 0, 0); blend(.01f); cap(C(6.9f), .915f, .155f, .007f, C(7.2f), .84f, .19f, .006f);
    part(R_ARML, .0100f, C(8.4f), .90f, 0); disp(D_SKIN, .004f, 18); mat(0x82906a, .3f, 0, 0); blend(.04f); cap(C(8.6f), .89f, .04f, .052f, C(9.0f), .80f, .25f, .036f); blend(.012f); for (int i = 0; i < 4; i++) cap(C(8.6f) + i * .026f, .80f, .27f, .014f, C(8.5f) + i * .030f, .765f - .015f * (i % 2), .35f, .008f);
    part(R_ARMR, .0100f, C(2.4f), .90f, 0); disp(D_SKIN, .004f, 18); mat(0x82906a, .3f, 0, 0); blend(.04f); cap(C(2.0f), .89f, .04f, .052f, C(1.6f), .74f, .23f, .036f); blend(.012f); for (int i = 0; i < 4; i++) cap(C(1.1f) + i * .026f, .735f, .25f, .014f, C(1.0f) + i * .030f, .685f - .015f * (i % 2), .32f, .008f);
    lid(0x6a7656, .40f, -.25f); eye(C(3.9f), .925f, .145f, .042f, 0xa8a890, 0, 0); lid(0, 0, 0); eye(C(7.25f), .82f, .205f, .036f, 0xa8a890, 0, 0);
}

/* ------------------------------------------------------------------ things on the floor, about a third of a square tall */
static void items_(void)
{
    char n[8]; int it = 0;
#define ITEM snprintf(n, 8, "item%d", it++); begin(n); part(R_BODY, .0065f, 0, 0, 0)
    /* gold *: a star-shaped glinting heap */
    ITEM; mat(0xf2b92c, 1, .10f, 0); blend(.010f); for (int i = 0; i < 6; i++) { float a = i * 1.0472f; cap(0, .05f, 0, .055f, cosf(a) * .25f, .012f, sinf(a) * .25f, .014f); } ell(0, .05f, 0, .12f, .085f, .12f);
    blend(.001f); for (int i = 0; i < 60; i++) { float a = i * 2.4f, r = .030f + .0040f * i; float y = .145f - r * .52f + .006f * (i % 3); if (y < .008f) y = .008f; if (i % 4 == 0) cap(cosf(a) * r, y, sinf(a) * r, .024f, cosf(a) * (r + .007f), y + .004f, sinf(a) * (r + .007f), .024f); else ell(cosf(a) * r, y + .008f, sinf(a) * r, .027f, .0085f, .027f); } mat(0xe03050, 1, .2f, 0); ball(.05f, .115f, .03f, .017f); mat(0x40c0e0, 1, .2f, 0); ball(-.07f, .095f, -.02f, .015f);
    /* potion !: a tall flask over a hanging drop */
    ITEM; mat(0xb8d8d0, 1, .02f, 0); blend(.02f); cap(0, .20f, 0, .062f, 0, .30f, 0, .050f); cap(0, .30f, 0, .030f, 0, .40f, 0, .024f); ring(0, .405f, 0, .026f, .010f, 1); mat(0xa03cd8, 1, .35f, 0); paint(); blend(.01f); box(0, .20f, 0, .2f, .055f, .2f, .001f, 0); add(); mat(0x8a5a2c, .2f, 0, 0); blend(.003f); cap(0, .41f, 0, .022f, 0, .435f, 0, .020f);
    mat(0xa03cd8, 1, .45f, 0); blend(.02f); ball(0, .055f, 0, .036f); cap(0, .07f, 0, .026f, 0, .115f, 0, .003f);
    /* scroll ?: curled into a question mark */
    ITEM; mat(0xe2cf9c, .1f, 0, 0); blend(.012f); { float px = -.09f, py = .30f; for (int i = 1; i <= 12; i++) { float a = 3.1f - i * .40f, qx = .095f * cosf(a) + .005f, qy = .32f + .090f * sinf(a); if (i > 9) { qx = .012f; qy = .245f - (i - 10) * .040f; } for (int z = -2; z <= 2; z++) cap(px, py, z * .026f, .014f, qx, qy, z * .026f, .014f); px = qx; py = qy; } } cap(.0f, .055f, -.055f, .032f, 0, .055f, .055f, .032f); paint(); blend(.004f); mat(0x4a2c1a, .1f, 0, 0); for (int i = 0; i < 5; i++) box(0, .40f - i * .037f, 0, .2f, .004f, .038f, .002f, 0); add(); mat(0xb02028, .6f, 0, 0); blend(.003f); ell(0, .055f, .088f, .020f, .020f, .010f);
    /* food :: two stacked ration cakes */
    ITEM; disp(D_SKIN, .003f, 26); mat(0xb07a3c, .15f, 0, 0); blend(.012f); for (int k = 0; k < 2; k++) { float y = .065f + k * .175f; ell(0, y, 0, .115f, .055f, .115f); box(0, y - .015f, 0, .10f, .035f, .10f, .03f, .0f); mat(0x7a4a20, .15f, 0, 0); ell(0, y + .038f, 0, .085f, .022f, .085f); mat(0xe8d0a0, .2f, 0, 0); blend(.002f); for (int i = 0; i < 6; i++) ell(cosf(i * 1.05f + k) * .05f, y + .058f, sinf(i * 1.05f + k) * .05f, .010f, .005f, .006f); mat(0xb07a3c, .15f, 0, 0); blend(.012f); } mat(0x9a3030, .1f, 0, 0); blend(.004f); box(0, .15f, 0, .012f, .15f, .118f, .004f, 0);
    /* weapon ): a curved blade */
    ITEM; blend(.006f); mat(0xc8d2dc, 1, 0, 0); { float px = -.045f, py = .12f; for (int i = 1; i <= 9; i++) { float a = -.62f + i * .20f, qx = -.20f + .235f * cosf(a), qy = .28f + .235f * sinf(a); if (i > 1) for (int z = -1; z <= 1; z++) cap(px + z * .012f, py, 0, .010f - .006f * (z == 1), qx + z * .012f, qy, 0, i == 9 ? .003f : .010f - .006f * (z == 1)); px = qx; py = qy; } } mat(0xd8a838, .9f, 0, 0); cap(-.062f, .175f, 0, .014f, .058f, .125f, 0, .014f); mat(0x4a2c18, .2f, 0, 0); cap(-.004f, .165f, 0, .012f, .0f, .13f, 0, .014f); cap(-.018f, .14f, 0, .016f, -.055f, .055f, 0, .015f); mat(0xd8a838, .9f, 0, 0); ball(-.06f, .045f, 0, .020f);
    /* armor ]: a bracket-shaped breastplate */
    ITEM; mat(0x98a4b0, .95f, 0, 0); blend(.025f); box(.05f, .22f, 0, .050f, .20f, .055f, .03f, 0); box(-.02f, .385f, 0, .115f, .035f, .060f, .025f, 0); box(-.02f, .055f, 0, .115f, .035f, .060f, .025f, 0); ell(.02f, .24f, .045f, .085f, .13f, .035f); mat(0xd0a440, .95f, 0, 0); blend(.004f); for (int i = 0; i < 4; i++) { ball(-.10f + i * .055f, .385f, .062f, .010f); ball(-.10f + i * .055f, .055f, .062f, .010f); } ell(.03f, .25f, .078f, .022f, .034f, .012f);
    /* ring =: two parallel bands */
    ITEM; mat(0xf0c23c, 1, .10f, 0); blend(.004f); ring(0, .12f, 0, .085f, .017f, 1); ring(0, .20f, 0, .085f, .017f, 1); blend(.004f); cap(.085f, .12f, 0, .012f, .085f, .20f, 0, .012f); cap(-.085f, .12f, 0, .012f, -.085f, .20f, 0, .012f); mat(0x38e0a0, 1, .55f, 0); ball(0, .16f, .092f, .030f);
    /* wand /: a leaning stick with a glowing tip */
    ITEM; disp(D_BARK, .003f, 20); mat(0x6a4426, .3f, 0, 0); blend(.012f); cap(-.13f, .03f, 0, .022f, .12f, .37f, 0, .014f); mat(0xb08a40, .9f, 0, 0); blend(.003f); ball(-.135f, .024f, 0, .028f); cap(-.02f, .18f, 0, .021f, .0f, .205f, 0, .021f); cap(.095f, .335f, 0, .020f, .112f, .36f, 0, .020f); mat(0x70c8ff, 1, 1, 0); ell(.138f, .395f, 0, .026f, .034f, .026f);
    /* the Amulet of Yendor ,: a teardrop shaped like a comma */
    ITEM; mat(0xffd860, 1, .55f, 0); blend(.03f); ball(0, .22f, 0, .078f); cap(.03f, .19f, 0, .052f, -.02f, .085f, 0, .028f); cap(-.02f, .085f, 0, .028f, -.075f, .035f, 0, .004f); mat(0xff3a2a, 1, 1, 0); blend(.004f); ball(.0f, .225f, .055f, .036f); mat(0xd8a020, 1, .1f, 0); ring(0, .225f, .062f, .042f, .009f, 0); blend(.002f); for (int i = 0; i < 22; i++) { float a = -1.05f + i * .25f; ball(cosf(a) * .115f, .39f + sinf(a) * .115f, 0, .011f); }
    /* trap ^: a caret of spikes */
    ITEM; mat(0x3c3632, .4f, 0, 0); blend(.01f); ring(0, .012f, 0, .30f, .018f, 1); mat(0xa8adb4, .95f, 0, 0); blend(.004f); for (int i = 0; i < 9; i++) { float t = (i - 4) / 4.f; cap(t * .24f, 0, fabsf(t) * .22f - .10f, .030f, t * .24f, .24f - fabsf(t) * .10f, fabsf(t) * .22f - .10f, .003f); }
    /* stairs %: two rings joined by a slanting stair */
    ITEM; disp(D_STONE, .004f, 14); mat(0x8f9aa6, .5f, .05f, 0); blend(.012f); for (int i = 0; i < 8; i++) { float t = i / 7.f; box(-.21f + t * .42f, .10f + t * .62f, 0, .050f, .026f, .15f, .010f, 0); } mat(0x9adcff, .9f, .75f, 0); blend(.01f); ring(-.20f, .66f, .04f, .105f, .030f, 0); ring(.20f, .16f, .04f, .105f, .030f, 0);
    /* magic $: a glowing sigil */
    ITEM; mat(0xe060ff, 1, 1, 0); blend(.02f); { float px = .085f, py = .34f; for (int i = 1; i <= 16; i++) { float t = i / 16.f, a = .6f + t * 2 * 3.1416f * .5f; float qx = t < .5f ? .085f * cosf(.4f + t * 2 * 3.9f) : -.085f * cosf(.4f + (1 - t) * 2 * 3.9f), qy = t < .5f ? .295f + .065f * sinf(.4f + t * 2 * 3.9f) : .165f - .065f * sinf(.4f + (1 - t) * 2 * 3.9f); cap(px, py, 0, .017f, qx, qy, 0, .017f); px = qx; py = qy; (void)a; } } cap(0, .08f, 0, .010f, 0, .385f, 0, .010f);
}

/* ------------------------------------------------------------------ the hero's gauntlet and what it holds */
static void gauntlet(void)
{
    part(R_BODY, .0065f, 0, 0, 0); disp(D_NONE, 0, 1); blend(.018f);
    mat(0x5a3c24, .3f, 0, 0); cap(0, -.34f, .02f, .060f, 0, -.10f, 0, .046f);                       /* sleeve and leather */
    mat(0x7c838c, .95f, 0, 0); blend(.008f); cap(0, -.24f, .015f, .064f, 0, -.115f, .004f, .055f); ring(0, -.115f, .004f, .052f, .010f, 1); ring(0, -.235f, .015f, .062f, .010f, 1);
    mat(0x6b4629, .3f, 0, 0); blend(.016f); ell(0, -.045f, 0, .050f, .054f, .040f);
    for (int i = 0; i < 4; i++) { float y = -.080f + i * .027f; cap(-.036f, y, -.006f, .0165f, .030f, y + .002f, -.034f, .0155f); cap(-.036f, y, -.006f, .0170f, -.024f, y, .026f, .0165f); }
    cap(.036f, -.03f, .010f, .019f, .018f, .024f, .034f, .015f);
    /* a steel plate over the back of the hand, with the @ engraved in it */
    mat(0x99a1aa, .95f, 0, 0); blend(.004f); ell(.002f, -.046f, .026f, .043f, .049f, .024f); for (int i = 0; i < 4; i++) ball(-.030f, -.080f + i * .027f, .034f, .0085f);
    part(R_BODY, .0028f, 0, 0, 0); mat(0xffc850, .95f, .55f, 0); blend(.001f);
    #define PZ(X, Y) (.0275f + .024f * sqrtf(fmaxf(0, 1 - ((X) - .002f) * ((X) - .002f) / (.043f * .043f) - ((Y) + .046f) * ((Y) + .046f) / (.049f * .049f))))
    float cy = -.046f;
    for (int i = 0; i < 16; i++) { float a = -.75f + i * .34f, b = a + .34f, x0 = .002f + cosf(a) * .027f, y0 = cy + sinf(a) * .031f, x1 = .002f + cosf(b) * .027f, y1 = cy + sinf(b) * .031f; cap(x0, y0, PZ(x0, y0), .0034f, x1, y1, PZ(x1, y1), .0034f); }
    for (int i = 0; i < 8; i++) { float a = i * .7854f, b = a + .7854f, x0 = cosf(a) * .011f, y0 = cy + sinf(a) * .012f, x1 = cosf(b) * .011f, y1 = cy + sinf(b) * .012f; cap(x0, y0, PZ(x0, y0), .0034f, x1, y1, PZ(x1, y1), .0034f); }
    cap(.0125f, cy + .014f, PZ(.0125f, cy + .014f), .0032f, .0155f, cy - .013f, PZ(.0155f, cy - .013f), .0032f); cap(.0155f, cy - .013f, PZ(.0155f, cy - .013f), .0032f, .025f, cy - .010f, PZ(.025f, cy - .010f), .0032f);
}
static void hands_(void)
{
    char n[8];
    for (int h = 0; h < 11; h++) {
        snprintf(n, 8, "hand%d", h); begin(n); gauntlet(); if (h == 9) continue;
        part(R_BODY, .0060f, 0, 0, 0); blend(.006f);
        switch (h) {
        case 0: mat(0x5a3820, .3f, 0, 0); cap(0, -.12f, .012f, .013f, 0, .30f, .012f, .014f); mat(0x8d949c, .95f, 0, 0); ball(0, .34f, .012f, .050f); ring(0, .285f, .012f, .018f, .007f, 1); mat(0xb4bcc4, .95f, 0, 0); for (int i = 0; i < 8; i++) { float a = i * .785f; for (int k = -1; k <= 1; k++) if (!(k && i & 1)) tooth(cosf(a) * .044f, .34f + k * .032f, .012f + sinf(a) * .044f, .040f, .013f, cosf(a), k * .75f, sinf(a)); } tooth(0, .38f, .012f, .05f, .014f, 0, 1, 0); break;       /* mace */
        case 1: case 5: { float l = h == 5 ? .70f : .52f, w = h == 5 ? .026f : .020f; mat(0xc8d2dc, 1, 0, 0); blend(.002f); box(0, .06f + l / 2, .012f, w, l / 2, .0065f, .004f, 0); cap(0, .06f + l, .012f, .009f, 0, .10f + l, .012f, .002f); mat(0x8d96a0, 1, 0, 0); box(0, .04f + l * .42f, .012f, .005f, l * .40f, .0085f, .003f, 0); mat(0xd0a038, .95f, 0, 0); blend(.006f); cap(h == 5 ? -.10f : -.075f, .055f, .012f, .012f, h == 5 ? .10f : .075f, .055f, .012f, .012f); mat(0x3a2418, .2f, 0, 0); cap(0, -.10f, .012f, .013f, 0, .05f, .012f, .013f); mat(0xd0a038, .95f, 0, 0); ball(0, -.115f, .012f, .022f); } break;       /* long sword, two-handed sword */
        case 2: { mat(0x7a4c26, .4f, 0, 0); float px = 0, py = 0; for (int s = -1; s <= 1; s += 2) { px = 0; py = -.02f; for (int i = 1; i <= 7; i++) { float t = i / 7.f, qy = -.02f + s * t * .38f, qx = -.13f * t * t * (1.3f - .5f * t); cap(px, py, .012f, .014f - .001f * i, qx, qy, .012f, .013f - .001f * i); px = qx; py = qy; } mat(0xe8e0cc, .2f, 0, 0); cap(px, py, .012f, .003f, -.104f, -.02f, .012f, .003f); mat(0x7a4c26, .4f, 0, 0); } } break;       /* short bow */
        case 3: case 6: mat(0xb89058, .3f, 0, 0); cap(0, -.16f, .012f, .008f, 0, h == 3 ? .34f : .20f, .012f, .008f); mat(0xc0c8d0, 1, 0, 0); cap(0, h == 3 ? .34f : .20f, .012f, .018f, 0, h == 3 ? .41f : .28f, .012f, .002f); mat(0xc03030, .1f, 0, 0); for (int i = 0; i < 3; i++) { float a = i * 2.09f; cap(cosf(a) * .008f, -.15f, .012f + sinf(a) * .008f, .005f, cosf(a) * .030f, -.17f, .012f + sinf(a) * .030f, .004f); } break;       /* arrow, dart */
        case 4: mat(0xc8d2dc, 1, 0, 0); blend(.002f); box(0, .15f, .012f, .015f, .10f, .006f, .004f, 0); cap(0, .24f, .012f, .009f, 0, .29f, .012f, .002f); mat(0x9a7a38, .9f, 0, 0); cap(-.045f, .042f, .012f, .010f, .045f, .042f, .012f, .010f); mat(0x2c2430, .3f, 0, 0); cap(0, -.09f, .012f, .012f, 0, .035f, .012f, .012f); mat(0x9a7a38, .9f, 0, 0); ball(0, -.10f, .012f, .017f); break;       /* dagger */
        case 7: mat(0xaab4bc, 1, 0, 0); blend(.004f); for (int i = 0; i < 6; i++) { float a = i * 1.0472f; cap(cosf(a) * .015f, .075f + sinf(a) * .015f, .030f, .012f, cosf(a) * .080f, .075f + sinf(a) * .080f, .030f, .002f); } cut(); ball(0, .075f, .030f, .012f); add(); break;       /* shuriken */
        case 8: mat(0x8a6238, .3f, 0, 0); cap(0, -.30f, .012f, .013f, 0, .56f, .012f, .012f); mat(0xc8d2dc, 1, 0, 0); cap(0, .57f, .012f, .026f, 0, .72f, .012f, .002f); mat(0xb03028, .1f, 0, 0); cap(0, .53f, .012f, .020f, 0, .56f, .012f, .018f); break;       /* spear */
        case 10: mat(0x8a6238, .4f, 0, 0); cap(0, -.12f, .012f, .015f, 0, .30f, .012f, .012f); mat(0x9ad0ff, 1, .5f, 0); ball(0, .32f, .012f, .022f); break;       /* anything else */
        }
    }
}

void models(void)
{
    A_aquator(); B_bat(); C_centaur(); D_dragon(); E_emu(); F_flytrap(); G_griffin(); H_hobgoblin(); I_ice(); J_jabberwock(); K_kestrel(); L_leprechaun(); M_medusa();
    N_nymph(); O_orc(); P_phantom(); Q_quagga(); R_rattlesnake(); S_snake(); T_troll(); U_unicorn(); V_vampire(); W_wraith(); X_xeroc(); Y_yeti(); Z_zombie();
    items_(); hands_();
}
