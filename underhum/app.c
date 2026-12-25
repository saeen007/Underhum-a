/* SPDX-License-Identifier: GPL-3.0-or-later
 * UNDERHUM for the M-VAVE FM-1: a boy, a valley, and the song that stopped. This is its first scene, the jungle.
 * Part of the unity build (device/unity.c, host/plat_host.c), after the platform: gfx.c and announce.c are in scope.
 * art.h (tools/make_art.py) the painted stamps and the ground; draw.h layers, light and water; nilo.h the boy; sound.h the score. */
#include "fastmath.h"
#include "art.h"
#include "sound.h"
#include "draw.h"

static uint32_t rnd_s = 0x2545F491u;
static uint32_t rnd(void) { rnd_s ^= rnd_s << 13; rnd_s ^= rnd_s >> 17; rnd_s ^= rnd_s << 5; return rnd_s; }
static float rf(void) { return (float)(rnd() >> 8) * (1.0f / 16777216.0f); }   /* 0..1 */

#define POOL0_X0 318.0f
#define POOL0_X1 576.0f
#define POOL0_Y 234.0f
#define POOL1_X0 1319.0f
#define POOL1_X1 1482.0f
#define POOL1_Y 254.0f
#define POOL2_X0 1799.0f
#define POOL2_X1 1967.0f
#define VOICE_X 2170.0f
#include "nilo.h"

/* ================================================================ the scene === */
typedef struct { uint8_t id; int16_t x, y; uint8_t flip, sway; } put_t;      /* sway: pixels at its free end; +100: it hangs */
static const put_t FAR_[] = {
    {S_CROWN, -40, -26, 0, 0}, {S_THIN, 22, 4, 0, 0}, {S_CROWN, 40, -34, 1, 0}, {S_THIN, 92, -8, 1, 0}, {S_CLIFF, 214, 34, 0, 0}, {S_THIN, 176, 0, 0, 0}, {S_CROWN, 150, -38, 0, 0},
    {S_THIN, 292, -4, 1, 0}, {S_CROWN, 262, -30, 1, 0}, {S_THIN, 352, 6, 0, 0}, {S_CROWN, 350, -36, 0, 0}, {S_THIN, 420, -6, 1, 0}, {S_CROWN, 446, -28, 1, 0}, {S_THIN, 498, 2, 0, 0}, {S_CROWN, 540, -34, 0, 0}, {S_THIN, 590, -4, 1, 0}, {S_CROWN, 640, -30, 1, 0},
    {S_BANK, -20, 160, 0, 0}, {S_BANK, 170, 164, 1, 0}, {S_BANK, 350, 158, 0, 0}, {S_BANK, 520, 164, 1, 0}, {S_BANK, 640, 160, 0, 0}};
static const put_t MID_[] = {
    {S_GIANT, 34, -44, 0, 0}, {S_ELDER, 186, -40, 0, 0}, {S_GIANT, 316, -46, 1, 0}, {S_ELDER, 470, -44, 1, 0}, {S_GIANT, 560, -40, 0, 0}, {S_ELDER, 716, -48, 0, 0}, {S_GIANT, 850, -44, 1, 0}, {S_ELDER, 960, -46, 1, 0}, {S_GIANT, 1080, -44, 0, 0},
    {S_BOUGH, -60, -50, 0, 2}, {S_BOUGH, 90, -66, 1, 2}, {S_BOUGH, 268, -56, 0, 2}, {S_BOUGH, 424, -62, 1, 2}, {S_BOUGH, 560, -58, 0, 2}, {S_BOUGH, 740, -64, 1, 2}, {S_BOUGH, 880, -56, 0, 2}, {S_BOUGH, 1040, -62, 1, 2},
    {S_BANK, -30, 178, 0, 0}, {S_BROAD, 128, 160, 0, 2}, {S_BANK, 160, 184, 1, 0}, {S_BANK, 346, 180, 0, 0}, {S_FERN, 330, 164, 0, 2}, {S_BANK, 530, 176, 1, 0}, {S_BROAD, 640, 150, 1, 2}, {S_BANK, 716, 172, 0, 0}, {S_BANK, 900, 176, 1, 0}, {S_BROAD, 1010, 156, 0, 2}, {S_BANK, 1080, 180, 0, 0}};
static const put_t BACK_[] = {                                               /* behind the ground he walks on */
    {S_ELDER, -30, -60, 0, 0}, {S_BROAD, 84, 184, 0, 2}, {S_FERN, 30, 192, 0, 2}, {S_BELLS, 216, 110, 0, 1}, {S_REEDS, 300, 186, 0, 2}, {S_REEDS, 556, 184, 1, 2}, {S_REEDS, 578, 188, 0, 2},
    {S_GIANT, 742, -122, 1, 0}, {S_FERN, 654, 136, 1, 2}, {S_BROAD, 690, 124, 0, 2}, {S_FERN2, 866, 146, 0, 2},
    {S_FERN, 912, 194, 0, 2}, {S_BROAD, 1040, 184, 1, 2}, {S_ELDER, 1070, -60, 1, 0}, {S_FERN2, 1140, 206, 0, 2}, {S_BELLS, 1206, 6, 0, 1}, {S_FERN, 1282, 88, 1, 2},
    {S_REEDS, 1492, 80, 0, 2}, {S_BROAD, 1520, 84, 0, 2}, {S_FERN2, 1598, 104, 1, 2}, {S_ELDER, 1660, -261, 1, 0}, {S_FERN, 1690, -1, 0, 2}, {S_BROAD, 1744, -13, 1, 2},
    {S_REEDS, 1974, 80, 1, 2}, {S_FERN, 2060, 94, 1, 2}, {S_GIANT, 2250, -170, 0, 0}, {S_BROAD, 2236, 82, 1, 2}};
