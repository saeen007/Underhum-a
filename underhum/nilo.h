/* SPDX-License-Identifier: GPL-3.0-or-later
 * UNDERHUM: Nilo. How he moves (the ground, ledges, pushing) and how he is drawn: a small skeleton, posed and never a sprite,
 * so every step meets the ground it is on. Positions are the play layer's pixels; y goes down; (x, y) is where he stands. */
enum { N_GROUND, N_AIR, N_HANG, N_CLIMB, N_PULL, N_GONE };
enum { P_HIPX, P_HIPY, P_LEAN, P_HEADX, P_HEADY, P_F0X, P_F0Y, P_F1X, P_F1Y, P_H0X, P_H0Y, P_H1X, P_H1Y, NP };
static struct {
    float x, y, vx, vy, phase, t, air, idle, edge_x, edge_y, hold, land, duck, look;
    int dir, st, ducked, run, wade, on_log, humming, on_pod;
    float pose[NP];
    float px[7], py[7], qx[7], qy[7];    /* the scarf's end: now, and a moment ago */
} N;
#define TALL 36.0f
#define LOW 18.0f
#define LOG_W 50.0f
#define LOG_H 40.0f
static struct { float x, y, vx; } wood = {985.0f, 0.0f, 0.0f};              /* the hollow log: its middle */
static struct { float x, y, open, hold; } pods[2] = {{1374.0f, 143.0f, 0.0f, 0.0f}, {1437.0f, 137.0f, 0.0f, 0.0f}};
#define TRUNK_X0 732.0f
#define TRUNK_X1 860.0f
#define TRUNK_Y0 88.0f
#define TRUNK_Y1 150.0f

static float ground(float x)             /* 400: nothing there */
{
    int i;
    if (x < 0.0f) x = 0.0f;
    if (x > (float)WORLD_W - 3.0f) x = (float)WORLD_W - 3.0f;
    i = (int)x >> 1;
    return WALK[i] == 255u ? 400.0f : (float)WALK[i];
}
static int in_wood(float x) { return x > wood.x - LOG_W * 0.5f + 2.0f && x < wood.x + LOG_W * 0.5f - 2.0f; }
/* what he would stand on at x with his feet about y (or just above it) */
static float floor_at(float x, float y)
{
    float g_ = ground(x);
    N.on_log = N.on_pod = 0;
    if (in_wood(x) && y <= wood.y - LOG_H + 7.0f && wood.y - LOG_H < g_) { g_ = wood.y - LOG_H; N.on_log = 1; }
    for (int k = 0; k < 2; k++)
        if (pods[k].open > 0.7f && fm_fabsf(x - pods[k].x) < 29.0f && y <= pods[k].y + 7.0f && pods[k].y < g_) { g_ = pods[k].y; N.on_pod = k + 1; }
    return g_;
}
static int blocked(float x, float y, float high, int wood_too)               /* no room for him with his feet at (x, y) */
{
    if (x < 14.0f || x > (float)WORLD_W - 60.0f) return 1;
    if (ground(x) < y - 8.0f) return 1;
    if (wood_too && in_wood(x) && y > wood.y - LOG_H + 8.0f && y - high < wood.y) return 1;
    if (x > TRUNK_X0 && x < TRUNK_X1 && y > TRUNK_Y0 && y - high < TRUNK_Y1) return 1;
    return 0;
}

static float smooth(float k) { return k * k * (3.0f - 2.0f * k); }

static void nilo_put(float x, float y, int dir)
{
    N.x = x; N.y = y; N.vx = N.vy = 0.0f; N.dir = dir; N.st = N_GROUND; N.air = 0.0f;
    for (int i = 0; i < 7; i++) { N.px[i] = N.qx[i] = x - 2.0f * (float)i; N.py[i] = N.qy[i] = y - 24.0f + 2.0f * (float)i; }
}

