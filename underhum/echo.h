/* SPDX-License-Identifier: GPL-3.0-or-later
 * UNDERHUM: what Nilo learns to do. An ability is his for good, but it takes the right place: in a ring of stones, the echo;
 * under an old bell, the stillness. One key for both. Anywhere else it does nothing.
 * The echo: the mountain takes in what he does for eight seconds, and then does it too, once: a second Nilo, made of light.
 * The stillness: it holds its breath, and for five seconds nothing moves but him. It stands on plates, pulls levers, pushes what he pushed,
 * hums what he hummed. Tall Ones hear it, and see it. (things.h steps this first; everything there may ask ec.on) */
#define EC_HZ 15
#define EC_MAX (8 * EC_HZ)
typedef struct { int16_t x, y; int8_t pose[NP], dir, hum; uint8_t st, hit; } ecf_t;
static ecf_t ec_f[EC_MAX + 1];
static struct { int mode, n, ring, on, pop, hum, st, dir, hit, at; float t, x, y, dx, say; } ec;     /* mode: 0 nothing, 1 it listens, 2 it repeats; on: it is here now */
static struct { float x, t; } spook;                                         /* and once, it does something he never did */
#define STILL 5.0f
enum { AB_NONE, AB_ECHO, AB_STILL };
static struct { int light, known, from, bell; float t, rung; } ab;           /* what he could do where he stands, all he has learned, since when; the bell he rang */
static void ec_clear(void) { ab.light = AB_NONE; still_t = 0.0f; ec.mode = ec.on = ec.pop = ec.hit = 0; ec.hum = -1; ec.t = 0.0f; spook.t = -1.0f; }
static float ec_scale(int j) { return j == P_LEAN ? 40.0f : 2.5f; }
static void ec_done(void)
{
    ec.mode = 2; ec.t = -0.6f; ec.on = ec.pop = 0;
    snd(SND_SINE, 587.3f, 0.12f, 900.0f, 0.0f); snd(SND_SINE, 880.0f, 0.09f, 1300.0f, 0.0f);
}
static void echo_step(float dt, uint32_t hit)
{
    int k;
    ec.hit = 0; ec.dx = 0.0f;
    if (ec.mode == 1) {
        static int tick;
        if (N.st == N_GONE) { ec.mode = 0; return; }                         /* carried off: it was not listening to that */
        if (hit & K_GRAB) ec.at = 1;                                         /* (kept for the next frame it writes) */
        while (ec.n <= EC_MAX && ec.t >= (float)ec.n / (float)EC_HZ) {
            ecf_t *f = &ec_f[ec.n++];
            f->x = (int16_t)N.x; f->y = (int16_t)N.y; f->dir = (int8_t)N.dir; f->st = (uint8_t)N.st; f->hit = (uint8_t)ec.at; f->hum = -1; ec.at = 0;
            if (N.humming) for (k = 0; k < 5; k++) if (hum_note == HUMK[k]) f->hum = (int8_t)k;
            for (k = 0; k < NP; k++) f->pose[k] = (int8_t)fm_clampf(N.pose[k] * ec_scale(k), -127.0f, 127.0f);
        }
        if ((int)ec.t != tick) { tick = (int)ec.t; if (tick) snd(SND_SINE, 1174.7f, 0.03f, 60.0f, 0.0f); }        /* a second gone */
        ec.t += dt;
        if (ec.n > EC_MAX) ec_done();
    } else if (ec.mode == 2) {
        float was = ec.x, q;
        int here = ec.on, old = ec.t > 0.0f ? (int)(ec.t * (float)EC_HZ) : -1, a, h;
        ec.t += dt;
        if (ec.t * (float)EC_HZ >= (float)(ec.n - 1)) { ec.mode = ec.on = 0; ec.hum = -1; snd(SND_SINE, 440.0f, 0.07f, 700.0f, -60.0f); return; }        /* once, and it is gone */
        ec.on = ec.t >= 0.0f && !ec.pop; h = ec.hum; ec.hum = -1;
        if (!ec.on) return;
        q = ec.t * (float)EC_HZ; a = (int)q; q -= (float)a;
        ec.x = (float)ec_f[a].x + (float)(ec_f[a + 1].x - ec_f[a].x) * q; ec.y = (float)ec_f[a].y + (float)(ec_f[a + 1].y - ec_f[a].y) * q;
        ec.dir = ec_f[a].dir; ec.st = ec_f[a].st; ec.hum = ec_f[a].hum; ec.hit = a != old && ec_f[a].hit;
        if (here) ec.dx = ec.x - was;
        ec.say -= dt; if (ec.hum >= 0 && (ec.hum != h || ec.say <= 0.0f)) { note(ec.hum, 0.17f); ec.say = 0.55f; }
        if (ec.st == N_PULL && ec.dx != 0.0f && fm_fabsf(ec.dx) < 6.0f)      /* it pushes what he pushed, if that is still there */
            for (k = 0; k < nod; k++) if (od_[k].t == O_CRATE && fm_fabsf(ob[k].x - ec.x - 26.0f * (float)ec.dir) < 12.0f && fm_fabsf(ob[k].y - ec.y) < 9.0f && k != held_now) {
                int up = N.st == N_GROUND && fm_fabsf(N.x - ob[k].x) < CR_W && fm_fabsf(N.y - ob[k].y + CR_H) < 6.0f;
                if (crate_go(k, ec.dx) && up) N.x += ec.dx;                  /* and whoever stands on it */
                break;
            }
    }
}
/* the place gives him its light while he stands in it; the key uses it */
static void ability_step(float dt, uint32_t hit)
{
    int i, a = AB_NONE;
    ab.t += dt;
    if (N.st == N_GROUND) for (i = 0; i < nod; i++) if ((od_[i].t == O_RING || od_[i].t == O_BELL) && fm_fabsf(N.x - ob[i].x) < 28.0f && fm_fabsf(N.y - ob[i].y) < 14.0f) { a = od_[i].t == O_RING ? AB_ECHO : AB_STILL; ab.from = i; }
    if (a != ab.light) { ab.light = a; ab.t = 0.0f; }
    if (a && !(ab.known >> a & 1)) {
        ab.known |= 1 << a; app_say(a == AB_ECHO ? place == 12 ? "NILO LEARNED THE ECHO" : "THE ECHO WORKS HERE" : place == 13 ? "NILO LEARNED THE STILLNESS" : "THE STILLNESS WORKS HERE", "BLACK KEY NEXT TO DUCK");
        snd(SND_SINE, 587.3f, 0.12f, 900.0f, 0.0f); snd(SND_SINE, 880.0f, 0.10f, 1400.0f, 0.0f); snd(SND_SINE, 1174.7f, 0.07f, 2000.0f, 0.0f);
    }
    if (!(hit & K_ABIL) || N.st == N_GONE || still_t > 0.0f) return;
    if (ec.mode == 1) { if (ec.t > 1.0f) ec_done(); return; }
    if (a == AB_ECHO) {
        ec.mode = 1; ec.n = 0; ec.t = 0.0f; ec.ring = ab.from; ec.on = 0; ec.hum = -1;
        snd(SND_SINE, 293.7f, 0.14f, 700.0f, 0.0f); snd(SND_SINE, 440.0f, 0.08f, 500.0f, 0.0f);
    } else if (a == AB_STILL) {
        still_t = STILL; ab.rung = 0.0f; ab.bell = ab.from;
        snd(SND_SINE, 523.3f, 0.24f, 2400.0f, 0.0f); snd(SND_SINE, 1244.5f, 0.09f, 1500.0f, 0.0f); snd(SND_NOISE, 1800.0f, 0.22f, 500.0f, -1500.0f); snd(SND_TRI, 65.4f, 0.4f, 900.0f, -8.0f);
    } else snd(SND_TRI, 110.0f, 0.12f, 90.0f, -60.0f);                       /* not here */
}
static int still_step(float dt)                                              /* 1: the world is holding its breath */
{
    int was = (int)still_t;
    ab.rung += dt;
    if (still_t <= 0.0f) return 0;
    still_t -= dt;
    if ((int)still_t != was) snd(SND_SINE, 1046.5f, 0.05f, 70.0f, 0.0f);
    if (still_t <= 0.0f) { still_t = 0.0f; snd(SND_NOISE, 500.0f, 0.24f, 420.0f, 900.0f); snd(SND_TRI, 98.0f, 0.25f, 500.0f, 0.0f); return 0; }
    return 1;
}
static int ec_on_plate(int i) { return ec.on && (ec.st == N_GROUND || ec.st == N_PULL) && fm_fabsf(ec.x - ob[i].x) < 20.0f && fm_fabsf(ec.y - ob[i].y) < 7.0f; }
static int sung(int i, float reach)      /* the notes that reach this thing now: his, the echo's, a tree's. One bit each */
{
    int m = 0, k;
    if (N.humming && fm_fabsf(N.x - ob[i].x) < reach) for (k = 0; k < 5; k++) if (hum_note == HUMK[k]) m |= 1 << k;
    if (ec.on && ec.hum >= 0 && fm_fabsf(ec.x - ob[i].x) < reach) m |= 1 << ec.hum;
    for (k = 0; k < nod; k++) if (od_[k].t == O_TREE && ob[k].t > 0.0f && fm_fabsf(ob[k].x - ob[i].x) < 260.0f) m |= 1 << (int)ob[k].hx;
    return m;
}
static void spook_step(int i, float dt)
{
    float was = spook.t;
    if (ob[i].st == 0 && N.x > ob[i].x && N.st == N_GROUND && ec.mode != 1) { ob[i].st = 1; spook.t = 0.0f; spook.x = N.x + 84.0f; ec.mode = ec.on = 0; ec.hum = -1; }
    if (spook.t < 0.0f || ob[i].st != 1) return;
    spook.t += dt;
#define AT_S(x) (was < (x) && spook.t >= (x))
    if (AT_S(1.0f)) note(0, 0.26f);
    if (AT_S(1.7f)) note(3, 0.24f);
    if (AT_S(2.4f)) note(1, 0.24f);
    if (AT_S(3.6f)) snd(SND_TRI, 73.4f, 0.4f, 1600.0f, -6.0f);
    if (spook.t > 4.6f) { spook.t = -1.0f; ob[i].st = 2; }
}