static const put_t FRONT_[] = {                                              /* just in front of him: low things only */
    {S_MEADOW, 8, 213, 0, 1}, {S_GRASS, 120, 216, 0, 1}, {S_MEADOW, 176, 206, 1, 1}, {S_GRASS, 252, 218, 1, 1}, {S_FERN2, 282, 216, 0, 2}, {S_MEADOW, 592, 213, 0, 1}, {S_GRASS, 660, 159, 0, 1}, {S_MEADOW, 700, 156, 1, 1},
    {S_GRASS, 868, 157, 1, 1}, {S_MEADOW, 1020, 216, 0, 1}, {S_GRASS, 1090, 218, 0, 1}, {S_MEADOW, 1240, 108, 0, 1}, {S_GRASS, 1500, 118, 0, 1}, {S_MEADOW, 1556, 115, 1, 1}, {S_GRASS, 1600, 116, 0, 1}, {S_MEADOW, 1650, 19, 0, 1}, {S_GRASS, 1744, 21, 1, 1}, {S_GRASS, 1984, 118, 0, 1}, {S_MEADOW, 2050, 115, 1, 1}, {S_GRASS, 2090, 116, 0, 1}, {S_MEADOW, 2222, 114, 0, 1}};
static const put_t NEAR_[] = {
    {S_NEARLEAF, -10, -16, 0, 103}, {S_NEARFROND, 330, 256, 1, 3}, {S_NEARTRUNK, 640, -40, 0, 0}, {S_NEARTRUNK, 640, 288, 0, 0}, {S_NEARLEAF, 800, -30, 1, 103}, {S_NEARFROND, 1010, 262, 0, 3}, {S_NEARLEAF, 1190, -84, 0, 103},
    {S_NEARTRUNK, 950, -60, 1, 0}, {S_NEARTRUNK, 950, 268, 1, 0}, {S_NEARFROND, 1520, 262, 1, 3}, {S_NEARLEAF, 1800, -88, 1, 103}, {S_NEARFROND, 1980, 104, 0, 3}, {S_NEARLEAF, 2110, -88, 0, 103}, {S_NEARTRUNK, 2235, -140, 0, 0}, {S_NEARTRUNK, 2235, 188, 0, 0}, {S_NEARFROND, 2620, 40, 0, 3}, {S_NEARLEAF, 2790, -152, 1, 103}, {S_NEARFROND, 2960, 90, 1, 3}, {S_NEARLEAF, 3260, -130, 1, 103}};

enum { ST_TITLE, ST_PLAY, ST_PAUSE };
#define NMOTE 26
static struct {
    int st, hits, spoken_hint, voice, talls;                                 /* voice: 0 still jammed, 1 it sings */
    uint32_t btn, keys, hit_b, hit_k, last, frame_at, us_draw, us_frame, tap_at[2];
    int tap_key, running, numbers;
    int go, twist, clicks, spent, hop, with; /* go: -2 run left .. 0 still .. 2 run right. This twist's way and its clicks so far */
    float kn_ago;                        /* since the knob's last click */
    float t, camx, camy, panx, pany, fade, gone, wedge, ribbon, done_t, tall_x, tall_v, tall_stop, hum_t, ring[3], ringx, ringy;
    float mx[NMOTE], my[NMOTE], mz[NMOTE];
    float sx, sy;                        /* where he is put back */
    char msg[2][40], spoken[80];
    uint32_t msg_until;
} g;

static void put(char *d, uint32_t room, const char *s)
{
    uint32_t i = 0;
    while (d[i]) i++;
    for (; *s && i + 1u < room; i++) d[i] = *s++;
    d[i] = 0;
}
static char *num(char *d, uint32_t v)
{
    char t[10];
    int n = 0;
    do t[n++] = (char)('0' + v % 10u); while ((v /= 10u) && n < 9);
    while (n) *d++ = t[--n];
    *d = 0;
    return d;
}
void app_say(const char *a, const char *b)
{
    g.msg[0][0] = g.msg[1][0] = g.spoken[0] = 0;
    put(g.msg[0], sizeof g.msg[0], a ? a : "");
    put(g.msg[1], sizeof g.msg[1], b ? b : "");
    g.msg_until = plat_ms() + 4200u;
    put(g.spoken, sizeof g.spoken, g.msg[0]); put(g.spoken, sizeof g.spoken, " "); put(g.spoken, sizeof g.spoken, g.msg[1]);
    if (ann_on()) ann_say(g.spoken, 0, ANN_NOW);
}

/* ================================================================== input === */
/* the left hand: SELECT. A twist sends him off, a second one makes him run, a twist back stops him. The right hand: the three highest white keys, duck,
 * grab and jump. In the middle, his voice: D F G A C. (Three low white keys walk and duck too, for whoever likes keys) */
#define K_LEFT (1u << 0)
#define K_DUCK (1u << 23 | 1u << 2)
#define K_RIGHT (1u << 4)
#define K_RUN (1u << 1 | 1u << 3 | 1u << 5)
#define K_GRAB (1u << 24)
#define K_JUMP (1u << 26)
#define K_HUM (1u << 9 | 1u << 12 | 1u << 14 | 1u << 16 | 1u << 19)

static void poll(void)                   /* the panel, more than once a frame: a quick press is never missed */
{
    uint32_t b = plat_buttons(), k = plat_keys();
    g.hit_b |= b & ~g.btn; g.hit_k |= k & ~g.keys;
    g.btn = b; g.keys = k;
}
void app_input_only(void) { poll(); }

static void begin(void)
{
    nilo_put(52.0f, ground(52.0f), 1);
    wood.x = 985.0f; wood.y = ground(985.0f);
    pods[0].open = pods[1].open = 0.0f;
    on_rope = was_rope = -1; for (int k = 0; k < NROPE; k++) ropes[k].a = ropes[k].w = ropes[k].tail = ropes[k].tw = 0.0f;
    g.go = g.twist = g.clicks = g.spent = g.hop = g.with = 0; g.sx = 52.0f; g.voice = 0; g.wedge = g.ribbon = g.done_t = 0.0f; g.fade = 1.0f; g.gone = 0.0f; g.spoken_hint = 0; horn_on = 0;
    g.tall_x = 250.0f; g.tall_v = 5.0f; g.camx = 0.0f; g.camy = 60.0f;
}

static void lift_wedge(void)
{
    g.voice = 1; horn_on = 1; g.done_t = 0.0f;
    snd(SND_NOISE, 700.0f, 0.4f, 90.0f, 0.0f); snd(SND_TRI, 146.8f, 0.3f, 900.0f, 0.0f); snd(SND_SINE, 293.7f, 0.25f, 1600.0f, 0.0f); snd(SND_SINE, 440.0f, 0.16f, 2200.0f, 0.0f);
}

