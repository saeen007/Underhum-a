/* SPDX-License-Identifier: GPL-3.0-or-later
 * UNDERHUM: putting it on the screen. Stamps (art.h) go down back to front; a stamp's bytes are material and shade, and each
 * layer has its own colours for those, sixteen depths of mist of them, so one tree can be near, far, or half gone. */
#define SCR 240
enum { L_OUM, L_HILLS, L_DIST, L_MID, L_PLAY, L_NEAR, L_UFAR, L_UPLAY, NLAYER };       /* the last two: under the river */
static const float PAR[NLAYER] = {0.049f, 0.056f, 0.20f, 0.45f, 1.0f, 1.5f, 0.5f, 1.0f};
#define MISTS 16
static uint16_t tints[NLAYER][MISTS][256] __attribute__((aligned(4))) PLAT_POOL;
#define SKY_H 200
static uint16_t sky_px[SKY_H * SCR] __attribute__((aligned(4))) PLAT_POOL;
static uint8_t mist_of[NLAYER][SCR];     /* each row's mist */
static int by0, by1;                     /* the band being drawn */
static int uw_y = 9999;                  /* the river's surface on the screen: things on the play layer are under water below it */
static uint16_t uw_col;


typedef struct { float r, g, b; } col_t;
static col_t WATER_C;                    /* the water's colour */
static uint16_t WATER_L;                 /* the light on it */
static col_t cmix(col_t a, col_t b, float k) { col_t c = {a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k}; return c; }
static uint16_t c565(col_t c) { return (uint16_t)RGB((uint32_t)fm_clampf(c.r, 0, 255), (uint32_t)fm_clampf(c.g, 0, 255), (uint32_t)fm_clampf(c.b, 0, 255)); }

static inline uint32_t spread(uint32_t c) { return (c | c << 16) & 0x07E0F81Fu; }
static inline uint16_t mixs(uint16_t under, uint32_t over, uint32_t a)       /* under: as the screen has it; over: spread; a 0..32 */
{
    uint32_t u = spread(swap16(under));
    u = (u + (((over - u) * a) >> 5)) & 0x07E0F81Fu;
    return swap16((u | u >> 16) & 0xFFFFu);
}

typedef struct { float amp, ph; int hang; float grow; } sway_t;
static float draw_t;

/* the camera's zoom. Everything is drawn at its size, never a finished picture stretched: the near layers grow and shrink more
 * than the far ones. The point that stays where it is: 120 across, 200 down. Z: what limbs, lights and lines are drawn at */
#define ZAX 120.0f
#define ZAY 200.0f
static const float ZW[NLAYER] = {0.22f, 0.28f, 0.5f, 0.75f, 1.0f, 1.2f, 0.6f, 1.0f};
static float cam_z = 1.0f, Z = 1.0f;
static float zof(int layer) { return 1.0f + (cam_z - 1.0f) * ZW[layer]; }
static inline float zx(float x) { return ZAX + (x - ZAX) * Z; }
static inline float zy(float y) { return ZAY + (y - ZAY) * Z; }

