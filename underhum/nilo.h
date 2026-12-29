/* SPDX-License-Identifier: GPL-3.0-or-later
 * UNDERHUM: Nilo. How he moves (the ground, ledges, pushing) and how he is drawn: a small skeleton, posed and never a sprite,
 * so every step meets the ground it is on. Positions are the play layer's pixels; y goes down; (x, y) is where he stands. */
enum { N_GROUND, N_AIR, N_HANG, N_CLIMB, N_PULL, N_ROPE, N_SWIM, N_GONE };
enum { P_HIPX, P_HIPY, P_LEAN, P_HEADX, P_HEADY, P_F0X, P_F0Y, P_F1X, P_F1Y, P_H0X, P_H0Y, P_H1X, P_H1Y, NP };
static struct {
    float x, y, vx, vy, phase, t, air, idle, edge_x, edge_y, hold, land, duck, look;
    float breath, pitch;                 /* 1 full .. 0; how his body points under water, -1 up .. 1 down */
    int spent, on_boat;
    int dir, st, ducked, run, wade, on_log, humming, on_pod;
    float pose[NP];
    float px[7], py[7], qx[7], qy[7];    /* the scarf's end: now, and a moment ago */
} N;
/* the vines: they hang from high in the trees. a: the angle, w: how fast it turns, tail: the angle of what hangs below him */
static struct { float x, y, len, top, a, w; } ropes[4];
static int on_rope = -1, was_rope = -1;
static float rope_s, rope_off, rope_up;  /* how far down it his hands are; since he let go of one; climbing */
#define TALL 36.0f
#define LOW 18.0f
#define LOG_W 50.0f
#define LOG_H 40.0f
static struct { float x, y, vx; } wood = {985.0f, 0.0f, 0.0f};              /* the hollow log: its middle */
static struct { float x, y, open, hold; int note; float keep; } pods[6];     /* the flowers: note 0-4 the one it knows, 9 any; keep: how long it stays */
static int npods, nropes;
/* where we are: 0 the village, 1 the Green, 2 the Drowned Steps. (0 and 2 have a river, or something like one) */
static int place;
static float river_y = 234.0f;           /* its face; at the Steps it moves */
#define RIVER_Y river_y
#define STONE_X0 2126.0f                 /* the stone that rises when the bells are right */
#define STONE_X1 2174.0f
static float gate_up, slab_up, rise_y = 460.0f;                              /* the temple's moving stones: 0 shut, 1 open; and how high */
static float ferry_lo = 640.0f, ferry_hi = 1151.0f;
#define PIER_X0 372.0f
#define PIER_X1 558.0f
#define PIER_Y 219.0f
#define FAR_X0 1194.0f                  /* the broken pier on the far bank */
#define FAR_X1 1252.0f
#define FAR_Y 159.0f
#define FLOAT_Y (RIVER_Y + 23.0f)        /* his feet, when he floats */
static struct { float x, y, vx; int tied; } ferry = {905.0f, 228.0f, 0.0f, 1};
static float world_w = (float)WALK_GREEN_W;
#define TRUNK_X0 732.0f
#define TRUNK_X1 860.0f
#define TRUNK_Y0 88.0f
#define TRUNK_Y1 150.0f