/* the knob: clicks close together are one twist. Standing: a twist walks him that way and he keeps walking. Walking: another
 * twist the same way runs, a twist back stops him (a long one turns him round). On a vine: a twist leans him into one swing */
static void knob(float dt, int32_t d)
{
    int way = d > 0 ? 1 : -1, n = d > 0 ? (int)d : -(int)d, fresh;
    g.kn_ago += dt;
    if (N.st == N_ROPE) {                /* a lean lasts until the swing turns */
        float w = ropes[on_rope].w;
        if (d) { g.go = way; g.with = 0; }
        if (g.go && (float)g.go * w > 0.12f) g.with = 1;
        if (g.go && g.with && (float)g.go * w < 0.02f) g.go = g.with = 0;
        g.kn_ago = d ? 0.0f : g.kn_ago; g.twist = d ? way : g.twist; g.clicks = 99;
        return;
    }
    if (!d) return;
    fresh = way != g.twist || g.kn_ago > 0.28f;
    g.kn_ago = 0.0f; g.twist = way;
    if (fresh) { g.clicks = 0; g.spent = 0; }
    g.clicks += n;
    if (fresh) {
        if (!g.go) g.go = way;
        else if (g.go * way > 0) g.go = 2 * way;
        else { g.go = 0; g.spent = 1; }
    } else if (g.spent && g.clicks >= 7) { g.go = way; g.spent = 0; }        /* back, and on turning: round he goes */
    else if (!g.spent && g.clicks >= 11 && g.go) g.go = 2 * way;             /* one long quick turn runs at once */
}