static int try_ledge(void)               /* the edge of something, in reach of his hands */
{
    float hands = N.y - 40.0f, ex = 0.0f, ey = 0.0f;
    int i, ok = 0;
    for (i = 3; i < 13 && !ok; i++) {
        float xx = N.x + (float)(N.dir * i), g_ = ground(xx);
        if (g_ < N.y - 20.0f && ground(xx - (float)(N.dir * 3)) > g_ + 20.0f) { ex = xx - (float)N.dir; ey = g_; ok = 1; }
        else if (in_wood(xx) && !in_wood(N.x) && wood.y - LOG_H < N.y - 14.0f) { ex = xx; ey = wood.y - LOG_H; ok = 1; }
    }
    if (!ok || hands > ey + 3.0f || hands < ey - 9.0f || N.vy < -70.0f) return 0;
    N.edge_x = ex; N.edge_y = ey; N.st = N_HANG; N.hold = 0.0f; N.t = 0.0f; N.vx = N.vy = 0.0f;
    N.x = ex - (float)N.dir * 6.0f; N.y = ey + 40.0f;
    snd(SND_NOISE, 1400.0f, 0.10f, 30.0f, 0.0f);
    return 1;
}

/* move: -1..1; jump, grab: just pressed or held; one short step of time */
static void nilo_step(float dt, int mv, int run, int duck, int jump, int grab)
{
    float want, f;
    N.t += dt;
    N.wade = N.st == N_GROUND && N.x > POOL0_X0 && N.x < POOL0_X1 && N.y > POOL0_Y + 1.0f;
    if (N.st == N_CLIMB) {
        float k = fm_minf(N.t / 0.62f, 1.0f), a = smooth(fm_minf(k * 1.45f, 1.0f)), b = smooth(fm_clampf(k * 2.0f - 1.0f, 0.0f, 1.0f));
        N.x = N.edge_x - (float)N.dir * 6.0f + (float)N.dir * 13.0f * b;
        N.y = N.edge_y + 40.0f * (1.0f - a);
        if (k >= 1.0f) { N.st = N_GROUND; N.y = floor_at(N.x, N.edge_y + 2.0f); N.t = 0.0f; }
        return;
    }
    if (N.st == N_HANG) {
        if (mv == N.dir) N.hold += dt; else N.hold = 0.0f;
        if (jump || (N.t > 0.22f && N.hold > 0.16f)) { N.st = N_CLIMB; N.t = 0.0f; snd(SND_NOISE, 900.0f, 0.10f, 60.0f, 500.0f); }
        else if (duck) { N.st = N_AIR; N.vy = 20.0f; N.x -= (float)N.dir * 3.0f; N.air = 0.3f; }
        return;
    }
    if (N.st == N_PULL) {                /* hands on the log */
        float nx, d;
        if (!grab || fm_fabsf(N.y - wood.y) > 9.0f) { N.st = N_GROUND; wood.vx = 0.0f; }
        else {
            want = (float)mv * 33.0f; N.vx += (want - N.vx) * fm_minf(1.0f, dt * 7.0f);
            d = N.vx * dt; nx = wood.x + d;
            if (nx < 926.0f || nx > 1153.0f || blocked(N.x + d, N.y, TALL, 0)) { d = 0.0f; N.vx = 0.0f; }
            wood.x += d; N.x += d; wood.vx = N.vx;
            N.y = ground(N.x); N.phase += d * (float)N.dir * (1.0f / 20.0f);
            if (fm_fabsf(N.vx) > 8.0f) { static float cr; cr += dt; if (cr > 0.11f) { cr = 0.0f; snd(SND_NOISE, 420.0f + rf() * 260.0f, 0.12f, 45.0f, 0.0f); } }
            return;
        }
    }
    N.ducked = N.st == N_GROUND && (duck || (N.ducked && blocked(N.x, N.y, TALL, 0)));
    want = (float)mv * (N.ducked ? 32.0f : N.wade ? 46.0f : run ? 122.0f : 66.0f);
    if (N.humming && N.st == N_GROUND && !run) want *= 0.5f;
    f = N.st == N_AIR ? 5.0f : 11.0f;
    N.vx += (want - N.vx) * fm_minf(1.0f, dt * f);
    if (mv) N.dir = mv;
    N.run = run && mv;
    if (grab && N.st == N_GROUND && !N.ducked) {
        float d = wood.x - N.x;
        if (fm_fabsf(d) < LOG_W * 0.5f + 11.0f && fm_fabsf(d) > LOG_W * 0.5f - 3.0f && fm_fabsf(N.y - wood.y) < 7.0f) {
            N.dir = d > 0.0f ? 1 : -1; N.x = wood.x - (float)N.dir * (LOG_W * 0.5f + 8.0f); N.st = N_PULL; N.vx = 0.0f; return;
        }
    }
    {                                    /* along */
        float d = N.vx * dt, nx = N.x + d, side = d > 0.0f ? 5.0f : -5.0f, high = N.ducked ? LOW : TALL - 2.0f;
        if (blocked(nx + side, N.y, high, 1)) N.vx = 0.0f;
        else N.x = nx;
        N.phase += (N.x - (nx - d)) * (float)N.dir * (N.ducked ? 1.0f / 22.0f : N.run ? 1.0f / 58.0f : 1.0f / 34.0f);
    }
    if (N.st == N_GROUND) {
        float g_ = floor_at(N.x, N.y);
        N.air = 0.0f;
        if (g_ > N.y + 9.0f) { N.st = N_AIR; N.vy = 0.0f; N.t = 0.0f; }
        else N.y = g_;
        if (jump && !N.ducked) { N.vy = N.wade ? -190.0f : -248.0f; N.st = N_AIR; N.t = 0.0f; N.air = 1.0f; snd(SND_NOISE, 1100.0f, 0.09f, 50.0f, 2500.0f); }
    } else {
        float g_, was = N.y;
        N.air += dt;
        if (jump && N.air < 0.15f && N.vy >= 0.0f) { N.vy = -248.0f; N.air = 1.0f; }     /* a step past the edge still jumps */
        N.vy += 760.0f * dt; N.y += N.vy * dt;
        if ((mv == N.dir || grab) && N.vy > -70.0f && try_ledge()) return;
        g_ = floor_at(N.x, was);
        if (N.vy > 0.0f && N.y >= g_) {
            N.land = fm_minf(1.0f, N.vy / 330.0f);
            N.y = g_; N.st = N_GROUND; N.t = 0.0f;
            snd(SND_NOISE, N.x > POOL0_X0 && N.x < POOL0_X1 ? 3000.0f : 520.0f, 0.10f + 0.2f * N.land, 40.0f, 0.0f);
            N.vy = 0.0f;
        }
    }
}