/* ------------------------------------------------------------ drawing it --- */
static void ghost_draw(float x, float y, int dir, const float *pose, float cx, float cy, float a)
{
    static uint8_t keep[sizeof N];
    int i; float d = (float)dir, ax, ay;
    if (x - cx < -60.0f || x - cx > 300.0f) return;
    glow(x - cx, y - 18.0f - cy, 44.0f, RGB(110, 214, 255), 0.75f * a);
    memcpy(keep, &N, sizeof N);
    N.x = x; N.y = y; N.dir = dir; N.st = N_GROUND;
    for (i = 0; i < NP; i++) N.pose[i] = pose[i];
    ax = x + d * (pose[P_HIPX] + fm_sinf(pose[P_LEAN]) * 10.5f - 1.6f); ay = y + pose[P_HIPY] - fm_cosf(pose[P_LEAN]) * 10.5f;
    for (i = 0; i < 7; i++) { N.px[i] = ax - d * 2.3f * (float)i; N.py[i] = ay + 0.9f * (float)i + 1.6f * fm_sinf(draw_t * 5.0f + (float)i * 0.8f); }
    ghost = 1 + (int)(31.0f * fm_clampf(a, 0.0f, 1.0f)); nilo_draw(cx, cy); ghost = 0;
    memcpy(&N, keep, sizeof N);
}
static void ring_draw(int i, float x, float y)                               /* five old stones behind him, three low ones before; each has a line of light cut in it */
{
    static const int8_t R[8][3] = {{-34, 27, -4}, {-19, 35, -2}, {0, 41, 0}, {19, 34, 2}, {34, 26, 4}, {-27, 7, -2}, {0, 5, 0}, {27, 7, 2}};
    int k, mine = ec.mode && ec.ring == i; float near_ = fm_fabsf(N.x - ob[i].x) < 24.0f ? 1.0f : 0.0f, pulse = 0.5f + 0.5f * fm_sinf(draw_t * 2.2f);
    glow(x, y - 16.0f, 62.0f, RGB(120, 220, 255), 0.42f + 0.12f * pulse + 0.2f * near_ + (mine ? 0.15f : 0.0f));
    for (k = 0; k < 8; k++) {
        float sx = x + (float)R[k][0], h = (float)R[k][1], lean = (float)R[k][2], sy = y + (k < 5 ? 0.0f : 4.0f), w = k < 5 ? 5.4f : 3.6f, on;
        if (mine && ec.mode == 1) on = (float)k >= ec.t ? 1.0f : 0.0f;       /* a stone goes out each second */
        else if (mine) { on = draw_t * 1.3f - (float)k * 0.125f; on -= fm_floorf(on); on = 1.0f - 0.8f * on; }
        else on = 0.35f + 0.25f * pulse + 0.4f * near_;
        limb(sx + lean, sy - h, w * 0.62f, sx, sy, w, RGB(30, 46, 58), RGB(150, 172, 170));
        if (k < 5) limb(sx + lean * 0.8f, sy - h * 0.82f, 1.5f, sx + lean * 0.35f, sy - h * 0.36f, 1.5f, c565(cmix((col_t){50, 74, 86}, (col_t){120, 226, 255}, on)), c565(cmix((col_t){60, 86, 96}, (col_t){230, 254, 255}, on)));
        if (k < 5 && on > 0.3f) glow(sx + lean * 0.6f, sy - h * 0.6f, 13.0f, RGB(130, 226, 255), 0.55f * on);
    }
}
static void bell_draw(int i, float x, float y)                               /* an old bell between two posts, green with age, a light inside it */
{
    float near_ = fm_fabsf(N.x - ob[i].x) < 26.0f ? 1.0f : 0.0f, p = 0.5f + 0.5f * fm_sinf(draw_t * 2.0f), sw = ab.bell == i && ab.rung > 0.0f && ab.rung < 2.5f ? 5.0f * fm_sinf(ab.rung * 9.0f) * (1.0f - ab.rung * 0.4f) : 0.0f, bx = x + sw, by = y - 50.0f;
    int s, full = !(ab.light == AB_STILL && ab.from == i) && still_t <= 0.0f;
    glow(x, y - 34.0f, 62.0f, RGB(255, 236, 160), 0.36f + 0.12f * p + 0.2f * near_);
    for (s = -1; s < 2; s += 2) { limb(x + 27.0f * (float)s, y - 66.0f, 3.6f, x + 31.0f * (float)s, y, 5.0f, RGB(34, 48, 52), RGB(166, 178, 156)); }
    limb(x - 34.0f, y - 67.0f, 4.0f, x + 34.0f, y - 67.0f, 4.0f, RGB(34, 48, 52), RGB(176, 188, 164));
    limb(x, y - 64.0f, 1.3f, bx, by, 1.3f, RGB(60, 50, 40), RGB(170, 146, 100));
    limb(bx, by + 2.0f, 7.0f, bx + sw * 0.3f, by + 13.0f, 11.0f, RGB(140, 84, 26), RGB(255, 218, 120)); limb(bx - 13.0f + sw * 0.4f, by + 24.0f, 2.6f, bx + 13.0f + sw * 0.4f, by + 24.0f, 2.6f, RGB(150, 90, 26), RGB(255, 232, 150));
    limb(bx - 7.5f, by + 9.0f, 0.9f, bx + 7.5f, by + 9.0f, 0.9f, RGB(86, 128, 96), RGB(120, 176, 128));
    if (full) { ell(bx + sw * 0.5f, by + 30.0f, 3.6f, 3.6f, RGB(255, 252, 226), 32); glow(bx, by + 30.0f, 22.0f, RGB(255, 240, 170), 0.6f + 0.3f * p); }
}
static void light_draw(float cx, float cy)                                   /* the light of the place, at his shoulder: here he can */
{
    float a = draw_t * 2.4f, k = fm_minf(1.0f, ab.t * 1.6f), x = N.x + (15.0f * fm_cosf(a) - 4.0f * (float)N.dir) * k, y = N.y - 40.0f - 3.0f * fm_sinf(a * 1.7f) - 14.0f * (1.0f - k);
    int e = ab.light == AB_ECHO;
    if (still_t > 0.0f) for (int k = 0; k < 5; k++) {
        float a = -2.7f + 0.565f * (float)k, on = (float)(4 - k) < still_t ? 1.0f : 0.0f, px = N.x - cx + 24.0f * fm_cosf(a), py = N.y - 34.0f - cy + 22.0f * fm_sinf(a);
        ell(px, py, 3.3f, 3.3f, RGB(70, 44, 10), 30); ell(px, py, 2.2f, 2.2f, on > 0.0f ? RGB(255, 240, 170) : RGB(110, 100, 84), 32); if (on > 0.0f) glow(px, py, 9.0f, RGB(255, 236, 150), 0.5f);
    }
    if (!ab.light || N.st == N_GONE || ec.mode == 1 || still_t > 0.0f) return;
    glow(x - cx, y - cy, 24.0f + 30.0f * (1.0f - k), e ? RGB(110, 220, 255) : RGB(255, 236, 150), 0.95f);
    ell(x - cx, y - cy, 3.6f, 3.6f, e ? RGB(20, 90, 130) : RGB(150, 96, 20), 32); ell(x - cx, y - cy, 2.6f, 2.6f, e ? RGB(210, 250, 255) : RGB(255, 252, 214), 32);
    if (!e) for (int i = 0; i < 4; i++) { float b = 0.7854f + 1.5708f * (float)i; limb(x - cx + 5.0f * fm_cosf(b), y - cy + 5.0f * fm_sinf(b), 0.8f, x - cx + 7.5f * fm_cosf(b), y - cy + 7.5f * fm_sinf(b), 0.8f, RGB(255, 226, 130), RGB(255, 226, 130)); }
}
static void still_draw(void)             /* over all of it but him: the colour goes out of things */
{
    uint32_t a = (uint32_t)(15.0f * fm_minf(1.0f, fm_minf((STILL - still_t) * 4.0f, still_t * 2.0f))), c = spread(RGB(196, 208, 206));
    if (still_t > 0.0f) for (int i = by0 * SCR; i < by1 * SCR; i++) cv_px[i] = mixs(cv_px[i], c, a);
}
static void echo_draw(float cx, float cy)
{
    int k;
    if (ec.mode == 1) for (k = 0; k < 8; k++) {                              /* over his head: how long it goes on listening */
        float a = -3.1416f + 0.4488f * (float)k, on = (float)k >= ec.t ? 1.0f : 0.0f;
        float px = N.x - cx + 24.0f * fm_cosf(a), py = N.y - 34.0f - cy + 22.0f * fm_sinf(a);
        ell(px, py, 3.3f, 3.3f, RGB(8, 34, 48), 30); ell(px, py, 2.2f, 2.2f, on > 0.0f ? RGB(150, 236, 255) : RGB(34, 62, 76), 32); if (on > 0.0f) glow(px, py, 9.0f, RGB(130, 226, 255), 0.5f);
    }
    if (ec.on) {
        float p[NP], q = ec.t * (float)EC_HZ, a, end = ((float)(ec.n - 1) / (float)EC_HZ - ec.t) * 3.0f; int i = (int)q;
        q -= (float)i; if (i + 1 > EC_MAX) return;
        for (k = 0; k < NP; k++) p[k] = ((float)ec_f[i].pose[k] + (float)(ec_f[i + 1].pose[k] - ec_f[i].pose[k]) * q) / ec_scale(k);
        a = fm_clampf(fm_minf(ec.t * 3.0f, end), 0.0f, 1.0f);
        if (ec.hum >= 0) for (k = 0; k < 22; k++) { float an = (float)k * 0.2856f, r0 = draw_t * 1.1f, r; r0 -= fm_floorf(r0); r = 8.0f + 46.0f * r0; ell(ec.x - cx + r * fm_cosf(an), ec.y - 26.0f - cy + r * fm_sinf(an), 0.9f, 0.9f, RGB(190, 242, 255), (uint32_t)(24.0f * (1.0f - r0))); }
        ghost_draw(ec.x, ec.y, ec.dir, p, cx, cy, a);
        for (k = 0; k < 8; k++) {        /* and over its head: how long it will still be here */
            float an = -3.1416f + 0.4488f * (float)k, px = ec.x - cx + 24.0f * fm_cosf(an), py = ec.y - 34.0f - cy + 22.0f * fm_sinf(an);
            if ((float)k + 1.0f > (float)(ec.n - 1) / (float)EC_HZ + 0.5f) break;
            ell(px, py, 2.6f, 2.6f, RGB(8, 34, 48), 30); if ((float)k >= ec.t) ell(px, py, 1.7f, 1.7f, RGB(214, 250, 255), 32);
        }
    }
    if (spook.t > 0.0f) {
        static const float ST[NP] = {0.0f, -15.0f, 0.02f, 0.8f, 0.0f, 2.6f, 0.0f, -2.8f, 0.0f, 1.8f, -14.5f, -1.4f, -14.5f};
        ghost_draw(spook.x, ground(spook.x), -1, ST, cx, cy, fm_clampf(fm_minf(spook.t * 1.5f, (4.6f - spook.t) * 1.2f), 0.0f, 1.0f));
    }
}
