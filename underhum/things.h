/* SPDX-License-Identifier: GPL-3.0-or-later
 * UNDERHUM: the things puzzles are made of, for any place: stone boxes and decks, crates, plates, levers, doors, lifts, listening
 * stones, hollow trees, hiding places, and the Tall Ones who walk between them. A place is a list of them (rooms.h).
 * They talk by sixteen signals: a plate, a lever or a stone sets bits; a door or a lift waits for bits. */
enum { O_CRATE, O_PLATE, O_LEVER, O_DOOR, O_LIFT, O_ECHO, O_TREE, O_TALL, O_CARVE, O_WHEEL, O_HIDE, O_CHOIR, O_SUN, O_MIRROR, O_BULB, O_VENT, O_BENCH, O_MURAL, O_RING, O_CHORD, O_SPOOK, O_BELL };
enum { B_STONE, B_DECK };
typedef struct { int16_t x, y, w, h; uint8_t kind; } box_t;                  /* h in pixels, 24 a course; a deck is only a floor */
typedef struct { uint8_t t; int16_t x, y, a, b; uint16_t in, out; } odef_t;
#define NOBJ 32
static void choir_set(int i);
static void ec_clear(void);
static float still_t;                    /* the world holds its breath for this much longer */
static float jelly_floor(int i, float x, float y, float g_);
static void note(int n, float amp);
static void jelly_at(int i, int j, float *x, float *y);
static const box_t *bx_; static int nbx;
static const odef_t *od_; static int nod;
static struct { float x, y, vx, vy, k, t, hx; int on, st; } ob[NOBJ];
static uint32_t sig_;                    /* the signals now */
static float kill_y = 380.0f, room_low = 62.0f;
static int g_sings;                      /* this place's Voice is free: the water does as it likes */
static uint32_t g_keys;                  /* the keys held now */
static int caught, carved_new = -1, wheel_l = -1;     /* wheel_l: the wheel turned last. All of them move the one water */
static uint16_t found;                   /* the carvings seen, kept */
static const uint8_t HUMK[5] = {9, 12, 14, 16, 19};
static const uint8_t TUNES[4][6] = {{3, 0, 2, 3, 0, 0}, {4, 3, 2, 1, 0, 0}, {5, 0, 1, 2, 3, 4}, {3, 0, 3, 1, 0, 0}};
/* a song to be given back by ear. Whoever sings it glows with each note, but does not show which one it is, unless he has asked (GLO) */
#define N_ON 0.36f                       /* a note, and the quiet after it */
#define N_GAP 0.26f
static struct { uint8_t miss, show; } ear[NOBJ];
static void note(int n, float amp);
/* he sings: 1 it is the right note, -1 it is another, 0 nothing */
static int ear_hears(int i, int n, uint32_t hit)
{
    for (int k = 0; k < 5; k++) if (hit >> HUMK[k] & 1u) { ob[i].vy = (float)k; ob[i].hx = 1.0f; return k == n ? 1 : -1; }
    return 0;
}
static void ear_wrong(int i) { if (ear[i].miss < 200) ear[i].miss++; snd(SND_TRI, 69.0f, 0.25f, 260.0f, -14.0f); }
#define CR_W 18.0f
#define CR_H 34.0f

static float obj_y(int i) { return od_[i].y ? (float)od_[i].y : ground((float)od_[i].x); }
/* the first time a plate or a lever is used, a spark of its light goes to what it moves, and that glows for a while. Nobody has to wait for it */
#define PEEK_GO 1.1f
#define PEEK_T 6.0f
static struct { float t, x0, y0; int k; uint32_t seen; } peek;               /* t: since it began (0: none); from where; to what; whose have been shown */
static void things_set(const box_t *b, int n, const odef_t *o, int m)
{
    bx_ = b; nbx = n; od_ = o; nod = m > NOBJ ? NOBJ : m; sig_ = 0; held_now = -1; caught = 0; carved_new = wheel_l = -1; ec_clear(); peek.t = 0.0f; peek.seen = 0;
    for (int i = 0; i < nod; i++) {
        ob[i].x = (float)o[i].x; ob[i].y = obj_y(i); ob[i].vx = ob[i].vy = ob[i].k = ob[i].t = 0.0f; ob[i].on = 0; ob[i].st = 0; ob[i].hx = 0.0f;
        if (o[i].t == O_TALL) ob[i].vx = 1.0f;
        ear[i].miss = ear[i].show = 0;
        if (o[i].t == O_CHOIR) { choir_set(i); ob[i].vy = 9.0f; }
        if (o[i].t == O_MIRROR) ob[i].k = (float)(ob[i].st = o[i].a);
    }
}
static float door_low(int i) { return ob[i].y - (float)od_[i].a * ob[i].k; }  /* where its foot is now */

