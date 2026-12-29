/* SPDX-License-Identifier: GPL-3.0-or-later
 * UNDERHUM: the Drowned Steps. Two wheels that move the water, a way under the temple in the dark, fish that are shy of a lamp,
 * three bells of stone, and the second Voice. */
#define WATER_HIGH 196.0f
#define WATER_LOW 250.0f
#define ROOF_X0 1400.0f                  /* the temple he swims under */
#define ROOF_X1 1784.0f
#define ROOF_Y0 60.0f
#define ROOF_Y1 300.0f
#define WEED_X 1610.0f                  /* the knot, in the dip: three strands round the chain that holds the slab */
#define NSHY 12                          /* the fish under the temple: three shoals of four */
static const float WHEEL_X[2] = {282.0f, 1211.0f}, VENT_X[2] = {1478.0f, 1702.0f};
static const struct { float x, y; } BELLS[3] = {{1905.0f, 330.0f}, {1998.0f, 296.0f}, {2078.0f, 356.0f}};       /* the big one, the middle one, the small one */
static const uint8_t ORDER[3] = {1, 0, 2};                                   /* as the wall shows it */
static struct {
    float level, spin[2], turn, eat[3], sulk[3], panic, swing[3], lit[3], shake, dark, since_all;
    int rung, open, all, hair, hits;
} T;
static struct { float x, y, vx, vy; } shy[NSHY], shoal[3];                   /* each of them; and the middle of each shoal, which is what moves */
static const float HOME[3][2] = {{1462.0f, 346.0f}, {1566.0f, 282.0f}, {1684.0f, 346.0f}};

static void steps_begin(void)
{
    river_y = T.level = WATER_LOW;
    for (int i = 0; i < 3; i++) T.swing[i] = T.lit[i] = 0.0f;
    T.spin[0] = T.spin[1] = T.turn = T.panic = T.shake = T.dark = T.since_all = 0.0f;
    T.rung = T.open = T.all = T.hair = 0;
    gate_up = slab_up = 0.0f; rise_y = 460.0f;
    ferry.x = 650.0f; ferry.tied = 0; ferry.vx = 0.0f; ferry_lo = 620.0f; ferry_hi = 857.0f;
    V.shell = 1; V.still = V.seen = 0; V.cine = 0.0f; V.since = 0.0f;
    for (int i = 0; i < NBUB; i++) V.bl[i] = 0.0f;
    for (int i = 0; i < 3; i++) T.eat[i] = T.sulk[i] = 0.0f;
    for (int i = 0; i < 3; i++) { shoal[i].x = HOME[i][0]; shoal[i].y = HOME[i][1]; shoal[i].vx = shoal[i].vy = 0.0f; }
    for (int i = 0; i < NSHY; i++) { shy[i].x = HOME[i / 4][0]; shy[i].y = HOME[i / 4][1]; shy[i].vx = 1.0f; }
}

