/* SPDX-License-Identifier: GPL-3.0-or-later
 * UNDERHUM: Woof, the dog. It goes where Nilo goes. It has no part in any puzzle: too light for a plate, and Tall Ones don't look down that
 * far. But it hears them before he does. It walks by itself on the same floors; where it can't, it leaps after him, and where he
 * goes a way no dog could, it finds its own and is there when he arrives. */
enum { DG_FOOT, DG_HOP, DG_SWIM, DG_AWAY };
static struct { float x, y, vx, vy, ph, t, stuck, a, sit, lie, fear, sing, idle, whine, glad, x0, y0, x1, y1, len; int st, dir, go, lost; } dg;                         /* lost: 1 about to run off, 2 running, 3 stuck behind a Tall One */

static float dog_floor(float x, float y)         /* (asking must not change what Nilo stands on) */
{
    int a = N.on_log, b = N.on_pod, c = N.on_boat; float f = floor_at(x, y);
    N.on_log = a; N.on_pod = b; N.on_boat = c; return f;
}
static void dog_put(float x, float y, int dir) { dg.x = x; dg.y = y; dg.dir = dir; dg.vx = dg.vy = dg.stuck = dg.idle = 0.0f; dg.go = 0; dg.st = DG_FOOT; }
static void dog_begin(void) { float x = fm_maxf(N.x - 24.0f, 20.0f); memset(&dg, 0, sizeof dg); dog_put(x, dog_floor(x, N.y - 6.0f), 1); dg.a = 1.0f; dg.lost = place == 13; }
static int dog_clear(float x1, float y1)         /* nothing solid between here and there */
{
    for (int k = 1; k < 20; k++) {
        float q = (float)k / 20.0f, x = dg.x + (x1 - dg.x) * q, y = dg.y + (y1 - dg.y) * q - 26.0f * 4.0f * q * (1.0f - q);
        if (stone_at(x, y - 12.0f, y - 5.0f)) return 0;
    }
    return 1;
}
static int dog_in_stone(void) { return stone_at(dg.x, dg.y - 11.0f, dg.y - 4.0f); }
#ifdef PLAT_HOST
static int dog_bad;                              /* a test counts the moments he could be seen inside a wall */
#endif
static int dog_arc(float dt)                     /* through the air, from there to there */
{
    float q;
    dg.t += dt; q = fm_minf(1.0f, dg.t / dg.len);
    dg.x = dg.x0 + (dg.x1 - dg.x0) * q; dg.y = dg.y0 + (dg.y1 - dg.y0) * q - (18.0f + 0.16f * fm_fabsf(dg.x1 - dg.x0)) * 4.0f * q * (1.0f - q) * (dg.y1 < dg.y0 - 30.0f ? 0.6f : 1.0f);
    if (q >= 1.0f) { dg.st = DG_FOOT; dg.vy = 0.0f; dg.vx = 40.0f * (float)dg.dir; dg.stuck = 0.0f; }
    return q >= 1.0f;
}
static void dog_leap(float x1, float y1, float len) { dg.st = DG_HOP; dg.t = 0.0f; dg.x0 = dg.x; dg.y0 = dg.y; dg.x1 = x1; dg.y1 = y1; dg.len = len; dg.dir = x1 > dg.x ? 1 : -1; }
static void dog_bark(void) { for (int i = 0; i < 2; i++) { snd(SND_TRI, 520.0f + 60.0f * (float)i, 0.16f, 70.0f + 60.0f * (float)i, -900.0f); snd(SND_NOISE, 1500.0f, 0.10f, 60.0f + 60.0f * (float)i, -900.0f); } }
static void dog_play(float dt)                   /* the first evening: off, up on the crate, and there it waits for him */
{
    float c = ob[0].x;
    dg.a = 1.0f; dg.idle = 0.5f; dg.sit = dg.lost == 6 ? fm_minf(1.0f, dg.sit + dt * 4.0f) : 0.0f;
    if (dg.lost == 4) { dg.vx = 150.0f; dg.dir = 1; dg.x += dg.vx * dt; dg.ph += dg.vx * dt / 34.0f; dg.y = ground(dg.x); if (dg.x > c - 36.0f) { dg.lost = 5; dog_leap(c, ob[0].y - CR_H, 0.45f); } }
    else if (dg.lost == 6) {
        dg.vx = 0.0f; dg.dir = N.x > c ? 1 : -1; dg.whine -= dt;
        if (dg.whine <= 0.0f) { dg.whine = 3.2f; dog_bark(); }
        if (N.x > c - 30.0f || held_now >= 0) { dg.lost = 7; dog_leap(c + 50.0f, ground(c + 50.0f), 0.5f); }
    } else if (dog_arc(dt)) { dg.lost = dg.lost == 5 ? 6 : 0; dg.whine = 0.2f; if (!dg.lost) dg.glad = 1.4f; }
}
static void dog_step(float dt)
{
    float dx = N.x - dg.x, ad = fm_fabsf(dx), dy = N.y - dg.y, want = 0.0f, tall = 999.0f, f;
    int i, wet = RIVER_Y < 900.0f && place != 1, firm = N.st == N_GROUND || N.st == N_PULL || (N.st == N_SWIM && N.y < FLOAT_Y + 14.0f), no = 0;
    if (still_t > 0.0f) return;                  /* it too */
    if (dg.lost == 1 && N.x > 170.0f && N.st == N_GROUND) { dg.lost = 2; dg.st = DG_FOOT; dg.a = 1.0f; dog_bark(); }
    if (dg.lost > 3) { dog_play(dt); return; }
    if (dg.lost > 1) {                           /* in the Held Breath: something moved, and it was off */
        dg.sit = dg.sing = dg.idle = 0.0f;
        if (dg.lost == 2) { dg.vx = 176.0f; dg.dir = 1; dg.x += dg.vx * dt; dg.ph += dg.vx * dt / 34.0f; dg.y = dog_floor(dg.x, dg.y - 2.0f); if (dg.x > 1010.0f) { dg.lost = 3; dg.vx = 0.0f; dg.whine = 1.0f; } return; }
        dg.dir = -1; dg.fear += (1.0f - dg.fear) * fm_minf(1.0f, dt * 5.0f); dg.lie += (0.6f - dg.lie) * fm_minf(1.0f, dt * 5.0f); dg.whine -= dt;
        if (dg.whine <= 0.0f) { dg.whine = 4.5f; snd(SND_SINE, 1150.0f, 0.10f * fm_clampf(1.2f - ad / 900.0f, 0.3f, 1.0f), 300.0f, -900.0f); snd(SND_SINE, 1300.0f, 0.05f, 460.0f, -700.0f); }
        if (ad < 70.0f && N.st == N_GROUND) { dg.lost = 0; dg.glad = 2.2f; snd(SND_TRI, 620.0f, 0.14f, 80.0f, -900.0f); }
        return;
    }
    dg.glad = fm_maxf(0.0f, dg.glad - dt);
    for (i = 0; i < nod; i++) if (od_[i].t == O_TALL && fm_fabsf(ob[i].y - dg.y) < 70.0f) tall = fm_minf(tall, fm_fabsf(ob[i].x - dg.x));
    dg.fear += ((tall < 210.0f ? 1.0f : 0.0f) - dg.fear) * fm_minf(1.0f, dt * 5.0f);
    dg.whine -= dt; if (tall < 210.0f && dg.whine <= 0.0f && dg.a > 0.8f) { snd(SND_SINE, 1150.0f, 0.05f, 260.0f, -900.0f); dg.whine = 14.0f; }
    dg.idle = fm_fabsf(N.vx) < 8.0f && N.st == N_GROUND && ad < 50.0f ? dg.idle + dt : 0.0f;
    dg.sing += ((N.humming && dg.fear < 0.3f && dg.st == DG_FOOT ? 1.0f : 0.0f) - dg.sing) * fm_minf(1.0f, dt * 6.0f);
    f = N.ducked && N.st == N_GROUND && ad < 60.0f ? 1.0f : dg.fear > 0.5f && fm_fabsf(dg.vx) < 10.0f ? 0.6f : 0.0f; dg.lie += (f - dg.lie) * fm_minf(1.0f, dt * 7.0f);
    dg.sit += ((dg.idle > 1.6f && f == 0.0f && dg.st == DG_FOOT ? 1.0f : 0.0f) - dg.sit) * fm_minf(1.0f, dt * 6.0f);

    if (dg.st == DG_AWAY) {                      /* on its own way round */
        dg.a = fm_maxf(0.0f, dg.a - dt * 3.5f); dg.t += dt;
        if (dg.a <= 0.0f && dg.t > 0.8f && firm && g.gone <= 0.0f) {
            float s = -(float)N.dir * 26.0f, x = N.x + s, y;
            if (N.st == N_SWIM) {
                y = RIVER_Y + 9.0f; if (blocked(x, y, 13.0f, 1)) x = N.x;
                if (!blocked(x, y, 13.0f, 1)) { dog_put(x, y, N.dir); dg.st = DG_SWIM; }
                return;
            }
            y = dog_floor(x, N.y - 5.0f);
            if (fm_fabsf(y - N.y) > 16.0f || blocked(x, y, 14.0f, 1)) { x = N.x - (float)N.dir * 8.0f; y = dog_floor(x, N.y - 5.0f); }
            if (fm_fabsf(y - N.y) < 16.0f) dog_put(x, y, N.dir);
        }
        return;
    }
    dg.a = fm_minf(1.0f, dg.a + dt * 3.0f);
    if (dg.st != DG_HOP && dog_in_stone()) { dg.st = DG_AWAY; dg.t = 0.0f; dg.a = fm_minf(dg.a, 0.3f); return; }       /* a gate came down, or the water took him under a roof: he is out of there */
    if (N.st == N_GONE || ad > 210.0f || fm_fabsf(dy) > 190.0f) { dg.st = DG_AWAY; dg.t = 0.0f; return; }

    if (dg.st == DG_HOP) {
        (void)dog_arc(dt);
        return;
    }
    /* how it keeps up: it lets him go a little, then trots, then runs */
    if (ad > (dg.go ? 31.0f : 46.0f)) dg.go = 1; else dg.go = 0;
    if (dg.go) want = (dx > 0.0f ? 1.0f : -1.0f) * fm_clampf((ad - 18.0f) * 4.2f, 30.0f, dg.st == DG_SWIM ? 74.0f : 168.0f);
    dg.vx += (want - dg.vx) * fm_minf(1.0f, dt * 9.0f);
    if (fm_fabsf(dg.vx) > 6.0f) dg.dir = dg.vx > 0.0f ? 1 : -1; else if (ad > 8.0f && dg.idle > 0.3f) dg.dir = dx > 0.0f ? 1 : -1;
    {
        float nx = dg.x + dg.vx * dt, s = dg.vx > 0.0f ? 9.0f : -9.0f;
        if (want != 0.0f) {
            if (blocked(nx + s, dg.y, 13.0f, 1)) no = 1;                              /* the same walls that stop Nilo */
            else if (dg.st == DG_FOOT && dog_floor(nx + s, dg.y) > dg.y + 44.0f && !(wet && ground(nx + s) > RIVER_Y + 14.0f && dg.y > RIVER_Y - 60.0f)) no = 1;       /* a drop: it waits to see where he goes */
        }
        if (no) dg.vx = 0.0f; else dg.x = nx;
    }
    dg.ph += fm_fabsf(dg.vx) * dt / (fm_fabsf(dg.vx) > 80.0f ? 34.0f : 21.0f);
    if (dg.st == DG_SWIM) {
        float to = RIVER_Y + 9.0f + 0.8f * fm_sinf(draw_t * 2.3f);
        dg.y += (to - dg.y) * fm_minf(1.0f, dt * 6.0f); dg.ph += dt * 1.6f;
        if (ground(dg.x) < RIVER_Y + 10.0f) { dg.st = DG_FOOT; dg.y = ground(dg.x); }
    } else {
        f = dog_floor(dg.x, dg.y);
        if (f > dg.y + 9.0f || dg.vy < 0.0f) {
            dg.vy += 760.0f * dt; dg.y += dg.vy * dt;
            if (wet && dg.y > RIVER_Y + 8.0f && f > RIVER_Y + 14.0f) { dg.st = DG_SWIM; dg.vy = 0.0f; snd(SND_NOISE, 3000.0f, 0.08f, 110.0f, -2600.0f); }
            else if (dg.y >= f) { dg.y = f; dg.vy = 0.0f; }
        } else { dg.y = f; dg.vy = 0.0f; }
        if (wet && dg.st == DG_FOOT && dg.y > RIVER_Y + 14.0f) dg.st = DG_SWIM;
    }
    /* somewhere it can't walk to: after him */
    if (firm && (no || (fm_fabsf(dy) > 18.0f && ad < 70.0f && !(dg.st == DG_SWIM && N.st == N_SWIM)))) dg.stuck += dt; else dg.stuck = fm_maxf(0.0f, dg.stuck - dt * 2.0f);
    if (dg.stuck > 0.28f) {
        float x1 = N.x - (dx > 0.0f ? 12.0f : -12.0f), y1 = N.st == N_SWIM ? RIVER_Y + 9.0f : dog_floor(x1, N.y - 6.0f);
        if (N.st == N_GROUND && fm_fabsf(y1 - N.y) > 14.0f) { x1 = N.x; y1 = N.y; }
        if (ad < 150.0f && fm_fabsf(dy) < 130.0f && dog_clear(x1, y1)) { dog_leap(x1, y1, 0.34f + 0.0022f * ad + 0.0018f * fm_fabsf(dy)); dg.dir = dx > 0.0f ? 1 : -1; dg.stuck = 0.0f; }
        else if (dg.stuck > 2.2f && ad > 60.0f) { dg.st = DG_AWAY; dg.t = 0.0f; dg.stuck = 0.0f; }
    }
}
static void dog_draw(float cx, float cy)         /* small, sandy, one ear that never stands up, and a scrap of his scarf round its neck */
{
    const uint16_t c = RGB(164, 108, 58), cl = RGB(246, 204, 140), k = RGB(104, 64, 42), kl = RGB(170, 114, 74), w = RGB(214, 190, 160), wl = RGB(255, 244, 222), or = RGB(236, 92, 20), orl = RGB(255, 176, 66), ink = RGB(24, 18, 26);
    float d = (float)dg.dir, x = dg.x - cx, y = dg.y - cy - (dg.glad > 0.0f ? 7.0f * fm_fabsf(fm_sinf(dg.glad * 9.0f)) : 0.0f), v = fm_minf(1.0f, fm_fabsf(dg.vx) / 60.0f), run = fm_clampf((fm_fabsf(dg.vx) - 80.0f) / 60.0f, 0.0f, 1.0f), s = dg.sit, l = dg.lie, q, hx, hy, px, py, fx, fy, ex, ey, wag, sw = dg.st == DG_SWIM ? 1.0f : 0.0f, up;
    int i;
    if (dg.a <= 0.02f || x < -40.0f || x > 280.0f) return;
    q = dg.st == DG_HOP ? (dg.t / dg.len - 0.5f) * 2.0f : 0.0f;                  /* -1 leaping up .. 1 coming down */
    up = 0.9f * fm_sinf(dg.ph * 12.5664f) * v * (0.6f + run);
    hx = x - d * (6.2f - 1.0f * s); hy = y - 9.6f + 4.6f * s + 5.2f * l + up + 3.0f * q; px = x + d * (5.4f - 1.6f * s); py = y - 10.4f - 2.4f * s + 5.6f * l - up * 0.6f - (dg.st == DG_HOP ? -2.5f * q : 0.0f);
    limb_a = (int)(32.0f * dg.a);
    wag = fm_sinf(draw_t * (dg.idle > 0.0f ? 13.0f : 8.0f)) * (1.0f - dg.fear) * (dg.idle > 0.2f || v > 0.2f ? 1.0f : 0.3f);
    for (i = 3; i >= 0; i--) {                   /* legs: far ones first */
        int fr = i & 1; float ph = dg.ph + (run > 0.5f ? (fr ? 0.0f : 0.45f) + (i > 1 ? 0.10f : 0.0f) : (fr ? 0.0f : 0.5f) + (i > 1 ? 0.5f : 0.0f)), a = ph * 6.28318f, st = (4.2f + 3.8f * run) * v, tx, ty, bx = fr ? px : hx, by = fr ? py + 1.5f : hy + 1.0f, kx, ky;
        tx = bx + d * (st * fm_cosf(a) + (i > 1 ? 1.4f : 0.0f)); ty = y - fm_maxf(0.0f, -fm_sinf(a)) * 3.4f * v;
        if (dg.st == DG_HOP) { tx = bx + d * (fr ? 6.0f + 2.0f * q : -6.5f + 5.0f * (q > 0.0f ? q : 0.0f)); ty = by + 5.0f + 2.5f * (fr ? q : -q); }
        else if (sw > 0.0f) { tx = bx + d * 4.0f * fm_cosf(a); ty = by + 6.0f + 2.0f * fm_sinf(a); }
        else if (!fr) { tx += d * (5.0f * s + 4.0f * l); } else tx += d * (5.5f * l);
        joint(bx, by, tx, ty - 0.9f, 5.0f, fr ? d : -d, &kx, &ky);
        limb(bx, by, fr ? 1.7f : 2.3f, kx, ky, 1.3f, i > 1 ? k : c, i > 1 ? k : cl); limb(kx, ky, 1.2f, tx, ty - 1.0f, 1.0f, i > 1 ? k : c, i > 1 ? kl : wl);
    }
    {                                            /* a tail with a will of its own */
        float a = (dg.fear > 0.5f ? 0.9f : -0.95f - 0.35f * v) + 0.42f * wag, tx = hx - d * 2.6f, ty = hy - 1.4f, mx = tx - d * 4.6f * fm_cosf(a), my = ty + 4.6f * fm_sinf(a);
        limb(tx, ty, 1.5f, mx, my, 1.6f, c, cl); limb(mx, my, 1.6f, mx - d * 3.6f * fm_cosf(a * 1.35f), my + 3.6f * fm_sinf(a * 1.35f), 0.7f, w, wl);
    }
    limb(hx, hy, 3.5f, px, py + 0.4f, 4.1f, c, cl); limb(hx + d * 1.5f, hy - 1.2f, 2.5f, x + d * 0.6f, (hy + py) * 0.5f - 1.4f, 2.6f, k, kl);    /* the body, and a dark saddle */
    ex = px + d * (5.0f - 1.2f * dg.sing + 1.4f * run); ey = py - 6.6f - 1.0f * s + 4.4f * dg.fear + 1.4f * l + 1.4f * run - 1.2f * dg.sing + 0.4f * fm_sinf(draw_t * 2.2f);
    limb(px + d * 1.2f, py - 1.4f, 2.8f, ex - d * 0.8f, ey + 1.6f, 2.4f, c, cl);
    limb(px + d * 0.4f, py - 3.0f, 1.3f, px + d * 4.0f, py - 1.2f, 1.3f, or, orl); limb(px + d * 0.2f, py - 2.6f, 1.1f, px - d * 3.2f, py - 1.6f + 0.8f * fm_sinf(draw_t * 5.0f), 0.5f, or, orl);
    limb(ex + d * 0.2f, ey - 2.4f, 1.2f, ex - d * (1.6f + 2.0f * dg.fear), ey - 5.8f + 4.2f * dg.fear, 0.5f, k, kl);                              /* the far ear */
    fx = ex + d * (4.9f - 1.2f * dg.sing); fy = ey + 1.4f - 4.2f * dg.sing;
    limb(ex, ey, 3.4f, ex + d * 0.6f, ey + 0.3f, 3.1f, c, cl); limb(ex + d * 2.0f, ey + 0.8f - 1.4f * dg.sing, 2.0f, fx, fy, 1.3f, w, wl);
    ell(fx + d * 0.9f, fy - 0.6f, 0.95f, 0.85f, ink, (uint32_t)limb_a);
    { float bl = draw_t * 0.31f; bl -= fm_floorf(bl); if (bl > 0.04f && dg.sing < 0.5f) ell(ex + d * 1.5f, ey - 0.7f, 0.75f, 0.9f, ink, (uint32_t)limb_a); }
    limb(ex - d * 1.6f, ey - 2.2f, 1.7f, ex - d * (3.4f + 1.2f * run), ey - 1.0f + (dg.sing > 0.4f ? 1.6f : 1.8f - 1.6f * run) + 1.0f * dg.fear, 1.0f, k, kl);         /* the near one hangs */
    limb_a = 32;
}