static float room_at(float x);
static float ground(float x)             /* 400: nothing there */
{
    int i;
    if (x < 0.0f) x = 0.0f;
    if (x > world_w - 3.0f) x = world_w - 3.0f;
    i = (int)x >> 1;
    if (place > 2) return room_at(x);
    if (place == 2) { if (x > STONE_X0 && x < STONE_X1 && rise_y < (float)WALK_STEPS[i]) return rise_y; return (float)WALK_STEPS[i]; }
    return (float)(place ? WALK_GREEN : WALK_VILLAGE)[i];
}
static int in_wood(float x) { return x > wood.x - LOG_W * 0.5f + 2.0f && x < wood.x + LOG_W * 0.5f - 2.0f; }
static float room_at(float x);           /* (rooms.h, things.h) */
static int thing_block(float x, float top, float bot, int crates, int skip);
static float thing_floor(float x, float y, float g_, int skip);
static int thing_edge(float xx, float *ex, float *ey);
static int crate_near(float reach), crate_go(int i, float d), crate_held(int i), try_crate(void);
static float crate_x(int i);
static int stone_at(float x, float top, float bot)                           /* the temple in the way: its roof, its gate, its slab */
{
    if (thing_block(x, top, bot, 0, -1)) return 1;
    if (place != 2) return 0;
    if (x > 1398.0f && x < 1786.0f && top < (x > 1496.0f && x < 1592.0f ? 256.0f : 301.0f) && bot > 60.0f) return 1;             /* (a hollow in the roof) */
    if (x > 1398.0f && x < 1410.0f && bot > 301.0f && top < 366.0f - 66.0f * gate_up) return 1;
    if (x > 1726.0f && x < 1778.0f && bot > 301.0f && top < 366.0f - 66.0f * slab_up) return 1;
    return 0;
}
/* what he would stand on at x with his feet about y (or just above it) */
static float floor_at(float x, float y)
{
    float g_ = ground(x);
    N.on_log = N.on_pod = N.on_boat = 0;
    if (place != 1) {
        if (!place && x > PIER_X0 && x < PIER_X1 && y <= PIER_Y + 7.0f && PIER_Y < g_) g_ = PIER_Y;
        if (!place && x > FAR_X0 && x < FAR_X1 && y <= FAR_Y + 7.0f && FAR_Y < g_) g_ = FAR_Y;
        for (int k = 0; k < npods; k++) if (pods[k].open > 0.7f && fm_fabsf(x - pods[k].x) < 30.6f && y <= pods[k].y + 7.0f && pods[k].y < g_) { g_ = pods[k].y; N.on_pod = k + 1; }
        if (place < 3 && fm_fabsf(x - ferry.x) < 35.0f && y <= ferry.y + 7.0f && ferry.y < g_) { g_ = ferry.y; N.on_boat = 1; }
        return thing_floor(x, y, g_, -1);
    }
    if (in_wood(x) && y <= wood.y - LOG_H + 7.0f && wood.y - LOG_H < g_) { g_ = wood.y - LOG_H; N.on_log = 1; }
    for (int k = 0; k < npods; k++)
        if (pods[k].open > 0.7f && fm_fabsf(x - pods[k].x) < 30.6f && y <= pods[k].y + 7.0f && pods[k].y < g_) { g_ = pods[k].y; N.on_pod = k + 1; }
    return thing_floor(x, y, g_, -1);
}
static int blocked(float x, float y, float high, int wood_too)               /* no room for him with his feet at (x, y) */
{
    if (x < 14.0f || x > world_w - 4.0f) return 1;
    if (ground(x) < y - 8.0f) return 1;
    if (thing_block(x, y - high, y - 2.0f, wood_too, -1)) return 1;
    if (place != 1) return stone_at(x, y - high, y - 2.0f);
    if (wood_too && in_wood(x) && y > wood.y - LOG_H + 8.0f && y - high < wood.y) return 1;
    if (x > TRUNK_X0 && x < TRUNK_X1 && y > TRUNK_Y0 && y - high < TRUNK_Y1) return 1;
    return 0;
}

static int deep(float x)                 /* water ahead that he can't wade, and nothing to step on */
{
    if (ground(x) < 399.0f || (place != 1 && RIVER_Y < 900.0f)) return 0;
    if (thing_floor(x, N.y, 999.0f, -1) < 900.0f) return 0;
    for (int k = 0; k < npods; k++) if (pods[k].open > 0.7f && fm_fabsf(x - pods[k].x) < 30.6f) return 0;
    return 1;
}

static int V_shell_held(void);           /* (village.h) he swims with the lamp-shell out in front of him */
static int held_now = -1;                /* the crate in his hands */
static float smooth(float k) { return k * k * (3.0f - 2.0f * k); }

static void nilo_put(float x, float y, int dir)
{
    N.x = x; N.y = y; N.vx = N.vy = 0.0f; N.dir = dir; N.st = N_GROUND; N.air = 0.0f; N.breath = 1.0f; N.spent = 0; N.pitch = 0.0f;
    for (int i = 0; i < 7; i++) { N.px[i] = N.qx[i] = x - 2.0f * (float)i; N.py[i] = N.qy[i] = y - 24.0f + 2.0f * (float)i; }
}

static int edge_ob = -1;                 /* what he hangs from, when it is a thing that moves: a lift, a crate */
static int edge_moved(float *ex, float *ey);
static int try_ledge(void)               /* the edge of something, in reach of his hands */
{
    float hands = N.y - 40.0f, ex = 0.0f, ey = 0.0f;
    int i, ok = 0;
    edge_ob = -1;
    for (i = 3; i < 13 && !ok; i++) {
        float xx = N.x + (float)(N.dir * i), g_ = ground(xx);
        if (g_ < N.y - 20.0f && ground(xx - (float)(N.dir * 3)) > g_ + 20.0f) { ex = xx - (float)N.dir; ey = g_; ok = 1; }
        else if (!place && N.y > PIER_Y + 20.0f && fm_fabsf(xx - (N.dir < 0 ? PIER_X1 : PIER_X0)) < 1.0f) { ex = xx; ey = PIER_Y; ok = 1; }
        else if (!place && N.dir > 0 && N.y > FAR_Y + 20.0f && fm_fabsf(xx - FAR_X0) < 1.0f) { ex = xx; ey = FAR_Y; ok = 1; }
        else if (thing_edge(xx, &ex, &ey)) ok = 1;
        else if (place == 1 && in_wood(xx) && !in_wood(N.x) && wood.y - LOG_H < N.y - 14.0f) { ex = xx; ey = wood.y - LOG_H; ok = 1; }
    }
    if (!ok || hands > ey + 3.0f || hands < ey - 9.0f || N.vy < -150.0f) return 0;
    N.edge_x = ex; N.edge_y = ey; N.st = N_HANG; N.hold = 0.0f; N.t = 0.0f; N.vx = N.vy = 0.0f;
    N.x = ex - (float)N.dir * 6.0f; N.y = ey + 40.0f;
    snd(SND_NOISE, 1400.0f, 0.10f, 30.0f, 0.0f);
    return 1;
}