static void steps_step(float dt)         /* the water, the stones, the fish */
{
    int i, near = 0;
    float d = T.level - river_y, lampy = N.y - 20.0f;
    if (d > 0.3f || d < -0.3f) {
        static float r;
        river_y += (d > 0.0f ? 1.0f : -1.0f) * fm_minf(fm_fabsf(d), 21.0f * dt);
        r += dt; T.shake = 1.0f;
        if (r > 0.13f) { r = 0.0f; snd(SND_NOISE, 260.0f + rf() * 200.0f, 0.22f, 120.0f, 0.0f); if (rf() < 0.4f) snd(SND_TRI, 55.0f + rf() * 14.0f, 0.2f, 220.0f, 0.0f); }
    } else { river_y = T.level; T.shake = fm_maxf(0.0f, T.shake - dt * 1.5f); }
    gate_up = fm_clampf(gate_up + (river_y > 241.0f ? 0.6f : -0.8f) * dt, 0.0f, 1.0f);
    if (T.open && slab_up < 1.0f) { slab_up = fm_minf(1.0f, slab_up + dt * 0.45f); T.shake = 1.0f; if (rf() < dt * 9.0f) snd(SND_NOISE, 300.0f, 0.25f, 110.0f, 0.0f); }
    if (T.all) {
        T.since_all += dt;
        if (T.since_all > 1.0f && rise_y > 216.0f) { rise_y = fm_maxf(216.0f, rise_y - 58.0f * dt); T.shake = 1.0f; if (rf() < dt * 10.0f) snd(SND_NOISE, 240.0f + rf() * 120.0f, 0.3f, 140.0f, 0.0f); }
        if (N.x > STONE_X0 - 6.0f && N.x < STONE_X1 + 6.0f && N.y > rise_y - 2.0f && N.st == N_SWIM) N.y = rise_y - 2.0f;    /* it lifts him if he is over it */
    }
    /* the fish are hungry, and shy: they keep out of the lamp's way, and the way to the weed is past it. So: push them, gently, then leave them in peace */
    if (N.st == N_SWIM && fm_fabsf(N.vx) > 74.0f) T.panic = 0.5f; else T.panic = fm_maxf(0.0f, T.panic - dt);
    for (i = 0; i < 3; i++) {
        int full = T.eat[i] >= 1.0f;
        float x = shoal[i].x, y = shoal[i].y, dx = x - N.x, dy = y - lampy, q = fm_sqrtf(dx * dx + 1.7f * dy * dy), reach = T.panic > 0.0f ? 84.0f : 50.0f;
        float sx = WEED_X + 14.0f * (float)(i - 1), sy = 374.0f, s = fm_sqrtf((sx - x) * (sx - x) + (sy - y) * (sy - y)), tx = (full ? 1444.0f + 24.0f * (float)i : HOME[i][0]) + (T.open ? 380.0f : 0.0f), ty = full ? 330.0f + 10.0f * (float)i : HOME[i][1], v = full ? 40.0f : 15.0f;
        if (y > 306.0f && ty < 300.0f) { if (fm_fabsf(tx - x) > 16.0f) ty = 330.0f; }                         /* under the hollow first, then up */
        T.sulk[i] -= dt; if (T.panic > 0.0f && q < reach && !full) T.sulk[i] = 2.5f;
        if (T.sulk[i] > 0.0f) v = 75.0f;                                      /* somebody in a hurry: straight home, and no thought of food */
        else if (N.st == N_SWIM && !full && q < reach) {                      /* the light! Aside; or, up in the hollow, down when it comes from above */
            v = 40.0f + 90.0f * (1.0f - q / reach); tx = x; ty = y;
            if (y < 303.0f) { if (dy > 6.0f) ty = y + 60.0f; else tx = x + (dx < 0.0f ? -60.0f : 60.0f); }
            else { tx = x + (dx < 0.0f ? -60.0f : 60.0f); if (dy > 0.0f) ty = y + 14.0f; }
        } else if (!full && s < (i == 2 ? 50.0f : 74.0f)) { v = 42.0f; tx = sx; ty = sy; if (s < 9.0f) near |= 4 << (4 * i); }
        dx = tx - x; dy = ty - y; q = fm_sqrtf(dx * dx + dy * dy) + 0.01f; v = fm_minf(v, q * 3.0f);
        shoal[i].vx += (dx / q * v - shoal[i].vx) * fm_minf(1.0f, dt * 6.0f); shoal[i].vy += (dy / q * v - shoal[i].vy) * fm_minf(1.0f, dt * 6.0f);
        x = fm_clampf(x + shoal[i].vx * dt, ROOF_X0 + 22.0f, T.open ? ROOF_X1 + 60.0f : 1697.0f);
        if (y < 306.0f) x = fm_clampf(x, 1508.0f, 1580.0f);
        shoal[i].x = x; shoal[i].y = fm_clampf(y + shoal[i].vy * dt, x > 1507.0f && x < 1581.0f ? 268.0f : 312.0f, ground(x) - 9.0f);
    }
    for (i = 0; i < NSHY; i++) {         /* and each keeps to its own, a little loosely; at the weed they stand along the strand */
        int g = i / 4, eats = near >> (4 * g) & 15;
        float k = (float)(i % 4), a = draw_t * (0.8f + 0.15f * k) + (float)i * 1.7f, wide = T.panic > 0.0f ? 2.0f : 1.0f;
        float tx = shoal[g].x + (eats ? (i & 1 ? 5.0f : -5.0f) : (9.0f * (k - 1.5f) + 4.0f * fm_sinf(a)) * wide), ty = shoal[g].y + (eats ? 8.0f * (k - 1.5f) + 1.5f * fm_sinf(draw_t * 9.0f + k) : (float)(i * 5 % 11 - 5) * wide + 2.0f * fm_cosf(a));
        float vx = (tx - shy[i].x) * 5.0f;
        shy[i].x += vx * dt; shy[i].y = fm_minf(shy[i].y + (ty - shy[i].y) * 5.0f * dt, ground(shy[i].x) - 4.0f);
        if (eats) shy[i].vx = i & 1 ? -1.0f : 1.0f; else if (vx > 6.0f || vx < -6.0f) shy[i].vx = vx;
    }
    if (!T.open) {
        for (i = 0; i < 3; i++) {        /* each shoal has its own strand */
            int n = near >> (4 * i) & 15;
            if (n < 2 || T.eat[i] >= 1.0f) continue;
            if ((int)(T.eat[i] * 6.0f) != (int)((T.eat[i] + dt * 0.11f * (float)n) * 6.0f)) snd(SND_NOISE, 2100.0f, 0.10f, 26.0f, 900.0f);
            T.eat[i] += dt * 0.11f * (float)n;
            if (T.eat[i] >= 1.0f) { T.eat[i] = 1.0f; snd(SND_TRI, 98.0f, 0.3f, 200.0f, -20.0f); snd(SND_SINE, 587.3f + 110.0f * (float)i, 0.10f, 700.0f, 0.0f); for (int k = 0; k < 4; k++) bubble(WEED_X + 14.0f * (float)(i - 1) + (float)(k * 3 - 4), 380.0f - 8.0f * (float)k); }
        }
        if (T.eat[0] + T.eat[1] + T.eat[2] >= 3.0f) { T.open = 1; snd(SND_TRI, 73.4f, 0.4f, 500.0f, 0.0f); snd(SND_NOISE, 900.0f, 0.3f, 300.0f, 0.0f); }
    }
    T.hits = near;
    for (i = 0; i < 3; i++) { T.swing[i] *= 1.0f - fm_minf(1.0f, dt * 0.8f); T.lit[i] = fm_clampf(T.lit[i] + ((T.rung > 0 && (T.all || (ORDER[0] == i && T.rung > 0) || (ORDER[1] == i && T.rung > 1))) ? 3.0f : -2.0f) * dt, 0.0f, 1.0f); }
    for (i = 0; i < 2; i++) if (rf() < dt * 5.0f) bubble(VENT_X[i] + rf() * 8.0f - 4.0f, ground(VENT_X[i]) - 4.0f);
    {                                    /* the dark under the temple */
        float in = N.st == N_SWIM && N.x > ROOF_X0 - 6.0f && N.x < ROOF_X1 + 4.0f && N.y > 270.0f ? 1.0f : 0.0f;
        T.dark += (in - T.dark) * fm_minf(1.0f, dt * 2.6f);
        if (in > 0.0f && (N.y < 292.0f || fm_fabsf(N.x - VENT_X[0]) < 24.0f || fm_fabsf(N.x - VENT_X[1]) < 24.0f)) { N.breath = fm_minf(1.0f, N.breath + dt * 0.9f); N.spent = 0; }      /* bubbles; and air under the top of the hollow */
    }
}

