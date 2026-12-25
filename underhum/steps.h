/* SPDX-License-Identifier: GPL-3.0-or-later
 * UNDERHUM: the Drowned Steps. Two wheels that move the water, a way under the temple in the dark, fish that love a lamp,
 * three bells of stone, and the second Voice. */
#define WATER_HIGH 196.0f
#define WATER_LOW 250.0f
#define ROOF_X0 1400.0f                  /* the temple he swims under */
#define ROOF_X1 1784.0f
#define ROOF_Y0 60.0f
#define ROOF_Y1 300.0f
#define PLATE_X 1608.0f
static const float WHEEL_X[2] = {282.0f, 1211.0f}, VENT_X[2] = {1478.0f, 1752.0f};
static const struct { float x, y; } BELLS[3] = {{1905.0f, 330.0f}, {1998.0f, 296.0f}, {2078.0f, 356.0f}};       /* the big one, the middle one, the small one */
static const uint8_t ORDER[3] = {1, 0, 2};                                   /* as the wall shows it */
static struct {
    float level, spin[2], turn, press, swing[3], lit[3], shake, dark, since_all;
    int rung, open, all, hair, hits;
} T;

static void steps_begin(void)
{
    river_y = T.level = WATER_LOW;
    for (int i = 0; i < 3; i++) T.swing[i] = T.lit[i] = 0.0f;
    T.spin[0] = T.spin[1] = T.turn = T.press = T.shake = T.dark = T.since_all = 0.0f;
    T.rung = T.open = T.all = T.hair = 0;
    gate_up = slab_up = 0.0f; rise_y = 460.0f;
    ferry.x = 650.0f; ferry.tied = 0; ferry.vx = 0.0f; ferry_lo = 520.0f; ferry_hi = 857.0f;
    V.shell = 1; V.still = V.seen = 0; V.cine = 0.0f; V.since = 0.0f;
    for (int i = 0; i < NBUB; i++) V.bl[i] = 0.0f;
    for (int i = 0; i < NFISH; i++) { V.fx[i] = 1440.0f + 22.0f * (float)i; V.fy[i] = 322.0f + (float)(i * 29 % 30); V.fv[i] = i & 1 ? 9.0f : -9.0f; V.fw[i] = 0.0f; }
}

static void steps_step(float dt)         /* the water, the stones, the fish */
{
    int i, near = 0;
    float d = T.level - river_y, lampx = N.x + (float)N.dir * 16.0f, lampy = N.y - 20.0f;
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
    /* the fish: they come to the lamp when it comes gently, and stay with it */
    for (i = 0; i < NFISH; i++) {
        float tx, ty, dx = lampx - V.fx[i], dy = lampy - V.fy[i], q = dx * dx + dy * dy, sx = (float)((i * 5) % 7 - 3) * 6.0f, sy = (float)((i * 3) % 5 - 2) * 5.0f, pull;
        int come = N.st == N_SWIM && q < 15000.0f && N.x > ROOF_X0 - 20.0f && N.x < ROOF_X1 && fm_fabsf(N.vx) < 80.0f;
        tx = come ? lampx + sx : V.fx[i] + V.fv[i]; ty = come ? lampy + sy + 4.0f : V.fy[i] + 4.0f * fm_sinf(draw_t * 0.8f + (float)i);
        pull = come ? 2.1f : 0.5f;
        dx = fm_clampf((tx - V.fx[i]) * pull, -66.0f, 66.0f); dy = fm_clampf((ty - V.fy[i]) * pull, -50.0f, 50.0f);
        V.fw[i] += (dx - V.fw[i]) * fm_minf(1.0f, dt * 4.0f);
        V.fx[i] = fm_clampf(V.fx[i] + V.fw[i] * dt, ROOF_X0 + 14.0f, T.open ? ROOF_X1 + 240.0f : 1672.0f); V.fy[i] = fm_clampf(V.fy[i] + dy * dt, 308.0f, ground(V.fx[i]) - 5.0f);
        if (!come) { if (V.fx[i] < ROOF_X0 + 26.0f) V.fv[i] = 9.0f; if (V.fx[i] > 1560.0f) V.fv[i] = -9.0f; }
        else V.fv[i] = V.fw[i] >= 0.0f ? 9.0f : -9.0f;
        if (fm_fabsf(V.fx[i] - PLATE_X) < 34.0f && V.fy[i] > 356.0f) near++;
    }
    if (!T.open) {                       /* their small weight, together, on the plate */
        T.press = fm_clampf(T.press + (near >= 4 ? 0.55f : -0.8f) * dt, 0.0f, 1.0f);
        if (T.press >= 1.0f) { T.open = 1; snd(SND_TRI, 73.4f, 0.4f, 500.0f, 0.0f); snd(SND_SINE, 587.3f, 0.12f, 700.0f, 0.0f); snd(SND_SINE, 698.5f, 0.10f, 1000.0f, 0.0f); }
    }
    T.hits = near;
    for (i = 0; i < 3; i++) { T.swing[i] *= 1.0f - fm_minf(1.0f, dt * 0.8f); T.lit[i] = fm_clampf(T.lit[i] + ((T.rung > 0 && (T.all || (ORDER[0] == i && T.rung > 0) || (ORDER[1] == i && T.rung > 1))) ? 3.0f : -2.0f) * dt, 0.0f, 1.0f); }
    for (i = 0; i < 2; i++) if (rf() < dt * 5.0f) bubble(VENT_X[i] + rf() * 8.0f - 4.0f, ground(VENT_X[i]) - 4.0f);
    {                                    /* the dark under the temple */
        float in = N.st == N_SWIM && N.x > ROOF_X0 - 6.0f && N.x < ROOF_X1 + 4.0f && N.y > ROOF_Y1 + 8.0f ? 1.0f : 0.0f;
        T.dark += (in - T.dark) * fm_minf(1.0f, dt * 2.6f);
        if (in > 0.0f) for (i = 0; i < 2; i++) if (fm_fabsf(N.x - VENT_X[i]) < 20.0f) { N.breath = fm_minf(1.0f, N.breath + dt * 0.75f); N.spent = 0; }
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
    int x, y, ix, iy, r0, k = (int)(T.dark * 27.0f);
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