/* a vine is a string of knots, RSEG apart, and hangs, bends and whips by itself. While he holds it, he and it are one pendulum
 * (a, w), and the knot in his hands goes where that goes: above, it bows a little behind him; below, it trails */
#define RSEG 14.0f
#define VINE_G 470.0f                    /* slow and heavy: there and back takes over four seconds */
#define VINE_TOP 0.855f                  /* the cosine of the highest he can swing: 31 degrees */
#define RN 23
static struct { float x[RN], y[RN], ox[RN], oy[RN]; int n; } vine[4];
static int leans;                        /* he puts his weight into it; left alone, it soon settles */
static float hang_a, hang_w, give, give_v;                                   /* how his body hangs from his hands; the vine giving as it takes his weight */
static void vine_reset(int k)
{
    vine[k].n = (int)(ropes[k].len / RSEG) + 1; if (vine[k].n > RN) vine[k].n = RN;
    for (int i = 0; i < vine[k].n; i++) { vine[k].x[i] = vine[k].ox[i] = ropes[k].x; vine[k].y[i] = vine[k].oy[i] = ropes[k].y + RSEG * (float)i; }
}
static void vine_hand(int k, float *hx, float *hy) { float s = rope_s + give; *hx = ropes[k].x + fm_sinf(ropes[k].a) * s; *hy = ropes[k].y + fm_cosf(ropes[k].a) * s; }
static void vine_step(int k, float dt)
{
    float *x = vine[k].x, *y = vine[k].y, *ox = vine[k].ox, *oy = vine[k].oy, hx = 0.0f, hy = 0.0f, f = 0.0f, keep = 1.0f - (on_rope == k ? 1.2f : 0.8f) * dt;
    int n = vine[k].n, held = on_rope == k, h = -1, i;
    if (held) { vine_hand(k, &hx, &hy); f = rope_s / RSEG; h = (int)f; if (h > n - 2) h = n - 2; f -= (float)h; }
    for (i = 1; i < n; i++) {
        float vx = (x[i] - ox[i]) * keep, vy = (y[i] - oy[i]) * keep;
        ox[i] = x[i]; oy[i] = y[i];
        x[i] += vx + 7.0f * fm_sinf(draw_t * 0.9f + (float)k * 2.0f + (float)i * 0.12f) * dt * dt; y[i] += vy + 560.0f * dt * dt;
    }
    for (int it = 0; it < 12; it++) {
        x[0] = ropes[k].x; y[0] = ropes[k].y;
        if (held) { float ex = hx - (x[h] + (x[h + 1] - x[h]) * f), ey = hy - (y[h] + (y[h + 1] - y[h]) * f); x[h] += ex; y[h] += ey; x[h + 1] += ex; y[h + 1] += ey; if (!h) { x[0] = ropes[k].x; y[0] = ropes[k].y; } }
        for (i = 1; i < n; i++) {
            float dx = x[i] - x[i - 1], dy = y[i] - y[i - 1], l = fm_sqrtf(dx * dx + dy * dy) + 1e-4f, q = (l - RSEG * (held && i <= h ? 1.006f : 1.0f)) / l, up = i == 1 ? 0.0f : 0.5f;
            x[i] -= dx * q * (1.0f - up); y[i] -= dy * q * (1.0f - up); x[i - 1] += dx * q * up; y[i - 1] += dy * q * up;
        }
    }
    if (held) {                          /* and it ends up in his hands, exactly */
        float ex = hx - (x[h] + (x[h + 1] - x[h]) * f), ey = hy - (y[h] + (y[h + 1] - y[h]) * f);
        if (h) { x[h] += ex; y[h] += ey; }
        x[h + 1] += ex; y[h + 1] += ey;
    }
    if (held) for (i = h + 2; i < n && ((float)i * RSEG - rope_s) < 38.0f; i++) {         /* between his feet */
        float q = (float)i * RSEG - rope_s; x[i] += (hx + fm_sinf(hang_a) * q - x[i]) * 0.35f; y[i] += (hy + fm_cosf(hang_a) * q - y[i]) * 0.35f;
    }
}
static void ropes_step(float dt)
{
    for (int k = 0; k < nropes; k++) {
        int m = vine[k].n * 3 / 4;
        if (!vine[k].n) { vine_reset(k); m = vine[k].n * 3 / 4; }
        if (on_rope == k) {
            float gl = VINE_G / (rope_s + 14.0f), a0 = ropes[k].a, w0 = ropes[k].w, room;
            ropes[k].w += (-gl * fm_sinf(a0) - w0 * (leans ? 0.35f : 0.80f)) * dt;
            /* however long he leans, there is only so much swing in it: what he has in speed and in height together stays under that */
            room = 2.0f * gl * (fm_cosf(ropes[k].a) - VINE_TOP);
            if (room <= 0.0f) { if (a0 * ropes[k].w > 0.0f) ropes[k].w *= 1.0f - fm_minf(1.0f, 14.0f * dt); }
            else if (ropes[k].w * ropes[k].w > room) { float m_ = fm_sqrtf(room); ropes[k].w = ropes[k].w > 0.0f ? m_ : -m_; }
            ropes[k].a += ropes[k].w * dt;
            if (w0 * ropes[k].w < 0.0f && fm_fabsf(a0) > 0.22f) snd(SND_TRI, 88.0f + 30.0f * rf(), 0.07f, 90.0f, -30.0f);                      /* it creaks at the end of a swing */
            /* his body, a second pendulum under the first */
            hang_w += ((ropes[k].a - hang_a) * 34.0f - (hang_w - ropes[k].w) * 4.6f) * dt; hang_a = fm_clampf(hang_a + hang_w * dt, ropes[k].a - 0.24f, ropes[k].a + 0.24f);
            give_v += (-give * 300.0f - give_v * 15.0f) * dt; give = fm_clampf(give + give_v * dt, -5.0f, 11.0f);
        } else {
            float ox_ = ropes[k].a;
            ropes[k].a = (vine[k].x[m] - ropes[k].x) / (RSEG * (float)m); ropes[k].w = dt > 0.0f ? fm_clampf((ropes[k].a - ox_) / dt, -2.0f, 2.0f) : 0.0f;
        }
        if (dt > 0.0f && fm_fabsf(ropes[k].x - N.x) < 520.0f) { vine_step(k, dt * 0.5f); vine_step(k, dt * 0.5f); }
    }
}
static int try_rope(float reach)         /* a vine in front of his hands: he takes it */
{
    for (int k = 0; k < nropes; k++) {
        float hy = N.y - 35.0f, s, x, sn, d2;
        int i = 1, n = vine[k].n;
        if ((k == was_rope && rope_off < 0.55f) || n < 2) continue;
        while (i < n - 1 && vine[k].y[i] < hy) i++;
        s = (hy - vine[k].y[i - 1]) / fm_maxf(3.0f, vine[k].y[i] - vine[k].y[i - 1]);
        x = vine[k].x[i - 1] + (vine[k].x[i] - vine[k].x[i - 1]) * fm_clampf(s, 0.0f, 1.0f); s = ((float)(i - 1) + s) * RSEG;
        if (s < ropes[k].top - 30.0f || s > ropes[k].len + 14.0f) continue;
        if (fm_fabsf(x - (N.x + (float)N.dir * 4.0f)) > reach) continue;
        s = fm_clampf(s, ropes[k].top, ropes[k].len - 6.0f);
        sn = fm_clampf((x - ropes[k].x) / s, -0.8f, 0.8f); d2 = fm_sqrtf(1.0f - sn * sn);
        on_rope = k; rope_s = s; rope_up = 0.0f; N.st = N_ROPE; N.t = 0.0f;
        ropes[k].a = sn * (1.0f + sn * sn * 0.1667f); ropes[k].w = ropes[k].w * 0.4f + N.vx * d2 / s * 0.72f;
        hang_a = ropes[k].a - 0.10f * (float)N.dir; hang_w = ropes[k].w * 1.6f; give = 0.0f; give_v = fm_clampf(N.vy * 0.45f, 20.0f, 150.0f);     /* it takes his weight; his legs fly on */
        snd(SND_NOISE, 2600.0f, 0.13f, 70.0f, -1500.0f); snd(SND_TRI, 130.0f, 0.10f, 60.0f, 0.0f);
        return 1;
    }
    return 0;
}