static void stamp(int id, float xf, float yf, int layer, int flip, const sway_t *w)
{
    const stamp_t *s = &STAMPS[id];
    int h = s->h, wd = s->w, yy, y0, y1;
    float z = zof(layer), gr = w ? w->grow : 0.0f, fx = ZAX + (xf - ZAX) * z, fy = ZAY + (yf - gr - ZAY) * z, hh = (float)h + gr, iz = 1.0f / z, rk = iz * (float)h / hh;
    int hard = z < 0.93f && (layer == L_DIST || layer == L_MID);             /* far leaves, made small: their edges need no blending */
    int one = z > 0.999f && z < 1.001f, ix = (int)(xf + 4096.5f) - 4096, iy = (int)(yf + 4096.5f) - 4096;
    uint32_t inv = (uint32_t)(iz * 65536.0f + 0.5f);
    int32_t zq = (int32_t)(z * 65536.0f + 0.5f);
    if (fx > (float)SCR + 14.0f || fx + (float)wd * z < -14.0f) return;
    if (one) { fy = (float)iy - gr; y0 = (int)fm_floorf(fy); y1 = iy + h; }
    else { y0 = (int)fm_floorf(fy + 0.5f); y1 = (int)fm_floorf(fy + hh * z + 0.5f); }
    if (y0 < by0) y0 = by0;
    if (y1 > by1) y1 = by1;
    for (yy = y0; yy < y1; yy++) {
        int row = one && gr == 0.0f ? yy - iy : (int)(((float)yy + 0.5f - fy) * rk), px = ix, dir = flip ? -1 : 1;
        float shift = 0.0f;
        const uint8_t *d, *e;
        int ly = layer == L_PLAY && yy >= uw_y ? L_UPLAY : layer;
        const uint16_t *pl = tints[ly][mist_of[ly][yy]];
        uint16_t *o = cv_px + yy * SCR;
        if (row < 0) row = 0;
        if (row >= h) row = h - 1;
        if (w && w->amp > 0.0f) {
            float k = w->hang ? (float)row / (float)h : 1.0f - (float)row / (float)h;
            shift = w->amp * k * (fm_sinf(draw_t * 1.1f + w->ph + k * 1.3f) + 0.35f * fm_sinf(draw_t * 2.7f + w->ph * 2.0f));
        }
        {                                /* every eighth row's place is written down; from there on, add */
            const uint8_t *l = STAMP_LEN + s->row + (row & ~7), *m = STAMP_LEN + s->row + row;
            uint32_t n = 0;
            while (l < m) n += *l++;
            d = STAMP_DATA + s->at + STAMP_ROW8[(s->row + row) >> 3] + (n << s->half); e = d + ((uint32_t)*m << s->half);
        }
        if (one) {
            px += (int)(shift + 64.5f) - 64;
            if (flip) px += wd - 1;
            while (d < e) {
                int t = *d >> 6, n = (*d & 63) + 1, i, a = 0, b = n;
                d++;
                if (dir > 0 ? px >= SCR : px < 0) break;
                if (t == 0) { px += dir * n; continue; }
                if (dir > 0) { if (px < 0) a = -px; if (px + n > SCR) b = SCR - px; }
                else { if (px >= SCR) a = px - SCR + 1; if (px - n + 1 < 0) b = px + 1; }
                if (t == 1) { for (i = a; i < b; i++) o[px + dir * i] = pl[d[i]]; d += n; }
                else if (t == 3) { uint16_t c = pl[*d++]; for (i = a; i < b; i++) o[px + dir * i] = c; }
                else { for (i = a; i < b; i++) o[px + dir * i] = mixs(o[px + dir * i], spread(swap16(pl[d[2 * i]])), (uint32_t)d[2 * i + 1] * 2u); d += 2 * n; }
                px += dir * n;
            }
        } else {                         /* any size: each screen pixel looks up the stamp's nearest */
            int32_t x16 = (int32_t)((fx + shift * z) * 65536.0f);            /* where the stamp's left edge lands */
            int p = 0;
            while (d < e) {
                int t = *d >> 6, n = (*d & 63) + 1, q = flip ? wd - p - n : p, a, b, i;
                int32_t l = x16 + q * zq, r = l + n * zq;
                const uint8_t *c = d + 1;
                uint32_t u;
                d++; p += n;
                if (flip ? r < 0 : l > SCR << 16) break;                     /* the rest of the row is off the screen */
                if (t == 0) continue;
                d += t == 1 ? n : t == 3 ? 1 : 2 * n;
                a = (l + 0x7FFF) >> 16; b = (r + 0x7FFF) >> 16;              /* the pixels whose middles lie in it */
                if (a < 0) a = 0;
                if (b > SCR) b = SCR;
                if (a >= b) continue;
                if (t == 3) { uint16_t v = pl[*c]; for (i = a; i < b; i++) o[i] = v; continue; }
                u = (uint32_t)(((float)((a << 16) + 0x8000 - l)) * iz);
                for (i = a; i < b; i++, u += inv) {
                    int m = (int)(u >> 16);
                    if (m >= n) m = n - 1;
                    if (flip) m = n - 1 - m;
                    if (t == 1) o[i] = pl[c[m]];
                    else if (hard) { if (c[2 * m + 1] > 7u) o[i] = pl[c[2 * m]]; }
                    else o[i] = mixs(o[i], spread(swap16(pl[c[2 * m]])), (uint32_t)c[2 * m + 1] * 2u);
                }
            }
        }
    }
}

