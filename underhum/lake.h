/* SPDX-License-Identifier: GPL-3.0-or-later
 * UNDERHUM: what lives under the lake. A choir of jellyfish that sings to him, longer each time he answers; sunbeams, and the
 * polished shells that turn them; plants that wake in the light and breathe out air. (things.h steps and draws these) */
#define NCSEQ 6
static uint8_t cseq[NOBJ][NCSEQ], clen[NOBJ];                                /* a choir's song so far */
static struct { uint8_t lit, miss, low; float bad; uint8_t soft, at; float held; } ch_[NOBJ];              /* bells he has answered; he got it wrong; the mirror is singing; how upset */
static struct { float x0, y0, x1, y1; } ray_[24]; static int nray;           /* the light, piece by piece */
static float smooth(float k);
static void duet_step(int i, float dt);
static int cool;                         /* lit blue, not gold: the lower voice */
static void bubble(float x, float y);

/* ------------------------------------------------------------- the choir ---
 * a: how long its last song is; b: where its stair begins (0: it makes none); in 1: it wants the song from its end to its beginning.
 * in 2: every note of it is two notes, and it wants them together: cseq holds low, high, low, high.
 * st: 0 asleep, 1 singing, 2 listening, 3 content, 4 its reflection sings (the first time, and after a mistake): that is the song he must give. k: how far it has gone to be a stair */
static void choir_set(int i)
{
    clen[i] = (uint8_t)(od_[i].a - 2); ch_[i].lit = ch_[i].miss = ch_[i].low = ch_[i].soft = ch_[i].at = 0; ch_[i].bad = 0.0f;
    for (int k = 0, was = -1; k < NCSEQ; k++) { int n; do n = k || od_[i].in ? (int)(rf() * 5.0f) : 0; while (n == was || n > 4); cseq[i][k] = (uint8_t)n; was = n; }
    if (od_[i].in & 2) for (int k = 0, was = -1; k < NCSEQ; k += 2) {
        int a, b; do a = (int)(rf() * 3.0f); while (a == was || a > 2);
        b = a + 1 + (int)(rf() * (3.99f - (float)a)); if (b > 4) b = 4;
        cseq[i][k] = (uint8_t)a; cseq[i][k + 1] = (uint8_t)b; was = a;
    }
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
    ob[i].hx = fm_maxf(0.0f, ob[i].hx - dt * 3.5f); ch_[i].bad = fm_maxf(0.0f, ch_[i].bad - dt * 1.4f);
    if (ob[i].st == 3) { if (od_[i].b) ob[i].k = fm_minf(1.0f, ob[i].k + dt * 0.35f); return; }
    if (od_[i].in & 2) { duet_step(i, dt); return; }
    if (!near_) { if (ad > 270.0f) ob[i].st = 0; return; }
    ob[i].t += dt;
    if (ob[i].st == 0) { ob[i].st = 1; ob[i].t = -0.5f; ob[i].on = 0; }
    if (ob[i].st == 1 || ob[i].st == 4) {
        int w = ob[i].st == 4, n;
        if (!w && ob[i].on == 0) ch_[i].lit = ch_[i].low = 0;
        if (ob[i].on > 0 && ob[i].t < N_ON) { ob[i].hx = 1.0f; return; }
        if (ob[i].on >= len && (w || !back || !(ch_[i].miss || len == od_[i].a - 2)))
            for (k = 0; k < 5; k++) if (hit >> HUMK[k] & 1u) { ob[i].st = 2; ob[i].on = 0; ob[i].t = 0.0f; goto hears; }                  /* he need not wait */
        if (ob[i].t < (ob[i].on ? N_ON + N_GAP : 0.4f)) return;
        ob[i].t = 0.0f;
        if (ob[i].on < len) { n = cseq[i][w ? len - 1 - ob[i].on : ob[i].on]; ob[i].on++; ob[i].vy = (float)n; ob[i].hx = 1.0f; note(n, w ? 0.24f : 0.34f); if (!w) snd(SND_TRI, midi_hz(65.0f + (float)HUMK[n]), 0.05f, 500.0f, 0.0f); }
        else if (!w && back && (ch_[i].miss || len == od_[i].a - 2)) { ob[i].st = 4; ob[i].on = 0; ob[i].t = -0.5f; ch_[i].low = 1; }
        else { ob[i].st = 2; ob[i].on = 0; }
        return;
    }
    if (ob[i].t > 8.0f) { ob[i].st = 1; ob[i].t = 0.0f; ob[i].on = 0; return; }               /* no answer: it sings it again */
hears:
    {
        int at_ = back ? len - 1 - ob[i].on : ob[i].on, r = ear_hears(i, cseq[i][at_], hit);
        if (r) { ob[i].t = 0.0f; ch_[i].low = 0; }
        if (r < 0) { ear_wrong(i); ob[i].hx = 0.0f; ch_[i].lit = 0; ch_[i].miss = 1; ch_[i].bad = 1.0f; ob[i].st = 1; ob[i].t = -1.2f; ob[i].on = 0; return; }
        if (r != 1) return;
        ch_[i].lit |= (uint8_t)(1u << cseq[i][at_]);                         /* yes: that one stays lit */
        if (++ob[i].on < len) return;
        ear[i].miss = ear[i].show = 0;
        if (len < od_[i].a) { clen[i]++; ch_[i].miss = 0; ob[i].st = 1; ob[i].t = -1.1f; ob[i].on = 0; snd(SND_SINE, 1174.7f, 0.08f, 600.0f, 0.0f); }                /* yes. And now a longer one */
        else { ob[i].st = 3; snd(SND_SINE, 587.3f, 0.2f, 1500.0f, 0.0f); snd(SND_SINE, 880.0f, 0.14f, 1900.0f, 0.0f); snd(SND_SINE, 1174.7f, 0.08f, 2200.0f, 0.0f); }
    }
}
/* a choir that sings in two voices: the lower lights blue, the upper gold. It hears only two notes that sound together, and he has one
 * voice; so the stones must hold the other. ob: st 1 sings, 2 listens; on the pair it is at; vx how long the pair has sounded */