static void bell_ring(int k)
{
    static const float HZ[3] = {146.8f, 174.6f, 220.0f};
    int i;
    T.swing[k] = 1.0f;
    snd(SND_SINE, HZ[k], 0.42f, 1500.0f, 0.0f); snd(SND_SINE, HZ[k] * 2.0f, 0.22f, 1100.0f, 0.0f); snd(SND_SINE, HZ[k] * 2.76f, 0.13f, 700.0f, 0.0f); snd(SND_TRI, HZ[k] * 5.4f, 0.05f, 260.0f, 0.0f);
    for (i = 0; i < 4; i++) bubble(BELLS[k].x + (float)(i * 7 - 10), BELLS[k].y);
    if (T.all) return;
    if (ORDER[T.rung] == k) { if (++T.rung == 3) { T.all = 1; T.since_all = 0.0f; snd(SND_SINE, 349.2f, 0.16f, 1800.0f, 0.0f); snd(SND_SINE, 698.5f, 0.10f, 2200.0f, 0.0f); } }
    else { T.rung = ORDER[0] == k ? 1 : 0; if (!T.rung) snd(SND_TRI, 61.7f, 0.3f, 420.0f, -14.0f); }
}

/* ------------------------------------------------------------ drawing it --- */
static void wall(float x0, float y0, int nx, int ny, float cx, float cy)     /* cut stone, 48 x 24 a block */
{
    for (int r = 0; r < ny; r++) {
        float y = zy(y0 + (float)r * 24.0f - cy);
        if (y > (float)by1 || y + 24.0f * Z < (float)by0) continue;
        for (int c = 0; c < nx; c++) stamp((r * 3 + c * 5 + (r * c & 3)) % 3 == 1 ? S_STONE2 : S_STONE, x0 + (float)c * 48.0f - cx, y0 + (float)r * 24.0f - cy, L_PLAY, (r + c) & 1, 0);
    }
}
static void wheel(float x, float y, float a)
{
    float px = 0.0f, py = 0.0f, r = 15.0f;
    int i;
    limb(x, y, 2.4f, x, y + 24.0f, 3.0f, RGB(48, 56, 58), RGB(160, 176, 150));
    for (i = 0; i <= 12; i++) { float q = a + (float)i * 0.5236f, qx = x + r * fm_cosf(q), qy = y + r * fm_sinf(q); if (i) limb(px, py, 1.9f, qx, qy, 1.9f, RGB(150, 92, 28), RGB(255, 208, 104)); px = qx; py = qy; }
    for (i = 0; i < 3; i++) { float q = a + (float)i * 1.0472f; limb(x - (r + 4.0f) * fm_cosf(q), y - (r + 4.0f) * fm_sinf(q), 1.2f, x + (r + 4.0f) * fm_cosf(q), y + (r + 4.0f) * fm_sinf(q), 1.2f, RGB(92, 66, 44), RGB(214, 168, 104)); }
    limb(x, y, 3.0f, x, y, 3.0f, RGB(180, 116, 34), RGB(255, 226, 140));
}
static void carved(float x, float y, float s, float lit)                      /* a bell, cut in the wall */
{
    uint16_t c = c565(cmix((col_t){176, 122, 48}, (col_t){255, 236, 160}, lit)), d = c565(cmix((col_t){120, 80, 34}, (col_t){240, 190, 90}, lit));
    limb(x - s * 0.35f, y - s, 1.0f, x - s * 0.55f, y - s * 0.2f, 1.0f, d, c); limb(x - s * 0.55f, y - s * 0.2f, 1.0f, x - s, y + s * 0.6f, 1.0f, d, c); limb(x + s * 0.35f, y - s, 1.0f, x + s * 0.55f, y - s * 0.2f, 1.0f, d, c);
    limb(x + s * 0.55f, y - s * 0.2f, 1.0f, x + s, y + s * 0.6f, 1.0f, d, c); limb(x - s * 0.35f, y - s, 1.0f, x + s * 0.35f, y - s, 1.0f, d, c); limb(x - s, y + s * 0.6f, 1.2f, x + s, y + s * 0.6f, 1.2f, d, c); limb(x, y + s * 0.85f, 1.2f, x, y + s * 0.9f, 1.2f, d, c);
    if (lit > 0.05f) glow(x, y, s * 2.2f, RGB(255, 220, 130), 0.5f * lit);
}
static void bells_draw(float cx, float cy)
{
    for (int k = 0; k < 3; k++) {
        float a = 0.16f * T.swing[k] * fm_sinf(draw_t * (5.0f + (float)k)) + 0.02f * fm_sinf(draw_t * 0.8f + (float)k), x = BELLS[k].x - cx, y = BELLS[k].y - cy, py = y - 25.0f + (float)k * 5.0f, top = py - 150.0f;
        limb(x, top, 1.2f, x + a * 20.0f, py, 1.4f, RGB(60, 66, 62), RGB(170, 180, 150));
        stamp(S_BELL0 + k, x + a * 40.0f - (k == 0 ? 22.0f : k == 1 ? 17.0f : 12.5f), py, L_PLAY, 0, 0);
        glow(x + a * 40.0f, y, 30.0f - 5.0f * (float)k, RGB(255, 214, 120), 0.22f + 0.6f * T.lit[k]);
        if (T.swing[k] > 0.1f) for (int i = 0; i < 24; i++) { float an = (float)i * 0.2618f, r = (1.0f - T.swing[k]) * 70.0f + 16.0f; ell(x + r * fm_cosf(an), y + r * fm_sinf(an), 0.9f, 0.9f, RGB(255, 236, 176), (uint32_t)(24.0f * T.swing[k])); }
    }
}
static void darkness(float cx, float cy) /* only what the lamp reaches */
{
    float lx, ly;
    int x, y, ix, iy, r0, k = (int)(T.dark * 24.0f);
    uint32_t c = spread(RGB(1, 9, 16));
    if (k < 1) return;
    lx = zx(N.x + (float)N.dir * 12.0f - cx); ly = zy(N.y - 20.0f - cy); ix = (int)lx; iy = (int)ly;
    r0 = (int)(44.0f * Z); r0 *= r0;
    for (y = by0; y < by1; y++) {
        uint16_t *o = cv_px + y * SCR;
        int dy2 = (y - iy) * (y - iy);
        for (x = 0; x < SCR; x++) {
            int q = (x - ix) * (x - ix) + dy2 - r0;
            if (q <= 0) continue;
            q = q * 3 / r0 + ((x ^ y) & 1) + (q * 8 / r0);
            o[x] = mixs(o[x], c, (uint32_t)(q > k ? k : q));
        }
    }
}
static void shy_draw(float cx, float cy) /* the weed, the chain and the fish have a little light of their own */
{
    float x = WEED_X - cx, fall = 40.0f * slab_up;
    int i, k;
    if (cx < 1080.0f || cx > 1980.0f) return;
    limb(x, 304.0f - cy, 1.0f, x, 398.0f - cy - fall, 1.0f, RGB(120, 84, 34), RGB(196, 148, 70)); limb(x, 304.0f - cy, 1.0f, 1752.0f - cx, 304.0f - cy, 1.0f, RGB(120, 84, 34), RGB(196, 148, 70));
    ell(x, 398.0f - cy - fall, 3.6f, 3.6f, RGB(214, 164, 80), 32);
    for (i = 0; i < 3; i++) {
        float h = 62.0f * (1.0f - T.eat[i]), bx = x + 14.0f * (float)(i - 1), px = bx, py = 400.0f - cy;
        if (T.eat[i] >= 1.0f) continue;
        for (k = 1; k < 9; k++) {
            float q = (float)k / 8.0f, nx = bx + (5.0f + 2.0f * (float)i) * fm_sinf(q * 5.0f + (float)i * 2.0f + 0.4f * fm_sinf(draw_t + (float)i)) * q, ny = 400.0f - cy - h * q;
            limb(px, py, 2.6f - 1.4f * q, nx, ny, 2.4f - 1.4f * q, RGB(26, 92, 50), RGB(96, 176, 84)); if (k & 1) ell(nx + 3.0f, ny, 2.6f, 1.5f, RGB(126, 206, 96), 30);
            px = nx; py = ny;
        }
        glow(bx, 400.0f - cy - h, 12.0f, RGB(170, 240, 130), 0.4f);
    }
    for (i = 0; i < NSHY; i++) {
        float fx = shy[i].x - cx, fy = shy[i].y - cy, d = shy[i].vx > 0.0f ? 1.0f : -1.0f; int full = T.eat[i / 4] >= 1.0f;
        uint16_t c = full ? c565((col_t){255, 214, 120}) : c565((col_t){186, 226, 214});
        limb(fx + d * 3.4f, fy, 2.3f, fx - d * 2.6f, fy, 1.2f, c, c); limb(fx - d * 4.0f, fy, 0.6f, fx - d * 6.6f, fy + 2.0f * fm_sinf(draw_t * 11.0f + (float)i), 1.7f, c, c);
    }
}