static void play(float dt, uint32_t hit)
{
    static const uint8_t HUMK[5] = {9, 12, 14, 16, 19};
    int mv = ((g.keys & K_RIGHT) ? 1 : 0) - ((g.keys & K_LEFT) ? 1 : 0), i, note = -1, jump = (hit & K_JUMP) != 0;
    uint32_t now = plat_ms();
    float left = dt;
    for (i = 0; i < 2; i++) {            /* a second quick tap runs */
        uint32_t k = i ? K_RIGHT : K_LEFT;
        if (hit & k) { if (g.tap_key == i && now - g.tap_at[i] < 330u) g.running = 1; g.tap_key = i; g.tap_at[i] = now; }
    }
    if (!mv) { if (now - g.tap_at[g.tap_key] > 330u) g.running = 0; }
    if (mv) g.go = 0;
    if (g.gone > 0.0f) g.go = g.hop = 0;
    if (g.hop && N.st == N_GROUND) g.go = g.hop = 0;                         /* down from a vine: he waits for you */
    if (!mv && g.go) mv = g.go > 0 ? 1 : -1;
    if (!g.voice && fm_fabsf(N.x - (VOICE_X - 34.0f)) < 26.0f && (g.keys & K_GRAB) && N.st == N_GROUND) { mv = 0; g.go = 0; }
    for (i = 0; i < 5; i++) if (g.keys >> HUMK[i] & 1u) note = HUMK[i];
    if (g.gone > 0.0f) { mv = 0; jump = 0; note = -1; }
    N.humming = note >= 0;
    hum_note = note;
    {                                    /* a jump pressed a moment before he lands still counts */
        static float early;
        early = jump ? 0.13f : early - dt;
        if (early > 0.0f && N.st == N_GROUND) jump = 1;
        if (jump && N.st == N_GROUND) early = 0.0f;
    }
    int was_st = N.st;
    while (left > 1e-4f) {
        float s = left > 0.0125f ? 0.0125f : left;
        if (N.st != N_GONE) nilo_step(s, mv, g.running || g.go == 2 || g.go == -2 || (g.keys & K_RUN), (g.keys & K_DUCK) != 0, jump, (g.keys & K_GRAB) != 0);
        jump = 0; left -= s;
    }
    if (N.st == N_ROPE && was_st != N_ROPE) { g.with = 0; if (on_rope == 0 || was_st == N_GROUND) g.go = 0; else g.go = N.dir; }
    if (was_st == N_ROPE && N.st == N_AIR) { g.go = N.dir; g.hop = 1; }
    ropes_step(dt);
    if (N.vx * (float)N.dir < 0.0f && N.st == N_GROUND && mv) N.vx *= 0.7f;
    /* footsteps */
    {
        static int was;
        int ph = (int)(N.phase * 2.0f + 1000.0f);
        if (ph != was && N.st == N_GROUND && fm_fabsf(N.vx) > 14.0f) snd(SND_NOISE, N.wade ? 2300.0f + rf() * 900.0f : 700.0f + rf() * 380.0f, N.ducked ? 0.03f : N.wade ? 0.09f : N.run ? 0.08f : 0.05f, N.wade ? 60.0f : 22.0f, N.wade ? -2600.0f : 0.0f);
        was = ph;
    }
    /* the hum: rings of it, and what it wakes */
    if (N.humming) {
        g.hum_t += dt;
        for (i = 0; i < 3; i++) { g.ring[i] += dt * 0.75f; if (g.ring[i] > 1.0f) g.ring[i] -= 1.0f; }
        g.ringx = N.x; g.ringy = N.y - 26.0f;
        g.tall_stop = 2.5f;
    } else g.hum_t = fm_maxf(0.0f, g.hum_t - dt * 3.0f);
    for (i = 0; i < 2; i++) {
        float d = fm_fabsf(N.x - pods[i].x);
        if (N.humming && d < 175.0f && g.hum_t > 0.25f) {
            if (pods[i].hold <= 0.0f && pods[i].open < 0.5f) { snd(SND_SINE, i ? 698.5f : 587.3f, 0.10f, 420.0f, 0.0f); snd(SND_SINE, i ? 1046.5f : 880.0f, 0.06f, 520.0f, 0.0f); }
            pods[i].hold = 4.5f;
        }
        pods[i].hold -= dt;
        pods[i].open = fm_clampf(pods[i].open + (pods[i].hold > 0.0f ? 2.4f : -0.9f) * dt, 0.0f, 1.0f);
    }
    /* the last safe place; the deep water puts him back there */
    if (N.st == N_GROUND && !N.on_pod && !N.wade) {
        if (N.x > 1190.0f && N.x < 1290.0f) g.sx = 1262.0f;
        else if (N.x > 1980.0f) g.sx = 2000.0f;
        else if (N.x > 1650.0f) g.sx = 1724.0f;
        else if (N.x > 1500.0f) g.sx = 1540.0f;
        else if (N.x < 1180.0f) g.sx = 52.0f;
    }
    if (N.st == N_AIR && N.y > POOL1_Y + 12.0f && g.gone <= 0.0f) {
        g.gone = 0.01f; N.st = N_GONE;
        for (i = 0; i < 3; i++) snd(SND_NOISE, 2600.0f - 700.0f * (float)i, 0.28f, 90.0f + 90.0f * (float)i, -3000.0f);
        snd(SND_SINE, 220.0f, 0.12f, 900.0f, -60.0f);
    }
    if (g.gone > 0.0f) {
        g.gone += dt;
        g.fade = fm_clampf(g.gone * 1.6f - 0.5f, 0.0f, 1.0f);
        if (g.gone > 1.9f) {             /* somebody tall put him down here. Leaves, and he wakes */
            g.gone = 0.0f; nilo_put(g.sx, ground(g.sx), 1); N.land = 2.6f; N.idle = 0.0f; on_rope = -1; g.talls = 1; g.tall_x = g.sx * 0.45f + 120.0f; g.tall_v = 11.0f; g.tall_stop = 0.0f;
            snd(SND_SINE, 293.7f, 0.10f, 700.0f, 0.0f); snd(SND_SINE, 349.2f, 0.07f, 1500.0f, 0.0f);
        }
    } else g.fade = fm_maxf(0.0f, g.fade - dt * 0.8f);
    /* the Voice, and the wedge in it */
    if (!g.voice && fm_fabsf(N.x - (VOICE_X - 34.0f)) < 26.0f && (g.keys & K_GRAB) && N.st == N_GROUND) {
        static float cr;
        g.wedge += dt * 0.55f; N.dir = 1; cr += dt;
        if (cr > 0.16f) { cr = 0.0f; snd(SND_TRI, 90.0f + rf() * 50.0f + g.wedge * 60.0f, 0.12f, 50.0f, 0.0f); }
        if (g.wedge >= 1.0f) lift_wedge();
    } else if (!g.voice) g.wedge = fm_maxf(0.0f, g.wedge - dt * 0.5f);
    if (g.voice) {
        g.done_t += dt; g.ribbon = fm_minf(1.0f, g.ribbon + dt * 0.22f);
        if (g.done_t > 7.0f && g.done_t - dt <= 7.0f) app_say("THE FIRST VOICE SINGS", "END OF THE TEST SCENE");
        if (g.done_t > 9.0f) horn_on = 0;
    }
    /* a word of help the first time it is needed */
    {
#ifdef PLAT_WEB
        static const struct { float x; const char *a, *b; } H[] = {
            {60, "LEFT AND RIGHT: WALK", "TAP TWICE TO RUN"}, {262, "SPACE, OR THE JUMP BUTTON", "JUMP"}, {606, "JUMP AT THE LEDGE", "KEEP GOING: HE CLIMBS UP"}, {690, "HOLD DOWN, OR DUCK", "CRAWL UNDER"},
            {940, "HOLD X, OR GRAB", "PUSH OR PULL THE LOG"}, {1258, "HOLD 1 TO 5, OR D F G A C", "HUM TO THE FLOWERS"}, {1530, "AT THE VINE, HOLD X OR GRAB", "CLIMB UP, THEN JUMP OFF"}, {1650, "JUMP TO THE VINE: SWING", "LEFT, RIGHT, THEN JUMP"}, {2104, "HOLD X, OR GRAB", "PULL THE WEDGE OUT"}};
#else
        static const struct { float x; const char *a, *b; } H[] = {
            {60, "TWIST SELECT: WALK. AGAIN: RUN", "TWIST IT BACK: STOP"}, {262, "HIGHEST WHITE KEY", "JUMP"}, {606, "JUMP AT THE LEDGE", "KEEP GOING: HE CLIMBS UP"}, {690, "HOLD THE THIRD WHITE KEY", "FROM THE RIGHT: DUCK"},
            {940, "HOLD THE KEY NEXT TO JUMP", "AND TWIST: MOVE THE LOG"}, {1258, "KEYS IN THE MIDDLE", "HUM TO THE FLOWERS"}, {1530, "AT THE VINE, HOLD THE KEY", "NEXT TO JUMP: CLIMB UP"}, {1650, "SWING: TWIST SELECT WITH IT", "BACK, FORTH, THEN JUMP"}, {2104, "HOLD THE KEY NEXT TO JUMP", "PULL THE WEDGE OUT"}};
#endif
        if (g.spoken_hint < 9 && N.x > H[g.spoken_hint].x && N.st != N_GONE) { app_say(H[g.spoken_hint].a, H[g.spoken_hint].b); g.spoken_hint++; }
    }
}

static void input(float dt)
{
    uint32_t b, k;
    int32_t d;
    poll();
    b = g.hit_b; k = g.hit_k; g.hit_b = g.hit_k = 0;
    if (b >> B_PLAY & 1u) {
        if (g.st == ST_TITLE) { begin(); g.st = ST_PLAY; }
        else { g.st = g.st == ST_PLAY ? ST_PAUSE : ST_PLAY; hum_note = -1; }
    }
    if ((b >> B_HOME & 1u) && g.st != ST_TITLE) { begin(); g.st = ST_TITLE; g.msg_until = 0; hum_note = -1; }
    d = plat_enc(EN_SELECT); if (g.st == ST_PLAY) knob(dt, d);
    d = plat_enc(EN_K2); if (d) g.panx = fm_clampf(g.panx + (float)d * 9.0f, -90.0f, 90.0f);
    d = plat_enc(EN_K1); if (d) g.pany = fm_clampf(g.pany - (float)d * 7.0f, -60.0f, 40.0f);
    d = plat_enc(EN_PRESET); if (d) g.numbers = d > 0;
    (void)plat_enc(EN_K3); (void)plat_enc(EN_K4); (void)plat_enc(EN_ALGO);
    if (g.st == ST_PLAY) play(dt, k);
}

