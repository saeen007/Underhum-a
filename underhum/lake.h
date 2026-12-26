/* SPDX-License-Identifier: GPL-3.0-or-later
 * UNDERHUM: what lives under the lake. A choir of jellyfish that sings to him, longer each time he answers; sunbeams, and the
 * polished shells that turn them; plants that wake in the light and breathe out air. (things.h steps and draws these) */
#define NCSEQ 6
static uint8_t cseq[NOBJ][NCSEQ], clen[NOBJ];                                /* a choir's song so far */
static struct { uint8_t lit, miss, low; float bad; } ch_[NOBJ];              /* bells he has answered; he got it wrong; the mirror is singing; how upset */
static struct { float x0, y0, x1, y1; } ray_[24]; static int nray;           /* the light, piece by piece */
static float smooth(float k);
static void bubble(float x, float y);

/* ------------------------------------------------------------- the choir ---
 * a: how long its last song is; b: where its stair begins (0: it makes none); in 1: it wants the song from its end to its beginning.
 * st: 0 asleep, 1 singing, 2 listening, 3 content, 4 its reflection sings (the first time, and after a mistake): that is the song he must give. k: how far it has gone to be a stair */
static void choir_set(int i)
{
    clen[i] = (uint8_t)(od_[i].a - 2); ch_[i].lit = ch_[i].miss = ch_[i].low = 0; ch_[i].bad = 0.0f;
    for (int k = 0, was = -1; k < NCSEQ; k++) { int n; do n = (int)(rf() * 5.0f); while (n == was || n > 4); cseq[i][k] = (uint8_t)n; was = n; }
}
static void jelly_at(int i, int j, float *x, float *y)                       /* the top of its bell */
{
    float k = smooth(fm_clampf(ob[i].k * 2.2f - (float)j * 0.24f, 0.0f, 1.0f)), px = ob[i].x + (float)(j - 2) * 34.0f, py = ob[i].y - (float)j * 7.0f + 3.0f * fm_sinf(draw_t * 1.1f + (float)j * 1.3f);
    *x = px + ((float)od_[i].b + (float)j * 54.0f - px) * k; *y = py + (RIVER_Y - 10.0f - (float)j * 24.0f + 0.7f * fm_sinf(draw_t * 1.4f + (float)j) - py) * k;
}
static void choir_step(int i, float dt, uint32_t hit)
{
    float ad = fm_fabsf(N.x - ob[i].x);
    int k, near_ = ad < 165.0f && !(N.st == N_SWIM && N.y > FLOAT_Y + 8.0f), len = clen[i], back = od_[i].in & 1;
    ob[i].hx = fm_maxf(0.0f, ob[i].hx - dt * 2.0f); ch_[i].bad = fm_maxf(0.0f, ch_[i].bad - dt * 1.4f);
    if (ob[i].st == 3) { if (od_[i].b) ob[i].k = fm_minf(1.0f, ob[i].k + dt * 0.35f); return; }
    if (!near_) { if (ad > 270.0f) ob[i].st = 0; return; }
    ob[i].t += dt;
    if (ob[i].st == 0) { ob[i].st = 1; ob[i].t = -0.5f; ob[i].on = 0; }
    if (ob[i].st != 2 && ob[i].on >= len && ob[i].t > 0.12f && (ob[i].st == 4 || !back || !(ch_[i].miss || len == od_[i].a - 2)))
        for (k = 0; k < 5; k++) if (hit >> HUMK[k] & 1u) { ob[i].st = 2; ob[i].on = 0; }                 /* he need not wait for the last note to fade */
    if (ob[i].st == 1 || ob[i].st == 4) {
        if (ob[i].st == 1 && ob[i].on == 0) ch_[i].lit = ch_[i].low = 0;
        if (ob[i].t < 0.62f) return;
        ob[i].t = 0.0f;
        if (ob[i].on < len) { int w = ob[i].st == 4, n = cseq[i][w ? len - 1 - ob[i].on : ob[i].on]; ob[i].on++; note(n, w ? 0.24f : 0.34f); if (!w) snd(SND_TRI, midi_hz(65.0f + (float)HUMK[n]), 0.05f, 500.0f, 0.0f); ob[i].vy = (float)n; ob[i].hx = 1.0f; }
        else if (ob[i].st == 1 && back && (ch_[i].miss || len == od_[i].a - 2)) { ob[i].st = 4; ob[i].on = 0; ob[i].t = 0.1f; ch_[i].low = 1; }
        else { ob[i].st = 2; ob[i].on = 0; }
        return;
    }
    if (ob[i].t > 8.0f) { ob[i].st = 1; ob[i].t = 0.0f; ob[i].on = 0; return; }               /* no answer: it sings it again */
    for (k = 0; k < 5; k++) if (hit >> HUMK[k] & 1u) {
        ob[i].vy = (float)k; ob[i].hx = 1.0f; ob[i].t = 0.0f; ch_[i].low = 0;
        if (cseq[i][back ? len - 1 - ob[i].on : ob[i].on] != k) { ob[i].hx = 0.0f; ch_[i].lit = 0; ch_[i].miss = 1; ch_[i].bad = 1.0f; ob[i].st = 1; ob[i].t = -1.0f; ob[i].on = 0; snd(SND_TRI, 69.0f, 0.25f, 260.0f, -14.0f); return; }
        ch_[i].lit |= (uint8_t)(1u << k);                                    /* yes: that one stays lit */
        if (++ob[i].on < len) continue;
        if (len < od_[i].a) { clen[i]++; ch_[i].miss = 0; ob[i].st = 1; ob[i].t = -1.1f; ob[i].on = 0; snd(SND_SINE, 1174.7f, 0.08f, 600.0f, 0.0f); }                /* yes. And now a longer one */
        else { ob[i].st = 3; snd(SND_SINE, 587.3f, 0.2f, 1500.0f, 0.0f); snd(SND_SINE, 880.0f, 0.14f, 1900.0f, 0.0f); snd(SND_SINE, 1174.7f, 0.08f, 2200.0f, 0.0f); }
        return;
    }
}
static void jelly(float x, float y, float s, float lit, float ph, float up, uint32_t a)       /* its bell's top at (x, y). up: -1 is its reflection */
{
    uint16_t c = c565(cmix((col_t){96, 120, 190}, (col_t){255, 226, 140}, lit)), hi = c565(cmix((col_t){196, 214, 255}, (col_t){255, 252, 224}, lit)), d = c565(cmix((col_t){60, 66, 140}, (col_t){214, 140, 60}, lit));
    float p = 1.0f + 0.09f * fm_sinf(draw_t * 2.2f + ph), w = 15.0f * s * p, h = 11.0f * s / p;
    int i;
    if (x < -40.0f || x > 280.0f) return;
    if (up > 0.0f) glow(x, y + 7.0f * s, 30.0f * s + 14.0f * lit, lit > 0.3f ? RGB(255, 220, 130) : RGB(130, 160, 240), 0.34f + 0.5f * lit);
    for (i = 0; i < 5; i++) {            /* its long threads */
        float q = (float)(i - 2) * 5.0f * s, yy = y + up * h, xx = x + q, l = (i & 1 ? 8.0f : 6.0f) * s;
        for (int k = 0; k < 3; k++) { float nx = x + q * (0.95f - 0.1f * (float)k) + (1.0f + (float)k) * 1.5f * fm_sinf(draw_t * 1.7f + ph + (float)k * 0.9f + (float)i * 0.4f), ny = yy + up * l; if (up > 0.0f) limb(xx, yy, 0.8f, nx, ny, 0.6f, d, c); else ell(nx, ny, 0.9f, 3.0f, d, a / 2u); xx = nx; yy = ny; }
    }
    ell(x, y + up * h * 0.62f, w, h * 0.62f, c, a); ell(x + w * 0.12f, y + up * h * 0.46f, w * 0.72f, h * 0.36f, hi, a * 5u / 8u);
    for (i = -2; i < 3; i++) ell(x + (float)i * w * 0.40f, y + up * h * 1.08f, w * 0.21f, 2.2f * s, d, a);
    ell(x, y + up * h * 0.7f, w * 0.24f, h * 0.22f, lit > 0.3f ? RGB(255, 255, 240) : RGB(250, 196, 214), a);
}
static void choir_draw(int i, float cx, float cy)
{
    for (int j = 0; j < 5; j++) {
        float x, y, now_ = (int)ob[i].vy == j ? ob[i].hx : 0.0f, lit = ob[i].st == 3 ? 0.75f : fm_maxf(ch_[i].low ? 0.0f : now_, ch_[i].lit >> j & 1 ? 0.55f : 0.0f), un = ch_[i].low ? now_ : lit;
        jelly_at(i, j, &x, &y); x += 4.0f * ch_[i].bad * fm_sinf(draw_t * 38.0f + (float)j);                                  /* no: they shiver */
        jelly(x - cx, y - cy, 1.0f, lit, (float)j * 1.1f, 1.0f, 28u);
        if (od_[i].in & 1) {             /* the same five, upside down in the mirror */
            float yy = 2.0f * ob[i].y + 74.0f - y - cy;
            if (ch_[i].low && un > 0.05f) glow(x - cx, yy - 7.0f, 42.0f, RGB(255, 220, 130), 0.8f * un);
            jelly(x - cx, yy, 0.9f, un, (float)j * 1.1f, -1.0f, ch_[i].low ? 14u + (uint32_t)(14.0f * un) : 11u);
        }
    }
}
static float jelly_floor(int i, float x, float y, float g_)                  /* content, they carry him */
{
    if (ob[i].k < 1.0f) return g_;
    for (int j = 0; j < 5; j++) { float jx, jy; jelly_at(i, j, &jx, &jy); if (fm_fabsf(x - jx) < 17.0f && y <= jy + 7.0f && jy < g_) g_ = jy; }
    return g_;
}