/* a limb: from one round end to the other, the side to the light brighter */
static int limb_a = 32;                  /* how solid limbs are, 0..32 */
static int ghost;                        /* drawing the echo: 1 + how much of it there is, 0..31. All it is made of is light */
static __attribute__((noinline)) void limb(float x0, float y0, float ra, float x1, float y1, float rb, uint16_t dark, uint16_t lit)
{
    uint32_t full = ghost ? (uint32_t)ghost - 1u : (uint32_t)limb_a;
    if (ghost) { dark = RGB(74, 150, 196); lit = RGB(220, 250, 255); }
    x0 = zx(x0); y0 = zy(y0); x1 = zx(x1); y1 = zy(y1); ra *= Z; rb *= Z;
    {
    float rm = fm_maxf(ra, rb) + 1.0f, dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy, inv = l2 > 1e-4f ? 1.0f / l2 : 0.0f;
    int xa = (int)fm_floorf(fm_minf(x0, x1) - rm), xb = (int)fm_floorf(fm_maxf(x0, x1) + rm) + 1;
    int ya = (int)fm_floorf(fm_minf(y0, y1) - rm), yb = (int)fm_floorf(fm_maxf(y0, y1) + rm) + 1, x, y;
    uint32_t cd = spread(dark), cl = spread(lit), ud = cd, ul = cl;
    if (yb > uw_y) {                     /* what is under water takes its colour, more the deeper */
        float dp = (y0 + y1) * 0.5f - (float)uw_y;
        uint32_t a = (uint32_t)fm_clampf(3.0f + dp * 0.03f, 3.0f, 8.0f), w = spread(uw_col);
        ud = (cd + (((w - cd) * a) >> 5)) & 0x07E0F81Fu; ul = (cl + (((w - cl) * a) >> 5)) & 0x07E0F81Fu;
    }
    if (xa < 0) xa = 0;
    if (xb > SCR) xb = SCR;
    if (ya < by0) ya = by0;
    if (yb > by1) yb = by1;
    for (y = ya; y < yb; y++) {
        uint16_t *o = cv_px + y * SCR;
        uint32_t kd = y >= uw_y ? ud : cd, kl = y >= uw_y ? ul : cl;
        for (x = xa; x < xb; x++) {
            float qx = (float)x + 0.5f - x0, qy = (float)y + 0.5f - y0, t = fm_clampf((qx * dx + qy * dy) * inv, 0.0f, 1.0f), r = ra + (rb - ra) * t, d2, d, c;
            qx -= dx * t; qy -= dy * t;
            d2 = qx * qx + qy * qy;
            if (d2 > (r + 0.5f) * (r + 0.5f)) continue;
            d = fm_sqrtf(d2);
            c = r + 0.5f - d;
            o[x] = mixs(o[x], qx * 0.62f - qy * 0.78f > r * 0.30f ? kl : kd, c >= 1.0f ? full : (uint32_t)(c * (float)full));
        }
    }
}
}
static void ell(float cx, float cy, float rx, float ry, uint16_t col, uint32_t a)
{
    cx = zx(cx); cy = zy(cy); rx *= Z; ry *= Z;
    {
    int ya = (int)fm_floorf(cy - ry), yb = (int)fm_floorf(cy + ry) + 1, x, y;
    uint32_t cs = spread(col);
    if (ya < by0) ya = by0;
    if (yb > by1) yb = by1;
    for (y = ya; y < yb; y++) {
        float v = ((float)y + 0.5f - cy) / ry, hw = 1.0f - v * v;
        int xa, xb;
        if (hw <= 0.0f) continue;
        hw = fm_sqrtf(hw) * rx;
        xa = (int)fm_floorf(cx - hw + 0.5f); xb = (int)fm_floorf(cx + hw + 0.5f);
        if (xa < 0) xa = 0;
        if (xb > SCR) xb = SCR;
        for (x = xa; x < xb; x++) cv_px[y * SCR + x] = mixs(cv_px[y * SCR + x], cs, a);
    }
}
}
static void glow(float cx, float cy, float r, uint16_t col, float k)         /* light in the air */
{
    cx = zx(cx); cy = zy(cy); r *= Z;
    {
    int ya = (int)(cy - r), yb = (int)(cy + r) + 1, xa = (int)(cx - r), xb = (int)(cx + r) + 1, x, y;
    uint32_t cs = spread(col);
    float ir = 1.0f / (r * r);
    if (cx < -r || cx > SCR + r) return;
    if (xa < 0) xa = 0;
    if (xb > SCR) xb = SCR;
    if (ya < by0) ya = by0;
    if (yb > by1) yb = by1;
    /* whole numbers only, and never the corners: the light falls off as a square of a square, 0..256 */
    {
        int32_t ik = (int32_t)(k * 256.0f), ir2 = (int32_t)(ir * 16777216.0f);
        for (y = ya; y < yb; y++) {
            float dy = (float)y - cy, hw = r * r - dy * dy;
            int xl, xr;
            int32_t dy2;
            uint16_t *o = cv_px + y * SCR;
            if (hw <= 0.0f) continue;
            hw = fm_sqrtf(hw);
            xl = (int)(cx - hw); xr = (int)(cx + hw) + 1;
            if (xl < xa) xl = xa;
            if (xr > xb) xr = xb;
            dy2 = (int32_t)(dy * dy);
            for (x = xl; x < xr; x++) {
                int32_t dx = x - (int32_t)cx, q = 256 - (((dx * dx + dy2) * ir2) >> 16);     /* (at most a little over 2^24: it fits) */
                uint32_t a;
                if (q <= 0) continue;
                a = (uint32_t)(((q * q >> 8) * ik + (((x + y) & 1) ? 920 : 0)) >> 11);
                if (a) o[x] = mixs(o[x], cs, a > 32u ? 32u : a);
            }
        }
    }
}
}
static void hline(float x0, float x1, float yf, uint16_t col, uint32_t a)       /* its ends fade */
{
    int xa = (int)zx(x0), xb = (int)zx(x1), y = (int)fm_floorf(zy(yf + 0.5f)), x, m;
    uint32_t cs = spread(col);
    if (y < by0 || y >= by1) return;
    m = xb - xa;
    for (x = xa < 0 ? 0 : xa; x < xb && x < SCR; x++) {
        int q = x - xa < xb - x ? x - xa : xb - x;
        uint32_t k = m > 0 ? (uint32_t)(q * 6 / (m / 2 + 1)) : 4u;
        cv_px[y * SCR + x] = mixs(cv_px[y * SCR + x], cs, a * (k > 4u ? 4u : k) / 4u);
    }
}

