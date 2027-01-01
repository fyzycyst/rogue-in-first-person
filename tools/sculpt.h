/* sculpt.h - a little clay: signed-distance shapes, smoothly joined, turned into meshes. */
#ifndef SCULPT_H
#define SCULPT_H
enum { R_BODY = 0, R_JAW, R_ARML, R_ARMR, R_TAIL, R_HEAD, R_EYE, R_EXTRA };
enum { D_NONE, D_SKIN, D_SCALE, D_STONE, D_ICE, D_BARK, D_CLOTH, D_FEATHER, D_CRACK };
void begin(const char *name);
void part(int role, float cell, float px, float py, float pz);
void disp(int kind, float amp, float freq);
/* material and blending for the shapes that follow */
void mat(unsigned rgb, float gloss, float glow, float fur);
void blend(float k);
void mirror(int on);                    /* also place each shape at -x */
/* shapes */
void ball(float x, float y, float z, float r);
void ell(float x, float y, float z, float rx, float ry, float rz);
void cap(float x0, float y0, float z0, float r0, float x1, float y1, float z1, float r1);
void box(float x, float y, float z, float hx, float hy, float hz, float round, float rotz);
void ring(float x, float y, float z, float R, float r, float axis);     /* axis: 0 faces z, 1 lies flat */
/* the same shapes, cut away or only painted on */
void cut(void); void paint(void); void add(void);
/* DEC letters: each run of dots becomes a rounded slab */
void letter(char c, float depth, float swell, int row0, int row1, int col0, int col1);
float CX(float col); float RY(float row);       /* dot coordinates to model space */
/* common bits */
void eye(float x, float y, float z, float r, unsigned iris, float glow, int slit);
void lid(unsigned rgb, float droop, float tilt);     /* eyes made after this get a lid: droop 0..1, tilt >0 scowls */
void tooth(float x, float y, float z, float len, float r, float dx, float dy, float dz);
void models(void);
#endif