/* ================================================================ the world === */
static void camera(float dt)
{
    float tx, ty, a = fm_minf(1.0f, dt * 2.6f);
    if (g.st == ST_TITLE) { tx = 236.0f + 60.0f * fm_sinf(g.t * 0.11f); ty = 60.0f; g.camx = tx; g.camy = ty; return; }
    if (N.vx > 8.0f || N.vx < -8.0f) { g.panx *= 1.0f - fm_minf(1.0f, dt * 2.0f); g.pany *= 1.0f - fm_minf(1.0f, dt * 2.0f); }
    N.look = g.panx * (float)N.dir * (1.0f / 60.0f);
    tx = N.x - 112.0f + (float)N.dir * 16.0f + N.vx * 0.22f + g.panx;
    if (N.st == N_ROPE) tx = ropes[on_rope].x - 112.0f + (N.x - ropes[on_rope].x) * 0.35f + (float)N.dir * 14.0f + g.panx;
    ty = (N.st == N_AIR ? fm_minf(N.y, g.camy + 190.0f) : N.y) - 168.0f + g.pany;
    if (g.voice) { ty -= 26.0f * fm_minf(1.0f, g.done_t * 0.5f); }
    if (N.st == N_GONE) { tx = g.camx; ty = g.camy; }
    tx = fm_clampf(tx, 0.0f, (float)(WORLD_W - SCR)); ty = fm_clampf(ty, -96.0f, 62.0f);
    if (fm_fabsf(tx - g.camx) > 260.0f) { g.camx = tx; g.camy = ty; }
    g.camx += (tx - g.camx) * a; g.camy += (ty - g.camy) * a * 0.9f;
}

static void motes(float dt)
{
    for (int i = 0; i < NMOTE; i++) {
        g.mx[i] += (7.0f + 6.0f * fm_sinf(g.t * 0.5f + (float)i)) * dt; g.my[i] += (4.0f + 5.0f * fm_sinf(g.t * 0.8f + (float)i * 2.1f)) * dt;
        if (g.mx[i] > 300.0f) g.mx[i] -= 300.0f;
        if (g.my[i] > 230.0f) g.my[i] -= 230.0f;
    }
}

static void many(const put_t *p, int n, int layer)
{
    float ox = g.camx * PAR[layer], oy = g.camy * PAR[layer];
    for (; n--; p++) {
        sway_t w = {(float)(p->sway % 100u), (float)p->x * 0.7f, p->sway >= 100u, 0.0f};
        stamp(p->id, (int)((float)p->x - ox + 4096.5f) - 4096, (int)((float)p->y - oy + 4096.5f) - 4096, layer, p->flip, p->sway ? &w : 0);
    }
}
#define MANY(a, l) many(a, (int)(sizeof a / sizeof a[0]), l)

/* one of the Tall Ones: a hundred and more pixels of leg, and one pale light */
static void tall_one(float x, float y, float ph, float k, int look)
{
    uint16_t c = c565(cmix((col_t){6, 20, 30}, (col_t){34, 96, 80}, k)), e = c565(cmix((col_t){24, 60, 66}, (col_t){60, 126, 100}, k));
    float bob = fm_sinf(ph * 12.566f) * 1.5f, hy = y - 74.0f + bob;
    for (int i = 0; i < 3; i++) {
        float fx, fy, kx, ky;
        gait(ph + (float)i * 0.333f, 15.0f, 9.0f, &fx, &fy);
        fx += (float)(i - 1) * 5.0f;
        joint(x + (float)(i - 1) * 2.0f, hy, x + fx, y + fy, 40.0f, i == 1 ? 1.0f : -1.0f, &kx, &ky);
        limb(x + (float)(i - 1) * 2.0f, hy, 2.2f, kx, ky, 1.6f, c, e); limb(kx, ky, 1.6f, x + fx, y + fy, 1.1f, c, e);
    }
    limb(x, hy, 5.0f, x + 3.0f, hy - 32.0f, 3.0f, c, e);                     /* a cloak of a body, a long bent neck */
    limb(x + 3.0f, hy - 32.0f, 2.6f, x + 9.0f, hy - 45.0f, 2.0f, c, e); limb(x + 9.0f, hy - 45.0f, 4.0f, x + 14.0f, hy - 45.0f + (float)look * 2.0f, 3.2f, c, e);
    limb(x + 1.0f, hy - 26.0f, 1.5f, x + 5.0f, hy - 2.0f + bob, 1.0f, c, e);
    glow(x + 15.0f, hy - 45.0f + (float)look * 2.0f, 17.0f, RGB(206, 240, 236), 0.55f);
    ell(x + 15.0f, hy - 45.0f + (float)look * 2.0f, 2.6f, 2.6f, RGB(236, 255, 246), 32);
}

static void falls(float x, float y)      /* the waterfall on the far cliff */
{
    for (int k = 0; k < 11; k++) {
        float xx = x + 33.0f + (float)k * 2.0f, sp_ = 0.55f + 0.09f * (float)(k * 5 % 4), o = g.t * sp_ + (float)k * 0.37f;
        int yy, x0 = (int)xx;
        if (x0 < 0 || x0 > SCR - 3) continue;
        for (yy = by0; yy < by1; yy++) {
            float v = ((float)yy - y - 18.0f) * 0.021f, q;
            uint32_t a;
            if (v < 0.0f || v > 3.4f) continue;
            q = v - o; q -= fm_floorf(q);
            a = (uint32_t)(14.0f + 12.0f * q);
            cv_px[yy * SCR + x0] = mixs(cv_px[yy * SCR + x0], spread(RGB(222, 244, 214)), a);
            cv_px[yy * SCR + x0 + 1] = mixs(cv_px[yy * SCR + x0 + 1], spread(RGB(190, 226, 196)), a * 3u / 4u);
        }
    }
    glow(x + 43.0f, y + 176.0f, 40.0f, RGB(214, 240, 210), 0.7f);
}