/* a beam going up from x0, y0 to x1, y1: it widens, and fades; its edges are soft */
static void shaft(float x0, float y0, float x1, float y1, float w0, float w1, uint16_t col, float k)
{
    uint32_t cs = spread(col);
    int y, ya, yb;
    float ih;
    x0 = zx(x0); x1 = zx(x1); y0 = zy(y0); y1 = zy(y1); w0 *= Z; w1 *= Z; ih = 1.0f / (y0 - y1 + 0.01f);
    ya = y1 < (float)by0 ? by0 : (int)y1; yb = y0 > (float)by1 ? by1 : (int)y0;
    for (y = ya; y < yb; y++) {
        float t = (y0 - (float)y) * ih, w = w0 + (w1 - w0) * t, c = x0 + (x1 - x0) * t, iw = 1.0f / w, f = k * (1.0f - t) * (1.0f - t * 0.4f) * 32.0f;
        int xa = (int)(c - w), xb = (int)(c + w) + 1, x;
        if (y0 - (float)y < 6.0f) f *= (y0 - (float)y) * (1.0f / 6.0f);
        if (xa < 0) xa = 0;
        if (xb > SCR) xb = SCR;
        for (x = xa; x < xb; x++) {
            float q = ((float)x - c) * iw;
            uint32_t a;
            q = 1.0f - q * q; if (q <= 0.0f) continue;
            a = (uint32_t)(f * q * q + (((x ^ y) & 1) ? 0.5f : 0.0f));
            if (a) cv_px[y * SCR + x] = mixs(cv_px[y * SCR + x], cs, a);
        }
    }
}