/* -------------------------------------------------------------- the light ---
 * it falls straight down, and each shell sends it on: st 0 leans like /, 1 like \ */
static void rays_step(void)
{
    int i, k, hop;
    nray = 0;
    for (i = 0; i < nod; i++) if (od_[i].t == O_BULB) ob[i].on = 0;
    for (i = 0; i < nod; i++) if (od_[i].t == O_SUN && fm_fabsf(ob[i].x - N.x) < 1300.0f) {
        float x = ob[i].x, y = ob[i].y, dx = 0.0f, dy = 1.0f;
        int last = -1;
        for (hop = 0; hop < 7 && nray < 24; hop++) {
            float to = 1100.0f, d;
            int m = -1;
            for (k = 0; k < nod; k++) if (od_[k].t == O_MIRROR && k != last) {
                float ax = ob[k].x - x, ay = ob[k].y - y, al = ax * dx + ay * dy, off = fm_fabsf(ax * dy - ay * dx);
                if (off < (od_[k].in ? 14.0f : 5.0f) && al > 0.0f && al < to) { to = al; m = k; }
            }
            for (d = 0.0f; d < to; d += 5.0f) { float px = x + dx * d, py = y + dy * d; if (ground(px) < py || thing_block(px, py - 1.0f, py + 1.0f, 1, -1)) { to = d; m = -1; break; } }
            ray_[nray].x0 = x; ray_[nray].y0 = y; x += dx * to; y += dy * to; ray_[nray].x1 = x; ray_[nray].y1 = y;
            for (k = 0; k < nod; k++) if (od_[k].t == O_BULB && ob[k].x > fm_minf(ray_[nray].x0, x) - 9.0f && ob[k].x < fm_maxf(ray_[nray].x0, x) + 9.0f && ob[k].y > fm_minf(ray_[nray].y0, y) - 9.0f && ob[k].y < fm_maxf(ray_[nray].y0, y) + 9.0f) ob[k].on = 1;
            nray++;
            if (m < 0) break;
            last = m; x = ob[m].x; y = ob[m].y; d = dx;
            if (ob[m].st) { dx = dy; dy = d; } else { dx = -dy; dy = -d; }
        }
    }
}
static void rays_draw(float cx, float cy)
{
    for (int i = 0; i < nray; i++) {
        float xa = zx(fm_minf(ray_[i].x0, ray_[i].x1) - cx), xb = zx(fm_maxf(ray_[i].x0, ray_[i].x1) - cx), ya = zy(fm_minf(ray_[i].y0, ray_[i].y1) - cy), yb = zy(fm_maxf(ray_[i].y0, ray_[i].y1) - cy);
        int up = xb - xa < 1.0f, w = (int)(6.0f * Z), x, y, x0, x1, y0, y1;
        uint32_t c = spread(RGB(255, 240, 184));
        if (up) { x0 = (int)xa - w; x1 = (int)xa + w + 1; y0 = (int)ya; y1 = (int)yb + 1; } else { x0 = (int)xa; x1 = (int)xb + 1; y0 = (int)ya - w; y1 = (int)ya + w + 1; }
        for (y = y0 < by0 ? by0 : y0; y < y1 && y < by1; y++)
            for (x = x0 < 0 ? 0 : x0; x < x1 && x < SCR; x++) {
                int q = up ? x - (int)xa : y - (int)ya; uint32_t a;
                if (q < 0) q = -q;
                a = (uint32_t)((w + 1 - q) * 20 / (w + 1) + ((((up ? y : x) + (int)(draw_t * 20.0f)) >> 3) & 1));
                cv_px[y * SCR + x] = mixs(cv_px[y * SCR + x], c, a);
            }
    }
}
static void mirror_draw(int i, float x, float y)
{
    float a = 0.7854f + (1.5708f) * ob[i].k, c = fm_cosf(a) * 15.0f, s = -fm_sinf(a) * 15.0f;
    if (od_[i].in) limb(x, y, 1.6f, x, y + 26.0f, 2.4f, RGB(60, 52, 48), RGB(176, 150, 110));
    else if (ground(ob[i].x) - ob[i].y < 60.0f) { limb(x, y, 1.6f, x, y + ground(ob[i].x) - ob[i].y, 2.4f, RGB(60, 52, 48), RGB(176, 150, 110)); }
    else limb(x, y - 300.0f, 0.8f, x, y, 0.8f, RGB(96, 78, 50), RGB(206, 180, 122));
    limb(x - c, y - s, 4.2f, x + c, y + s, 4.2f, RGB(150, 92, 28), RGB(255, 214, 120)); limb(x - c * 0.9f, y - s * 0.9f, 2.4f, x + c * 0.9f, y + s * 0.9f, 2.4f, RGB(196, 220, 226), RGB(255, 255, 250));
    glow(x, y, 24.0f, RGB(255, 230, 160), 0.4f);
}
static void bulb_draw(int i, float x, float y)                               /* a plant that sleeps until light touches it */
{
    float k = ob[i].k, g_ = ground(ob[i].x) - ob[i].y;
    if (g_ < 90.0f) limb(x, y + 4.0f, 1.4f, x + 3.0f, y + g_, 2.2f, RGB(14, 60, 60), RGB(80, 170, 130)); else limb(x, y - 300.0f, 0.8f, x, y - 5.0f, 1.2f, RGB(20, 70, 60), RGB(90, 170, 120));
    for (int j = 0; j < 7; j++) { float a = -1.5708f + (float)(j - 3) * (0.16f + 0.62f * k), l = 8.0f + 7.0f * k; limb(x, y, 2.4f, x + l * fm_cosf(a), y + l * fm_sinf(a), 0.8f + 1.5f * k, j & 1 ? RGB(150, 70, 130) : RGB(196, 96, 150), RGB(255, 200, 216)); }
    ell(x, y, 3.0f + 2.0f * k, 3.0f + 2.0f * k, k > 0.5f ? RGB(255, 246, 190) : RGB(190, 130, 70), 32); if (k > 0.05f) glow(x, y, 42.0f, RGB(255, 226, 150), 0.75f * k);
}