static int crate_swim(float dt);
static float plunge;                     /* how hard he last went in */
/* in the river: the knob swims him along, jump held swims up, duck held dives. He can't drown: with no breath left he comes up */
static void swim(float dt, int mv, int run, int duck, int jump, int up, int grab)
{
    float wx = (float)mv * (run ? 92.0f : 62.0f), wy, bed = ground(N.x), nx, ny, side;
    int top = N.y < FLOAT_Y + 5.0f;      /* his head is out */
    if (top) { N.breath = fm_minf(1.0f, N.breath + dt * 0.9f); if (N.breath > 0.5f) N.spent = 0; }
    else { N.breath -= dt * (1.0f / 17.0f); if (N.breath <= 0.0f) { N.breath = 0.0f; N.spent = 1; } }
    wy = N.spent ? -96.0f : duck ? 74.0f : up && !top ? -86.0f : top ? (FLOAT_Y + 0.9f * fm_sinf(draw_t * 1.9f) - N.y) * 5.0f : -11.0f;
    if (N.spent) wx *= 0.4f;
    if (mv) N.dir = mv;
    N.vx += (wx - N.vx) * fm_minf(1.0f, dt * 3.6f); N.vy += (wy - N.vy) * fm_minf(1.0f, dt * (top && !duck ? 7.0f : 3.4f));
    /* a crate, or the boat, held: it comes along */
    if (grab && top && !N.spent && crate_swim(dt)) return;
    if (place < 3 && top && !ferry.tied && fm_fabsf(N.x - ferry.x) > 30.0f && !N.spent && grab && fm_fabsf(N.x - ferry.x) < 56.0f) {        /* (only when held, like all that he moves) */
        float d = N.vx * 0.72f * dt, bx = ferry.x + d;
        N.dir = ferry.x > N.x ? 1 : -1;
        if (bx < ferry_lo || bx > ferry_hi) { d = 0.0f; N.vx = 0.0f; }
        ferry.x += d; ferry.vx = N.vx * 0.72f; N.x = ferry.x - (float)N.dir * 45.0f; N.y += N.vy * dt; N.phase += fm_fabsf(d) * (1.0f / 26.0f);
        return;
    }
    nx = N.x + N.vx * dt; ny = N.y + N.vy * dt; side = N.vx > 0.0f ? 4.0f : -4.0f;
    if (ground(nx + side) < N.y - 9.0f || nx < 20.0f || stone_at(nx + side * 2.6f, N.y - 26.0f, N.y - 10.0f)) { N.vx = 0.0f; nx = N.x; }
    if (ny > bed - 3.0f) { ny = bed - 3.0f; if (N.vy > 0.0f) N.vy = 0.0f; }
    if (stone_at(nx, ny - 27.0f, ny - 9.0f)) { ny = N.y; if (N.vy < 0.0f) N.vy = 0.0f; }
    /* he is not a fish: at the top he stays in the water; under the boat he goes round */
    if (ny < FLOAT_Y - 3.0f) { ny = FLOAT_Y - 3.0f; N.vy = 0.0f; }
    if (place < 3 && fm_fabsf(nx - ferry.x) < 40.0f && ny - 34.0f < RIVER_Y + 12.0f) { if (N.y - 34.0f >= RIVER_Y + 11.0f) { ny = RIVER_Y + 46.0f; nx += (nx < ferry.x ? -40.0f : 40.0f) * (duck ? 0.0f : dt); } else { nx = N.x; N.vx = 0.0f; } }
    N.phase += (0.35f + fm_sqrtf(N.vx * N.vx + N.vy * N.vy) * 0.018f) * dt;
    N.x = nx; N.y = ny;
    if (jump && top && !N.spent) {       /* a push off the water: enough for a boat, or a low pier */
        N.vy = -236.0f; N.st = N_AIR; N.air = 1.0f; N.t = 0.0f; snd(SND_NOISE, 3000.0f, 0.18f, 110.0f, 2500.0f); return;
    }
    if (bed < RIVER_Y + 20.0f && N.y > bed - 6.0f) { N.st = N_GROUND; N.y = bed; N.vy = 0.0f; N.t = 0.0f; }          /* he can stand here */
}