/* three slanting beams through the leaves */
static void beams(float camx)
{
    static const float B[4][4] = {{40, 26, 0.85f, 0.0f}, {100, 13, 0.6f, 1.7f}, {150, 44, 1.0f, 3.1f}, {232, 20, 0.7f, 4.4f}};     /* where, how wide, how bright */
    uint32_t cs = spread(RGB(206, 232, 158));
    for (int k = 0; k < 4; k++) {
        float off = B[k][0] - camx * 0.32f, br = B[k][2] * (0.75f + 0.25f * fm_sinf(draw_t * 0.4f + B[k][3]));
        off -= fm_floorf(off / 340.0f) * 340.0f;
        for (int y = by0; y < by1 && y < 205; y++) {
            float xl = off + 60.0f - (float)y * 0.62f, wd = B[k][1] * (0.7f + (float)y * 0.004f), f = br * (1.0f - (float)y / 205.0f) * 11.0f;
            int xa = (int)xl, n = (int)wd, x;
            for (x = xa < 0 ? 0 : xa; x < xa + n && x < SCR; x++) {
                int q = x - xa < xa + n - x ? x - xa : xa + n - x;
                uint32_t a = (uint32_t)(f * (q >= 5 ? 1.0f : (float)q * 0.2f) + (((x ^ y) & 1) ? 0.5f : 0.0f));
                if (a) cv_px[y * SCR + x] = mixs(cv_px[y * SCR + x], cs, a);
            }
        }
    }
}