/* ---------------------------------------------------------------- his pose --- */
static void gait(float ph, float stride, float lift, float *fx, float *fy)
{
    ph -= fm_floorf(ph);
    if (ph < 0.55f) { *fx = stride * (1.0f - 2.0f * ph / 0.55f); *fy = 0.0f; }
    else { float k = (ph - 0.55f) / 0.45f; *fx = stride * (-1.0f + 2.0f * smooth(k)); *fy = -lift * fm_sinf(k * 3.14159f); }
}
static void nilo_pose(float dt)
{
    float w[NP], sp_ = fm_fabsf(N.vx), br = fm_sinf(draw_t * 2.1f), rate = 16.0f, c, s2;
    int i;
    w[P_HIPX] = 0.0f; w[P_HIPY] = -15.0f + br * 0.25f; w[P_LEAN] = 0.05f; w[P_HEADX] = 0.8f; w[P_HEADY] = 0.0f;
    w[P_F0X] = 2.6f; w[P_F0Y] = 0.0f; w[P_F1X] = -2.8f; w[P_F1Y] = 0.0f;
    w[P_H0X] = 1.8f; w[P_H0Y] = -14.5f + br * 0.3f; w[P_H1X] = -1.4f; w[P_H1Y] = -14.5f + br * 0.3f;
    c = fm_cosf(N.phase * 6.28318f); s2 = fm_cosf(N.phase * 12.5664f);
    if (N.st == N_GROUND && N.ducked) {
        gait(N.phase, 5.0f, 2.0f, &w[P_F0X], &w[P_F0Y]); gait(N.phase + 0.5f, 5.0f, 2.0f, &w[P_F1X], &w[P_F1Y]);
        if (sp_ < 4.0f) { w[P_F0X] = 2.0f; w[P_F1X] = -4.0f; w[P_F0Y] = w[P_F1Y] = 0.0f; }
        w[P_F0X] -= 3.0f; w[P_F1X] -= 3.0f;
        w[P_HIPX] = -4.0f; w[P_HIPY] = -8.2f; w[P_LEAN] = 1.12f; w[P_HEADX] = 2.4f; w[P_HEADY] = 1.6f;
        w[P_H0X] = 9.0f + 3.0f * c * fm_minf(sp_ / 20.0f, 1.0f); w[P_H0Y] = -1.6f; w[P_H1X] = 8.0f - 3.0f * c * fm_minf(sp_ / 20.0f, 1.0f); w[P_H1Y] = -1.6f;
    } else if (N.st == N_GROUND && sp_ > 6.0f) {
        float k = fm_clampf((sp_ - 70.0f) / 45.0f, 0.0f, 1.0f), a = fm_minf(sp_ / 50.0f, 1.0f), st = (9.0f + 6.5f * k) * a, lf = (3.6f + 5.5f * k + (N.wade ? 2.5f : 0.0f)) * a;
        gait(N.phase, st, lf, &w[P_F0X], &w[P_F0Y]); gait(N.phase + 0.5f, st, lf, &w[P_F1X], &w[P_F1Y]);
        w[P_HIPY] = -14.6f + s2 * (0.7f + 1.1f * k); w[P_LEAN] = 0.08f + 0.30f * k; w[P_HEADX] = 1.0f + k;
        w[P_H0X] = 1.0f - c * (5.5f + 3.0f * k) + 2.0f * k; w[P_H1X] = 1.0f + c * (5.5f + 3.0f * k) + 2.0f * k;
        w[P_H0Y] = -15.0f - 4.0f * k - (w[P_H0X] > 0.0f ? w[P_H0X] * 0.35f : 0.0f); w[P_H1Y] = -15.0f - 4.0f * k - (w[P_H1X] > 0.0f ? w[P_H1X] * 0.35f : 0.0f);
        rate = 34.0f;
    } else if (N.st == N_AIR) {
        float up = fm_clampf(-N.vy / 200.0f, -1.0f, 1.0f);
        w[P_LEAN] = 0.14f; w[P_F0X] = 5.0f; w[P_F0Y] = -5.0f - 3.0f * up; w[P_F1X] = -4.5f; w[P_F1Y] = -1.0f + 0.5f * up;
        w[P_H0X] = 7.0f; w[P_H0Y] = -23.0f - 5.0f * up + 3.0f; w[P_H1X] = -6.5f; w[P_H1Y] = -21.0f + 3.0f * up; w[P_HEADY] = -0.4f * up;
    } else if (N.st == N_HANG) {
        float sw = fm_sinf(draw_t * 2.4f) * fm_maxf(0.4f, 2.4f - N.t * 1.6f);
        w[P_HIPX] = -1.5f + sw * 0.3f; w[P_HIPY] = -15.5f; w[P_LEAN] = 0.10f; w[P_HEADX] = 0.5f; w[P_HEADY] = -1.0f;
        w[P_F0X] = 1.0f + sw; w[P_F0Y] = -1.6f; w[P_F1X] = -2.0f + sw * 0.7f; w[P_F1Y] = 0.0f; w[P_H0X] = 7.0f; w[P_H0Y] = -40.0f; w[P_H1X] = 6.4f; w[P_H1Y] = -40.0f; rate = 26.0f;
    } else if (N.st == N_CLIMB) {
        float k = fm_minf(N.t / 0.62f, 1.0f), ex = (N.edge_x - N.x) * (float)N.dir + 1.5f, ey = N.edge_y - N.y;
        w[P_HIPY] = -13.0f + 2.5f * fm_sinf(k * 3.14f); w[P_LEAN] = 0.25f + 0.85f * fm_sinf(k * 3.14f); w[P_HIPX] = -2.0f + k;
        w[P_F0X] = 2.0f + 5.0f * fm_sinf(k * 3.14f); w[P_F0Y] = -9.0f * fm_sinf(k * 3.14f); w[P_F1X] = -3.0f; w[P_F1Y] = 0.0f;
        w[P_H0X] = ex + 1.0f; w[P_H0Y] = ey; w[P_H1X] = ex; w[P_H1Y] = ey;
        if (k > 0.8f) { w[P_H0Y] = fm_minf(ey, -10.0f); w[P_H1Y] = w[P_H0Y]; }
        rate = 30.0f;
    } else if (N.st == N_PULL) {
        float a = N.vx * (float)N.dir, ln = a > 4.0f ? 0.62f : a < -4.0f ? -0.10f : 0.30f;
        gait(N.phase, 6.5f, 2.6f, &w[P_F0X], &w[P_F0Y]); gait(N.phase + 0.5f, 6.5f, 2.6f, &w[P_F1X], &w[P_F1Y]);
        if (fm_fabsf(a) < 4.0f) { w[P_F0X] = 4.0f; w[P_F1X] = -5.0f; w[P_F0Y] = w[P_F1Y] = 0.0f; }
        w[P_F0X] -= a > 4.0f ? 5.0f : -2.0f; w[P_F1X] -= a > 4.0f ? 5.0f : -2.0f;
        w[P_HIPX] = a > 4.0f ? -3.5f : -1.5f; w[P_HIPY] = -13.2f; w[P_LEAN] = ln; w[P_H0X] = 8.4f; w[P_H0Y] = -20.0f; w[P_H1X] = 8.2f; w[P_H1Y] = -17.0f; rate = 22.0f;
    } else if (N.humming) { w[P_H0X] = 4.6f; w[P_H0Y] = -21.0f; w[P_HEADY] = -0.7f; w[P_HEADX] = 0.2f; w[P_LEAN] = -0.06f; }
    if (N.st == N_GROUND && N.land > 0.0f) { w[P_HIPY] += 5.0f * N.land; w[P_LEAN] += 0.25f * N.land; N.land -= dt * 5.0f; rate = 30.0f; }
    if (N.st == N_GROUND && !N.ducked) { w[P_HEADX] += N.look * 0.8f; }
    rate = fm_minf(1.0f, rate * dt);
    for (i = 0; i < NP; i++) N.pose[i] += (w[i] - N.pose[i]) * rate;
    /* the scarf: seven knots on a thread, in the wind */
    {
        float *p = N.pose, d = (float)N.dir, sn = fm_sinf(p[P_LEAN]), cs = fm_cosf(p[P_LEAN]), ax = N.x + d * (p[P_HIPX] + sn * 10.5f - 1.6f), ay = N.y + p[P_HIPY] - cs * 10.5f;
        float wind = -9.0f + 16.0f * fm_sinf(draw_t * 0.7f) + 12.0f * fm_sinf(draw_t * 2.9f);
        for (i = 0; i < 7; i++) {
            float vx = (N.px[i] - N.qx[i]) * 0.90f, vy = (N.py[i] - N.qy[i]) * 0.90f;
            N.qx[i] = N.px[i]; N.qy[i] = N.py[i];
            N.px[i] += vx + (wind + 14.0f * fm_sinf(draw_t * 6.0f + (float)i * 0.9f) - d * 18.0f) * dt * dt * 6.0f; N.py[i] += vy + 210.0f * dt * dt;
        }
        N.px[0] = ax; N.py[0] = ay;
        for (int it = 0; it < 3; it++)
            for (i = 1; i < 7; i++) {
                float dx = N.px[i] - N.px[i - 1], dy = N.py[i] - N.py[i - 1], l = fm_sqrtf(dx * dx + dy * dy) + 1e-4f, k = (l - 2.7f) / l;
                if (i == 1) { N.px[i] -= dx * k; N.py[i] -= dy * k; }
                else { N.px[i] -= dx * k * 0.6f; N.py[i] -= dy * k * 0.6f; N.px[i - 1] += dx * k * 0.4f; N.py[i - 1] += dy * k * 0.4f; }
                if (N.py[i] > N.y - 2.0f && N.st == N_GROUND) N.py[i] = N.y - 2.0f;
            }
        N.px[0] = ax; N.py[0] = ay;
    }
}