/* Oda's bench: her tools, and wedges, half made */
static void wedge_draw(float x, float y, float s)                            /* its thick end at (x, y), its point to the right: pale new wood, the only new thing down here */
{
    limb(x, y, 6.0f * s, x + 21.0f * s, y + 3.0f * s, 1.3f * s, RGB(120, 62, 34), RGB(255, 224, 168));
    ell(x - 2.0f * s, y, 3.2f * s, 6.0f * s, RGB(255, 236, 196), 32); ell(x - 2.0f * s, y, 1.8f * s, 3.8f * s, RGB(206, 140, 84), 32); ell(x - 2.0f * s, y, 0.8f * s, 1.8f * s, RGB(255, 226, 176), 32);
}
static void bench_draw(float x, float y)
{
    int i;
    limb(x - 34.0f, y - 21.0f, 2.2f, x + 34.0f, y - 21.0f, 2.2f, RGB(64, 44, 40), RGB(190, 140, 94)); for (i = -1; i < 2; i += 2) { limb(x + (float)i * 28.0f, y - 20.0f, 1.8f, x + (float)i * 31.0f, y, 1.8f, RGB(48, 34, 36), RGB(140, 100, 72)); }
    for (i = 0; i < 3; i++) wedge_draw(x - 34.0f + (float)i * 17.0f, y - 26.0f, 0.62f);
    limb(x + 20.0f, y - 24.0f, 1.2f, x + 29.0f, y - 25.0f, 1.2f, RGB(92, 66, 44), RGB(214, 168, 104)); limb(x + 29.0f, y - 27.0f, 1.8f, x + 29.0f, y - 23.0f, 1.8f, RGB(70, 80, 84), RGB(190, 206, 200));
    stamp(S_LANTERN, x + 4.0f, y - 70.0f, L_PLAY, 0, 0); limb(x + 10.0f, y - 150.0f, 0.7f, x + 10.0f, y - 68.0f, 0.7f, RGB(80, 66, 50), RGB(170, 140, 96)); glow(x + 10.0f, y - 57.0f, 54.0f, RGB(255, 196, 100), 0.6f);
    for (i = 0; i < 9; i++) limb(x - 58.0f + (float)(i * 23 % 40) * 0.6f - 20.0f, y - 1.0f, 0.8f, x - 55.0f + (float)(i * 23 % 40) * 0.6f - 20.0f, y - 2.5f, 0.8f, RGB(130, 92, 60), RGB(220, 176, 120));     /* shavings */
}
/* the great wall: 0 people singing round the hill, and the hill has a face; 1 the hill, and itself upside down */
static void mural(float x, float y, int n, float k)
{
    uint16_t c = c565(cmix((col_t){130, 108, 66}, (col_t){255, 236, 164}, k)), d = c565(cmix((col_t){80, 66, 48}, (col_t){232, 176, 80}, k));
    static const int8_t H[9][2] = {{-58, 0}, {-46, -20}, {-34, -30}, {-18, -26}, {-4, -40}, {16, -48}, {36, -36}, {48, -16}, {58, 0}};
    int i, f;
#define ML(a, b, e, g_) limb(x + (a), y + (b), 1.3f, x + (e), y + (g_), 1.3f, d, c)
    wall(x - 72.0f, y - 72.0f, 3, 5, 0.0f, 0.0f);
    for (f = 1; f > (n ? -2 : 0); f -= 2) for (i = 0; i < 8; i++) ML(H[i][0], (float)f * H[i][1] + (n ? -6.0f : 0.0f), H[i + 1][0], (float)f * H[i + 1][1] + (n ? -6.0f : 0.0f));
    if (n) { ML(-62, -6, 62, -6); }
    else {
        ML(-42, -18, -34, -16); ML(-30, -16, -24, -18); ML(-38, -8, -28, -7);                              /* shut eyes, and a mouth */
        for (i = 0; i < 7; i++) { float a = (float)i * 18.0f - 54.0f; ML(a, 34, a, 22); ML(a, 25, a - 5, 18); ML(a, 25, a + 5, 18); ell(x + a, y + 18.0f, 2.2f, 2.2f, c, 32); }
        for (i = 0; i < 3; i++) ML(-36.0f + (float)i * 36.0f, 14, -26.0f + (float)i * 24.0f, 2);            /* and from their mouths, ropes */
    }
#undef ML
    if (k > 0.05f) glow(x, y - 10.0f, 80.0f, RGB(255, 220, 130), 0.3f * k);
}