/* still water: what is above it, upside down, darker, moving a little. wy, x0, x1 on the screen */
static void water(int x0, int x1, int wy, int seed, float see)               /* see: 0 a mirror; above, how far one looks down into it */
{
    int y, x;
    uint32_t tint = spread(c565(WATER_C));
    float keep_z = Z;
    Z = 1.0f;                            /* (what it is given is the screen's already) */
    if (see < 1.0f) for (y = wy < by0 ? by0 : wy; y < by1; y++) {
        uint32_t va = 32u;
        int dp = y - wy, sy = wy - 1 - dp, edge = (int)(2.4f * fm_sinf((float)y * 0.31f + (float)seed) + 8.0f) - 8;
        float am = 0.6f + (float)dp * 0.055f, o1 = fm_sinf((float)dp * 0.62f - draw_t * 2.1f) * am + fm_sinf((float)dp * 0.23f + draw_t * 1.3f) * am * 0.8f;
        int dx = (int)(o1 + 32.5f) - 32, xa = x0 + edge, xb = x1 + edge;
        uint16_t *o = cv_px + y * SCR;
        const uint16_t *s;
        uint32_t deep = (uint32_t)(dp > 60 ? 60 : dp);
        if (sy < 0) sy = 0;
        if (see > 0.0f) { float v = (1.0f - see) * (1.0f - (float)dp / 74.0f) * 30.0f; if (v < 1.0f) continue; va = (uint32_t)v; }
        s = cv_px + sy * SCR;
        if (xa < 0) xa = 0;
        if (xb > SCR) xb = SCR;
        {                                /* five eighths of it, and some of the water's own colour: one step for both */
            uint32_t a = 7u + deep / 5u, k = (20u * (32u - a)) >> 5, c = ((tint * a) >> 5) & 0x07E0F81Fu;
            int lo = -dx > xa ? -dx : xa, hi = SCR - dx < xb ? SCR - dx : xb;
            for (x = xa; x < xb; x++) {
                uint32_t u = spread(swap16(s[x < lo ? 0 : x >= hi ? SCR - 1 : x + dx]));
                u = (((u * k) >> 5) & 0x07E0F81Fu) + c;
                if (va != 32u) { uint32_t w = spread(swap16(o[x])); u = (w + (((u - w) * va) >> 5)) & 0x07E0F81Fu; }
                o[x] = swap16((u | u >> 16) & 0xFFFFu);
            }
        }
    }
    for (int k = 0; k < 9; k++) {        /* lines of light lying on it */
        int yl = wy + 1 + (k * k * 7 + k * 3) % 58;
        float xx = (float)x0 + (float)((k * 97 + seed * 31) % (x1 - x0 + 1)) + 9.0f * fm_sinf(draw_t * 0.35f + (float)k), l = 14.0f + (float)(k * 13 % 26);
        if (xx < (float)x0 + 3.0f) xx = (float)x0 + 3.0f;
        if (xx + l > (float)x1 - 3.0f) l = (float)x1 - 3.0f - xx;
        if (l > 4.0f) hline(xx, xx + l, (float)yl, WATER_L, (uint32_t)(7.0f + 5.0f * fm_sinf(draw_t * 0.9f + (float)k * 1.7f)));
    }
    hline((float)x0, (float)x1, (float)wy, WATER_L, 14);
    Z = keep_z;
}