static void duet_step(int i, float dt)     /* (soft: what he is to sing next, always there to see. at: the pair that belongs to) */
{
    int m, lo, hi, want;
    ch_[i].soft = 0;
    if (fm_fabsf(N.x - ob[i].x) > 230.0f && !ec.on) { ob[i].st = 0; ch_[i].lit = 0; return; }
    ob[i].t += dt;
    if (ec.mode == 1) {                  /* he is showing the stones: hush. The blue ones, one after the other, as he gets to them */
        if (ec.t <= dt * 1.5f) { ch_[i].at = 0; ch_[i].held = 0.0f; }
        ob[i].st = 2; ob[i].on = 0; ob[i].t = 0.0f; ob[i].vx = 0.0f; ch_[i].lit = 0;
        if (ch_[i].at > 2) return;
        m = sung(i, 260.0f); want = 1 << cseq[i][2 * ch_[i].at];
        if (m & want) { ch_[i].lit = (uint8_t)want; ch_[i].held += dt; }
        else { if (ch_[i].held > 0.35f) ch_[i].at++; ch_[i].held = 0.0f; if (ch_[i].at < 3) ch_[i].soft = (uint8_t)(1u << cseq[i][2 * ch_[i].at]); }
        return;
    }
    if (ob[i].st == 0) { ob[i].st = 1; ob[i].on = -1; ob[i].t = 0.4f; }
    ch_[i].at = (uint8_t)(ob[i].on < 0 ? 0 : ob[i].on > 2 ? 2 : ob[i].on);
    if (ob[i].st == 1) {
        ch_[i].lit = 0;
        if (ob[i].on >= 0 && ob[i].on < 3 && ob[i].t < 1.1f) ch_[i].lit = (uint8_t)(1u << cseq[i][2 * ob[i].on] | 1u << cseq[i][2 * ob[i].on + 1]);
        if (ob[i].t < 1.4f) return;
        ob[i].t = 0.0f;
        if (++ob[i].on < 3) for (m = 0; m < 2; m++) { int n = cseq[i][2 * ob[i].on + m]; note(n, 0.26f); snd(SND_SINE, midi_hz(65.0f + (float)HUMK[n]), 0.10f, 1500.0f, 0.0f); }
        else { ob[i].st = 2; ob[i].on = 0; ob[i].vx = 0.0f; }
        return;
    }
    lo = cseq[i][2 * ob[i].on]; hi = cseq[i][2 * ob[i].on + 1]; want = 1 << lo | 1 << hi;
    m = sung(i, 260.0f); ch_[i].lit = (uint8_t)(m & want);
    if (ec.mode) ch_[i].soft = (uint8_t)want;                                /* its turn, and his */
    else if (!m && !ob[i].on) {          /* it waits, and goes through them again, without a sound */
        int q = (int)(ob[i].t * (1.0f / 1.4f)); float r = ob[i].t - 1.4f * (float)q;
        if (q < 3) { ch_[i].at = (uint8_t)q; if (r > 0.2f) ch_[i].soft = (uint8_t)(1u << cseq[i][2 * q] | 1u << cseq[i][2 * q + 1]); }
    }
    if (m) ob[i].t = 0.0f;
    ob[i].vx = (m & want) == want ? ob[i].vx + dt : 0.0f;
    if (ob[i].vx > 0.22f) {
        ob[i].vx = 0.0f;
        snd(SND_SINE, midi_hz(77.0f + (float)HUMK[lo]), 0.08f, 900.0f, 0.0f); snd(SND_SINE, midi_hz(77.0f + (float)HUMK[hi]), 0.08f, 1100.0f, 0.0f);
        if (++ob[i].on >= 3) { ob[i].on = 0; ob[i].st = 3; ch_[i].lit = ch_[i].soft = 0; snd(SND_SINE, 587.3f, 0.2f, 1500.0f, 0.0f); snd(SND_SINE, 880.0f, 0.14f, 1900.0f, 0.0f); snd(SND_SINE, 1174.7f, 0.08f, 2200.0f, 0.0f); }
    } else if (ob[i].t > (ec.mode ? 60.0f : ob[i].on ? 3.0f : 4.6f)) { ob[i].st = 1; ob[i].on = -1; ob[i].t = 0.4f; }     /* not to the end: it sings it all again */
}
static void jelly(float x, float y, float s, float lit, float ph, float up, uint32_t a)       /* its bell's top at (x, y). up: -1 is its reflection */
{
    uint16_t c = c565(cmix((col_t){96, 120, 190}, cool ? (col_t){110, 214, 255} : (col_t){255, 226, 140}, lit)), hi = c565(cmix((col_t){196, 214, 255}, cool ? (col_t){226, 250, 255} : (col_t){255, 252, 224}, lit)), d = c565(cmix((col_t){60, 66, 140}, cool ? (col_t){40, 120, 190} : (col_t){214, 140, 60}, lit));
    float p = 1.0f + 0.09f * fm_sinf(draw_t * 2.2f + ph), w = 15.0f * s * p, h = 11.0f * s / p;
    int i;
    if (x < -40.0f || x > 280.0f) return;
    if (up > 0.0f) glow(x, y + 7.0f * s, 30.0f * s + 14.0f * lit, lit > 0.3f ? cool ? RGB(90, 200, 255) : RGB(255, 220, 130) : RGB(130, 160, 240), 0.34f + 0.5f * lit);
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
        float x, y, now_ = !(od_[i].in & 2) && (ob[i].st == 1 || ob[i].st == 4) && !ear[i].show ? 0.6f * ob[i].hx : (int)ob[i].vy == j ? ob[i].hx : 0.0f, lit = ob[i].st == 3 ? 0.75f : fm_maxf(ch_[i].low ? 0.0f : now_, ch_[i].lit >> j & 1 ? 0.55f : 0.0f), un = ch_[i].low ? now_ : lit;
        jelly_at(i, j, &x, &y); x += 4.0f * ch_[i].bad * fm_sinf(draw_t * 38.0f + (float)j);                                  /* no: they shiver */
        if (od_[i].in & 2 && ob[i].st != 3) { lit = ch_[i].lit >> j & 1 ? 1.0f : ch_[i].soft >> j & 1 ? 0.62f + 0.16f * fm_sinf(draw_t * 5.0f) : 0.0f; cool = lit > 0.0f && cseq[i][2 * (ch_[i].at < 3 ? ch_[i].at : 2)] == j; }
        jelly(x - cx, y - cy, 1.0f, lit, (float)j * 1.1f, 1.0f, 28u); cool = 0;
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
    if (n == 2) {                        /* three who sing, and the stone that hears them. The third is made of light */
        for (i = 0; i < 3; i++) {
            float a = -44.0f + 26.0f * (float)i, w_ = i == 2 ? 1.0f : 0.0f; uint16_t c2 = w_ > 0.0f ? RGB(150, 232, 255) : c;
            ell(x + a, y + 6.0f, 4.0f, 4.0f, c2, 32); limb(x + a, y + 12.0f, 1.6f, x + a - 1.0f, y + 26.0f, 2.6f, w_ > 0.0f ? c2 : d, c2); limb(x + a - 1.0f, y + 26.0f, 1.2f, x + a - 5.0f, y + 38.0f, 1.2f, w_ > 0.0f ? c2 : d, c2); limb(x + a, y + 26.0f, 1.2f, x + a + 4.0f, y + 38.0f, 1.2f, w_ > 0.0f ? c2 : d, c2);
            for (f = 0; f < 4; f++) { float q = (float)f / 3.0f; ell(x + a + 5.0f + (44.0f - a - 5.0f) * q, y + 4.0f - 34.0f * q * (1.6f - q) + (float)i * 4.0f * (1.0f - q), 1.7f, 1.7f, c2, 32); }
            if (w_ > 0.0f) glow(x + a, y + 18.0f, 26.0f, RGB(110, 214, 255), 0.35f + 0.3f * k);
        }
        limb(x + 48.0f, y - 24.0f, 7.0f, x + 48.0f, y + 38.0f, 9.0f, d, c); for (i = 0; i < 3; i++) ell(x + 48.0f, y - 14.0f + 14.0f * (float)i, 3.4f, 3.4f, d, 32);
        return;
    }
    if (n == 3) {                        /* a bell, a Tall One gone stiff, and people going by under its hands */
        ML(-56, -44, -56, 38); ML(-22, -44, -22, 38); ML(-60, -44, -18, -44); limb(x - 39.0f, y - 38.0f, 4.0f, x - 39.0f, y - 24.0f, 9.0f, d, c); ML(-50, -20, -28, -20);
        for (i = 0; i < 3; i++) { float r = 16.0f + 6.0f * (float)i; for (f = -2; f < 3; f++) ell(x - 39.0f + r * fm_cosf(0.35f * (float)f), y - 28.0f + r * fm_sinf(0.35f * (float)f), 0.9f, 0.9f, c, 32); }
        ell(x + 26.0f, y - 44.0f, 5.0f, 5.0f, c, 32); ML(26, -38, 26, 2); ML(26, 2, 14, 20); ML(14, 20, 16, 38); ML(26, 2, 40, 20); ML(40, 20, 38, 38); ML(26, -34, 8, -22); ML(8, -22, 6, -2); ML(26, -34, 46, -22); ML(46, -22, 48, -2);
        for (i = 0; i < 4; i++) { float a = -8.0f + 17.0f * (float)i; ell(x + a, y + 20.0f, 2.6f, 2.6f, c, 32); ML(a, 24, a - 1, 31); ML(a - 1, 31, a - 5, 38); ML(a - 1, 31, a + 4, 38); }
        if (k > 0.05f) glow(x - 39.0f, y - 28.0f, 46.0f, RGB(255, 220, 130), 0.5f * k);
        return;
    }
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