static void joint(float hx, float hy, float fx, float fy, float l, float bend, float *kx, float *ky)     /* the knee or elbow between */
{
    float dx = fx - hx, dy = fy - hy, d = fm_sqrtf(dx * dx + dy * dy) + 1e-3f, h = l * l - d * d * 0.25f;
    h = h > 0.0f ? fm_sqrtf(h) * bend : 0.0f;
    *kx = (hx + fx) * 0.5f - dy / d * h; *ky = (hy + fy) * 0.5f + dx / d * h;
}
#define BC(r, g, b) swap16(RGB(r, g, b))
static void nilo_draw(float ox, float oy)                                    /* ox, oy: the camera */
{
    const float *p = N.pose;
    float d = (float)N.dir, X = N.x - ox, Y = N.y - oy, sn = fm_sinf(p[P_LEAN]), cs = fm_cosf(p[P_LEAN]);
    float hx = X + d * p[P_HIPX], hy = Y + p[P_HIPY], sx = hx + d * sn * 9.0f, sy = hy - cs * 9.0f, nx = hx + d * sn * 11.0f, ny = hy - cs * 11.0f;
    float qx = nx + d * (p[P_HEADX] + sn * 4.2f), qy = ny - cs * 4.6f + p[P_HEADY], kx, ky;
    const uint16_t skin = RGB(196, 128, 86), skinl = RGB(240, 184, 130), skd = RGB(120, 74, 62), pant = RGB(30, 34, 58), pantl = RGB(58, 72, 104), pantd = RGB(18, 22, 42),
                   tun = RGB(22, 98, 104), tunl = RGB(84, 184, 168), tund = RGB(12, 62, 72), hair = RGB(22, 18, 30), hairl = RGB(70, 58, 78), or = RGB(236, 92, 20), orl = RGB(255, 176, 66), wrap = RGB(112, 74, 48), wrapl = RGB(196, 148, 96);
    int k;
    if (N.st == N_GONE) return;
    /* far arm, far leg */
    joint(sx, sy, X + d * p[P_H1X], Y + p[P_H1Y], 5.9f, d, &kx, &ky);
    limb(sx, sy, 1.7f, kx, ky, 1.4f, tund, tund); limb(kx, ky, 1.3f, X + d * p[P_H1X], Y + p[P_H1Y], 1.2f, skd, skd);
    joint(hx, hy, X + d * p[P_F1X], Y + p[P_F1Y] - 1.6f, 7.4f, -d, &kx, &ky);
    limb(hx, hy, 2.6f, kx, ky, 2.0f, pantd, pantd); limb(kx, ky, 1.9f, X + d * p[P_F1X], Y + p[P_F1Y] - 1.8f, 1.4f, pantd, pantd);
    limb(X + d * (p[P_F1X] - 0.6f), Y + p[P_F1Y] - 1.3f, 1.3f, X + d * (p[P_F1X] + 2.2f), Y + p[P_F1Y] - 1.0f, 1.0f, skd, skd);
    /* the scarf's end, behind him */
    for (k = 5; k >= 0; k--) limb(N.px[k] - ox, N.py[k] - oy, 1.25f + (float)k * 0.06f, N.px[k + 1] - ox, N.py[k + 1] - oy, 1.3f + (float)k * 0.06f, k & 1 ? or : RGB(222, 78, 16), orl);
    /* near leg */
    joint(hx, hy, X + d * p[P_F0X], Y + p[P_F0Y] - 1.6f, 7.4f, -d, &kx, &ky);
    limb(hx, hy, 2.8f, kx, ky, 2.2f, pant, pantl); limb(kx, ky, 2.1f, X + d * p[P_F0X], Y + p[P_F0Y] - 1.9f, 1.5f, pant, pantl);
    limb((kx + X + d * p[P_F0X]) * 0.5f, (ky + Y + p[P_F0Y]) * 0.5f, 1.8f, X + d * p[P_F0X], Y + p[P_F0Y] - 2.0f, 1.5f, wrap, wrapl);
    limb(X + d * (p[P_F0X] - 0.6f), Y + p[P_F0Y] - 1.3f, 1.4f, X + d * (p[P_F0X] + 2.4f), Y + p[P_F0Y] - 1.0f, 1.1f, skin, skinl);
    /* the tunic, longer at the back, and a belt */
    limb(sx, sy + 0.4f, 3.0f, hx - d * 0.3f, hy + 1.8f, 3.7f, tun, tunl);
    limb(hx - d * 2.6f, hy - 0.8f, 0.7f, hx + d * 2.8f, hy - 0.8f + sn, 0.7f, wrap, wrapl);
    /* the head: neck, face, hair with a tuft that never lies down */
    limb(sx, sy - 1.0f, 1.5f, qx - d * 0.6f, qy + 2.0f, 1.5f, skin, skin);
    limb(qx, qy, 4.3f, qx + d * 0.5f, qy + 0.9f, 3.7f, skin, skinl);
    limb(qx - d * 1.9f, qy - 1.0f, 3.7f, qx - d * 2.2f, qy + 1.4f, 2.4f, hair, hairl); limb(qx - d * 1.2f, qy - 3.0f, 2.5f, qx + d * 2.6f, qy - 3.3f, 1.5f, hair, hairl);
    limb(qx - d * 2.8f, qy - 3.4f, 1.5f, qx - d * 5.6f, qy - 5.0f, 0.5f, hair, hairl); limb(qx - d * 0.6f, qy - 4.4f, 1.4f, qx + d * 0.4f, qy - 6.9f, 0.4f, hair, hairl);
    { float bl = draw_t * 0.27f; bl -= fm_floorf(bl); if (bl > 0.035f) limb(qx + d * 2.6f, qy + 0.1f, 0.75f, qx + d * 2.6f, qy + 1.0f, 0.75f, hair, hair); }
    /* the scarf round his neck, and the near arm over it */
    limb(nx - d * 2.3f, ny + 0.7f, 1.9f, nx + d * 2.1f, ny + 1.0f, 1.8f, or, orl);
    joint(sx, sy + 0.6f, X + d * p[P_H0X], Y + p[P_H0Y], 5.9f, d, &kx, &ky);
    limb(sx, sy + 0.8f, 1.9f, (sx + kx) * 0.5f, (sy + ky) * 0.5f + 0.4f, 1.8f, tun, tunl); limb((sx + kx) * 0.5f, (sy + ky) * 0.5f + 0.4f, 1.4f, kx, ky, 1.4f, skin, skinl);
    limb(kx, ky, 1.4f, X + d * p[P_H0X], Y + p[P_H0Y], 1.3f, skin, skinl);
}