/* =============================================================== the colours === */
static int col_only = -1;                /* when the silence comes down from the mountain: only this layer changes */
static void colours(int where)           /* 0 the village at dusk, 1 the village gone still, 2 the Green, 3 the Drowned Steps */
{
    /* each material: dark, middle, light. The fifth is lamplight: a window, a lantern */
    static col_t M[8][3] = {
        {{5, 34, 38}, {32, 122, 66}, {188, 232, 110}}, {{16, 24, 32}, {92, 86, 66}, {232, 220, 172}}, {{5, 20, 28}, {44, 82, 80}, {176, 200, 166}}, {{96, 40, 10}, {240, 160, 40}, {255, 242, 176}},
        {{190, 84, 30}, {255, 176, 70}, {255, 246, 196}}, {{0, 4, 8}, {30, 40, 50}, {120, 130, 140}}, {{88, 24, 76}, {236, 128, 150}, {255, 246, 232}}, {{3, 46, 38}, {40, 140, 40}, {200, 242, 92}}};
    /* each layer: at the top of the picture and at its foot, how much mist and its colour; and how much light is left */
    static const struct { float a, b; col_t ca, cb; float lit; } YY[5][NLAYER] = {
        {{0.62f, 0.80f, {104, 82, 146}, {226, 146, 146}, 0.9f}, {0.66f, 0.86f, {132, 92, 142}, {240, 170, 150}, 0.9f}, {0.60f, 0.74f, {92, 68, 122}, {206, 134, 134}, 0.9f}, {0.34f, 0.54f, {40, 34, 82}, {126, 80, 108}, 0.9f},
         {0.06f, 0.14f, {28, 22, 60}, {30, 24, 58}, 0.95f}, {0.35f, 0.35f, {8, 6, 22}, {8, 6, 22}, 0.40f}, {0.74f, 0.90f, {28, 80, 104}, {6, 32, 58}, 0.8f}, {0.26f, 0.56f, {24, 78, 100}, {4, 24, 48}, 0.92f}},
        {{0.62f, 0.80f, {52, 58, 98}, {108, 112, 144}, 0.8f}, {0.66f, 0.86f, {62, 66, 104}, {120, 122, 150}, 0.8f}, {0.60f, 0.74f, {46, 50, 88}, {98, 100, 130}, 0.8f}, {0.36f, 0.56f, {22, 24, 56}, {62, 62, 96}, 0.8f},
         {0.10f, 0.22f, {16, 18, 46}, {18, 20, 48}, 0.80f}, {0.35f, 0.35f, {4, 5, 16}, {4, 5, 16}, 0.32f}, {0.78f, 0.93f, {16, 46, 70}, {3, 16, 34}, 0.7f}, {0.34f, 0.68f, {14, 44, 68}, {2, 12, 28}, 0.8f}},
        {{0.80f, 0.90f, {150, 196, 160}, {158, 204, 158}, 1.0f}, {0.66f, 0.84f, {112, 170, 140}, {146, 196, 146}, 1.0f}, {0.62f, 0.76f, {62, 122, 100}, {112, 168, 124}, 0.9f}, {0.30f, 0.52f, {14, 62, 58}, {44, 112, 88}, 0.86f},
         {0.03f, 0.10f, {10, 50, 48}, {8, 40, 44}, 1.0f}, {0.35f, 0.35f, {1, 12, 16}, {1, 10, 14}, 0.45f}, {0.8f, 0.9f, {20, 80, 80}, {4, 30, 40}, 0.8f}, {0.3f, 0.6f, {20, 80, 80}, {4, 30, 40}, 0.9f}},
        {{0.74f, 0.88f, {176, 178, 146}, {240, 214, 156}, 1.0f}, {0.66f, 0.86f, {150, 162, 134}, {238, 212, 154}, 1.0f}, {0.56f, 0.74f, {112, 138, 122}, {222, 200, 146}, 0.95f}, {0.30f, 0.54f, {44, 84, 84}, {150, 152, 112}, 0.95f},
         {0.05f, 0.12f, {22, 48, 54}, {24, 48, 50}, 1.0f}, {0.35f, 0.35f, {4, 16, 20}, {4, 14, 18}, 0.42f}, {0.72f, 0.88f, {44, 112, 102}, {8, 54, 64}, 0.9f}, {0.20f, 0.44f, {40, 108, 100}, {6, 46, 58}, 1.0f}},
        {{0.8f, 0.9f, {20, 44, 74}, {14, 34, 60}, 0.7f}, {0.8f, 0.9f, {20, 44, 74}, {14, 34, 60}, 0.7f}, {0.66f, 0.80f, {30, 84, 112}, {12, 38, 70}, 0.85f}, {0.34f, 0.58f, {14, 46, 76}, {10, 34, 62}, 0.85f},
         {0.05f, 0.14f, {8, 28, 52}, {6, 20, 42}, 0.95f}, {0.35f, 0.35f, {2, 7, 18}, {2, 6, 16}, 0.35f}, {0.76f, 0.92f, {16, 70, 104}, {3, 18, 42}, 0.85f}, {0.24f, 0.58f, {14, 66, 98}, {3, 16, 40}, 0.98f}}};
    static const col_t SKY[5][4] = {     /* above, below, the light, how the light falls off */
        {{70, 58, 122}, {236, 156, 140}, {255, 214, 146}, {84, 122, 1.6f}}, {{26, 32, 66}, {112, 114, 144}, {168, 172, 190}, {84, 118, 2.4f}}, {{58, 124, 108}, {140, 190, 140}, {250, 250, 196}, {176, 36, 2.6f}}, {{104, 142, 146}, {238, 206, 150}, {255, 244, 200}, {150, 84, 1.5f}}, {{16, 42, 72}, {8, 22, 44}, {126, 206, 214}, {150, -16, 1.9f}}};
    int l, m, i, x, y;
    M[4][0] = where == 1 ? (col_t){10, 14, 32} : (col_t){190, 84, 30}; M[4][1] = where == 1 ? (col_t){22, 28, 52} : (col_t){255, 176, 70}; M[4][2] = where == 1 ? (col_t){52, 62, 92} : (col_t){255, 246, 196};
    if (col_only < 0) {
    WATER_C = where == 0 ? (col_t){44, 38, 84} : where == 1 ? (col_t){14, 20, 48} : where == 3 ? (col_t){52, 84, 74} : where == 4 ? (col_t){6, 30, 58} : (col_t){6, 44, 50};
    WATER_L = where == 0 ? RGB(255, 206, 178) : where == 1 ? RGB(130, 144, 178) : where == 3 ? RGB(255, 236, 178) : where == 4 ? RGB(150, 214, 236) : RGB(170, 226, 202);
    }
    for (l = 0; l < NLAYER; l++)
        if (col_only < 0 || l == col_only)
        for (m = 0; m < MISTS; m++) {
            float t = (float)m / (float)(MISTS - 1), k = YY[where][l].a + (YY[where][l].b - YY[where][l].a) * t;
            col_t mc = cmix(YY[where][l].ca, YY[where][l].cb, t);
            for (i = 0; i < 256; i++) {
                float s = (float)(i & 31) / 31.0f * YY[where][l].lit, kk = k;
                const col_t *q = M[i >> 5];
                col_t c;
                if ((i >> 5) == 4) { s = (float)(i & 31) / 31.0f; kk = where == 1 ? k : k * 0.45f; }     /* lamplight cuts through mist */
                c = s < 0.5f ? cmix(q[0], q[1], s * 2.0f) : cmix(q[1], q[2], s * 2.0f - 1.0f);
                if (where == 0 && (i >> 5) != 4) { c.r = c.r * 1.06f + 8.0f; c.g *= 0.80f; c.b = c.b * 0.92f + 8.0f; }                  /* the last of the sun */
                if (where == 3) { c.r = c.r * 1.08f + 6.0f; c.g = c.g * 1.02f + 2.0f; c.b *= 0.90f; }                                     /* low gold sun */
                if (where == 4 && (i >> 5) != 3 && (i >> 5) != 4) { float g_ = c.r * 0.3f + c.g * 0.5f + c.b * 0.2f; c.r = c.r * 0.52f + g_ * 0.06f; c.g = c.g * 0.70f + g_ * 0.10f; c.b = c.b * 0.72f + g_ * 0.42f + 6.0f; }     /* what is left of colour down there */
                if (where == 1) { float g_ = c.r * 0.3f + c.g * 0.5f + c.b * 0.2f; c = cmix(c, (col_t){g_ * 0.66f, g_ * 0.74f, g_ * 1.02f}, 0.72f); }
                tints[l][m][i] = swap16(c565(cmix(c, mc, kk)));
            }
        }
    if (col_only <= 0) for (y = 0; y < SKY_H; y++)
        for (x = 0; x < SCR; x++) {
            static const uint8_t BAY[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
            const col_t *q = SKY[where];
            float dx = (float)x - q[3].r, dy = (float)y - q[3].g, g_, t = (float)y / (float)SKY_H, b = ((float)BAY[y & 3][x & 3] - 7.5f) * 0.42f;
            col_t c;
            dx *= where == 2 ? 1.0f / 150.0f : 1.0f / 230.0f; dy *= where == 2 ? 1.0f / 120.0f : 1.0f / 74.0f;
            g_ = 1.0f / (1.0f + q[3].b * (dx * dx + dy * dy));
            c = cmix(q[0], q[1], where == 2 ? t : fm_minf(1.0f, t * 1.25f));
            c = cmix(c, q[2], fm_clampf(g_ * 1.05f - (where == 2 ? 0.10f : 0.22f), 0.0f, 1.0f));
            c.r += b; c.g += b * 0.6f; c.b += b;
            sky_px[y * SCR + x] = swap16(c565(c));
        }
}