static void ribbon(void)                 /* light from the Voice's mouth to the mountain. It looks like healing */
{
    float x0 = VOICE_X + 6.0f - g.camx, y0 = 2.0f - g.camy, x1 = 206.0f - g.camx * PAR[L_OUM], y1 = 62.0f;
    int i, n = (int)(g.ribbon * 90.0f);
    for (i = 0; i < n; i++) {
        float k = (float)i / 89.0f, q = 1.0f - k, x = q * q * x0 + 2.0f * q * k * ((x0 + x1) * 0.5f) + k * k * x1, y = q * q * y0 + 2.0f * q * k * (y0 - 64.0f) + k * k * y1;
        y += 5.0f * fm_sinf(k * 9.0f - g.t * 2.0f) * (1.0f - k * 0.6f);
        glow(x, y, 9.0f - 5.0f * k, RGB(255, 226, 140), 0.24f);
        ell(x, y, 1.5f - 0.7f * k, 1.5f - 0.7f * k, RGB(255, 250, 214), 24);
    }
}

static int32_t words(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { cv_text(x + 1, y + 1, f, s, RGB(2, 22, 24)); return cv_text(x, y, f, s, c); }
static void mid(int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { words(120 - text_w(f, s) / 2, y, f, s, c); }
static void dim_rows(int y0, int y1, uint32_t a, uint16_t to)                /* a darker band for words, its edges soft */
{
    for (int y = y0 < by0 ? by0 : y0; y < y1 && y < by1; y++) {
        int q = y - y0 < y1 - 1 - y ? y - y0 : y1 - 1 - y;
        uint32_t k = a * (uint32_t)(q >= 8 ? 8 : q + 1) / 8u;
        for (int x = 0; x < SCR; x++) cv_px[y * SCR + x] = mixs(cv_px[y * SCR + x], spread(to), k);
    }
}

static void title_word(int y)            /* UNDERHUM, drawn as reeds and arcs: thin, with one orange dot */
{
    static const float L[8][5][4] = {    /* strokes in a 14 x 20 cell; x0 < 0: none. Curves come from short pieces */
        {{1, 0, 1, 14}, {1, 14, 6, 19}, {6, 19, 11, 14}, {11, 14, 11, 0}, {-1, 0, 0, 0}}, {{1, 20, 1, 0}, {1, 0, 11, 20}, {11, 20, 11, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
        {{1, 0, 1, 20}, {1, 0, 7, 1}, {7, 1, 11, 10}, {11, 10, 7, 19}, {7, 19, 1, 20}}, {{10, 0, 1, 0}, {1, 0, 1, 20}, {1, 10, 8, 10}, {1, 20, 10, 20}, {-1, 0, 0, 0}},
        {{1, 20, 1, 0}, {1, 0, 9, 1}, {9, 1, 9, 9}, {9, 9, 1, 11}, {4, 11, 11, 20}}, {{1, 0, 1, 20}, {11, 0, 11, 20}, {1, 10, 11, 10}, {-1, 0, 0, 0}, {-1, 0, 0, 0}},
        {{1, 0, 1, 14}, {1, 14, 6, 19}, {6, 19, 11, 14}, {11, 14, 11, 0}, {-1, 0, 0, 0}}, {{1, 20, 1, 0}, {1, 0, 7, 11}, {7, 11, 13, 0}, {13, 0, 13, 20}, {-1, 0, 0, 0}}};
    for (int s = 0; s < 2; s++)
        for (int i = 0; i < 8; i++)
            for (int k = 0; k < 5; k++) {
                const float *q = L[i][k];
                float x = 27.0f + (float)i * 23.6f + (s ? 0.0f : 0.8f), yy = (float)y + (s ? 0.0f : 1.6f);
                if (q[0] < 0.0f) continue;
                limb(x + q[0] * 1.15f, yy + q[1] * 1.3f, 1.15f, x + q[2] * 1.15f, yy + q[3] * 1.3f, 1.15f, s ? RGB(250, 248, 224) : RGB(10, 50, 48), s ? RGB(255, 255, 244) : RGB(10, 50, 48));
            }
}

static void scene(void)                  /* the band by0 .. by1, back to front */
{
    float cx = g.camx, cy = g.camy;
    int y, i;
    for (y = by0; y < by1; y++) {        /* the sky */
        const uint16_t *s = sky_px + (y < SKY_H ? y : SKY_H - 1) * SCR;
        uint16_t *o = cv_px + y * SCR;
        for (int x = 0; x < SCR; x++) o[x] = s[x];
    }
    {                                    /* Oum. It breathes: nine seconds, two pixels */
        sway_t w = {0.0f, 0.0f, 0, 1.6f + 1.6f * fm_sinf(g.t * 0.7f)};
        stamp(S_OUM, (int)(-cx * PAR[L_OUM]), 44 - (int)(cy * PAR[L_OUM]), L_OUM, 0, &w);
    }
    stamp(S_HILLS, (int)(-cx * PAR[L_HILLS]), 128 - (int)(cy * PAR[L_HILLS]), L_HILLS, 0, 0);
    MANY(FAR_, L_DIST);
    falls(214.0f - cx * PAR[L_DIST], 34.0f - cy * PAR[L_DIST]);
    poll();
    tall_one(g.tall_x - cx * PAR[L_MID], 214.0f - cy * PAR[L_MID], g.tall_x / 31.0f, 0.75f, g.tall_stop > 0.0f);
    MANY(MID_, L_MID);
    beams(cx);
    if (g.ribbon > 0.0f) ribbon();
    poll();
    MANY(BACK_, L_PLAY);
    stamp(S_VOICE, (int)(VOICE_X - 68.0f - cx), (int)(-12.0f - cy + 4096.0f) - 4096, L_PLAY, 0, 0);
    if (g.voice) { glow(VOICE_X + 6.0f - cx, 1.0f - cy, 52.0f, RGB(255, 226, 140), 0.75f * fm_minf(1.0f, g.done_t)); }
    if (g.wedge < 1.0f) stamp(S_WEDGE, (int)(VOICE_X - 44.0f - g.wedge * 11.0f - cx + rf() * (g.wedge > 0.0f ? 1.6f : 0.0f)), (int)(98.0f - cy + 4096.0f) - 4096, L_PLAY, 1, 0);
    for (i = 0; i < 2; i++) {            /* the flowers that listen */
        sway_t w = {1.0f - pods[i].open, (float)i, 0, 0.0f};
        float px = pods[i].x - cx, py = pods[i].y - cy;
        for (int st = 0; st < 150; st += 12) { float a = (float)st; limb(px + 3.0f * fm_sinf(a * 0.04f + (float)i), py + 22.0f + a, 2.0f, px + 3.0f * fm_sinf((a + 12.0f) * 0.04f + (float)i), py + 34.0f + a, 2.2f, RGB(12, 66, 50), RGB(86, 158, 66)); }
        if (g.hum_t > 0.0f && pods[i].hold > 0.0f) glow(px, py, 34.0f, RGB(255, 226, 170), 0.35f * fm_minf(1.0f, g.hum_t));
        stamp(S_POD0 + (int)(pods[i].open * 4.0f + 0.5f), (int)px - 30, (int)(py - 18.0f + 4096.0f) - 4096, L_PLAY, 0, &w);
    }
    for (i = (int)cx / GROUND_CH; i < GROUND_N && i * GROUND_CH < (int)cx + SCR; i++) stamp(S_GROUND0 + i, (int)((float)(i * GROUND_CH) - cx + 4096.5f) - 4096, (int)((float)GROUND_Y - cy + 4096.5f) - 4096, L_PLAY, 0, 0);
    poll();
    stamp(S_FALLEN, (int)(721.0f - cx), (int)(94.0f - cy + 4096.5f) - 4096, L_PLAY, 0, 0);
    stamp(S_LOG, (int)(wood.x - 25.0f - cx + 4096.5f) - 4096, (int)(wood.y - 41.0f - cy + 4096.5f) - 4096, L_PLAY, 0, 0);
    if (N.humming || g.hum_t > 0.0f)
        for (i = 0; i < 3; i++) {        /* rings of sound */
            float r = 8.0f + g.ring[i] * 46.0f, a = (1.0f - g.ring[i]) * fm_minf(1.0f, g.hum_t * 2.0f);
            for (int k = 0; k < 26; k++) { float an = (float)k * 0.2417f + (float)i; ell(g.ringx - cx + r * fm_cosf(an), g.ringy - cy + r * fm_sinf(an), 0.9f, 0.9f, RGB(255, 236, 176), (uint32_t)(26.0f * a)); }
        }
    ropes_draw(cx, cy);
    if (g.st != ST_TITLE) nilo_draw(cx, cy);
    MANY(FRONT_, L_PLAY);
    for (i = 0; i < 3; i++) {            /* the pools: everything drawn so far, upside down */
        float x0 = i == 2 ? POOL2_X0 : i ? POOL1_X0 : POOL0_X0, x1 = i == 2 ? POOL2_X1 : i ? POOL1_X1 : POOL0_X1;
        int wy = (int)((i ? POOL1_Y : POOL0_Y) - cy + 0.5f);
        if (x1 < cx || x0 > cx + 240.0f || wy >= SCR) continue;
        water((int)(x0 - cx + 4096.0f) - 4096, (int)(x1 - cx + 4096.0f) - 4096, wy, i);
        stamp(S_PADS, (int)(x0 + (i ? 62.0f : 70.0f) - cx + 4096.0f) - 4096, wy + 13, L_PLAY, 0, 0);
        if (!i) { stamp(S_PADS, (int)(x0 + 168.0f - cx + 4096.0f) - 4096, wy + 32, L_PLAY, 1, 0); stamp(S_PADS, (int)(x0 + 8.0f - cx + 4096.0f) - 4096, wy + 42, L_PLAY, 1, 0); }
    }
    if (N.wade && g.st != ST_TITLE) {    /* rings on the water round his legs */
        float r = N.phase * 2.0f, px = N.x - cx;
        int wy = (int)(POOL0_Y - cy + 0.5f);
        r = fm_fabsf(N.vx) > 6.0f ? r - fm_floorf(r) : 0.4f + 0.2f * fm_sinf(g.t * 2.0f);
        hline(px - 6.0f - 12.0f * r, px + 7.0f + 12.0f * r, wy + 1, RGB(214, 246, 226), (uint32_t)(24.0f * (1.0f - r * 0.7f)));
        hline(px - 3.0f - 20.0f * r, px + 4.0f + 20.0f * r, wy + 3, RGB(170, 226, 206), (uint32_t)(15.0f * (1.0f - r)));
    }
    for (i = 0; i < NMOTE; i++) {        /* pollen in the light */
        float z = 0.4f + g.mz[i] * 0.9f, x = g.mx[i] - cx * z, yy = g.my[i] - cy * z * 0.5f + 20.0f, tw = 0.55f + 0.45f * fm_sinf(g.t * 1.7f + (float)i * 1.9f);
        x -= fm_floorf(x / 260.0f) * 260.0f; yy -= fm_floorf(yy / 230.0f) * 230.0f;
        if (i % 6 == 0) glow(x, yy, 6.0f, RGB(255, 224, 130), 0.55f * tw);
        ell(x, yy, 0.6f + z * 0.55f, 0.6f + z * 0.55f, i % 6 == 0 ? RGB(255, 240, 180) : RGB(228, 244, 204), (uint32_t)(10.0f + 17.0f * tw));
    }
    MANY(NEAR_, L_NEAR);
}

static void hud(void)
{
    uint32_t now = plat_ms();
    if (g.st == ST_TITLE) {
        dim_rows(28, 98, 9, RGB(6, 44, 42));
        title_word(44);
        limb(120.0f, 84.0f, 1.8f, 120.0f, 84.0f, 1.8f, RGB(255, 140, 40), RGB(255, 190, 90));
        dim_rows(196, 240, 20, RGB(2, 22, 26));
        mid(203, &FONT_M, "PRESS PLAY", RGB(255, 236, 190));
        mid(224, &FONT_XS, "THE GREEN - TEST 4", RGB(150, 200, 176));
    } else {
        if (now < g.msg_until && g.msg[0][0] && g.fade < 0.5f) {
            dim_rows(8, 50, 17, RGB(2, 28, 30));
            mid(13, &FONT_S, g.msg[0], RGB(255, 246, 220)); mid(31, &FONT_S, g.msg[1], RGB(255, 190, 100));
        }
        if (g.fade > 0.0f) {
            uint32_t a = (uint32_t)(g.fade * 32.0f);
            for (int i = by0 * SCR; i < by1 * SCR; i++) cv_px[i] = mixs(cv_px[i], spread(RGB(0, 8, 10)), a);
        }
        if (g.st == ST_PAUSE) { dim_rows(94, 146, 22, RGB(2, 22, 26)); mid(108, &FONT_M, "PAUSED", RGB(255, 246, 220)); }
    }
#ifndef PLAT_HOST
    if (g.numbers) {                     /* what this FM-1 manages: pictures a second, and ms to draw one */
        char b[32];
        uint32_t fps = g.us_frame ? 10000000u / g.us_frame : 0u;
        char *e = num(b, fps / 10u);
        *e++ = '.'; e = num(e, fps % 10u); *e = 0;
        put(b, sizeof b, " FPS  DRAW "); e = b; while (*e) e++;
        num(e, g.us_draw / 1000u); put(b, sizeof b, " MS");
        words(6, 226, &FONT_XS, b, RGB(190, 255, 200));
    }
#endif
}

void app_frame(void)
{
    uint32_t now = plat_ticks24(), t0, us;
    float dt;
    us = (now - g.frame_at) / PLAT_TICKS_PER_US;
#ifdef PLAT_HOST
    if (plat_ms() - g.last < 31u) return;
    g.last = plat_ms();
    dt = 0.032f;                         /* the simulator's frames are all alike */
#else
    dt = fm_clampf((float)us * 1e-6f, 0.004f, 0.06f);
#endif
    g.frame_at = now;
    if (us < 1000000u) g.us_frame = g.us_frame ? g.us_frame + ((int32_t)(us - g.us_frame) >> 4) : us;
    input(dt);
    if (g.st != ST_PAUSE) {
        g.t += dt; if (g.t > 6283.18f) g.t -= 6283.18f;
        draw_t = g.t;
        camera(dt); motes(dt);
        if (g.st == ST_PLAY) nilo_pose(dt);
        if (g.tall_stop > 0.0f) g.tall_stop -= dt; else g.tall_x += g.tall_v * dt;
        if (g.tall_x > 900.0f) g.tall_x = -60.0f;
        {
            float a = N.x - 447.0f, b = N.x - (N.x > 1640.0f ? 1882.0f : 1400.0f), w = 1.0f / (1.0f + a * a * 0.00004f) + 1.0f / (1.0f + b * b * 0.00006f);
            mx_water = fm_minf(1.0f, w); mx_music = g.st == ST_TITLE ? 0.9f : 0.75f; mx_warm = g.ribbon; mx_leaves = 0.6f;
        }
    }
    us = 0;
    /* two bands: while one goes out to the screen the other is drawn. A band's memory is free again once the next one's
     * sending has begun, which itself waits for it (lcd_blit) */
    for (int k = 0; k < 2; k++) {
        t0 = plat_ticks24();
        cv_w = cv_h = SCR; cv_oy = 0;
        by0 = cv_y0 = k * (SCR / 2); by1 = cv_y1 = (k + 1) * (SCR / 2);
        scene(); hud();
        us += (plat_ticks24() - t0) / PLAT_TICKS_PER_US;
        lcd_blit(0, (uint32_t)by0, SCR, SCR / 2, cv_px + by0 * SCR);
    }
    g.us_draw = g.us_draw ? g.us_draw + ((int32_t)(us - g.us_draw) >> 3) : us;
    plat_glow(1);
    plat_leds((g.st == ST_TITLE ? 1u << B_PLAY : 0u) | g.btn, g.st == ST_PLAY ? 1u << 23 | K_JUMP | K_GRAB | K_HUM : 0u);
    ann_tick(plat_ms());
    if (ann_on() && ann_where()) ann_say(g.st == ST_TITLE ? "UNDERHUM. PRESS PLAY" : g.spoken, 0, ANN_NOW);
}

/* =================================================================== start === */
void app_init(void) {}
void app_ui_init(void)
{
    colours();
    for (int l = 0; l < NLAYER; l++)
        for (int y = 0; y < SCR; y++) mist_of[l][y] = (uint8_t)clamp((y * 16 + ((y & 1) ? 90 : 0)) / SCR, 0, MISTS - 1);
    for (int i = 0; i < NMOTE; i++) { g.mx[i] = rf() * 300.0f; g.my[i] = rf() * 230.0f; g.mz[i] = rf(); }
    for (int i = 0; i < 3; i++) g.ring[i] = (float)i / 3.0f;
    g.numbers = 1;                       /* (on while the scene is a test) */
    begin(); g.st = ST_TITLE; g.fade = 0.0f;
    g.frame_at = plat_ticks24();
}

int app_expect(const char *what, int *got)
{
#ifdef PLAT_HOST
    struct { const char *n; int v; } E[] = {{"state", g.st}, {"x", (int)N.x}, {"y", (int)N.y}, {"mode", N.st}, {"log", (int)wood.x}, {"wade", N.wade}, {"duck", N.ducked}, {"voice", g.voice}, {"pod", (int)(pods[0].open * 10.0f)}, {"run", N.run && N.vx * N.vx > 8100.0f}, {"vx", (int)N.vx}, {"rope", on_rope}, {"angle", on_rope < 0 ? 0 : (int)(ropes[on_rope].a * 100.0f)}, {"hands", (int)rope_s}, {"go", g.go}, {"still", N.vx * N.vx < 16.0f}, {"gone", g.gone > 0.0f}, {"onlog", N.on_log}};
    if (!strncmp(what, "at", 2) && what[2] >= '0' && what[2] <= '9') { float x = (float)atoi(what + 2); nilo_put(x, ground(x), 1); on_rope = -1; g.go = 0; g.kn_ago = 9.0f; g.fade = 0.0f; g.camx = fm_clampf(x - 96.0f, 0, WORLD_W - SCR); g.camy = N.y - 168.0f; g.msg_until = 0; g.spoken_hint = 9; *got = 1; return 1; }
    if (!strncmp(what, "log", 3) && what[3]) { wood.x = (float)atoi(what + 3); *got = 1; return 1; }
    for (unsigned i = 0; i < sizeof E / sizeof E[0]; i++) if (!strcmp(what, E[i].n)) { *got = E[i].v; return 1; }
    if (!strncmp(what, "past", 4)) { *got = N.x > (float)atoi(what + 4); return 1; }
#endif
    (void)what; (void)got;
    return 0;
}