/* is there stone (or a door, or a crate) at x between top and bot? skip: the crate that asks */
static int thing_block(float x, float top, float bot, int crates, int skip)
{
    int i;
    for (i = 0; i < nbx; i++) if (bx_[i].kind == B_STONE && x > (float)bx_[i].x && x < (float)(bx_[i].x + bx_[i].w) && bot > (float)bx_[i].y && top < (float)(bx_[i].y + bx_[i].h)) return 1;
    for (i = 0; i < nod; i++) {
        if (od_[i].t == O_DOOR && fm_fabsf(x - ob[i].x) < 11.0f && bot > door_low(i) - (float)od_[i].a && top < door_low(i)) return 1;
        if (crates && od_[i].t == O_CRATE && i != skip && fm_fabsf(x - ob[i].x) < CR_W - 1.0f && bot > ob[i].y - CR_H && top < ob[i].y) return 1;
    }
    return 0;
}
/* the highest floor at x that is not above y - 7 */
static float thing_floor(float x, float y, float g_, int skip)
{
    int i;
    for (i = 0; i < nbx; i++) if (x > (float)bx_[i].x && x < (float)(bx_[i].x + bx_[i].w) && y <= (float)bx_[i].y + 7.0f && (float)bx_[i].y < g_) g_ = (float)bx_[i].y;
    for (i = 0; i < nod; i++) {
        if (od_[i].t == O_CRATE && i != skip && fm_fabsf(x - ob[i].x) < CR_W && y <= ob[i].y - CR_H + 7.0f && ob[i].y - CR_H < g_) g_ = ob[i].y - CR_H;
        if (od_[i].t == O_LIFT && fm_fabsf(x - ob[i].x) < (float)od_[i].b * 0.5f && y <= ob[i].y + 7.0f && ob[i].y < g_) g_ = ob[i].y;
        if (od_[i].t == O_CHOIR && od_[i].b) g_ = jelly_floor(i, x, y, g_);
    }
    return g_;
}
static float edge_off;                   /* where on it his hands are */
static int edge_moved(float *ex, float *ey)                                  /* where the thing he hangs from has its edge now */
{
    if (edge_ob >= nod) return 0;
    *ex = ob[edge_ob].x + edge_off; *ey = ob[edge_ob].y - (od_[edge_ob].t == O_LIFT ? 0.0f : CR_H);
    return 1;
}
static int thing_edge(float xx, float *ex, float *ey)                        /* the edge of something at xx, for his hands */
{
    float x0 = 0.0f, x1 = 0.0f, y = 0.0f;
    int i, n = nbx + nod;
    for (i = 0; i < n; i++) {
        if (i < nbx) { x0 = (float)bx_[i].x; x1 = x0 + (float)bx_[i].w; y = (float)bx_[i].y; }
        else if (od_[i - nbx].t == O_CRATE) { x0 = ob[i - nbx].x - CR_W; x1 = x0 + 2.0f * CR_W; y = ob[i - nbx].y - CR_H; }
        else if (od_[i - nbx].t == O_LIFT) { x0 = ob[i - nbx].x - (float)od_[i - nbx].b * 0.5f; x1 = x0 + (float)od_[i - nbx].b; y = ob[i - nbx].y; }
        else continue;
        if (xx < x0 || xx > x1 || y > N.y - 14.0f || N.y - 40.0f > y + 3.0f || N.y - 40.0f < y - 9.0f) continue;      /* (only what his hands are at: a high wall must not hide the lift beside it) */
        *ex = N.dir > 0 ? x0 + 1.0f : x1 - 1.0f; *ey = y;
        if (N.dir > 0 ? N.x > x0 + 12.0f : N.x < x1 - 12.0f) {               /* already under it. A lift has a gap in its boards for that; a crate or a wall has not */
            if (i < nbx ? bx_[i].kind != B_DECK || (N.dir > 0 ? N.x - x0 : x1 - N.x) > 30.0f : od_[i - nbx].t != O_LIFT) continue;
            *ex = fm_clampf(N.x + 6.0f * (float)N.dir, x0 + 9.0f, x1 - 9.0f);
        }
        if (thing_block(*ex + (float)N.dir * 8.0f, y - 30.0f, y - 2.0f, 1, -1)) continue;
        edge_ob = i - nbx; if (edge_ob >= 0) edge_off = *ex - ob[edge_ob].x;
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------------ the crates --- */
static float crate_floor(int i, float x, float y)
{
    float a = ground(x - 11.0f), b = ground(x + 11.0f), c = ground(x), f = a < b ? a : b;
    f = c < f ? c : f;
    for (int k = 0; k < npods; k++) if (pods[k].open > 0.7f && y <= pods[k].y + 7.0f && pods[k].y < f && (fm_fabsf(x - 11.0f - pods[k].x) < 30.6f || fm_fabsf(x + 11.0f - pods[k].x) < 30.6f)) f = pods[k].y;    /* an open flower holds it too */
    a = thing_floor(x - 11.0f, y, f, i); b = thing_floor(x + 11.0f, y, f, i);
    return a < b ? a : b;
}
static int crate_go(int i, float d)      /* along, if there is room */
{
    if (still_t > 0.0f) return 0;
    float nx = ob[i].x + d, e = nx + (d > 0.0f ? CR_W : -CR_W);
    if (place == 2 && (nx > 594.0f || nx < 496.0f)) return 0;                       /* always afloat, and out of the boat's way */
    if (place == 14 && d > 0.0f && nx > 318.0f) return 0;                          /* never to the edge: it would shut the way up */
    if (nx < 30.0f || nx > world_w - 40.0f || ground(e) < ob[i].y - (ob[i].y > RIVER_Y + 4.0f && ob[i].y < RIVER_Y + 24.0f ? 18.0f : 6.0f) || thing_block(e, ob[i].y - CR_H + 1.0f, ob[i].y - 3.0f, 1, i)) return 0;
    ob[i].x = nx; return 1;
}
static float side_floor(int i, float dx) { float x = ob[i].x + dx; return thing_floor(x, ob[i].y - 2.0f, ground(x), i); }
static int crate_near(float reach)       /* a crate beside him to take hold of */
{
    for (int i = 0; i < nod; i++) {
        float d = ob[i].x - N.x;
        if (od_[i].t == O_CRATE && fm_fabsf(d) < CR_W + reach && fm_fabsf(d) > CR_W - 4.0f && fm_fabsf(N.y - ob[i].y) < 7.0f) return i;
    }
    return -1;
}

static float crate_x(int i) { return ob[i].x; }
static int crate_held(int i) { return fm_fabsf(ob[i].x - N.x) < 34.0f && fm_fabsf(N.y - ob[i].y) < 8.0f; }
static int crate_swim(float dt)          /* swimming, with a floating crate in hand */
{
    for (int i = 0; i < nod; i++) {
        float d = ob[i].x - N.x, m;
        if (od_[i].t != O_CRATE || fm_fabsf(d) > 48.0f || ob[i].y < RIVER_Y + 4.0f || ob[i].y > RIVER_Y + 24.0f) continue;
        N.dir = d > 0.0f ? 1 : -1; m = N.vx * 0.72f * dt;
        if (ground(N.x + m) < N.y - 9.0f || !crate_go(i, m)) { m = 0.0f; N.vx = 0.0f; }
        N.x = ob[i].x - (float)N.dir * 29.0f; N.y += N.vy * dt; N.phase += fm_fabsf(m) * (1.0f / 26.0f);
        return 1;
    }
    return 0;
}

/* ----------------------------------------------------------- a step of it --- */
static void note(int n, float amp) { float hz = midi_hz(53.0f + (float)HUMK[n]); snd(SND_SINE, hz, amp, 420.0f, 0.0f); snd(SND_SINE, hz * 2.0f, amp * 0.35f, 300.0f, 0.0f); snd(SND_SINE, hz * 3.01f, amp * 0.12f, 160.0f, 0.0f); }

static int hidden(void)                  /* down among the leaves */
{
    for (int i = 0; i < nod; i++) if (od_[i].t == O_HIDE && N.ducked && fm_fabsf(N.x - ob[i].x) < (float)od_[i].a * 0.5f && fm_fabsf(N.y - ob[i].y) < 24.0f) return 1;
    return 0;
}
#include "echo.h"
static void tall_step(int i, float dt)
{
    float x0 = (float)od_[i].x, x1 = (float)od_[i].a, sp_ = (float)od_[i].b, dx = N.x - ob[i].x, ad = fm_fabsf(dx), lure = 0.0f, dir = ob[i].vx > 0.0f ? 1.0f : -1.0f;
    int k, sees, near_ = fm_fabsf(N.y - ob[i].y) < 60.0f;
    for (k = 0; k < nod; k++) if (od_[k].t == O_TREE && ob[k].t > 0.0f && fm_fabsf(ob[k].x - ob[i].x) < 760.0f) lure = ob[k].x;
    if (lure == 0.0f) for (k = 0; k < nod; k++) if (od_[k].t == O_ECHO && ob[k].st == 1 && fm_fabsf(ob[k].x - ob[i].x) < 240.0f) lure = ob[k].x;
    if (lure == 0.0f && N.humming && ad < 235.0f && near_) lure = N.x;
    if (lure == 0.0f && ec.on && fm_fabsf(ec.y - ob[i].y) < 60.0f) {         /* the other one, made of light: heard, not seen */
        float ex = ec.x - ob[i].x;
        if (ec.hum >= 0 && fm_fabsf(ex) < 235.0f) lure = ec.x;               /* (it has no smell, and no weight in the grass: he does not see it) */
        if (fm_fabsf(ex) < 13.0f && ob[i].st != 3) { ec.pop = 1; ec.on = 0; ec.hum = -1; ob[i].st = 2; ob[i].t = 5.6f; snd(SND_SINE, 698.5f, 0.10f, 240.0f, -500.0f); return; }      /* it closes its hands on nothing */
    }
    sees = N.st != N_GONE && near_ && !hidden() && ((dx * dir > -8.0f && ad < 132.0f) || ad < 20.0f);
    if (sees) for (k = 1; k < 6; k++) if (thing_block(ob[i].x + dx * (float)k / 6.0f, ob[i].y - 50.0f, ob[i].y - 34.0f, 0, -1)) { sees = 0; break; }
    /* st: 0 it walks its way, 1 it has heard something, 2 it stands and listens there, 3 it has seen him */
    if (sees) { if (ob[i].st != 3) { snd(SND_SINE, 349.2f, 0.16f, 260.0f, 0.0f); snd(SND_SINE, 293.7f, 0.14f, 520.0f, 0.0f); ob[i].t = 0.0f; } ob[i].st = 3; ob[i].hx = N.x; }
    else if (ob[i].st == 3) { ob[i].t += dt; if (ob[i].t > 1.4f || hidden()) { ob[i].st = 2; ob[i].t = 2.2f; } }
    else if (lure != 0.0f) { if (ob[i].st != 1) snd(SND_SINE, 293.7f, 0.10f, 300.0f, 0.0f); ob[i].st = 1; ob[i].hx = lure; ob[i].on = 1; }
    if (ob[i].st == 1 && fm_fabsf(ob[i].hx - ob[i].x) < 12.0f) { ob[i].st = 2; ob[i].t = 4.2f; }
    if (ob[i].st == 2) { ob[i].t -= dt; if (ob[i].t <= 0.0f) ob[i].st = 0; ob[i].k += dt * 0.12f; return; }
    {
        float want, v;
        if (ob[i].st == 0) { if (ob[i].x > x1) dir = -1.0f; if (ob[i].x < x0) dir = 1.0f; want = dir; v = sp_; }
        else { want = ob[i].hx > ob[i].x ? 1.0f : -1.0f; v = ob[i].st == 3 ? 88.0f : sp_ * 1.7f; }
        ob[i].vx = want;
        if (thing_block(ob[i].x + want * 16.0f, ob[i].y - 50.0f, ob[i].y - 10.0f, 0, -1) || fm_fabsf(ground(ob[i].x + want * 20.0f) - ob[i].y) > 30.0f) { if (ob[i].st == 0) ob[i].vx = -want; else if (ob[i].st == 1) { ob[i].st = 2; ob[i].t = 3.0f; } v = 0.0f; }
        ob[i].x += want * v * dt; ob[i].k += v * dt / 44.0f;
    }
    if (ob[i].st == 3 && ad < 17.0f && near_ && !hidden()) caught = 1;
}
static void wall(float x0, float y0, int nx, int ny, float cx, float cy);
#include "lake.h"
static void peek_at(int i)
{
    int k, best = -1;
    if (peek.seen >> i & 1u) return;
    for (k = 0; k < nod; k++) if ((od_[k].t == O_DOOR || od_[k].t == O_LIFT) && od_[k].in & 0x7fffu & od_[i].out && (best < 0 || fm_fabsf(ob[k].x - ob[i].x) < fm_fabsf(ob[best].x - ob[i].x))) best = k;
    peek.seen |= 1u << i;
    if (best < 0) return;
    peek.t = 0.001f; peek.k = best; peek.x0 = ob[i].x; peek.y0 = ob[i].y - 8.0f;
}
static void stirs(int i, float dt)       /* it would, but this alone will not do: a gate or a lift that wants more than one thing */
{
    uint32_t in = od_[i].in & 0x7fffu; int part = (sig_ & in) && (sig_ & in) != in;
    if (part && !ob[i].st) { ob[i].t = 0.9f; snd(SND_NOISE, 420.0f, 0.22f, 160.0f, 0.0f); }
    ob[i].st = part; ob[i].t = fm_maxf(0.0f, ob[i].t - dt);
}
static void things_step(float dt, uint32_t hit)
{
    if (peek.t > 0.0f) { peek.t += dt; if (peek.t > PEEK_T) peek.t = 0.0f; }
    int i, k, grab = (hit & K_GRAB) != 0;
    uint32_t s = 0;
    static float squeak;
    squeak += dt;
    ability_step(dt, hit);
    if (still_step(dt)) return;
    echo_step(dt, hit); rays_step();
    for (i = 0; i < nod; i++) {
        const odef_t *o = &od_[i];
        float dx = N.x - ob[i].x;
        int by_him = fm_fabsf(dx) < 20.0f && fm_fabsf(N.y - ob[i].y) < 16.0f;
        switch (o->t) {
        case O_CRATE: {
            float f = crate_floor(i, ob[i].x, ob[i].y - 2.0f), top = RIVER_Y + 11.0f;
            if (RIVER_Y < 900.0f && f > top + 1.0f && ob[i].y > top - 3.0f) {                     /* it floats */
                ob[i].vy += ((top + 0.8f * fm_sinf(draw_t * 1.4f + ob[i].x) - ob[i].y) * 26.0f - ob[i].vy * 5.0f) * dt;
                if (ob[i].vy < 0.0f && (thing_block(ob[i].x - 14.0f, ob[i].y - CR_H - 2.0f, ob[i].y - CR_H + 3.0f, 0, -1) || thing_block(ob[i].x + 14.0f, ob[i].y - CR_H - 2.0f, ob[i].y - CR_H + 3.0f, 0, -1))) ob[i].vy = 0.0f;       /* stone above holds it down */
                ob[i].y += ob[i].vy * dt;
            } else if (ob[i].y < f - 0.6f) {
                ob[i].vy += 700.0f * dt; ob[i].y += ob[i].vy * dt;
                if (ob[i].y >= f) { if (ob[i].vy > 70.0f) { snd(SND_NOISE, 340.0f, 0.4f, 90.0f, 0.0f); snd(SND_TRI, 82.0f, 0.3f, 130.0f, -40.0f); } ob[i].y = f; ob[i].vy = 0.0f; }
            } else {
                ob[i].vy = 0.0f;
                if (ob[i].vx == 0.0f && RIVER_Y < 900.0f && ob[i].y > f + 6.0f) ob[i].vx = side_floor(i, 11.0f) < side_floor(i, -11.0f) ? 1.0f : -1.0f;      /* out of the water: a corner is on the bank */
                if (ob[i].vx != 0.0f && ob[i].y > f + 1.0f) ob[i].y = fm_maxf(f, ob[i].y - 110.0f * dt);
                else {
                    ob[i].y = f;
                    if (ob[i].vx != 0.0f) {                     /* and the rest of it follows, until all of it lies on the ground */
                        float d = ob[i].vx * 80.0f * dt; int on_it = fm_fabsf(dx) < CR_W && fm_fabsf(N.y - ob[i].y + CR_H) < 4.0f;
                        if (side_floor(i, -17.0f * ob[i].vx) < ob[i].y + 5.0f || !crate_go(i, d)) ob[i].vx = 0.0f;
                        else if (on_it) N.x += d;
                    }
                }
                goto lies;
            }
            ob[i].vx = 0.0f;
        lies:
            if (ob[i].y > kill_y + 60.0f) { ob[i].x = (float)o->x; ob[i].y = obj_y(i); ob[i].vy = 0.0f; if (held_now == i) held_now = -1; }
            break; }
        case O_PLATE: {
            int on = (!o->b && N.st == N_GROUND && fm_fabsf(dx) < 20.0f && fm_fabsf(N.y - ob[i].y) < 7.0f) || ec_on_plate(i);
            for (k = 0; k < nod; k++) if (od_[k].t == O_CRATE && fm_fabsf(ob[k].x - ob[i].x) < 24.0f && fm_fabsf(ob[k].y - (o->b ? CR_H : 0.0f) - ob[i].y) < 6.0f) on = 1;     /* (b: it looks down, and is pressed from below) */
                else if (od_[k].t == O_TALL && fm_fabsf(ob[k].x - ob[i].x) < 22.0f && fm_fabsf(ob[k].y - ob[i].y) < 8.0f) on = 1;         /* somebody tall is somebody heavy */
            if (on && !ob[i].on) { snd(SND_TRI, 98.0f, 0.3f, 160.0f, 0.0f); if (o->b || (fm_fabsf(dx) < 60.0f && fm_fabsf(N.y - ob[i].y) < 60.0f)) peek_at(i); }
            if (!on && ob[i].on && !o->a) snd(SND_TRI, 74.0f, 0.2f, 160.0f, 0.0f);
            ob[i].on = on || (o->a && ob[i].on); ob[i].k += ((ob[i].on ? 1.0f : 0.0f) - ob[i].k) * fm_minf(1.0f, dt * 9.0f);
            if (ob[i].on) s |= o->out;
            break; }
        case O_LEVER:
            if (((grab && fm_fabsf(dx + (float)N.dir * 4.0f) < 24.0f && fm_fabsf(N.y - ob[i].y) < 22.0f) || (ec.on && ec.hit && fm_fabsf(ec.x + (float)ec.dir * 4.0f - ob[i].x) < 24.0f && fm_fabsf(ec.y - ob[i].y) < 22.0f)) && !(o->a && ob[i].on)) { ob[i].on ^= 1; if (ob[i].on) peek_at(i); snd(SND_TRI, 130.0f, 0.3f, 90.0f, 0.0f); snd(SND_NOISE, 900.0f, 0.2f, 40.0f, 0.0f); }
            ob[i].k += ((ob[i].on ? 1.0f : 0.0f) - ob[i].k) * fm_minf(1.0f, dt * 8.0f);
            if (ob[i].on) s |= o->out;
            break;
        case O_DOOR: {
            float to = (sig_ & o->in) == o->in ? 1.0f : 0.0f, was = ob[i].k;
            stirs(i, dt);
            if (to < ob[i].k && fm_fabsf(dx) < 18.0f && fm_fabsf(N.y - ob[i].y) < 60.0f) to = ob[i].k;       /* never down on him */
            ob[i].k = to > ob[i].k ? fm_minf(to, ob[i].k + dt * (o->b ? 0.01f * (float)o->b : 0.55f)) : fm_maxf(to, ob[i].k - dt * 4.0f);                        /* it opens slowly, and falls like the stone it is */
            if (was > 0.0f && ob[i].k == 0.0f) snd(SND_TRI, 58.0f, 0.4f, 160.0f, -12.0f);
            if (ob[i].k != was && squeak > 0.12f) snd(SND_NOISE, 280.0f + rf() * 160.0f, 0.2f, 90.0f, 0.0f);
            break; }
        case O_LIFT: {
            uint32_t in = o->in & 0x7fffu;
            float y0 = obj_y(i), to = (sig_ & in) == in ? (float)o->a : y0, d, m = 38.0f * dt;
            stirs(i, dt);
            if (o->in >> 15 && to != y0 && !(N.st == N_GROUND && fm_fabsf(dx) < (float)o->b * 0.5f && fm_fabsf(N.y - ob[i].y) < 9.0f)) to = N.y > ob[i].y + 30.0f ? y0 : ob[i].y;     /* one that waits for him */
            d = to - ob[i].y;
            if (fm_fabsf(d) > 0.2f) { ob[i].y += d > m ? m : d < -m ? -m : d; if (squeak > 0.12f) snd(SND_TRI, 60.0f + rf() * 8.0f, 0.12f, 100.0f, 0.0f); }
            break; }
        case O_ECHO: {                   /* st: 0 quiet, 1 it sings, 2 it listens, 3 it is content */
            const uint8_t *t = TUNES[o->a];
            float ad = fm_fabsf(dx);
            ob[i].hx = fm_maxf(0.0f, ob[i].hx - dt * 3.0f);                  /* (the light of the last note) */
            if (ob[i].st == 3) { s |= o->out; break; }
            if (ob[i].st != 1 && ((grab && ad < 34.0f) || (ob[i].st == 0 && ad < 40.0f && ob[i].k == 0.0f && fm_fabsf(N.y - ob[i].y) < 30.0f))) { ob[i].st = 1; ob[i].t = 0.0f; ob[i].on = 0; ob[i].k = 1.0f; }
            if (ob[i].st == 1) {
                ob[i].t += dt;
                if (ob[i].on > 0 && ob[i].t < N_ON) ob[i].hx = 1.0f;
                if (ob[i].t >= (ob[i].on ? N_ON + N_GAP : 0.4f)) {
                    ob[i].t = 0.0f;
                    if (ob[i].on < t[0]) { ob[i].vy = (float)t[1 + ob[i].on]; ob[i].hx = 1.0f; note(t[1 + ob[i].on++], 0.34f); }
                    else { ob[i].st = 2; ob[i].on = 0; }
                }
            } else if (ad < 190.0f) {
                int r = ear_hears(i, t[1 + ob[i].on], hit);
                if (r == 1) { ob[i].st = 2; if (++ob[i].on >= t[0]) { ob[i].st = 3; snd(SND_SINE, 587.3f, 0.2f, 1500.0f, 0.0f); snd(SND_SINE, 880.0f, 0.14f, 1900.0f, 0.0f); snd(SND_SINE, 1174.7f, 0.08f, 2200.0f, 0.0f); } }
                else if (r < 0) { ear_wrong(i); ob[i].on = 0; }
            }
            break; }
        case O_TREE:                     /* hum into it: it keeps the sound a while */
            if (ob[i].t > 0.0f) { ob[i].t -= dt; ob[i].k += dt; if (ob[i].k > 1.1f) { ob[i].k = 0.0f; note((int)ob[i].hx, 0.16f + 0.02f * ob[i].t); } }
            else if (N.humming && fm_fabsf(dx) < 34.0f && fm_fabsf(N.y - ob[i].y) < 30.0f) { ob[i].vy += dt; if (ob[i].vy > 0.7f) { ob[i].t = 8.5f; ob[i].k = 0.0f; ob[i].vy = 0.0f; for (k = 0; k < 5; k++) if (hum_note == HUMK[k]) ob[i].hx = (float)k; } }
            else ob[i].vy = 0.0f;
            break;
        case O_TALL: tall_step(i, dt); break;
        case O_CARVE:
            if (fm_fabsf(dx) < 34.0f && fm_fabsf(N.y - ob[i].y) < 44.0f && !ob[i].on) { ob[i].on = 1; if (!(found >> o->a & 1u)) { found |= (uint16_t)(1u << o->a); carved_new = o->a; } note(2, 0.14f); note(4, 0.12f); }
            ob[i].k += ((ob[i].on ? 1.0f : 0.0f) - ob[i].k) * fm_minf(1.0f, dt * 1.6f);
            break;
        case O_WHEEL:
            if (by_him && (g_keys & K_GRAB) && ob[i].st == 0) { ob[i].t += dt * 0.9f; ob[i].k += dt * 3.0f; if (squeak > 0.12f) snd(SND_TRI, 95.0f + 30.0f * rf(), 0.14f, 45.0f, 0.0f); if (ob[i].t >= 1.0f) { ob[i].t = 0.0f; ob[i].st = 1; ob[i].on = fm_fabsf(river_y - (float)o->a) < fm_fabsf(river_y - (float)o->b); wheel_l = i; snd(SND_TRI, 65.4f, 0.4f, 700.0f, 0.0f); } }
            else { ob[i].t = 0.0f; if (!(g_keys & K_GRAB)) ob[i].st = 0; }
            if (wheel_l == i && !g_sings) {
                float to = (float)(ob[i].on ? o->b : o->a), d = to - river_y, m = 24.0f * dt;
                if (fm_fabsf(d) > 0.2f) { river_y += d > m ? m : d < -m ? -m : d; if (squeak > 0.12f) snd(SND_NOISE, 260.0f + rf() * 200.0f, 0.2f, 120.0f, 0.0f); }
            }
            break;
        case O_CHOIR: choir_step(i, dt, hit); if (ob[i].st == 3) s |= o->out; break;
        case O_MIRROR:
            if (o->in) { k = o->in - 1; ob[i].x = ob[k].x; ob[i].y = ob[k].y - CR_H - 26.0f; }           /* it stands on a crate, and he turns it from up there */
            if (grab && fm_fabsf(dx) < 27.0f && (o->in ? fm_fabsf(N.y - 26.0f - ob[i].y) < 9.0f : fm_fabsf(N.y - 26.0f - ob[i].y) < 32.0f)) { ob[i].st ^= 1; snd(SND_SINE, 1396.9f, 0.10f, 260.0f, 0.0f); snd(SND_TRI, 220.0f, 0.2f, 70.0f, 0.0f); }
            ob[i].k += ((float)ob[i].st - ob[i].k) * fm_minf(1.0f, dt * 9.0f);
            break;
        case O_BULB:
            if (ob[i].on && ob[i].k < 0.02f) { note(2, 0.12f); note(4, 0.10f); }
            ob[i].k = fm_clampf(ob[i].k + (ob[i].on ? 1.8f : -1.2f) * dt, 0.0f, 1.0f);
            if (ob[i].k > 0.6f) { s |= o->out; if (ob[i].y > RIVER_Y + 6.0f) { if (rf() < dt * 6.0f) bubble(ob[i].x + rf() * 10.0f - 5.0f, ob[i].y - 6.0f); if (fm_fabsf(dx) < 26.0f) { N.breath = fm_minf(1.0f, N.breath + dt * 0.75f); N.spent = 0; } } }
            break;
        case O_VENT:
            if (rf() < dt * 5.0f) bubble(ob[i].x + rf() * 12.0f - 6.0f, ob[i].y - 30.0f);
            if (fm_fabsf(dx) < 24.0f && N.st == N_SWIM) { N.breath = fm_minf(1.0f, N.breath + dt * 0.75f); N.spent = 0; }
            break;
        case O_BENCH:
            if (fm_fabsf(dx) < 60.0f && fm_fabsf(N.y - ob[i].y) < 30.0f && !ob[i].on) { ob[i].on = 1; snd(SND_SINE, 349.2f, 0.12f, 1600.0f, 0.0f); snd(SND_SINE, 293.7f, 0.10f, 2200.0f, 0.0f); app_say("A WORKBENCH. WEDGES, HALF MADE", "AND ODA'S TOOLS"); }
            break;
        case O_SPOOK: spook_step(i, dt); break;
        case O_CHORD: {                  /* a stone that wants all its notes in one breath */
            int m = sung(i, 190.0f);
            if (ob[i].st == 3) { s |= o->out; break; }
            for (k = 0; k < 5; k++) if ((m & ~ob[i].on & o->a) >> k & 1) snd(SND_SINE, midi_hz(77.0f + (float)HUMK[k]), 0.06f, 500.0f, 0.0f);
            ob[i].on = m;
            ob[i].k = fm_clampf(ob[i].k + ((m & o->a) == o->a ? dt * 0.8f : -dt * 0.6f), 0.0f, 1.0f);
            if (ob[i].k >= 1.0f) { ob[i].st = 3; for (k = 0; k < 5; k++) if (o->a >> k & 1) { snd(SND_SINE, midi_hz(65.0f + (float)HUMK[k]), 0.13f, 2600.0f, 0.0f); snd(SND_TRI, midi_hz(53.0f + (float)HUMK[k]), 0.10f, 2200.0f, 0.0f); } }
            break; }
        case O_MURAL: ob[i].k += ((fm_fabsf(dx) < 90.0f ? 1.0f : 0.0f) - ob[i].k) * fm_minf(1.0f, dt * 1.2f); break;
        default: break;
        }
    }
    if (squeak > 0.12f) squeak = 0.0f;
    sig_ = s;
}

/* ------------------------------------------------------------ drawing it --- */
static void deck(float x0, float x1, float y, float cx, float cy)            /* a wooden floor, hung or held */
{
    float x, w = (x1 - x0) / (float)(int)((x1 - x0) / 9.0f + 0.5f);
    limb(x0 + 2.0f - cx, y - cy + 4.8f, 1.5f, x1 - 2.0f - cx, y - cy + 4.8f, 1.5f, RGB(38, 28, 40), RGB(84, 62, 60));
    for (x = x0; x < x1 - 1.0f; x += w) limb(x + 1.4f - cx, y - cy + 1.7f, 1.7f, x + w - 1.6f - cx, y - cy + 1.7f, 1.7f, RGB(84, 60, 54), RGB(208, 156, 108));
}
static void tall_one(float x, float y, float ph, float k, int look, float d);
static void flat_fill(float x0, float x1, float y0, int idx)                 /* dark earth from y0 down */
{
    int xa = (int)fm_floorf(zx(x0) + 0.5f), xb = (int)fm_floorf(zx(x1) + 0.5f), y = (int)fm_floorf(zy(y0) + 0.5f), x;
    if (xa < 0) xa = 0;
    if (xb > SCR) xb = SCR;
    for (y = y < by0 ? by0 : y; y < by1; y++) {
        int l = y >= uw_y ? L_UPLAY : L_PLAY;
        uint16_t c = tints[l][mist_of[l][y]][idx], *o = cv_px + y * SCR;
        for (x = xa; x < xb; x++) o[x] = c;
    }
}
/* what the carvings show: a few cut lines each. Together they are the other half of the story */
static float carve_z = 1.0f;             /* how large (the Carvings page) */
/* 0 it has a face, and sleeps. 1 people hand in hand, and notes going up to it. 2 ropes, pegged down round it. 3 eyes open, and it weeps. 4 a tall one, with a
 * child in its arms. 5 houses in its shade; its breath over them. 6 one person, a hand held up; and a hand that comes down to it. 7 it has legs, and stands in the
 * sea. 8 all of it: what it is. In halves: a line from, to; or, 127 third, a dot and its size in tenths */
static const uint16_t CARVE_AT[10] = {0, 15, 55, 73, 97, 117, 149, 168, 213, 285};
static const int8_t CARVE[285][4] = {{-50,20,-42,2}, {-42,2,-28,-10}, {-28,-10,-12,-22}, {-12,-22,6,-26}, {6,-26,22,-20}, {22,-20,34,-8}, {34,-8,44,6}, {44,6,50,20}, {-22,-2,-14,2}, {-14,2,-6,-2}, {10,-2,18,2}, {18,2,26,-2}, {-6,14,0,17}, {0,17,8,14}, {-54,24,54,24}, {-50,20,-42,2}, {-42,2,-28,-10}, {-28,-10,-12,-22}, {-12,-22,6,-26}, {6,-26,22,-20}, {22,-20,34,-8}, {34,-8,44,6}, {44,6,50,20}, {-45,34,-45,42}, {-45,42,-49,48}, {-45,42,-41,48}, {-42,38,-30,38}, {-27,34,-27,42}, {-27,42,-31,48}, {-27,42,-23,48}, {-24,38,-12,38}, {-9,34,-9,42}, {-9,42,-13,48}, {-9,42,-5,48}, {-6,38,6,38}, {9,34,9,42}, {9,42,5,48}, {9,42,13,48}, {12,38,24,38}, {27,34,27,42}, {27,42,23,48}, {27,42,31,48}, {30,38,42,38}, {45,34,45,42}, {45,42,41,48}, {45,42,49,48}, {-45,30,127,17}, {-27,30,127,17}, {-9,30,127,17}, {9,30,127,17}, {27,30,127,17}, {45,30,127,17}, {-18,12,127,10}, {0,4,127,10}, {18,12,127,10}, {-50,20,-42,2}, {-42,2,-28,-10}, {-28,-10,-12,-22}, {-12,-22,6,-26}, {6,-26,22,-20}, {22,-20,34,-8}, {34,-8,44,6}, {44,6,50,20}, {-54,48,-24,-12}, {-60,48,-48,48}, {0,48,0,-22}, {-6,48,6,48}, {54,48,24,-12}, {48,48,60,48}, {-48,28,48,28}, {-24,-12,127,18}, {0,-22,127,18}, {24,-12,127,18}, {-50,20,-42,2}, {-42,2,-28,-10}, {-28,-10,-12,-22}, {-12,-22,6,-26}, {6,-26,22,-20}, {22,-20,34,-8}, {34,-8,44,6}, {44,6,50,20}, {-24,-2,-14,-8}, {-14,-8,-4,-2}, {-24,-2,-14,4}, {-14,4,-4,-2}, {8,-2,18,-8}, {18,-8,28,-2}, {8,-2,18,4}, {18,4,28,-2}, {-14,-2,127,15}, {-14,14,127,10}, {-14,24,127,12}, {-14,36,127,15}, {18,-2,127,15}, {18,14,127,10}, {18,24,127,12}, {18,36,127,15}, {0,-34,0,8}, {0,-28,-18,-16}, {-18,-16,-8,-2}, {0,-28,18,-16}, {18,-16,8,-2}, {0,8,-10,28}, {-10,28,-8,48}, {0,8,10,28}, {10,28,8,48}, {-4,-6,8,-4}, {-40,34,-40,42}, {-40,42,-44,48}, {-40,42,-36,48}, {40,34,40,42}, {40,42,36,48}, {40,42,44,48}, {0,-40,127,26}, {-7,-8,127,17}, {-40,30,127,17}, {40,30,127,17}, {-50,20,-42,2}, {-42,2,-28,-10}, {-28,-10,-12,-22}, {-12,-22,6,-26}, {6,-26,22,-20}, {22,-20,34,-8}, {34,-8,44,6}, {44,6,50,20}, {-44,38,-34,28}, {-34,28,-24,38}, {-40,38,-40,48}, {-28,38,-28,48}, {-40,48,-28,48}, {-10,38,0,28}, {0,28,10,38}, {-6,38,-6,48}, {6,38,6,48}, {-6,48,6,48}, {24,38,34,28}, {34,28,44,38}, {28,38,28,48}, {40,38,40,48}, {28,48,40,48}, {-28,12,-22,6}, {-22,6,-16,12}, {-16,12,-10,6}, {0,12,6,6}, {6,6,12,12}, {12,12,18,6}, {28,12,34,6}, {34,6,40,12}, {40,12,46,6}, {-50,20,-42,2}, {-42,2,-28,-10}, {-28,-10,-12,-22}, {-12,-22,6,-26}, {6,-26,22,-20}, {22,-20,34,-8}, {34,-8,44,6}, {44,6,50,20}, {-30,34,-30,42}, {-30,42,-34,48}, {-30,42,-26,48}, {-30,37,-18,28}, {22,2,12,18}, {12,18,-4,22}, {-4,22,-12,23}, {-4,22,-10,28}, {22,2,28,18}, {28,18,28,48}, {-30,30,127,17}, {-50,20,-42,2}, {-42,2,-28,-10}, {-28,-10,-12,-22}, {-12,-22,6,-26}, {6,-26,22,-20}, {22,-20,34,-8}, {34,-8,44,6}, {44,6,50,20}, {-36,20,-38,34}, {-28,20,-28,34}, {-12,20,-14,34}, {-4,20,-4,34}, {12,20,10,34}, {20,20,20,34}, {36,20,34,34}, {44,20,44,34}, {-50,20,50,20}, {-56,38,-48,34}, {-48,34,-40,38}, {-56,48,-48,44}, {-48,44,-40,48}, {-40,38,-32,34}, {-32,34,-24,38}, {-40,48,-32,44}, {-32,44,-24,48}, {-24,38,-16,34}, {-16,34,-8,38}, {-24,48,-16,44}, {-16,44,-8,48}, {-8,38,0,34}, {0,34,8,38}, {-8,48,0,44}, {0,44,8,48}, {8,38,16,34}, {16,34,24,38}, {8,48,16,44}, {16,44,24,48}, {24,38,32,34}, {32,34,40,38}, {24,48,32,44}, {32,44,40,48}, {40,38,48,34}, {48,34,56,38}, {40,48,48,44}, {48,44,56,48}, {-50,20,-42,2}, {-42,2,-28,-10}, {-28,-10,-12,-22}, {-12,-22,6,-26}, {6,-26,22,-20}, {22,-20,34,-8}, {34,-8,44,6}, {44,6,50,20}, {-64,48,-40,4}, {64,48,40,4}, {-28,-30,-18,-40}, {-18,-40,-8,-30}, {-24,-30,-24,-20}, {-12,-30,-12,-20}, {-24,-20,-12,-20}, {-2,-36,8,-46}, {8,-46,18,-36}, {2,-36,2,-26}, {14,-36,14,-26}, {2,-26,14,-26}, {28,-32,28,-24}, {28,-24,24,-18}, {28,-24,32,-18}, {50,20,66,8}, {66,8,72,-6}, {72,-6,66,-18}, {66,-18,52,-16}, {52,-16,44,2}, {54,-6,64,-6}, {-36,20,-38,34}, {-28,20,-28,34}, {-12,20,-14,34}, {-4,20,-4,34}, {12,20,10,34}, {20,20,20,34}, {36,20,34,34}, {44,20,44,34}, {-50,20,50,20}, {-56,38,-48,34}, {-48,34,-40,38}, {-56,48,-48,44}, {-48,44,-40,48}, {-40,38,-32,34}, {-32,34,-24,38}, {-40,48,-32,44}, {-32,44,-24,48}, {-24,38,-16,34}, {-16,34,-8,38}, {-24,48,-16,44}, {-16,44,-8,48}, {-8,38,0,34}, {0,34,8,38}, {-8,48,0,44}, {0,44,8,48}, {8,38,16,34}, {16,34,24,38}, {8,48,16,44}, {16,44,24,48}, {24,38,32,34}, {32,34,40,38}, {24,48,32,44}, {32,44,40,48}, {40,38,48,34}, {48,34,56,38}, {40,48,48,44}, {48,44,56,48}, {-64,48,127,12}, {64,48,127,12}, {28,-36,127,17}, {59,-6,127,14}, {60,4,127,10}, {60,14,127,12}};
static void carving(float x, float y, int n, float lit)
{
    uint16_t c = c565(cmix((col_t){150, 116, 60}, (col_t){255, 238, 170}, lit)), d = c565(cmix((col_t){98, 74, 40}, (col_t){236, 184, 84}, lit));
    float h = 0.5f * carve_z, r = 0.4f + 0.6f * carve_z;
    for (int i = CARVE_AT[n]; i < CARVE_AT[n + 1]; i++) {
        const int8_t *q = CARVE[i];
        if (q[2] == 127) ell(x + (float)q[0] * h, y + (float)q[1] * h, (float)q[3] * 0.1f * carve_z, (float)q[3] * 0.1f * carve_z, c, 32);
        else limb(x + (float)q[0] * h, y + (float)q[1] * h, r, x + (float)q[2] * h, y + (float)q[3] * h, r, d, c);
    }
}
static void things_draw(float cx, float cy)                                  /* all but what he can hide in */
{
    int i, k;
    for (i = 0; i < nod; i++) {          /* the ones that stand behind everything */
        float x = ob[i].x - cx, y = ob[i].y - cy;
        if (od_[i].t == O_CHOIR && x > -200.0f && x < 700.0f) { choir_draw(i, cx, cy); continue; }
        if (x < -110.0f || x > 350.0f) continue;
        if (od_[i].t == O_CARVE) {
            for (k = 0; k < 3; k++) stamp(S_STONE, x - 24.0f, y - 72.0f + 24.0f * (float)k, L_PLAY, k & 1, 0);
            stamp(S_CAP, x - 24.0f, y - 81.0f, L_PLAY, 0, 0); carve_z = 0.7f; carving(x, y - 50.0f, od_[i].a, ob[i].k); carve_z = 1.0f; if (ob[i].k > 0.05f) glow(x, y - 48.0f, 44.0f, RGB(255, 214, 120), 0.3f * ob[i].k);
        } else if (od_[i].t == O_TREE) {
            stamp(S_HOLLOW, x - 38.0f, y - 125.0f, L_PLAY, 0, 0);
            if (ob[i].t > 0.0f) { glow(x, y - 48.0f, 30.0f, RGB(255, 220, 140), 0.55f); for (k = 0; k < 22; k++) { float an = (float)k * 0.2856f, r = 10.0f + 60.0f * ob[i].k / 1.1f; ell(x + r * fm_cosf(an), y - 48.0f + r * fm_sinf(an), 0.9f, 0.9f, RGB(255, 236, 176), (uint32_t)(24.0f * (1.0f - ob[i].k / 1.1f))); } }
        } else if (od_[i].t == O_ECHO) {
            stamp(S_ECHO, x - 22.0f, y - 64.0f, L_PLAY, 0, 0);
            for (k = 0; k < 5; k++) { float yy = y - 15.0f - 10.0f * (float)k, on = ob[i].st == 3 ? 1.0f : ob[i].st == 1 && !ear[i].show ? 0.6f * ob[i].hx : (int)ob[i].vy == k ? ob[i].hx : 0.0f; ell(x, yy, 3.4f, 3.4f, c565(cmix((col_t){96, 78, 40}, (col_t){255, 238, 170}, on)), 32); if (on > 0.05f) glow(x, yy, 15.0f, RGB(255, 220, 130), 0.7f * on); }
        } else if (od_[i].t == O_CHORD) {
            stamp(S_ECHO, x - 22.0f, y - 64.0f, L_PLAY, 0, 0);
            for (k = 0; k < 5; k++) {    /* the notes it wants are gold, and large */
                float yy = y - 15.0f - 10.0f * (float)k, on = ob[i].st == 3 || (ob[i].on >> k & 1) ? 1.0f : 0.0f;
                if (!(od_[i].a >> k & 1)) { ell(x, yy, 1.5f, 1.5f, RGB(40, 58, 60), 32); continue; }
                ell(x, yy, 5.0f, 5.0f, RGB(214, 150, 50), 32); ell(x, yy, 3.7f, 3.7f, on > 0.0f ? RGB(255, 252, 224) : RGB(34, 44, 50), 32); if (on > 0.0f) glow(x, yy, 20.0f, RGB(255, 220, 130), 0.8f);
            }
            if (ob[i].k > 0.02f) glow(x, y - 34.0f, 30.0f + 40.0f * ob[i].k, RGB(255, 226, 150), 0.7f * ob[i].k);
        } else if (od_[i].t == O_RING) { ring_draw(i, x, y);
        } else if (od_[i].t == O_BELL) { bell_draw(i, x, y);
        } else if (od_[i].t == O_MURAL) mural(x, y - 50.0f, od_[i].a, ob[i].k);
        else if (od_[i].t == O_BENCH) bench_draw(x, y);
        else if (od_[i].t == O_VENT) stamp(S_TUBES, x - 22.0f, y - 48.0f, L_PLAY, 0, 0);
        else if (od_[i].t == O_WHEEL) { wheel(x, y - 24.0f, ob[i].k); glow(x, y - 24.0f, 26.0f, RGB(255, 214, 120), 0.28f); }
        else if (od_[i].t == O_LIFT) {   /* its ropes, up out of the picture */
            float w = (float)od_[i].b * 0.5f - 4.0f; limb(x - w, y - 300.0f, 0.9f, x - w, y, 0.9f, RGB(96, 78, 50), RGB(206, 180, 122)); limb(x + w, y - 300.0f, 0.9f, x + w, y, 0.9f, RGB(96, 78, 50), RGB(206, 180, 122));
        }
    }
    for (i = 0; i < nod; i++) if (od_[i].t == O_DOOR) {
        float x = ob[i].x - cx, y0 = door_low(i) - (float)od_[i].a - cy, y1 = door_low(i) - cy, s = 0.0f;
        if (x < -100.0f || x > 340.0f) continue;
        if (ob[i].t > 0.0f) { float r = 3.0f * fm_fabsf(fm_sinf(ob[i].t * 14.0f)); y0 -= r; y1 -= r; }
        limb(x, y0 + 9.0f, 10.0f, x, y1 - 10.0f, 10.0f, RGB(38, 58, 62), RGB(126, 150, 132));
        for (k = 1; (float)k * 22.0f < (float)od_[i].a - 8.0f; k++) limb(x - 8.0f, y0 + (float)k * 22.0f, 0.8f, x + 8.0f, y0 + (float)k * 22.0f, 0.8f, RGB(20, 34, 40), RGB(20, 34, 40));
        s = (y0 + y1) * 0.5f; limb(x, s - 9.0f, 1.3f, x, s + 9.0f, 1.3f, RGB(186, 122, 40), RGB(255, 224, 132)); ell(x, s, 3.4f, 3.4f, RGB(255, 210, 110), 32);
    }
    for (i = 0; i < nbx; i++) {
        float x = (float)bx_[i].x - cx, y = (float)bx_[i].y - cy;
        if (x + (float)bx_[i].w < -70.0f || x > 310.0f || place == 14) continue;                 /* (the cave draws its own) */
        if (bx_[i].kind == B_DECK) deck((float)bx_[i].x, (float)(bx_[i].x + bx_[i].w), (float)bx_[i].y, cx, cy);
        else { wall((float)bx_[i].x, (float)bx_[i].y, bx_[i].w / 48, bx_[i].h / 24, cx, cy); for (k = 0; k < bx_[i].w / 48; k++) stamp(S_CAP, x + 48.0f * (float)k, y - 9.0f, L_PLAY, k & 1, 0); }
    }
    for (i = 0; i < nod; i++) {
        float x = ob[i].x - cx, y = ob[i].y - cy;
        if (x < -110.0f || x > 350.0f) continue;
        switch (od_[i].t) {
        case O_LIFT: { float w = (float)od_[i].b * 0.5f, r = ob[i].t > 0.0f ? 3.0f * fm_fabsf(fm_sinf(ob[i].t * 14.0f)) : 0.0f; y += r; deck(ob[i].x - w, ob[i].x + w, ob[i].y + r, cx, cy); limb(x - w + 3.0f, y + 3.0f, 1.6f, x + w - 3.0f, y + 3.0f, 1.6f, RGB(180, 116, 34), RGB(255, 222, 128)); break; }
        case O_PLATE: { float dn = 2.4f * ob[i].k; if (od_[i].b) dn = 3.6f - dn; limb(x - 17.0f, y - 1.6f + dn, 2.0f, x + 17.0f, y - 1.6f + dn, 2.0f, RGB(176, 112, 32), RGB(255, 226, 140)); glow(x, y - 4.0f, 26.0f, RGB(255, 214, 120), 0.14f + 0.5f * ob[i].k); break; }
        case O_LEVER: { float a = -0.7f + 1.4f * ob[i].k; limb(x - 5.0f, y - 2.0f, 2.6f, x + 5.0f, y - 2.0f, 2.6f, RGB(48, 56, 58), RGB(160, 176, 150)); limb(x, y - 3.0f, 1.5f, x + 19.0f * fm_sinf(a), y - 3.0f - 19.0f * fm_cosf(a), 1.3f, RGB(92, 66, 44), RGB(214, 168, 104)); ell(x + 20.0f * fm_sinf(a), y - 3.0f - 20.0f * fm_cosf(a), 3.2f, 3.2f, RGB(255, 208, 104), 32); glow(x, y - 14.0f, 22.0f, RGB(255, 214, 120), 0.25f); break; }
        case O_CRATE: stamp(S_CRATE, x - 19.0f, y - 35.0f, L_PLAY, 0, 0); break;
        case O_MIRROR: mirror_draw(i, x, y); break;
        case O_TALL: tall_one(x, y, ob[i].k, 0.05f, ob[i].st == 3 ? 3 : ob[i].st != 0, ob[i].vx > 0.0f ? 1.0f : -1.0f); break;
        default: break;
        }
    }
    echo_draw(cx, cy);
    if (peek.t > 0.0f) {                 /* the spark, and where it went */
        float tx = ob[peek.k].x, ty = od_[peek.k].t == O_DOOR ? door_low(peek.k) - (float)od_[peek.k].a * 0.5f : ob[peek.k].y;
        for (int n = 0; n < 6 && peek.t < PEEK_GO + 0.2f; n++) {
            float q = fm_clampf((peek.t - 0.035f * (float)n) / PEEK_GO, 0.0f, 1.0f), px, py;
            q = q * q * (3.0f - 2.0f * q); px = peek.x0 + (tx - peek.x0) * q - cx; py = peek.y0 + (ty - peek.y0) * q - 136.0f * q * (1.0f - q) - cy;
            if (px < -60.0f || px > 300.0f) continue;
            ell(px, py, 2.6f - 0.35f * (float)n, 2.6f - 0.35f * (float)n, RGB(255, 232, 160), (uint32_t)(32 - 5 * n)); if (!n) glow(px, py, 20.0f, RGB(255, 214, 120), 0.6f);
        }
        if (peek.t > PEEK_GO && tx - cx > -60.0f && tx - cx < 300.0f) glow(tx - cx, ty - cy, 40.0f, RGB(255, 214, 120), 0.5f * fm_minf(1.0f, (PEEK_T - peek.t) * 0.5f));
    }
}
static void lake_lights(float cx, float cy)                                 /* over the dark: the beams, and what they woke */
{
    if (nray) rays_draw(cx, cy);
    for (int i = 0; i < nod; i++) if (od_[i].t == O_BULB && ob[i].x > cx - 90.0f && ob[i].x < cx + 330.0f) bulb_draw(i, ob[i].x - cx, ob[i].y - cy);
}
/* where he can hide: taller than any fern that only grows there, dark inside, and gold in it, like all he can use */
static void hides_back(float cx, float cy)
{
    for (int i = 0; i < nod; i++) if (od_[i].t == O_HIDE && ob[i].x > cx - 90.0f && ob[i].x < cx + 330.0f) {
        float x = ob[i].x - cx, y = ob[i].y - cy;
        sway_t w = {2.0f, ob[i].x + 1.0f, 0, 0.0f};
        ell(x, y - 8.0f, 33.0f, 14.0f, RGB(12, 40, 32), 18); ell(x, y - 8.0f, 26.0f, 11.0f, RGB(4, 14, 16), 26);
        stamp(S_FERN, x - 47.0f, y - 38.0f, L_PLAY, 0, &w); stamp(S_FERN, x - 5.0f, y - 39.0f, L_PLAY, 1, &w); stamp(S_FERN2, x - 20.0f, y - 34.0f, L_PLAY, 1, &w);
    }
}
static void hides_draw(float cx, float cy)
{
    int in = hidden();
    for (int i = 0; i < nod; i++) if (od_[i].t == O_HIDE && ob[i].x > cx - 90.0f && ob[i].x < cx + 330.0f) {
        static const int8_t BUD[8][2] = {{-38, -25}, {-27, -37}, {-15, -27}, {-5, -41}, {7, -30}, {17, -40}, {28, -28}, {39, -32}};
        float x = ob[i].x - cx, y = ob[i].y - cy, ad = fm_fabsf(N.x - ob[i].x);
        int here = in && ad < 40.0f;
        sway_t w = {here ? 1.2f : ad < 40.0f ? 4.0f : 2.0f, ob[i].x, 0, 0.0f};
        stamp(S_BROAD, x - 52.0f, y - 38.0f, L_PLAY, 0, &w); stamp(S_FERN, x - 6.0f, y - 30.0f, L_PLAY, 1, &w); stamp(S_FERN, x - 46.0f, y - 28.0f, L_PLAY, 0, &w); stamp(S_FERN2, x + 6.0f, y - 20.0f, L_PLAY, 0, &w);
        for (int k = 0; k < 8; k++) {
            float bx = x + (float)BUD[k][0] + 1.6f * fm_sinf(draw_t * 1.3f + (float)k * 1.7f + ob[i].x), by = y + (float)BUD[k][1];
            limb(x + (float)BUD[k][0] * 0.6f, y - 8.0f, 0.7f, bx, by, 0.6f, RGB(34, 92, 44), RGB(110, 176, 70));
            limb(bx - 0.8f, by - 1.2f, 1.7f, bx + 0.8f, by + 0.8f, 1.6f, RGB(222, 146, 40), RGB(255, 232, 150));
            if (!here) glow(bx, by, 7.0f, RGB(255, 214, 120), 0.35f + 0.15f * fm_sinf(draw_t * 2.0f + (float)k));
        }
    }
}