/* move: -1..1; jump, grab: just pressed or held; one short step of time */
static void nilo_step(float dt, int mv, int run, int duck, int jump, int up, int grab)
{
    float want, f;
    N.t += dt;
    N.wade = N.st == N_GROUND && N.y > RIVER_Y + 1.0f && (place != 1 || (N.x > POOL0_X0 && N.x < POOL0_X1));
    if (N.st == N_SWIM) { swim(dt, mv, run, duck, jump, up, grab); return; }
    N.breath = fm_minf(1.0f, N.breath + dt * 0.8f);
    if ((N.st == N_HANG || N.st == N_CLIMB) && edge_ob >= 0 && edge_moved(&N.edge_x, &N.edge_y) && N.st == N_HANG) {        /* he goes where it goes */
        N.x = N.edge_x - (float)N.dir * 6.0f; N.y = N.edge_y + 40.0f;
        if (N.y >= ground(N.x)) { N.st = N_GROUND; N.y = ground(N.x); N.t = 0.0f; edge_ob = -1; }                          /* down to the ground: he stands */
    }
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
    if (N.st == N_ROPE) {
        int k = on_rope;
        float sn, cs, hx, hy, oa = ropes[k].a, os = rope_s;
        leans = mv;
        if (mv) {                        /* he leans into it: with the swing it grows, against it, it slows a little */
            ropes[k].w += (float)mv * ((float)mv * ropes[k].w >= -0.05f ? 0.62f : 0.30f) * dt;
            if ((float)mv * ropes[k].w > 0.0f) N.dir = mv;
        }
        rope_up = grab ? 46.0f * (0.55f + 0.75f * fm_fabsf(fm_cosf(N.phase * 6.28318f))) : duck ? -64.0f : 0.0f;                        /* hand over hand: a pull, a reach */
        rope_s = fm_clampf(rope_s - rope_up * dt, ropes[k].top, ropes[k].len - 6.0f);
        if (rope_s == os) rope_up = 0.0f;
        N.phase += (os - rope_s) * (1.0f / 22.0f);
        for (int t = 0; t < 2; t++) {
            sn = fm_sinf(ropes[k].a); cs = fm_cosf(ropes[k].a);
            hx = ropes[k].x + sn * (rope_s + give); hy = ropes[k].y + cs * (rope_s + give);
            if (!blocked(hx - 6.0f, hy + 37.0f, 30.0f, 0) && !blocked(hx + 6.0f, hy + 37.0f, 30.0f, 0)) break;
            ropes[k].a = oa - (oa > 0.0f ? 0.004f : -0.004f); ropes[k].w *= -0.25f; rope_s = os;     /* the cliff is in the way */
        }
        N.x = hx - (float)N.dir * 2.5f; N.y = hy + 37.0f;
        N.vx = ropes[k].w * rope_s * cs; N.vy = -ropes[k].w * rope_s * sn;
        if (jump) {                      /* off, with all the swing there is */
            float v = N.vx * 1.12f;
            if (fm_fabsf(ropes[k].a) > 0.26f && ropes[k].a * ropes[k].w < 0.0f && fm_fabsf(ropes[k].w) < 2.2f) { v = 150.0f + 110.0f * fm_maxf(0.0f, 0.62f - fm_fabsf(ropes[k].a)); if (ropes[k].a < 0.0f) v = -v; mv = 0; }     /* a moment past the top of the swing still counts as the top */
            if (mv) { N.dir = mv; if ((float)mv * v < 92.0f) v = (float)mv * 92.0f; }
            else if (v > 20.0f || v < -20.0f) N.dir = v > 0.0f ? 1 : -1;
            if (v * (float)N.dir < 92.0f) v = 92.0f * (float)N.dir;
            N.vx = fm_clampf(v, -235.0f, 235.0f); N.vy = fm_minf(N.vy, 0.0f) * 0.7f - 205.0f;
            N.st = N_AIR; N.air = 1.0f; N.t = 0.0f; was_rope = k; on_rope = -1; rope_off = 0.0f;
            snd(SND_NOISE, 1500.0f, 0.12f, 120.0f, 2500.0f);
        }
        return;
    }
    rope_off += dt;
    if (N.st == N_PULL) {                /* hands on the log */
        float nx, d;
        if (held_now >= 0) {
            if (!grab || !crate_held(held_now)) { N.st = N_GROUND; held_now = -1; return; }
            want = (float)mv * 36.0f; N.vx += (want - N.vx) * fm_minf(1.0f, dt * 7.0f);
            d = N.vx * dt;
            if (blocked(N.x + d + (d > 0.0f ? 5.0f : -5.0f), N.y, TALL, 0) || deep(N.x + d) || !crate_go(held_now, d)) { d = 0.0f; N.vx = 0.0f; }
            N.x += d; N.y = floor_at(N.x, N.y); N.phase += d * (float)N.dir * (1.0f / 20.0f);
            if (fm_fabsf(N.vx) > 8.0f) { static float cr; cr += dt; if (cr > 0.11f) { cr = 0.0f; snd(SND_NOISE, 420.0f + rf() * 260.0f, 0.12f, 45.0f, 0.0f); } }
            return;
        }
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
    f = N.st == N_AIR ? (fm_fabsf(N.vx) > 125.0f && (float)mv * N.vx >= 0.0f ? 0.5f : 5.0f) : mv ? 11.0f : 17.0f;   /* a good swing carries him */
    N.vx += (want - N.vx) * fm_minf(1.0f, dt * f);
    if (mv) N.dir = mv;
    N.run = run && mv;
    if (grab && N.st == N_GROUND && !N.ducked && fm_fabsf(N.vx) < 130.0f && try_rope(12.0f)) return;
    if (grab && N.st == N_GROUND && !N.ducked && (held_now = crate_near(12.0f)) >= 0) {
        N.dir = crate_x(held_now) > N.x ? 1 : -1; N.x = crate_x(held_now) - (float)N.dir * 26.0f; N.st = N_PULL; N.vx = 0.0f; return;
    }
    if (place == 1 && grab && N.st == N_GROUND && !N.ducked) {
        float d = wood.x - N.x;
        if (fm_fabsf(d) < LOG_W * 0.5f + 11.0f && fm_fabsf(d) > LOG_W * 0.5f - 3.0f && fm_fabsf(N.y - wood.y) < 7.0f) {
            N.dir = d > 0.0f ? 1 : -1; N.x = wood.x - (float)N.dir * (LOG_W * 0.5f + 8.0f); N.st = N_PULL; N.vx = 0.0f; return;
        }
    }
    {                                    /* along */
        float d = N.vx * dt, nx = N.x + d, side = d > 0.0f ? 5.0f : -5.0f, high = N.ducked ? LOW : TALL - 2.0f;
        if (blocked(nx + side, N.y, high, 1)) N.vx = 0.0f;
        else if (N.st == N_GROUND && !run && d != 0.0f && (deep(nx + side * 0.8f) || (N.on_boat && place < 3 && fm_fabsf(nx + side - ferry.x) > 34.0f && ground(nx + side) > RIVER_Y + 20.0f))) N.vx = 0.0f;     /* walking, he stops at the brink */
        else N.x = nx;
        N.phase += (N.x - (nx - d)) * (float)N.dir * (N.ducked ? 1.0f / 22.0f : N.run ? 1.0f / 58.0f : 1.0f / 34.0f);
    }
    if (N.st == N_GROUND) {
        float g_ = floor_at(N.x, N.y);
        N.air = 0.0f;
        if (g_ > N.y + 9.0f) { N.st = N_AIR; N.vy = 0.0f; N.t = 0.0f; }
        else N.y = g_;
        if (N.st == N_GROUND && place != 1 && N.y > RIVER_Y + 21.0f) { N.st = N_SWIM; N.t = 0.0f; N.vy = 0.0f; N.spent = 0; return; }
        if (jump && !N.ducked) { N.vy = N.wade ? -190.0f : -248.0f; N.st = N_AIR; N.t = 0.0f; N.air = 1.0f; snd(SND_NOISE, 1100.0f, 0.09f, 50.0f, 2500.0f); }
    } else {
        float g_, was = N.y;
        N.air += dt;
        if (jump && N.air < 0.15f && N.vy >= 0.0f) { N.vy = -248.0f; N.air = 1.0f; }     /* a step past the edge still jumps */
        N.vy += 760.0f * dt; N.y += N.vy * dt;
        if (try_rope(grab ? 13.0f : 9.0f)) return;
        if ((mv == N.dir || grab) && N.vy > -150.0f && try_ledge()) return;
        g_ = floor_at(N.x, was);
        if (place != 1 && N.vy > 0.0f && N.y > RIVER_Y + 14.0f && g_ > RIVER_Y + 20.0f) {        /* into the river */
            N.st = N_SWIM; N.t = 0.0f; N.spent = 0; plunge = fm_minf(1.0f, N.vy / 260.0f); N.vy = fm_minf(N.vy * 0.55f, 150.0f);
            snd(SND_NOISE, 3400.0f, 0.12f + 0.24f * plunge, 160.0f, -4200.0f); snd(SND_NOISE, 900.0f, 0.2f * plunge, 90.0f, 0.0f);
            return;
        }
        if (N.vy > 0.0f && N.y >= g_) {
            N.land = fm_minf(1.0f, N.vy / 330.0f);
            N.y = g_; N.st = N_GROUND; N.t = 0.0f;
            snd(SND_NOISE, N.y > RIVER_Y && (place != 1 || N.x < POOL0_X1) ? 3000.0f : 520.0f, 0.10f + 0.2f * N.land, 40.0f, 0.0f);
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
    } else if (N.st == N_SWIM) {
        int top = N.y < FLOAT_Y + 5.0f;
        float a = N.phase * 6.28318f, go = fm_clampf(sp_ / 40.0f, 0.0f, 1.0f), want = top ? 0.0f : fm_clampf(N.vy / 60.0f, -1.0f, 1.0f), flat = top ? 0.45f * go : fm_minf(1.0f, go + 0.5f * fm_fabsf(want) + 0.35f);
        N.pitch += (want - N.pitch) * fm_minf(1.0f, dt * 5.0f);
        /* standing in the water, then the same body laid along the way he swims */
        w[P_LEAN] = 0.10f + flat * (1.42f + N.pitch * 0.75f);
        w[P_HIPX] = -7.0f * flat; w[P_HIPY] = -15.0f - 2.5f * flat - N.pitch * 5.0f * flat; w[P_HEADX] = 0.8f; w[P_HEADY] = -1.6f * flat;
        {
            float ba = 1.5708f + flat * (1.32f + N.pitch * 0.8f), k0 = fm_sinf(a * 2.0f) * (0.22f + 0.25f * flat), lx = fm_cosf(ba), ly = fm_sinf(ba), l = 14.0f;      /* legs, kicking along the body's line */
            w[P_F0X] = w[P_HIPX] + l * (lx - ly * k0); w[P_F0Y] = w[P_HIPY] + l * (ly + lx * k0) + 1.6f; w[P_F1X] = w[P_HIPX] + l * (lx + ly * k0); w[P_F1Y] = w[P_HIPY] + l * (ly - lx * k0) + 1.6f;
            if (top && go < 0.3f) { w[P_F0X] = 3.0f + 3.0f * fm_cosf(draw_t * 3.4f); w[P_F1X] = -2.0f - 3.0f * fm_cosf(draw_t * 3.4f); w[P_F0Y] = -1.5f; w[P_F1Y] = -1.0f; }
        }
        {                                /* arms: reach, pull, glide */
            float sx = w[P_HIPX] + fm_sinf(w[P_LEAN]) * 9.0f, sy = w[P_HIPY] - fm_cosf(w[P_LEAN]) * 9.0f, r = 10.5f, u = a, v = top ? a + 3.14159f : a + 0.35f;
            if (top && go < 0.3f) { w[P_H0X] = sx + 8.0f + 2.0f * fm_cosf(draw_t * 2.6f); w[P_H0Y] = sy + 4.0f; w[P_H1X] = sx - 7.0f - 2.0f * fm_cosf(draw_t * 2.6f); w[P_H1Y] = sy + 4.0f; }
            else {
                w[P_H0X] = sx + r * fm_cosf(u) * 0.95f + 2.0f; w[P_H0Y] = sy + r * fm_sinf(u) * (top ? 0.85f : 0.6f) + N.pitch * 5.0f;
                w[P_H1X] = sx + r * fm_cosf(v) * 0.95f + 2.0f; w[P_H1Y] = sy + r * fm_sinf(v) * (top ? 0.85f : 0.6f) + N.pitch * 5.0f;
            }
            if (V_shell_held()) { w[P_H0X] = sx + 9.0f + 2.0f * N.pitch; w[P_H0Y] = sy + 2.0f + 5.0f * N.pitch; }
        }
        rate = 13.0f;
    } else if (N.st == N_ROPE) {
        /* he hangs from his hands. q: down the line of his body; p: in front of it */
        float d = (float)N.dir, b = hang_a * d, sb = fm_sinf(b), cb = fm_cosf(b), sa = fm_sinf(ropes[on_rope].a) * d, ca = fm_cosf(ropes[on_rope].a);
        float c2 = fm_sinf(N.phase * 6.28318f), climb = rope_up != 0.0f ? 1.0f : 0.0f, fly = fm_clampf((hang_a - ropes[on_rope].a) * d * 2.6f + ropes[on_rope].w * d * 0.22f, -0.8f, 0.8f), q, p;
#define HANG(X_, Y_, q_, p_) (q = (q_), p = (p_), w[X_] = 2.5f + sb * q + cb * p, w[Y_] = -37.0f + cb * q - sb * p)
        q = -2.5f + 3.4f * c2 * climb; w[P_H0X] = 2.5f + sa * q; w[P_H0Y] = -37.0f + ca * q; q = 3.2f - 3.4f * c2 * climb; w[P_H1X] = 2.5f + sa * q; w[P_H1Y] = -37.0f + ca * q;
        HANG(P_HIPX, P_HIPY, 22.0f - 2.0f * climb * (c2 > 0.0f ? c2 : -c2), -4.4f + 1.6f * fly);
        HANG(P_F0X, P_F0Y, 35.0f - 2.4f * fm_fabsf(fly) - climb * (3.5f + 3.5f * c2), 1.8f + 7.5f * fly); HANG(P_F1X, P_F1Y, 32.5f - climb * (3.5f + 3.5f * c2), 0.4f + 5.0f * fly);
        w[P_LEAN] = 0.17f - b - 0.30f * fly; w[P_HEADX] = 0.8f; w[P_HEADY] = -0.6f; rate = 45.0f;
#undef HANG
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
            N.px[i] += vx + (wind + 14.0f * fm_sinf(draw_t * 6.0f + (float)i * 0.9f) - d * 18.0f) * dt * dt * 6.0f; N.py[i] += vy + (N.st == N_SWIM && N.py[i] > RIVER_Y ? -14.0f : 210.0f) * dt * dt;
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

static void ropes_draw(float ox, float oy)
{
    for (int k = 0; k < nropes; k++) {
        const float *vx = vine[k].x, *vy = vine[k].y;
        int n = vine[k].n, i;
        float x = ropes[k].x - ox, y = ropes[k].y - oy;
        if (x < -260.0f || x > 500.0f || n < 3) continue;
        limb(x, y - 110.0f, 1.3f, x, y, 1.45f, RGB(80, 80, 40), RGB(190, 182, 100));
        for (i = 0; i < 2 * (n - 1); i++) {                                 /* a smooth line through the knots */
            int j_ = (i + 1) >> 1;
            float nx, ny, tw = i & 1 ? 0.6f : -0.6f;
            if (i & 1) { nx = vx[j_]; ny = vy[j_]; if (j_ < n - 1) { nx = nx * 0.75f + (vx[j_ - 1] + vx[j_ + 1]) * 0.125f; ny = ny * 0.75f + (vy[j_ - 1] + vy[j_ + 1]) * 0.125f; } }
            else { nx = (vx[i / 2] + vx[i / 2 + 1]) * 0.5f; ny = (vy[i / 2] + vy[i / 2 + 1]) * 0.5f; }
            nx -= ox; ny -= oy;
            limb(x + tw, y, 1.45f, nx - tw, ny, 1.45f, i & 1 ? RGB(70, 84, 38) : RGB(92, 78, 44), RGB(204, 196, 108));
            if (i % 6 == 3) limb(nx - 1.3f, ny, 1.5f, nx + 1.3f, ny + 0.5f, 1.5f, RGB(214, 138, 34), RGB(255, 222, 128));                      /* gold: he can use it */
            if (i % 5 == 1) { float s = i % 10 == 1 ? 1.0f : -1.0f; limb(nx, ny, 1.4f, nx + s * 5.5f, ny + 2.6f + s * (nx - x) * 0.4f, 0.3f, RGB(28, 112, 48), RGB(170, 224, 92)); }
            x = nx; y = ny;
        }
        limb(x, y, 2.6f, x, y + 2.0f, 2.2f, RGB(214, 138, 34), RGB(255, 222, 128));
    }
}
