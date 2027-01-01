/* SPDX-License-Identifier: GPL-3.0-or-later
 * UNDERHUM for the M-VAVE FM-1: a boy, a valley, and the song that stopped. The places, in the order he comes to them: PATH.
 * Part of the unity build (device/unity.c, host/plat_host.c), after the platform: gfx.c and announce.c are in scope.
 * art.h (tools/make_art.py) the painted stamps and the ground; draw.h layers, light and water; nilo.h the boy; village.h the village's people and its river; sound.h the score. */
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
static float voice_x = 2170.0f, voice_g = 126.0f;                            /* the Voice of this place: where, and the ground under it */
#define VOICE_X voice_x
#define K_LEFT (1u << 0)
#define K_DUCK (1u << 23 | 1u << 2)
#define K_RIGHT (1u << 4)
#define K_RUN (1u << 1 | 1u << 3 | 1u << 5)
#define K_GRAB (1u << 24)
#define K_CLOSE (1u << 25)                /* the black key between them: a closer look */
#define K_ABIL (1u << 22)                 /* the black key by duck: what he can do here */
#define K_JUMP (1u << 26)
#define K_HUM (1u << 9 | 1u << 12 | 1u << 14 | 1u << 16 | 1u << 19)
#include "nilo.h"
#include "village.h"
#include "steps.h"
void app_say(const char *a, const char *b);
#include "things.h"
#include "rooms.h"

/* ================================================================ the scene === */
typedef struct { uint8_t id; int16_t x, y; uint8_t flip, sway; } put_t;      /* sway: pixels at its free end; +100: it hangs */
static const put_t FAR_[] = {
    {S_CROWN, -40, -26, 0, 0}, {S_THIN, 22, 4, 0, 0}, {S_CROWN, 40, -34, 1, 0}, {S_THIN, 92, -8, 1, 0}, {S_CLIFF, 214, 34, 0, 0}, {S_THIN, 176, 0, 0, 0}, {S_CROWN, 150, -38, 0, 0},
    {S_THIN, 292, -4, 1, 0}, {S_CROWN, 262, -30, 1, 0}, {S_THIN, 352, 6, 0, 0}, {S_CROWN, 350, -36, 0, 0}, {S_THIN, 420, -6, 1, 0}, {S_CROWN, 446, -28, 1, 0}, {S_THIN, 498, 2, 0, 0}, {S_CROWN, 540, -34, 0, 0}, {S_THIN, 590, -4, 1, 0}, {S_CROWN, 640, -30, 1, 0},
    {S_BANK, -20, 160, 0, 0}, {S_BANK, 170, 164, 1, 0}, {S_BANK, 350, 158, 0, 0}, {S_BANK, 520, 164, 1, 0}, {S_BANK, 640, 160, 0, 0}};
static const put_t MID_[] = {
    {S_GIANT, 34, -44, 0, 0}, {S_ELDER, 186, -40, 0, 0}, {S_GIANT, 316, -46, 1, 0}, {S_ELDER, 470, -44, 1, 0}, {S_GIANT, 560, -40, 0, 0}, {S_ELDER, 716, -48, 0, 0}, {S_GIANT, 850, -44, 1, 0}, {S_ELDER, 960, -46, 1, 0}, {S_GIANT, 1080, -44, 0, 0},
    {S_BOUGH, -60, -50, 0, 2}, {S_BOUGH, 90, -66, 1, 2}, {S_BOUGH, 268, -56, 0, 2}, {S_BOUGH, 424, -62, 1, 2}, {S_BOUGH, 560, -58, 0, 2}, {S_BOUGH, 740, -64, 1, 2}, {S_BOUGH, 880, -56, 0, 2}, {S_BOUGH, 1040, -62, 1, 2}, {S_BOUGH, 500, -92, 1, 2}, {S_BOUGH, 640, -96, 0, 2}, {S_BOUGH, 770, -106, 1, 2}, {S_BOUGH, 880, -98, 0, 2}, {S_BOUGH, 1030, -100, 1, 2}, {S_BOUGH, 1090, -90, 0, 2},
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
    {S_NEARLEAF, -10, -30, 0, 103}, {S_NEARFROND, 330, 256, 1, 3}, {S_NEARTRUNK, 640, -40, 0, 0}, {S_NEARTRUNK, 640, 288, 0, 0}, {S_NEARLEAF, 800, -30, 1, 103}, {S_NEARFROND, 1010, 262, 0, 3}, {S_NEARLEAF, 1190, -138, 0, 103},
    {S_NEARTRUNK, 950, -60, 1, 0}, {S_NEARTRUNK, 950, 268, 1, 0}, {S_NEARFROND, 1520, 262, 1, 3}, {S_NEARLEAF, 1800, -146, 1, 103}, {S_NEARFROND, 1980, 104, 0, 3}, {S_NEARLEAF, 2110, -146, 0, 103}, {S_NEARTRUNK, 2235, -140, 0, 0}, {S_NEARTRUNK, 2235, 188, 0, 0}, {S_NEARFROND, 2620, 40, 0, 3}, {S_NEARLEAF, 2790, -222, 1, 103}, {S_NEARFROND, 2960, 90, 1, 3}, {S_NEARLEAF, 3260, -176, 1, 103}};

/* the village */
static const put_t VFAR_[] = {
    {S_THIN, 60, 12, 0, 0}, {S_CROWN, 6, -22, 1, 0}, {S_BANK, -30, 158, 0, 0}, {S_BANK, 150, 162, 1, 0}, {S_HUT2, 200, 62, 0, 0}, {S_BANK, 330, 158, 0, 0}, {S_HUT2, 330, 66, 1, 0}, {S_THIN, 430, 0, 1, 0}, {S_CROWN, 390, -28, 0, 0}, {S_BANK, 500, 162, 1, 0}, {S_CROWN, 500, -34, 1, 0}, {S_THIN, 512, 4, 0, 0}};
static const put_t VMID_[] = {
    {S_ELDER, -34, -50, 0, 0}, {S_BOUGH, -90, -58, 0, 2}, {S_HUT, 236, 78, 1, 0}, {S_BANK, 40, 182, 0, 0}, {S_BANK, 232, 186, 1, 0}, {S_HUT2, 372, 106, 0, 0}, {S_BANK, 420, 184, 0, 0}, {S_FERN, 208, 172, 0, 2}, {S_HUT, 500, 82, 0, 0}, {S_BANK, 590, 182, 1, 0},
    {S_ELDER, 720, -46, 1, 0}, {S_BOUGH, 690, -60, 1, 2}, {S_BANK, 770, 176, 0, 0}, {S_GIANT, 830, -44, 0, 0}, {S_BOUGH, 860, -56, 0, 2}};
static const put_t VBACK_[] = {
    {S_HUT, 22, 88, 0, 0}, {S_HUT2, 140, 110, 1, 0}, {S_HUT, 260, 86, 1, 0}, {S_POTS, 128, 200, 0, 0}, {S_FERN2, -8, 200, 0, 2}, {S_BROAD, 376, 180, 0, 2},
    {S_REEDS, 414, 194, 0, 2}, {S_REEDS, 1262, 116, 1, 2}, {S_FERN, 1290, 126, 0, 2}, {S_BROAD, 1380, 126, 1, 2}, {S_ELDER, 1440, -80, 0, 0}, {S_BELLS, 1336, 40, 0, 1}, {S_FERN, 1550, 178, 1, 2}, {S_GIANT, 1590, -74, 1, 0}, {S_BROAD, 1700, 182, 0, 2}};
static const put_t VFRONT_[] = {
    {S_MEADOW, 60, 207, 0, 1}, {S_GRASS, 216, 210, 1, 1}, {S_GRASS, 344, 211, 0, 1}, {S_MEADOW, 1270, 144, 0, 1}, {S_GRASS, 1352, 148, 1, 1}, {S_MEADOW, 1470, 174, 1, 1}, {S_MEADOW, 1620, 209, 0, 1}, {S_GRASS, 1680, 211, 0, 1}};
static const put_t VBED_[] = {           /* in the river: weed, clams */
    {S_KELP2, 566, 254, 0, 4}, {S_KELP2, 616, 284, 1, 4}, {S_CLAM, 668, 352, 0, 0}, {S_KELP, 706, 274, 0, 5}, {S_KELP2, 742, 326, 1, 4}, {S_CLAM, 778, 383, 1, 0}, {S_KELP2, 868, 340, 0, 4}, {S_KELP, 928, 290, 1, 5}, {S_CLAM, 976, 380, 0, 0},
    {S_KELP, 1020, 290, 0, 5}, {S_KELP2, 1064, 334, 1, 4}, {S_CLAM, 1106, 387, 1, 0}, {S_KELP, 1140, 294, 1, 5}, {S_KELP, 1192, 292, 0, 5}};
static const put_t VBEDF_[] = {{S_KELP2, 646, 306, 0, 4}, {S_KELP2, 800, 342, 0, 4}, {S_KELP2, 1000, 330, 1, 4}, {S_KELP2, 1110, 340, 0, 4}};          /* in front of him */
static const put_t VNEAR_[] = {{S_NEARLEAF, -20, -20, 0, 103}, {S_NEARFROND, 330, 256, 1, 3}, {S_NEARLEAF, 1900, -90, 1, 103}, {S_NEARLEAF, 2260, -30, 0, 103}, {S_NEARTRUNK, 2420, -40, 0, 0}, {S_NEARTRUNK, 2420, 288, 0, 0}};

#define SET_MAGIC 0x55484D33u            /* "UHM3" */
#define SET_OLD 0x55484D32u              /* before the keys were how one walks: kept, but for that */
static struct { uint32_t magic; uint8_t reached, last, found, move; } set;        /* the furthest place reached; the one last played; carvings; how he is moved */
enum { MOVE_TWIST, MOVE_TURN, MOVE_KEYS, NMOVE };
static struct { int on, was, at; } menu; /* the settings (1), or the carvings (2): open; what they opened over; which carving */

#define NPLACE 14
/* the way he goes. 0 the village, 1 the Green, 2 the Steps; from 3 the rooms made of pieces */
static const uint8_t PATH[NPLACE] = {0, 3, 4, 1, 5, 12, 6, 7, 13, 2, 8, 9, 10, 11};
static const struct { const char *chapter, *name; } TITLES[NPLACE] = {{"1.1", "THE STILL VILLAGE"}, {"1.2", "THE REED BEDS"}, {"1.3", "THE OLD MILL"}, {"2.1", "THE GREEN"}, {"2.2", "THE HOLLOW"}, {"2.3", "THE LISTENING STONES"}, {"2.4", "THE CANOPY"}, {"3.1", "THE SUNKEN COURT"}, {"3.2", "THE HELD BREATH"}, {"3.3", "THE DROWNED STEPS"}, {"4.1", "THE LAKE BELOW"}, {"4.2", "THE HALL OF MIRRORS"}, {"4.3", "THE WORKSHOP"}, {"4.4", "THE SHORE"}};
static float eye_t;                      /* the Shore: since he stopped to look */
static int path_at(void) { for (int i = 0; i < NPLACE; i++) if (PATH[i] == place) return i; return 0; }
enum { ST_TITLE, ST_PLAY, ST_PAUSE };
#define NMOTE 26
static struct {
    int st, hits, spoken_hint, voice, talls;                                 /* voice: 0 still jammed, 1 it sings */
    uint32_t btn, keys, hit_b, hit_k, last, frame_at, us_draw, us_frame, tap_at[2];
    int tap_key, running, numbers;
    uint32_t hint_until;
    int told, start, dark, to_next, side;            /* the title's choice; the still village's colours are up; on the way to the next place */
    int go, twist, clicks, spent, hop, with; /* go: -2 run left .. 0 still .. 2 run right. This twist's way and its clicks so far */
    float kn_ago;                        /* since the knob's last click */
    float look_t;                        /* a carving has just been found: a closer look */
    float shot, zuser;                   /* since this place began; the player's own closer or further (K3) */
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
static void poll(void)                   /* the panel, more than once a frame: a quick press is never missed */
{
    uint32_t b = plat_buttons(), k = plat_keys();
    g.hit_b |= b & ~g.btn; g.hit_k |= k & ~g.keys;
    g.btn = b; g.keys = k;
}
void app_input_only(void) { poll(); }

static int dog_off;                      /* he is drawn again, over the stillness: it is not */
#include "dog.h"
#include "hall.h"
static const odef_t GR_O[] = {{O_ECHO, 2120, 126, 0, 0, 0, 1}, {O_DOOR, 2244, 129, 96, 0, 1, 0}};         /* the Green's last: a stone that sings three notes */
static const box_t GR_B[] = {{2220, -63, 48, 96, B_STONE}};
/* the Drowned Steps' first: the gate on the wall opens to a plate that looks down, under a stone in the water. What floats, presses it, when the water is high;
 * but it only gets in under there when the water is low */
static const odef_t ST_O[] = {{O_CRATE, 504, 261, 0, 0, 0, 0}, {O_PLATE, 554, 180, 0, 1, 0, 1}, {O_DOOR, 947, 126, 96, 0, 1, 0}};
static const box_t ST_B[] = {{530, 108, 48, 72, B_STONE}, {923, -138, 48, 168, B_STONE}};
static void go_to(int where)             /* a place: its ground, its colours, its things */
{
    int i;
    place = where; g.dark = 0; uw_y = 9999; kill_y = 300.0f; room_low = 62.0f;
    eye_t = 0.0f; T.shake = 0.0f; voice_x = -9000.0f; voice_g = 126.0f; horn_inc = 7150000u; npods = nropes = 0; T.dark = 0.0f;
    things_set(0, 0, 0, 0);
    if (where >= 3) {
        const room_t *r = &ROOMS[where - 3];
        room_ground(r->ground);
        world_w = (float)(npc * KIT_W);
        village_begin(); V.shell = r->theme != 1 && where != CAVE; V.still = r->col == 1; V.since = 99.0f; g.dark = r->col == 1;
        river_y = r->river ? (float)r->river : 9999.0f;
        colours(r->col);
        if (r->voice) voice_x = (float)r->voice;
        for (i = 0; i < r->npod; i++) { pods[i].x = r->pod[i].x; pods[i].y = r->pod[i].y; pods[i].note = r->pod[i].note; pods[i].keep = (float)r->pod[i].hold * 0.1f; pods[i].open = pods[i].hold = 0.0f; }
        npods = r->npod;
        for (i = 0; i < r->nvine; i++) { ropes[i].x = r->vine[i].x; ropes[i].y = r->vine[i].y; ropes[i].len = r->vine[i].len; ropes[i].top = r->vine[i].top; }
        nropes = r->nvine;
        things_set(r->box, r->nbox, r->obj, r->nobj);
        if (r->voice) voice_g = ground((float)r->voice);
        if (where == 10) horn_inc = 9544000u;
        if (where == HALL) hall_begin();
        return;
    }
    world_w = (float)(where == 2 ? WALK_STEPS_W : where ? WALK_GREEN_W : WALK_VILLAGE_W);
    colours(where ? where + 1 : 0);
    if (where == 2) { voice_x = 2338.0f; voice_g = 149.0f; horn_inc = 8503000u; steps_begin(); things_set(ST_B, 2, ST_O, 3); }
    else village_begin();
    if (where == 1) {
        river_y = 234.0f;
        pods[0].x = 1374.0f; pods[0].y = 143.0f; pods[1].x = 1434.0f; pods[1].y = 137.0f;
        for (i = 0; i < 2; i++) { pods[i].note = 9; pods[i].keep = 4.5f; pods[i].open = pods[i].hold = 0.0f; }
        ropes[0].x = 1617.0f; ropes[0].y = -130.0f; ropes[0].len = 232.0f; ropes[0].top = 104.0f; ropes[1].x = 1868.0f; ropes[1].y = -134.0f; ropes[1].len = 208.0f; ropes[1].top = 62.0f;
        npods = nropes = 2;
        things_set(GR_B, 1, GR_O, 2);
    }
}
static struct { int st; float t, hold, bark; } cave;                         /* the chase: 0 after it, 1 it is in and the crate comes down, 2 shut out, 3 the way is free, 4 found */
static void begin(void)
{
    { float x0 = place == CAVE ? world_w - 76.0f : place ? 52.0f : 236.0f; nilo_put(x0, ground(x0), place == CAVE || !place ? -1 : 1); }
    memset(&cave, 0, sizeof cave);
    wood.x = 985.0f; wood.y = ground(985.0f);
    held_now = -1;
    on_rope = was_rope = -1; for (int k = 0; k < 4; k++) { ropes[k].a = ropes[k].w = 0.0f; vine[k].n = 0; }
    g.go = g.twist = g.clicks = g.spent = g.hop = g.with = 0; g.sx = N.x; g.voice = 0; g.side = 0; g.wedge = g.ribbon = g.done_t = 0.0f; g.fade = 1.0f; g.gone = 0.0f; g.spoken_hint = 0; g.told = 0; g.to_next = 0; g.shot = 0.0f; cam_z = 0.78f; horn_on = 0;
    g.tall_x = 250.0f; g.tall_v = 5.0f; g.camx = place == CAVE ? world_w - 240.0f : place ? 0.0f : 116.0f; g.camy = 60.0f;
    dog_begin();
    if (place == CAVE) { dg.lost = 9; dog_put(N.x - 74.0f, ground(N.x - 74.0f), -1); }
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
    if (set.move == MOVE_KEYS) d = 0;
    if (N.st == N_ROPE) {                /* a lean lasts until the swing turns */
        float w = ropes[on_rope].w;
        if (d) { g.go = way; g.with = 0; }
        if (g.go && (float)g.go * w > 0.12f) g.with = 1;
        if (g.go && g.with && (float)g.go * w < 0.02f) g.go = g.with = 0;
        g.kn_ago = d ? 0.0f : g.kn_ago; g.twist = d ? way : g.twist; g.clicks = 99;
        return;
    }
    if (set.move == MOVE_TURN) {         /* he goes while it turns, and stops with it; turned faster, he runs */
        static float rate;
        if (d) {
            float now_ = (float)n / fm_clampf(g.kn_ago, 0.016f, 0.4f);
            rate = way != g.twist || g.kn_ago > 0.3f ? 0.0f : rate + (now_ - rate) * 0.3f;
            g.go = rate > (g.go == 2 * way ? 11.0f : 15.0f) ? 2 * way : way; g.twist = way; g.kn_ago = 0.0f; g.hop = 0;
        } else if (g.go && !g.hop && N.st != N_AIR && g.kn_ago > 0.3f) g.go = 0;   /* (a jump, once begun, carries on) */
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

/* the first evening, a word at a time: what is said, and (GLO) what more there is to say */
static const char *const EVE[13][4] = {
    {"EVERY EVENING,", "THE MOUNTAIN HUMMED", "", ""},
    {"WOOF! COME BACK!", "TWIST SELECT LEFT TO WALK", "TWICE TO RUN,", "BACK TO STOP"}, {"", "", "", ""}, {"", "", "", ""}, {"THERE YOU ARE, YOU TWO!", "GRANNY IS LOOKING FOR YOU", "", ""}, {"NILO! COME HERE, MY BOY", "GO TO GRANNY ODA", "WALK EAST", "TO GRANNY ODA"},
    {"", "", "", ""}, {"NOW OUR SONG. HUM WITH ME", "3 NOTES OR MORE: D F G A C", "THE FIVE KEYS IN THE MIDDLE", "ARE HIS VOICE"}, {"LISTEN...", "THE MOUNTAIN HUMS IT BACK", "", ""}, {"", "", "", ""},
    {"BRING BACK GRANNY'S LAMP", "INTO THE RIVER, EAST", "PAST THE PIER,", "THEN DUCK KEY DIVES"}, {"DIVE: KEY LEFT OF GRAB", "SWIM UP: JUMP", "ITS LIGHT RISES IN THE WATER.", "DIVE THERE"}, {"GRANNY'S LAMP-SHELL!", "HOLD GRAB", "THE KEY NEXT TO JUMP", ""}};
/* Nilo and Oda. (She means every word of it) */
static const struct { int8_t act, who; const char *a, *b; float t; } HER[7] = {                  /* who: 0 her, 1 her, with a heart, -1 nobody */
    {6, -1, "GRANNY ODA RAISED NILO", "SINCE HE WAS VERY SMALL", 3.6f}, {6, 0, "LOOK AT YOU. YOUR SCARF", "HAS COME LOOSE AGAIN", 3.4f}, {6, 1, "I MADE IT ORANGE, SO I CAN", "ALWAYS FIND YOU", 3.8f},
    {9, 0, "IT KNOWS YOUR VOICE, NILO.", "BUT IT SOUNDS SO TIRED...", 3.8f}, {9, 0, "OH! MY LAMP-SHELL!", "", FALL + 1.6f}, {9, 0, "WILL YOU DIVE FOR IT,", "MY LITTLE FISH?", 3.2f}, {9, 1, "TAKE YOUR TIME DOWN THERE.", "I LOVE YOU, NILO", 3.8f}};
static int her(void) { return V.act == 6 ? V.line : V.act == 9 ? 3 + V.line : -1; }
static void her_say(void) { int k = her(); app_say(HER[k].a, HER[k].b); g.msg_until = plat_ms() + (uint32_t)(fm_minf(HER[k].t, 3.7f) * 1000.0f); }
static void eve_say(int k)
{
    const char *b = EVE[k][1];
    if (k == 6 || k == 9) { her_say(); return; }
    if (k == 1 && set.move == MOVE_TURN) b = "KEEP TURNING SELECT LEFT";
    if (k == 1 && set.move == MOVE_KEYS) b = "WALK LEFT: THE 1ST WHITE KEY";
    app_say(EVE[k][0], b); g.msg_until = plat_ms() + (k == 4 ? 2400u : k == 8 ? 3400u : k == 10 ? 5000u : 9000u);
}
static void eve(int k) { V.act = k; V.tale = 0.0f; V.line = 0; eve_say(k); }
/* a hint, only when he asks for one (GLO): first a nudge; asked again, the answer */
static void village_tip(const char **t)
{
    static const char *const W[3][4] = {{"THE FAR PIER IS HIGH", "A BOAT WOULD HELP", "DIVE TO THE STAKE UNDER IT.", "HOLD GRAB AND JUMP: PULL UP"},
        {"THE BOAT IS FREE", "BRING IT TO THE PIER", "SWIM TO ITS WEST SIDE,", "HOLD GRAB, AND SWIM EAST"}, {"UP INTO THE BOAT", "AND THEN UP AGAIN", "JUMP INTO THE BOAT, THEN", "JUMP AT THE BROKEN PIER"}};
    const char *const *w = V.shell ? W[ferry.tied ? 0 : ferry.x < 1110.0f ? 1 : 2] : EVE[V.act < 1 ? 1 : V.act > 12 ? 11 : V.act];
    if (N.x > 1200.0f) return;
    for (int i = 0; i < 4; i++) t[i] = w[i];
    if (!V.shell && V.act < 2 && set.move == MOVE_TURN) { t[1] = "KEEP TURNING SELECT TO WALK"; t[2] = "FASTER"; t[3] = "TO RUN"; }
    if (!V.shell && V.act < 2 && set.move == MOVE_KEYS) { t[1] = "WHITE KEYS, LEFT END:"; t[2] = "1ST LEFT, 3RD RIGHT."; t[3] = "TAP TWICE: RUN"; }
}
static void green_tip(const char **t)
{
    static const struct { int16_t x; const char *t[4]; } W[8] = {
        {0, {"THE PATH GOES EAST", "THROUGH THE WATER", "AT A LEDGE: JUMP, KEEP GOING,", "AND HE CLIMBS UP"}}, {676, {"TOO LOW TO WALK UNDER", "", "HOLD THE DUCK KEY", "AND CRAWL"}}, {890, {"THE CLIFF IS TOO HIGH", "WHAT COULD HE STAND ON?", "HOLD GRAB AT THE LOG", "AND PUSH IT TO THE CLIFF"}},
        {1184, {"THE FLOWERS ARE LISTENING", "", "HOLD D, F, G, A OR C", "AND CROSS WHILE THEY'RE OPEN"}}, {1490, {"A VINE", "", "HOLD GRAB: CLIMB UP", "THEN JUMP OFF TO THE RIGHT"}}, {1645, {"TOO WIDE TO JUMP", "", "RUN, JUMP AT THE VINE, LEAN", "WITH THE SWING, THEN JUMP"}},
        {1970, {"THE STONE SINGS", "LISTEN, AND SING IT BACK", "HUM D, G, A", "ONE AFTER THE OTHER"}}, {2250, {"THE PATH GOES EAST", "", "WALK ON", ""}}};
    int k = 0;
    for (int i = 0; i < 8; i++) if (N.x > (float)W[i].x) k = i;
    if (k == 6 && (sig_ & 1u)) k = 7;
    for (int i = 0; i < 4; i++) t[i] = W[k].t[i];
}
static void steps_tip(const char **t)
{
    static const char *const W[9][4] = {
        {"THE WALL IS TOO HIGH", "THE WHEEL MOVES THE WATER", "RAISE IT, GRAB THE BOAT", "TO THE WALL, CLIMB"}, {"THERE IS ANOTHER WHEEL", "WHAT DOES LOW WATER OPEN?", "TURN IT. THE GATE BELOW", "THE TEMPLE OPENS"}, {"UNDER THE TEMPLE", "BUBBLES ARE AIR", "DIVE THROUGH THE GATE", "AND FOLLOW THE TUNNEL"},
        {"", "", "", ""}, {"THREE BELLS", "THE WALL BEHIND YOU KNOWS", "GRAB THE MIDDLE ONE, THE BIG", "ONE, THEN THE SMALL ONE"}, {"A STONE HAS RISEN", "", "CLIMB IT, THEN THE BANK", ""},
        {"A GREAT HORN, JAMMED", "", "HOLD GRAB AT THE WEDGE", ""}, {"THE GATE'S PLATE LOOKS DOWN", "WHAT COULD PRESS IT FROM BELOW?", "LOW WATER: FLOAT THE CRATE UNDER", "THE PLATE, THEN RAISE THE WATER"}, {"", "", "", ""}};
    int k = N.x < 1000.0f ? (sig_ & 1 || N.y < 130.0f ? 0 : 7) : N.x < 1330.0f ? (T.level > 220.0f ? 2 : 1) : N.x < 1790.0f ? 2 : N.x < 2198.0f ? (T.all ? 5 : 4) : 6;
    for (int i = 0; i < 4; i++) t[i] = W[k][i];
}
static void cave_tip(const char **t);
static void hint(void)
{
    static const char *last;
    const char *t[4] = {"THE WAY IS OPEN", "GO EAST", "WALK ON", "EAST"};
    if (!place) village_tip(t);
    else if (place == 1) green_tip(t);
    else if (place == 2) steps_tip(t);
    else if (place == CAVE) cave_tip(t);
    else for (int i = 0; i < ROOM->ntip; i++) {
        const tip_t *h = &ROOM->tip[i];
        if (N.x > (float)h->x && !(h->done && (sig_ & h->done) == h->done)) { t[0] = h->n0; t[1] = h->n1; t[2] = h->a0; t[3] = h->a1; }
        else if (N.x > (float)h->x && !(i && h[-1].x == h->x)) { t[0] = "THE WAY IS OPEN"; t[1] = "GO EAST"; t[2] = "WALK ON"; t[3] = "EAST"; }
    }
    if (last == t[0] && plat_ms() < g.hint_until) {
        app_say(t[2], t[3]); last = 0;
        for (int i = 0; i < nod; i++) if ((od_[i].t == O_ECHO || (od_[i].t == O_CHOIR && !(od_[i].in & 2))) && ob[i].st != 3 && fm_fabsf(N.x - ob[i].x) < 190.0f) { ear[i].show = 1; if (od_[i].t == O_CHOIR) { ob[i].st = 1; ob[i].on = 0; ob[i].t = -1.5f; } }        /* he has asked: they show him */
    }
    else { app_say(t[0], t[1]); last = t[0]; g.hint_until = plat_ms() + 60000u; }
    g.msg_until = plat_ms() + 6000u;
    snd(SND_SINE, 698.5f, 0.08f, 300.0f, 0.0f);
}

static void next_place(void) { if (!g.to_next && path_at() < NPLACE - 1) { g.to_next = 1; g.go = 0; } }
static float shut_t, open_t;             /* the title page says: not yet; or: all of them */
static void keep_it(void);
static void opens(uint32_t k, float dt)  /* a place opens when the one before it is done. Or all of them: his five notes, from low to high, on the title page */
{
    static int at; static float since;
    int i;
    shut_t = fm_maxf(0.0f, shut_t - dt); open_t = fm_maxf(0.0f, open_t - dt); since += dt;
    if (since > 2.5f) at = 0;
    for (i = 0; i < 5; i++) if (k >> HUMK[i] & 1u) { at = i == at ? at + 1 : i == 0; since = 0.0f; snd(SND_SINE, midi_hz(53.0f + (float)HUMK[i]), 0.14f, 500.0f, 0.0f); }
    if (at < 5) return;
    at = 0; set.reached = NPLACE - 1; keep_it(); open_t = 4.0f; shut_t = 0.0f;
    for (i = 0; i < 5; i++) snd(SND_SINE, midi_hz(65.0f + (float)HUMK[i]), 0.07f, 900.0f + 300.0f * (float)i, 0.0f);
}
static void keep_it(void) { set.found = (uint8_t)found; (void)plat_store_save(OBJ_SETTINGS, &set, sizeof set); }
static void eve_say(int k);
static void leave(float dt)              /* the picture goes dark, and it is the next place */
{
    int at;
    if (!g.to_next && !g.side) return;
    g.fade = fm_minf(1.0f, g.fade + dt * 1.6f);
    if (g.fade < 1.0f) return;
    if (g.side) {                        /* after the dog, or home with it: still the same evening */
        at = g.side; go_to(at == 1 ? CAVE : at == 2 ? 0 : at == 3 ? HALL : 2); begin(); g.shot = 9.0f; g.msg_until = 0;
        if (at == 3) { nilo_put(232.0f, 326.0f, 1); N.st = N_SWIM; g.camx = 112.0f; g.camy = 150.0f; dg.st = DG_AWAY; dg.a = 0.0f; app_say(ROOM->name, ""); g.msg_until = plat_ms() + 2600u; }
        if (at == 4) { nilo_put(1808.0f, 352.0f, 1); N.st = N_SWIM; g.camx = 1690.0f; g.camy = 160.0f; g.sx = 1808.0f; }
        if (at == 2) { V.act = 4; V.tale = 0.0f; nilo_put(66.0f, ground(66.0f), 1); dog_begin(); g.camx = 0.0f; eve_say(4); }
        return;
    }
    g.to_next = 0; at = path_at() + 1; go_to(PATH[at]); begin();
    if (set.reached < at) set.reached = (uint8_t)at;
    set.last = (uint8_t)at; keep_it();
    g.start = at; app_say(TITLES[at].name, ""); g.msg_until = plat_ms() + 2600u;
}
static float choke = 3.0f;               /* since the jammed horn last tried to sing */
static int in_reach(void) { return !g.voice && fm_fabsf(N.x - (VOICE_X - 34.0f)) < 34.0f && N.st == N_GROUND; }
/* a Voice sings: he stands and listens until it has been said (jump, once it can be read, goes on) */
static float voice_says(void) { return place == 2 ? 5.2f : place == 10 ? 2.6f : 3.2f; }
static float voice_holds(void) { return place == 2 ? 8.8f : place == 10 ? 6.6f : 7.0f; }
static int listening(void) { return g.voice && g.done_t < voice_holds(); }
static void voice_play(float dt)
{
    g_sings = g.voice;
    float far_ = fm_fabsf(N.x - VOICE_X);
    choke += dt;
    if (!g.voice && far_ < 330.0f && choke > 3.4f) {                         /* two notes begin, and are cut off */
        float a = 0.26f * (1.0f - far_ / 400.0f);
        choke = 0.0f; snd(SND_TRI, 146.8f, a, 190.0f, 40.0f); snd(SND_TRI, 293.7f, a * 0.6f, 150.0f, 60.0f); snd(SND_NOISE, 900.0f, a * 0.5f, 130.0f, 0.0f);
    }
    /* the Voice, and the wedge in it */
    if (!g.voice && fm_fabsf(N.x - (VOICE_X - 34.0f)) < 34.0f && (g.keys & K_GRAB) && N.st == N_GROUND) {
        static float cr;
        g.wedge += dt * 0.55f; N.dir = 1; cr += dt;
        if (cr > 0.16f) { cr = 0.0f; snd(SND_TRI, 90.0f + rf() * 50.0f + g.wedge * 60.0f, 0.12f, 50.0f, 0.0f); }
        if (g.wedge >= 1.0f) lift_wedge();
    } else if (!g.voice) g.wedge = fm_maxf(0.0f, g.wedge - dt * 0.5f);
    if (g.voice) {
        g.done_t += dt; g.ribbon = fm_minf(1.0f, g.ribbon + dt * 0.22f);
        if (listening() && g.done_t > voice_says() + 1.0f && (g.keys & K_JUMP)) { g.done_t = voice_holds(); g.msg_until = 0; }
        if (g.done_t > voice_says() && g.done_t - dt <= voice_says()) app_say(place == 10 ? "THE THIRD VOICE SINGS" : place == 2 ? "THE SECOND VOICE SINGS" : "THE FIRST VOICE SINGS", place == 10 ? "SOMETHING PULLS TIGHT" : "THE PATH GOES ON, EAST");
        if (g.done_t > 9.0f) horn_on = 0;
    }
}

/* the chase. Woof is always a little ahead; over the log, up the ledge, and in at the hole. Then the crate comes down */
static const char *const CAVE_SAY[8][4] = {
    {"HE IS FAST! RUN:", "TAP THE KEY TWICE, AND HOLD", "THE SAME KEY, TWO QUICK TAPS,", "THE SECOND ONE HELD"}, {"OVER THE LOG", "JUMP: THE LAST WHITE KEY", "RUN AT IT,", "AND JUMP JUST BEFORE"}, {"UP THERE!", "JUMP AT THE LEDGE", "HE CATCHES THE EDGE,", "AND PULLS HIMSELF UP"},
    {"WOOF? ARE YOU IN THERE?", "HOLD GRAB, WALK AWAY FROM IT", "GRAB: THE KEY LEFT OF JUMP.", "STAND AT THE CRATE, WALK RIGHT"}, {"IT IS VERY LOW", "HOLD DUCK, AND WALK IN", "DUCK: THE KEY LEFT OF GRAB.", "OVER THE CRATE FIRST"}, {"THERE YOU ARE, WOOF!", "TIME TO GO HOME", "BACK OUT, AND EAST", "TO THE VILLAGE"},
    {"NOT WITHOUT WOOF!", "HE RAN WEST", "GO WEST,", "AFTER WOOF"}, {"", "", "", ""}};
static int cave_now(void) { return cave.st == 4 ? 5 : cave.st == 3 ? 4 : cave.st ? 3 : N.x < 600.0f ? 2 : N.x < 940.0f ? 1 : 0; }
static void cave_say(int k)
{
    const char *b = CAVE_SAY[k][1];
    if (!k && set.move == MOVE_TWIST) b = "TWIST SELECT LEFT AGAIN";
    if (!k && set.move == MOVE_TURN) b = "TURN SELECT FASTER";
    app_say(CAVE_SAY[k][0], b); g.msg_until = plat_ms() + 7000u;
}
static void cave_tip(const char **t) { int k = cave_now(); if (k == 4 && ob[0].x < 290.0f && N.x > ob[0].x) k = 3; for (int i = 0; i < 4; i++) t[i] = CAVE_SAY[k][i]; }
static void cave_play(float dt)
{
    static int said;
    int k = cave_now();
    float up = ground(330.0f);
    cave.t += dt; cave.hold -= dt; cave.bark -= dt; T.shake = fm_maxf(0.0f, T.shake - dt * 1.6f);
    if (cave.t <= dt * 1.5f && !cave.st) said = -1;
    if (said >= 0 && said < 8 && ((said == 1 && N.x < 744.0f) || (said == 2 && cave.st) || (said == 4 && N.x < 236.0f))) { said += 8; g.msg_until = plat_ms(); }        /* done: the words go */
    if (k > (said & 7) - (said < 0 ? 8 : 0) && cave.t > 0.5f && cave.hold <= 0.0f && !(k == 2 && cave.st == 0 && N.x < 372.0f)) { said = k; cave_say(k); }
    if (cave.st < 4 && N.x > world_w - 44.0f) { N.x = world_w - 44.0f; N.vx = 0.0f; g.go = 0; if (plat_ms() > g.msg_until) cave_say(6); }
    if (cave.st == 4 && N.x > world_w - 48.0f && !g.side) { g.side = 2; g.go = 0; }
    if (dg.lost < 9) return;
    if (dg.st == DG_HOP) (void)dog_arc(dt);
    else if (!cave.st) {
        if (dg.x > 306.0f && (N.x - dg.x < 88.0f)) {
            dog_run(dt, N.x - dg.x < 56.0f ? 178.0f : 126.0f);
            if (dg.x < (float)CAVE_LOG + 64.0f && dg.x > (float)CAVE_LOG + 40.0f) dog_leap((float)CAVE_LOG - 26.0f, ground((float)CAVE_LOG - 26.0f), 0.46f);
            else if (dg.x < 404.0f && dg.x > 376.0f && dg.y > up + 20.0f) dog_leap(346.0f, up, 0.44f);
        } else {
            dg.vx = 0.0f; dg.dir = 1; dg.sit = 0.0f; dg.y = dog_floor(dg.x, dg.y - 3.0f);
            if (cave.bark <= 0.0f) { cave.bark = 2.4f; dog_bark(); }
        }
        if (N.st == N_GROUND && N.y < up + 10.0f && N.x < 376.0f) { cave.st = 1; cave.t = 1.0f; cave.hold = 2.3f; dog_bark(); }          /* he is up: in, quick */
    } else if (cave.st < 4) {
        float x = ob[0].x, y = ob[0].y;
        if (dg.a > 0.0f && dg.x > 168.0f) { float a = dg.x < 236.0f ? fm_clampf((dg.x - 180.0f) / 56.0f, 0.0f, 1.0f) : 1.0f; dog_run(dt, 165.0f); dg.a = a; } else dg.a = 0.0f;
        if (cave.st == 1) {              /* he brushed the wall; and what stood on top of it did not stand well */
            if (cave.hold < 1.7f && x < 270.0f) { ob[0].x = fm_minf(270.0f, x + 62.0f * dt); if (cave.hold + dt >= 1.7f) snd(SND_NOISE, 700.0f, 0.2f, 260.0f, -200.0f); }
            if (x >= 269.0f && y > ground(270.0f) - 3.0f) { cave.st = 2; T.shake = 1.0f; snd(SND_TRI, 62.0f, 0.5f, 170.0f, -60.0f); snd(SND_NOISE, 420.0f, 0.45f, 160.0f, -500.0f); cave.bark = 0.9f; }
        } else {
            if (cave.bark <= 0.0f) { cave.bark = 3.4f; snd(SND_TRI, 380.0f, 0.10f, 80.0f, -700.0f); snd(SND_TRI, 420.0f, 0.10f, 90.0f, -700.0f); }        /* from inside */
            if (cave.st == 2 && (x > 296.0f || y > up + 20.0f)) { cave.st = 3; snd(SND_SINE, 587.3f, 0.10f, 420.0f, 0.0f); }
            if (N.x < 176.0f && N.y < 190.0f) {                              /* and out he comes */
                cave.st = 4; cave.hold = 1.5f; dog_put(34.0f, ground(34.0f), 1); dg.lost = 0; dg.a = 0.2f; dg.glad = 2.6f; dog_bark(); snd(SND_SINE, 587.3f, 0.12f, 700.0f, 0.0f); snd(SND_SINE, 880.0f, 0.09f, 1000.0f, 0.0f);
            }
        }
    }
}
static void cave_back(float cx, float cy)                                    /* a hill with a hole in it */
{
    static const int8_t P[3][2] = {{1, 0}, {2, 0}, {5, 1}};
    const uint16_t d0 = RGB(30, 24, 46), d1 = RGB(16, 13, 30);
    if (cx > 330.0f) return;
    for (int i = 0; i < 3; i++) stamp(S_KIT0 + P[i][0], -38.0f + 96.0f * (float)i - cx, 40.0f - (float)KIT_0 - cy, L_PLAY, P[i][1], 0);
    limb(20.0f - cx, 152.0f - cy, 45.0f, 100.0f - cx, 152.0f - cy, 43.0f, d0, d0); limb(120.0f - cx, 165.0f - cy, 18.0f, 233.0f - cx, 165.0f - cy, 18.0f, d0, d0);
    limb(20.0f - cx, 156.0f - cy, 39.0f, 98.0f - cx, 156.0f - cy, 36.0f, d1, d1); limb(120.0f - cx, 167.0f - cy, 14.0f, 228.0f - cx, 167.0f - cy, 14.0f, d1, d1);
    for (int i = 0; i < 5; i++) {        /* small lights that grow where nobody goes */
        static const int8_t M[5][2] = {{22, 0}, {31, 5}, {112, 0}, {121, 4}, {70, 2}};
        float x = (float)M[i][0] - cx, y = 178.0f - cy, h = 9.0f + (float)M[i][1];
        limb(x, y, 1.2f, x + 0.8f, y - h, 0.9f, RGB(120, 140, 150), RGB(200, 220, 220)); ell(x + 0.8f, y - h, 4.6f, 2.8f, RGB(84, 190, 200), 32); glow(x, y - h, 20.0f, RGB(110, 220, 230), 0.40f + 0.1f * fm_sinf(draw_t * 1.4f + (float)i));
    }
}
static void cave_front(float cx, float cy)                                   /* the log across the way */
{
    float x = (float)CAVE_LOG - cx, y = 215.5f - cy;
    if (x < -60.0f || x > 300.0f) return;
    limb(x + 10.0f, y, 11.5f, x + 34.0f, y + 0.5f, 11.0f, RGB(74, 48, 46), RGB(164, 112, 84));
    for (int i = -1; i < 2; i++) limb(x + 6.0f, y + 5.0f * (float)i - 1.0f, 0.7f, x + 33.0f, y + 5.0f * (float)i, 0.7f, RGB(56, 36, 40), RGB(110, 72, 60));
    ell(x + 37.0f, y, 7.0f, 10.5f, RGB(226, 178, 124), 32); ell(x + 37.4f, y, 4.6f, 7.2f, RGB(186, 132, 90), 32); ell(x + 37.8f, y, 2.4f, 3.8f, RGB(222, 174, 122), 32);
    ell(x + 14.0f, y - 10.0f, 9.0f, 3.0f, RGB(84, 138, 62), 32); ell(x + 24.0f, y - 10.6f, 6.0f, 2.4f, RGB(118, 170, 76), 32);
}

/* the rooms: falling, being carried back, the way on */
static void room_play(float dt)
{
    int i;
    if (N.st == N_AIR && N.y > (RIVER_Y < 900.0f ? 900.0f : kill_y) && g.gone <= 0.0f) { g.gone = 0.01f; N.st = N_GONE; snd(SND_NOISE, 900.0f, 0.25f, 300.0f, -700.0f); }
    river_step(dt);
    if (place == 3) T.dark += ((N.st == N_SWIM && N.y > FLOAT_Y + 16.0f ? 0.8f : 0.0f) - T.dark) * fm_minf(1.0f, dt * 2.0f);
    if (place == CAVE) { cave_play(dt); T.dark += ((N.x < 246.0f && N.y < 190.0f ? 0.48f : 0.0f) - T.dark) * fm_minf(1.0f, dt * 2.0f); }
    if (place >= 8 && place < 12) {
        static float air;
        int roof = N.st == N_SWIM && N.y > FLOAT_Y + 8.0f && thing_block(N.x, N.y - 130.0f, N.y - 28.0f, 0, -1);
        T.dark += ((roof ? 0.92f : N.st == N_SWIM && N.y > FLOAT_Y + 16.0f ? 0.3f : 0.0f) - T.dark) * fm_minf(1.0f, dt * 2.4f);
        air = roof && N.spent ? air + dt : 0.0f;                             /* no air, and stone above: somebody tall reaches in */
        if (air > 1.3f && g.gone <= 0.0f) { g.gone = 0.01f; N.st = N_GONE; air = 0.0f; }
    }
    if (place == 10) {                   /* the third rope pulls tight, and the lake comes in */
        if (g.voice && g.done_t > 6.6f && river_y > 6.0f) { river_y = fm_maxf(6.0f, river_y - 21.0f * dt); T.shake = 1.0f; if (rf() < dt * 8.0f) snd(SND_NOISE, 200.0f + rf() * 160.0f, 0.3f, 200.0f, 0.0f); if (rf() < dt * 3.0f) snd(SND_TRI, 41.0f + rf() * 8.0f, 0.3f, 420.0f, 0.0f); }
        else T.shake = fm_maxf(0.0f, T.shake - dt * 0.8f);
    }
    if (place == 11) {
        float was = eye_t;
        if (eye_t > 0.0f || (N.x > 800.0f && N.st == N_GROUND)) { eye_t += dt; V.cine = 1.0f; }
#define AT_(x) (was < (x) && eye_t >= (x))
        if (AT_(7.6f)) { snd(SND_NOISE, 120.0f, 0.5f, 900.0f, 0.0f); snd(SND_TRI, 36.7f, 0.5f, 1500.0f, 0.0f); }
        if (AT_(10.0f)) { horn_inc = 3575000u; horn_on = 1; }
        if (AT_(16.0f)) horn_on = 0;
        if (AT_(17.0f)) { snd(SND_SINE, 349.2f, 0.12f, 900.0f, 0.0f); }
        if (AT_(17.7f)) { snd(SND_SINE, 293.7f, 0.12f, 1600.0f, 0.0f); }
        if (AT_(23.0f)) { app_say("THE MOUNTAIN IS ALIVE", "END OF PART ONE"); g.msg_until = plat_ms() + 60000u; }
        if (AT_(29.5f)) { snd(SND_TRI, 73.4f, 0.30f, 2600.0f, 0.0f); snd(SND_SINE, 146.8f, 0.14f, 2600.0f, 0.0f); }           /* it hums; the light goes */
        if (eye_t > 34.0f) { g.start = 0; set.last = 0; keep_it(); go_to(PATH[0]); begin(); g.fade = 0.0f; g.st = ST_TITLE; g.msg_until = 0; hum_note = -1; return; }          /* and home */
        T.shake = eye_t > 7.6f && eye_t < 12.0f ? 0.7f : fm_maxf(0.0f, T.shake - dt);
    }
    if (g.gone > 0.0f) {
        g.gone += dt; g.fade = fm_clampf(g.gone * 1.6f - 0.5f, 0.0f, 1.0f);
        if (g.gone > 1.9f) {
            float s = (float)ROOM->safe[0];
            for (i = 0; i < ROOM->nsafe; i++) if ((float)ROOM->safe[i] < N.x + 4.0f) s = (float)ROOM->safe[i];
            g.gone = 0.0f; nilo_put(s, ground(s), 1); N.land = 2.6f; g.go = 0; on_rope = -1; caught = 0;
            for (i = 0; i < nod; i++) if (od_[i].t == O_TALL) { ob[i].st = 0; ob[i].x = (float)od_[i].a; ob[i].vx = -1.0f; } else if (od_[i].t == O_TREE) ob[i].t = 0.0f;
            snd(SND_SINE, 293.7f, 0.10f, 700.0f, 0.0f); snd(SND_SINE, 349.2f, 0.07f, 1500.0f, 0.0f);
        }
    } else if (eye_t > 29.5f) g.fade = fm_minf(1.0f, (eye_t - 29.5f) * 0.29f);
    else if (!g.to_next) g.fade = fm_maxf(0.0f, g.fade - dt * 0.8f);
    voice_play(dt);
    if (place < CAVE && N.x > world_w - 26.0f) next_place();
    if (place == HALL) { hall_step(dt); if (hall.roll >= 1.0f && !g.side && fm_fabsf(N.x - DOOR_X) < 24.0f && N.y > 506.0f) { g.side = 4; g.go = 0; } }
    leave(dt);
}

/* what happens at the Steps: the wheels, the bells, and running out of breath under a roof */
static void steps_play(float dt, uint32_t hit)
{
    int i, grab = (g.keys & K_GRAB) != 0, at = -1;
    for (i = 0; i < 2; i++) if (N.st == N_GROUND && fm_fabsf(N.x - WHEEL_X[i]) < 24.0f) at = i;
    if (at >= 0 && grab && T.level == river_y) {
        static float cr;
        T.turn += dt * 0.8f; T.spin[at] += dt * 3.0f; cr += dt; N.vx = 0.0f; g.go = 0;
        if (cr > 0.14f) { cr = 0.0f; snd(SND_TRI, 90.0f + 40.0f * rf(), 0.16f, 45.0f, 0.0f); }
        if (T.turn >= 1.0f) { T.turn = -1.2f; T.level = T.level > 220.0f ? WATER_HIGH : WATER_LOW; snd(SND_TRI, 65.4f, 0.4f, 700.0f, 0.0f); }
    } else T.turn = T.turn < 0.0f ? fm_minf(0.0f, T.turn + dt) : fm_maxf(0.0f, T.turn - dt);
    if (hit & K_GRAB) for (i = 0; i < 3; i++) if (N.st == N_SWIM && fm_fabsf(N.x + (float)N.dir * 6.0f - BELLS[i].x) < 30.0f && fm_fabsf(N.y - 20.0f - BELLS[i].y) < 34.0f) { bell_ring(i); break; }
    {                                    /* no air, and stone above: somebody tall reaches in */
        static float t;
        t = N.st == N_SWIM && N.spent && T.dark > 0.5f ? t + dt : 0.0f;
        if (t > 1.3f && g.gone <= 0.0f) { g.gone = 0.01f; N.st = N_GONE; t = 0.0f; }
    }
    voice_play(dt);
    if (g.voice && g.done_t > 0.7f && !T.hair) { T.hair = 1; app_say("ON THE WEDGE:", "ONE LONG WHITE HAIR"); }
    if (N.x > world_w - 62.0f && !g.voice) N.x = world_w - 62.0f;
    if (N.x > world_w - 30.0f) next_place();
    leave(dt);
}

/* what happens in the village: the shell, the silence, the boat's knot, the road out */
#define CUT_STOP 6.0f                    /* in the look at the village: from here on the child may stop */
static void cut_step(float dt)           /* he has the shell. Up there: the mountain goes out, then the far windows, then the near ones; and a child stops in the middle of a skip */
{
    float t = V.cut += dt;
    g.go = g.running = 0; g.hit_k = 0; hum_note = -1; N.humming = 0;
    if (!V.still) {
        g.fade = t < 0.5f ? fm_minf(1.0f, t * 2.4f) : fm_maxf(0.0f, 1.5f - t);
        if (V.wave < 4 && t > 2.3f + 0.6f * (float)V.wave) {
            col_only = V.wave++; colours(1); col_only = -1;
            snd(SND_SINE, V.wave == 1 ? 55.0f : 130.0f - 12.0f * (float)V.wave, 0.4f, V.wave == 1 ? 1500.0f : 420.0f, -14.0f); snd(SND_NOISE, 500.0f, 0.10f, 200.0f, -300.0f);
        }
        if (t > CUT_STOP && fm_sinf(draw_t * 6.28318f) > 0.9f) { V.still = 1; V.since = 0.0f; V.tstop = draw_t; g.dark = 1; colours(1); snd(SND_SINE, 110.0f, 0.4f, 1300.0f, -40.0f); }
        return;
    }
    V.since += dt;
    if (V.since > 1.9f) g.fade = fm_minf(1.0f, (V.since - 1.9f) * 2.0f);
    if (V.since > 2.5f) { V.cut = 0.0f; g.fade = 1.0f; g.camx = N.x - 120.0f; g.camy = 200.0f; cam_z = 1.5f; }
}
static void answer(float dt)             /* he hums, the others hum along; he stops, and the mountain hums it back to him */
{
    int k = hum_note;
    V.glow = fm_maxf(0.0f, V.glow - dt * 0.9f);
    if (V.shell || !V.act) return;
    if (k >= 0) {
        if (tune.back) { tune.back = tune.n = 0; }                           /* he goes on: it listens again */
        if (!tune.n) tune.t = 0.0f;
        if (k != tune.last && tune.n < NTUNE) {
            tune.at[tune.n] = tune.t; tune.key[tune.n++] = (uint8_t)k; tune.all++;
            snd(SND_SINE, midi_hz(65.0f + (float)k), 0.05f, 500.0f, 0.0f); snd(SND_TRI, midi_hz(53.0f + (float)k), 0.05f, 700.0f, 0.0f);
        }
        tune.quiet = 0.0f;
    } else if (tune.n && !tune.back && (tune.quiet += dt) > 0.9f) { tune.back = 1; tune.t = -dt; }
    tune.last = k;
    if (!tune.n) return;
    tune.t += dt;
    if (tune.back && tune.back <= tune.n && tune.t >= tune.at[tune.back - 1]) {       /* an octave lower, and as large as it is */
        float m = 41.0f + (float)tune.key[tune.back++ - 1];
        snd(SND_TRI, midi_hz(m), 0.42f, 1100.0f, 0.0f); snd(SND_SINE, midi_hz(m), 0.34f, 1500.0f, 0.0f); snd(SND_SINE, midi_hz(m + 12.0f), 0.12f, 900.0f, 0.0f);
        V.glow = 1.0f;
    }
    if (tune.back > tune.n && tune.t > tune.at[tune.n - 1] + 1.3f) tune.back = tune.n = 0;
}
/* who is speaking: a small bubble over them, or at the edge of the picture on the side where they are */
static void speaker(float cx, float cy)
{
    static const int8_t WHO[13] = {-1, 6, -1, 4, 4, 0, -1, 0, -1, -1, -1, -1, -1};             /* by V.act: one of FOLK, or 6, Nilo */
    int k_ = her(), w = V.act > 12 || V.still || plat_ms() >= g.msg_until ? -1 : k_ >= 0 ? (HER[k_].who < 0 ? -1 : 0) : WHO[V.act];
    float x, y, d, e = 120.0f / Z - 15.0f, pop;
    if (w < 0 || g.st == ST_TITLE || (V.fall > 0.5f && V.line == 1 && V.act == 9)) return;
    x = (w == 6 ? N.x : folk_x(w, draw_t, &d)) + 9.0f - cx; y = (w == 6 ? N.y - 57.0f : w == 4 ? 162.0f : w == 3 ? 183.0f : 175.0f) - cy;
    x = fm_clampf(x, 120.0f - e, 120.0f + e); pop = fm_minf(1.0f, 0.3f + V.tale * 5.0f);
    limb(x - 5.0f, y + 5.0f, 2.6f, x - 9.0f, y + 12.0f, 0.5f, RGB(252, 244, 222), RGB(252, 244, 222));
    ell(x, y, 12.5f * pop, 8.5f * pop, RGB(252, 244, 222), 32);
    if (k_ >= 0 && HER[k_].who == 1) {   /* no words for it */
        float b = 1.0f + 0.12f * fm_sinf(draw_t * 6.0f);
        for (int q = -1; q < 2; q += 2) { ell(x + 2.3f * b * (float)q, y - 1.4f * b, 2.7f * b, 2.6f * b, RGB(224, 70, 70), 32); limb(x + 3.0f * b * (float)q, y - 0.6f, 1.7f, x, y + 4.0f * b, 0.8f, RGB(224, 70, 70), RGB(224, 70, 70)); }
        return;
    }
    for (int k = 0; k < 3; k++) { float b = fm_sinf(draw_t * 7.0f - (float)k * 0.9f); ell(x - 5.5f + 5.5f * (float)k, y - 1.6f * fm_maxf(0.0f, b), 1.7f, 1.7f, RGB(214, 104, 40), 32); }
}
static void evening(float dt)            /* before it: what they ask of him, and how he learns to walk, to climb, to pull, to hum */
{
    float was = V.tale;
    int a = V.act, fresh = !set.reached;
    V.tale += dt;
    if (a > 12) return;
    if (!a) {
        if (was < 2.3f && V.tale >= 2.3f) { eve_say(0); g.msg_until = plat_ms() + 2900u; }
        if (was < 5.3f && V.tale >= 5.3f) { app_say("AND THE VILLAGE", "HUMMED ALONG"); g.msg_until = plat_ms() + 2600u; }
        if (V.tale > 8.0f || (V.tale > 0.4f && (g.keys & K_JUMP))) { eve(1); dg.lost = 4; dg.st = DG_FOOT; dog_bark(); }                  /* and it is off, west */
        return;
    }
    if ((a == 1 || a == 5 || a == 7) && V.tale > 20.0f) eve(a);              /* he may not have seen it */
    if (a == 1) { if (N.x < 50.0f && !g.side) { g.side = 1; g.go = 0; } }
    else if (a == 4 && V.tale > 2.6f) eve(5);
    else if (a == 5 && N.x > 268.0f && N.x < 366.0f && N.st == N_GROUND) eve(6);
    else if (a == 6 || a == 9) {         /* the two of them */
        static uint32_t held;
        int skip = (g.keys & ~held & K_JUMP) != 0 && V.tale > 0.5f, k = her();
        held = g.keys;
        if (fm_fabsf(N.x - 294.0f) < 4.0f && fm_fabsf(N.vx) < 20.0f) N.dir = 1;
        if (k == 4) {                    /* it slips out of her hand */
            float t0 = V.fall; V.fall += dt; skip = 0;
            for (int i = 0; i < 3; i++) { float at_ = FALL * 0.08f * (float)(i + 1); if (t0 < at_ && V.fall >= at_) { if (i < 2) snd(SND_TRI, 880.0f, 0.12f, 90.0f, -300.0f); else { snd(SND_NOISE, 2600.0f, 0.3f, 200.0f, -3000.0f); for (int q = 0; q < 5; q++) bubble(438.0f + 4.0f * (float)q, 246.0f + 3.0f * (float)q); } } }
            if (V.fall > FALL * 0.24f && V.fall < FALL && (int)(V.fall * 5.0f) != (int)(t0 * 5.0f)) { float bx, by; shell_at(V.fall, &bx, &by); bubble(bx, by - 4.0f); }
            if (t0 < FALL && V.fall >= FALL) { snd(SND_SINE, 587.3f, 0.12f, 700.0f, 0.0f); snd(SND_SINE, 880.0f, 0.07f, 1100.0f, 0.0f); }
        }
        if (V.tale > HER[k].t || skip) {
            V.line++; V.tale = 0.0f;
            if (V.line == (a == 6 ? 3 : 4)) eve(a + 1); else her_say();
        }
    }
    else if (a == 7 && tune.back && tune.all > 2) eve(8);
    else if (a == 8 && !tune.back && !tune.n && V.tale > 2.8f) eve(9);
    else if (a == 10 && N.st == N_SWIM) eve(11);
    else if (a == 11 && !V.shell && N.st == N_SWIM && N.y > 340.0f && fm_fabsf(N.x - SHELL_X) < 44.0f) eve(12);
    if (V.act < 10 && N.x > 366.0f) {    /* not yet. (Whoever has been further may go where he likes) */
        if (fresh) { N.x = 366.0f; N.vx = 0.0f; g.go = 0; if (plat_ms() > g.msg_until) eve_say(V.act); }
        else { V.act = 10; V.fall = FALL; }
    }
}
/* the boat. Shove at it while it is tied and it strains, and he is shown what holds it: a stake in the riverbed. Hands on that, and up */
static void mooring(float dt, int grab)
{
    int near_ = N.st == N_SWIM && fm_fabsf(N.x - STAKE_X) < 28.0f && N.y > 366.0f, way = ferry.x > N.x ? 1 : -1, shove;
    float want = 0.0f;
    static float cr;
    V.hop = fm_maxf(0.0f, V.hop - dt); V.lookgap -= dt;
    if (V.look > 0.0f) { V.look -= dt; return; }
    if (!ferry.tied || !V.still) { V.held = 0; V.strain = 0.0f; return; }
    cr += dt;
    shove = (N.st == N_SWIM && N.y < FLOAT_Y + 6.0f && fm_fabsf(N.x - ferry.x) < 58.0f && fm_fabsf(N.x - ferry.x) > 34.0f && (grab || N.dir == way) && (g.go || g.keys & (K_LEFT | K_RIGHT) || grab)) || N.on_boat;
    if (shove) {
        want = N.on_boat ? 0.0f : 11.0f * (float)way; V.tug += dt;
        if (cr > 0.25f && want != 0.0f) { cr = 0.0f; snd(SND_TRI, 105.0f + 30.0f * rf(), 0.14f, 70.0f, 0.0f); }
        if (V.tug > 0.7f && V.lookgap <= 0.0f) { V.look = 3.4f; V.lookgap = 20.0f; V.tug = 0.0f; app_say("THE BOAT IS TIED DOWN", "PULL THE STAKE OUT"); g.msg_until = plat_ms() + 3600u; snd(SND_SINE, 440.0f, 0.10f, 500.0f, 0.0f); }
    } else V.tug = 0.0f;
    V.strain += (want - V.strain) * fm_minf(1.0f, dt * 6.0f);
    if (!grab || !near_) { V.held = 0; V.untie = fm_maxf(0.0f, V.untie - dt * 0.5f); return; }
    if (!V.held) { V.held = 1; N.dir = way; snd(SND_TRI, 196.0f, 0.2f, 90.0f, 0.0f); if (!(g.keys & K_JUMP)) { app_say("HOLD ON, AND PULL UP:", "GRAB + JUMP TOGETHER"); g.msg_until = plat_ms() + 5000u; } }
    if (g.keys & K_JUMP) {               /* it gives a little, and a little more */
        V.untie += dt * (0.45f + 0.4f * fm_fabsf(fm_sinf(V.tale * 7.0f)));
        if (cr > 0.13f) { cr = 0.0f; snd(SND_TRI, 95.0f + 120.0f * V.untie, 0.22f, 60.0f, 0.0f); bubble(STAKE_X - 8.0f + 16.0f * rf(), ground(STAKE_X) - 3.0f); }
    } else V.untie = fm_maxf(0.0f, V.untie - dt * 0.12f);
    N.x += (STAKE_X - 9.0f * (float)N.dir - N.x) * fm_minf(1.0f, dt * 10.0f); N.y += (ground(STAKE_X) - 4.0f - 13.0f * V.untie - N.y) * fm_minf(1.0f, dt * 12.0f); N.vx = N.vy = 0.0f; g.go = 0;
    if (V.untie >= 1.0f) {
        ferry.tied = V.held = 0; V.untie = 0.0f; V.strain = 0.0f; V.hop = 1.2f; N.vy = -150.0f;
        for (int q = 0; q < 9; q++) bubble(STAKE_X - 14.0f + 3.4f * (float)q, ground(STAKE_X) - 4.0f - 5.0f * (float)(q % 3));
        snd(SND_NOISE, 1500.0f, 0.3f, 200.0f, 1500.0f); snd(SND_TRI, 73.4f, 0.4f, 260.0f, 60.0f); snd(SND_SINE, 587.3f, 0.14f, 700.0f, 0.0f);
        app_say("THE BOAT IS FREE!", "HOLD GRAB, AND SWIM EAST"); g.msg_until = plat_ms() + 6000u;
    }
}
static void village_play(float dt)
{
    int grab = (g.keys & K_GRAB) != 0;
    answer(dt); evening(dt);
    if (!V.shell && N.st == N_SWIM && fm_fabsf(N.x + (float)N.dir * 7.0f - SHELL_X) < 19.0f && N.y > ground(SHELL_X) - 26.0f && grab) {
        V.shell = 1; V.act = 13; V.cut = 0.001f; g.msg_until = 0;            /* and in that moment, it stops */
        snd(SND_SINE, 587.3f, 0.16f, 700.0f, 0.0f); snd(SND_SINE, 880.0f, 0.10f, 1100.0f, 0.0f); return;
    }
    if (V.still && !g.dark && V.since > 0.5f) { g.dark = 1; colours(1); }
    if (V.still && !V.seen && V.since > 1.2f && (N.st != N_SWIM || N.y < FLOAT_Y + 5.0f)) { V.seen = 1; V.cine = CINE; g.go = 0; }
    if (V.cine > 0.0f) { V.cine -= dt; }
    V.tale += V.act > 12 ? dt : 0.0f; mooring(dt, grab);
    if (N.x > world_w - 26.0f) next_place();
    leave(dt);
}

#ifdef PLAT_HOST
static float au_x = -1.0f, au_j = -1.0f;                                     /* the tests walk him: to here; and jump on passing there */
static int au_run, au_sing = -1, au_duet = -1;
#endif
static void play(float dt, uint32_t hit)
{
    if (V.cut > 0.0f) { cut_step(dt); return; }
    int mv = ((g.keys & K_RIGHT) ? 1 : 0) - ((g.keys & K_LEFT) ? 1 : 0), i, note = -1, jump = (hit & K_JUMP) != 0;
    if (place == 2 && N.st == N_SWIM && N.x > 1446.0f && N.x < 1600.0f && N.y > 300.0f && !g.side) { g.side = 3; g.go = 0; }                 /* under the temple: there is more of it */
    if (V.cine > 0.0f || g.to_next || g.side || cave.hold > 0.0f || listening() || (!place && (!V.act || V.act == 6 || V.act == 9 || V.look > 0.0f))) { mv = 0; jump = 0; g.go = 0; g.running = 0; g.hit_k = 0; }
    uint32_t now = plat_ms();
    float left = dt;
    for (i = 0; i < 2; i++) {            /* a second quick tap runs */
        uint32_t k = i ? K_RIGHT : K_LEFT;
        if (hit & k) { if (g.tap_key == i && now - g.tap_at[i] < 330u) g.running = 1; g.tap_key = i; g.tap_at[i] = now; }
    }
    if (!mv) { if (now - g.tap_at[g.tap_key] > 330u) g.running = 0; }
    if (mv) g.go = 0;
    if (!place && V.act == 6 && fm_fabsf(N.x - 294.0f) > 3.0f) mv = N.x < 294.0f ? 1 : -1;                  /* to her side */
    if (g.gone > 0.0f) g.go = g.hop = 0;
    if (g.hop && N.st == N_GROUND) g.go = g.hop = 0;                         /* down from a vine: he waits for you */
    if (!mv && g.go) mv = g.go > 0 ? 1 : -1;
    if (!g.voice && fm_fabsf(N.x - (VOICE_X - 34.0f)) < 34.0f && (g.keys & K_GRAB) && N.st == N_GROUND) { mv = 0; g.go = 0; }
    for (i = 0; i < 5; i++) if (g.keys >> HUMK[i] & 1u) note = HUMK[i];
    if (g.gone > 0.0f) { mv = 0; jump = 0; note = -1; }
    if (spook.t >= 0.0f && spook.t < 4.4f) { mv = 0; jump = 0; note = -1; g.go = 0; }      /* he stands and stares */
    if (N.st == N_SWIM && N.y > FLOAT_Y + 6.0f) note = -1;                  /* no humming under water */
#ifdef PLAT_HOST
    if (au_duet >= 0) {                  /* a tester who holds the low notes for the stones, and then sings the high ones */
        int s_ = ob[au_duet].on, r_ = (int)(ec.t / 2.4f); float q_ = ec.t / 2.4f - (float)r_;
        note = -1; if (ec.mode == 1 && r_ < 3 && q_ > 0.12f && q_ < 0.9f) note = HUMK[cseq[au_duet][2 * r_]];
        if (ec.on && s_ < 3 && ec.hum == cseq[au_duet][2 * s_]) note = HUMK[cseq[au_duet][2 * s_ + 1]];
        if (ob[au_duet].st == 3) au_duet = -1;
    }
#endif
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
#ifdef PLAT_HOST
        if (g.gone > 0.0f) au_x = au_j = -1.0f;
        if (au_x >= 0.0f) { mv = N.x < au_x ? 1 : -1; if (fm_fabsf(N.x - au_x) < 2.5f) { mv = 0; au_x = -1.0f; } g.running = au_run; g.go = 0; }
        if (au_j >= 0.0f && (N.x - au_j) * (float)N.dir >= 0.0f) { jump = 1; au_j = -1.0f; }
#endif
        if (N.st != N_GONE) nilo_step(s, mv, g.running || g.go == 2 || g.go == -2 || (g.keys & K_RUN), V.cine <= 0.0f && (g.keys & K_DUCK) != 0, jump, V.cine <= 0.0f && (g.keys & K_JUMP) != 0, (g.keys & K_GRAB) != 0);
        jump = 0; left -= s;
    }
    if (N.st == N_ROPE && was_st != N_ROPE) { g.with = 0; if (on_rope == 0 || was_st == N_GROUND) g.go = 0; else g.go = N.dir; }
    if (was_st == N_ROPE && N.st == N_AIR) { g.go = N.dir; g.hop = 1; }
    ropes_step(still_t > 0.0f && on_rope < 0 ? 0.0f : dt);
    if (N.st == N_ROPE) { float hx, hy; vine_hand(on_rope, &hx, &hy); N.x = hx - (float)N.dir * 2.5f; N.y = hy + 37.0f; }                      /* his hands are where the vine is now, not where it was */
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
    for (i = 0; i < npods && still_t <= 0.0f; i++) {
        float d = fm_fabsf(N.x - pods[i].x);
        int by_tree = ec.on && ec.hum >= 0 && fm_fabsf(ec.x - pods[i].x) < 190.0f && (pods[i].note > 4 || pods[i].note == ec.hum);
        for (int k = 0; k < nod; k++) if (od_[k].t == O_TREE && ob[k].t > 0.0f && (int)ob[k].hx == pods[i].note && fm_fabsf(ob[k].x - pods[i].x) < 260.0f) by_tree = 1;       /* a tree that keeps its note will do */
        if (by_tree || (N.humming && d < 190.0f && g.hum_t > 0.12f && (pods[i].note > 4 || HUMK[pods[i].note] == note)))  {
            if (pods[i].hold <= 0.0f && pods[i].open < 0.5f) { snd(SND_SINE, i ? 698.5f : 587.3f, 0.10f, 420.0f, 0.0f); snd(SND_SINE, i ? 1046.5f : 880.0f, 0.06f, 520.0f, 0.0f); }
            pods[i].hold = pods[i].keep;
        }
        pods[i].hold -= dt;
        pods[i].open = fm_clampf(pods[i].open + (pods[i].hold > 0.0f ? 2.8f : -0.9f) * dt, 0.0f, 1.0f);
    }
    g_keys = g.keys;
#ifdef PLAT_HOST
    if (au_sing >= 0) { static float w_; int i_ = au_sing, n_ = clen[i_]; w_ += dt; if (ob[i_].st == 3) au_sing = -1; else if (ob[i_].st == 2 && w_ > 0.35f) { w_ = 0.0f; hit |= 1u << HUMK[cseq[i_][(od_[i_].in & 1) ? n_ - 1 - ob[i_].on : ob[i_].on]]; } }
#endif
    if (nod) things_step(dt, hit);
    dog_step(dt);
#ifdef PLAT_HOST
    if (dg.a > 0.35f && dog_in_stone()) dog_bad++;
#endif
    if (carved_new >= 0) {
        int n = 0;
        char b[24], *e;
        for (i = 0; i < 8; i++) n += found >> i & 1;
        b[0] = 0; e = num(b, (uint32_t)n); *e = 0; put(b, sizeof b, " OF 8");
        app_say(n == 8 ? "THE LAST CARVING" : "AN OLD CARVING", n == 8 ? "ALL ARE ON THE TITLE PAGE: GLO" : b); carved_new = -1; g.look_t = 4.5f; keep_it();
    }
    if (g.look_t > 0.0f) g.look_t -= dt;
    if (caught && g.gone <= 0.0f) { caught = 0; g.gone = 0.01f; N.st = N_GONE; held_now = -1; snd(SND_SINE, 220.0f, 0.14f, 900.0f, -40.0f); snd(SND_SINE, 349.2f, 0.10f, 1400.0f, 0.0f); }
    if (place >= 3) { room_play(dt); return; }
    if (place == 2) {
        steps_step(dt); river_step(dt); steps_play(dt, hit);
        if (g.gone > 0.0f) {
            g.gone += dt; g.fade = fm_clampf(g.gone * 1.6f - 0.5f, 0.0f, 1.0f);
            if (g.gone > 1.9f) { g.gone = 0.0f; nilo_put(1204.0f, ground(1204.0f), 1); N.land = 2.6f; g.go = 0; }
        } else if (!g.to_next) g.fade = fm_maxf(0.0f, g.fade - dt * 0.8f);
        return;
    }
    if (!place) { village_step(dt); village_play(dt); if (g.gone <= 0.0f && !g.to_next) g.fade = fm_maxf(0.0f, g.fade - dt * 0.8f); return; }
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
    voice_play(dt);
    if (N.x > world_w - 26.0f) next_place();
    leave(dt);
}

static void closer(uint32_t hit), closer_off(void);
static void input(float dt)
{
    uint32_t b, k;
    int32_t d;
    poll();
    b = g.hit_b; k = g.hit_k; g.hit_b = g.hit_k = 0;
    if (menu.on == 2) {
        d = plat_enc(EN_SELECT); if (!d) d = ((k & K_RIGHT) ? 1 : 0) - ((k & K_LEFT) ? 1 : 0);
        if (d) { menu.at = clamp(menu.at + (d > 0 ? 1 : -1), 0, found == 255u ? 8 : 7); snd(SND_TRI, 196.0f, 0.08f, 60.0f, 0.0f); }
        if (b & (1u << B_SEL | 1u << B_PLAY | 1u << B_HOME | 1u << B_GLO)) menu.on = 0;
        return;
    }
    if (g.st == ST_TITLE && !menu.on && (b >> B_GLO & 1u)) { menu.on = 2; menu.was = g.st; for (menu.at = 0; menu.at < 7 && !(found >> menu.at & 1u); menu.at++) ; if (!found) menu.at = 0; if (found == 255u) menu.at = 8; return; }
    if (menu.on) {
        d = plat_enc(EN_SELECT); if (!d) d = ((k & K_RIGHT) ? 1 : 0) - ((k & K_LEFT) ? 1 : 0);
        if (d) set.move = (uint8_t)clamp((int)set.move + (d > 0 ? 1 : -1), 0, NMOVE - 1);
        if (b & (1u << B_SEL | 1u << B_PLAY | 1u << B_HOME)) { menu.on = 0; g.st = menu.was; g.go = g.twist = g.running = 0; g.kn_ago = 9.0f; keep_it(); }
        if (!(b >> B_HOME & 1u)) return;
    } else if (b >> B_SEL & 1u) { menu.on = 1; menu.was = g.st; if (g.st == ST_PLAY) g.st = ST_PAUSE; hum_note = -1; closer(0); return; }
    if (b >> B_PLAY & 1u) {
        if (g.st == ST_TITLE) { go_to(PATH[g.start]); begin(); g.st = ST_PLAY; closer_off(); set.last = (uint8_t)g.start; keep_it(); app_say(TITLES[g.start].name, ""); g.msg_until = plat_ms() + 2600u; }
        else { g.st = g.st == ST_PLAY ? ST_PAUSE : ST_PLAY; hum_note = -1; }
    }
    if ((b >> B_GLO & 1u) && g.st != ST_TITLE && g.gone <= 0.0f && V.cine <= 0.0f && V.cut <= 0.0f && (place || (V.act && V.act != 6 && V.act != 9))) hint();
    if ((b >> B_HOME & 1u) && g.st != ST_TITLE) { g.start = path_at(); keep_it(); go_to(PATH[g.start]); begin(); g.fade = 0.0f; g.st = ST_TITLE; g.msg_until = 0; hum_note = -1; }
    if (g.st == ST_TITLE) opens(k, dt);
    if (g.st == ST_TITLE && (k & (K_LEFT | K_RIGHT))) { if ((k & K_RIGHT) && g.start >= set.reached) shut_t = 2.6f; g.start = clamp(g.start + ((k & K_RIGHT) ? 1 : -1), 0, set.reached); if (PATH[g.start] != place) { go_to(PATH[g.start]); begin(); g.fade = 0.0f; g.st = ST_TITLE; } }
    d = plat_enc(EN_SELECT); if (g.st == ST_PLAY) knob(dt, d);
    else if (d && g.st == ST_TITLE) { if (d > 0 && g.start >= set.reached) shut_t = 2.6f; g.start = clamp(g.start + (d > 0 ? 1 : -1), 0, set.reached); if (PATH[g.start] != place) { go_to(PATH[g.start]); begin(); g.fade = 0.0f; g.st = ST_TITLE; } }
    d = plat_enc(EN_K2); if (d) g.panx = fm_clampf(g.panx + (float)d * 9.0f, -90.0f, 90.0f);
    d = plat_enc(EN_K1); if (d) g.pany = fm_clampf(g.pany - (float)d * 7.0f, -60.0f, 40.0f);
    d = plat_enc(EN_PRESET); if (d) g.numbers = d > 0;
    d = plat_enc(EN_K3); if (d) g.zuser = fm_clampf(g.zuser + (float)d * 0.04f, 0.7f, 1.5f); (void)plat_enc(EN_K4); (void)plat_enc(EN_ALGO);
    closer(g.st == ST_PLAY ? k : 0u);
    if (g.st == ST_PLAY) play(dt, k);
}

/* ================================================================ the world === */
/* how close to look: close on him and on faces, wide where there is something to work out or to see */
static struct { int on, was, held; uint32_t at; } close_;                    /* held: while it is held; a quick tap: until the next one */
static void closer(uint32_t hit)
{
    uint32_t now = plat_ms();
    if (hit & K_CLOSE) { close_.was = close_.on; close_.on = close_.held = 1; close_.at = now; }
    if (close_.held && !(g.keys & K_CLOSE)) { close_.held = 0; if (close_.was || now - close_.at > 300u) close_.on = 0; }
}
static void closer_off(void) { close_.on = close_.held = 0; }
static float want_zoom(void)
{
    float x = N.x;
    if (!place) {
        if (V.cine > 0.0f) { float t = CINE - V.cine; return t < 1.7f ? 1.5f : t < 5.4f ? 2.0f : t < 9.0f ? 0.76f : 1.1f; }
        if (g.shot < 2.6f || !V.act) return 0.78f;
        if (V.act == 6 || V.act == 7 || (V.act == 9 && V.line != 1)) return 1.9f;
        if (V.act == 8) return 0.9f;
        if (V.look > 0.0f) return 1.0f;
        if (V.held) return 1.6f;
        if (N.st == N_SWIM) {
            if (N.y > FLOAT_Y + 14.0f) return !V.shell && fm_fabsf(x - SHELL_X) < 70.0f && N.y > 340.0f ? 1.5f : V.since > 0.0f && V.since < 3.0f ? 1.5f : 1.15f;
            return x > 1080.0f || (!ferry.tied && fm_fabsf(x - ferry.x) < 60.0f) ? 0.86f : 1.05f;
        }
        return x < 230.0f ? 1.65f : x < 372.0f ? 1.9f : x < 600.0f ? 1.4f : x < 1200.0f ? 0.86f : x < 1290.0f ? 1.3f : 1.65f;
    }
    if (place == 2) {
        if (g.voice) return g.done_t < 4.6f ? 2.0f : 0.74f;
        if (g.shot < 3.2f) return 0.76f;
        if (x < 600.0f && (T.shake > 0.0f || x > 420.0f || fm_fabsf(x - 282.0f) < 26.0f)) return 0.76f;             /* the wheel, the crate and the arch */
        if (T.shake > 0.3f) return 0.76f;                 /* something big is moving */
        if (T.dark > 0.4f) return 0.95f;
        if (N.st == N_SWIM) return x > 1790.0f ? (N.y > FLOAT_Y + 14.0f ? 0.95f : 0.80f) : N.y > FLOAT_Y + 14.0f ? 1.15f : 0.9f;
        return x < 540.0f ? 1.6f : x < 1000.0f ? 0.9f : x < 1390.0f ? 1.25f : x < 2196.0f ? 0.86f : g.wedge > 0.05f ? 1.5f : 1.05f;
    }
    if (g.look_t > 0.0f && fm_fabsf(N.vx) < 90.0f) return 1.9f;
    if (place == 11) return eye_t > 0.0f ? 0.76f : g.shot < 3.2f ? 0.78f : 1.5f - 0.6f * fm_clampf((x - 300.0f) * 0.002f, 0.0f, 1.0f);
    if (place == 10 && g.voice && g.done_t > 6.6f) return N.st == N_SWIM ? 0.8f : 1.1f;
    if (place >= 3) {
        if (g.voice) return N.vx > 20.0f && g.done_t > 9.0f ? 1.5f : g.done_t < 1.2f ? 1.3f : 0.74f;
        if (g.shot < 3.2f) return 0.78f;
        if (g.wedge > 0.05f) return 1.6f;
        for (int i = 0; i < ROOM->nlook; i++) if (x > (float)ROOM->look[i].x0 && x < (float)ROOM->look[i].x1) return (float)ROOM->look[i].z * 0.02f;
        return ROOM->voice && x > (float)ROOM->voice - 160.0f ? 1.0f : 1.6f;
    }
    if (g.voice) return N.vx > 20.0f && g.done_t > 9.0f ? 1.5f : g.done_t < 1.2f ? 1.3f : 0.74f;
    if (g.shot < 3.0f && x < 200.0f) return 0.78f;
    if (N.st == N_ROPE) return on_rope ? 0.72f : 0.84f;
    return x < 290.0f ? 1.65f : x < 590.0f ? 1.35f : x < 872.0f ? 1.65f : x < 1190.0f ? 0.88f : x < 1228.0f ? 1.3f : x < 1492.0f ? 0.78f : x < 1560.0f ? 1.3f : x < 1650.0f ? 0.84f : x < 1700.0f ? 1.3f : x < 1985.0f ? 0.72f : x < 2100.0f ? 1.6f : g.wedge > 0.05f ? 1.6f : 1.0f;
}
/* ducked at the edge of a drop, and still: he looks down. How far (0-1, eased), which way, and where that ends */
#define THORNS_Y (place == 1 ? 238.0f : 268.0f)
static struct { float k, t, foot; int side, once; } peer;
static void peer_step(float dt)
{
    int s, i, on = 0;
    if (N.st == N_GROUND && N.ducked && N.vx < 9.0f && N.vx > -9.0f && V.cine <= 0.0f)
        for (s = 0; s < 2 && !on; s++) for (i = 8; i <= 32 && !on; i += 4) {
            int d = s ? -N.dir : N.dir;
            float x = N.x + (float)(d * i), g_ = ground(x), f;
            if (stone_at(x, N.y - 16.0f, N.y - 3.0f)) break;
            if (g_ > N.y + 7.0f && g_ < N.y + 30.0f && i < 32) continue;
            f = thing_floor(x, N.y, g_, -1); if (f > RIVER_Y && f < 396.0f) f = RIVER_Y;
            if (f > N.y + 34.0f) { on = 1; peer.side = d; peer.foot = f > 396.0f ? THORNS_Y + 34.0f : f; }
        }
    if (place == 1 && !peer.once && N.st == N_GROUND && N.x > 1236.0f && N.x < 1318.0f) { peer.once = 1; app_say("WHAT IS DOWN THERE?", "DUCK AT AN EDGE TO LOOK"); }
    peer.t = on ? peer.t + dt : 0.0f;
    if (peer.t > 0.3f) { peer.once = 1; peer.k = fm_minf(1.0f, peer.k + dt * 3.0f); } else if (!on) peer.k = fm_maxf(0.0f, peer.k - dt * 3.0f);
}
static void camera(float dt)
{
    float tx, ty, a = fm_minf(1.0f, dt * 2.6f), zt, m, low;
    g.shot += dt;
    if (g.st == ST_TITLE) { tx = (place == 2 ? 270.0f : place == 1 ? 236.0f : place ? 330.0f : 150.0f) + 60.0f * fm_sinf(g.t * 0.11f); ty = 60.0f; g.camx = tx; g.camy = ty; cam_z = 1.0f; return; }
    if (V.cut > 0.5f) {                  /* the village, without him */
        if (V.cut < 4.7f) { g.camx = 34.0f; g.camy = 52.0f; cam_z = 0.78f; return; }
        a = fm_minf(1.0f, dt * 2.2f); g.camx += (62.0f - g.camx) * a; g.camy += (25.0f - g.camy) * a; cam_z += (2.0f - cam_z) * a; return;
    }
    if (V.act == 9 && V.line == 1 && V.fall > 0.3f && !place) {              /* where it goes */
        shell_at(V.fall, &tx, &ty); a = fm_minf(1.0f, dt * 5.0f); g.camx += (tx - 112.0f - g.camx) * a; g.camy += (fm_minf(ty - 130.0f, 236.0f) - g.camy) * a; cam_z += (1.0f - cam_z) * fm_minf(1.0f, dt * 2.0f); return;
    }
    peer_step(dt);
    zt = want_zoom();
    if (peer.k > 0.0f) zt = fm_minf(zt, fm_maxf(0.8f, 240.0f / (peer.foot - N.y + 74.0f)));
    if (zt > 1.35f && (N.vx > 95.0f || N.vx < -95.0f)) zt = 1.35f;           /* running, he needs to see further */
    { int c = close_.on && V.cine <= 0.0f;
    zt = fm_clampf(c ? fm_maxf(2.0f, zt * 1.25f) : zt * g.zuser, 0.72f, 2.2f);
    if (N.st != N_GONE) cam_z += (zt - cam_z) * fm_minf(1.0f, dt * (c ? 4.0f : V.cine > 0.0f ? 1.9f : 1.35f)); }
    if (fm_fabsf(zt - cam_z) < 0.0015f) cam_z = zt;
    if (N.vx > 8.0f || N.vx < -8.0f) { g.panx *= 1.0f - fm_minf(1.0f, dt * 2.0f); g.pany *= 1.0f - fm_minf(1.0f, dt * 2.0f); }
    N.look = g.panx * (float)N.dir * (1.0f / 60.0f);
    tx = N.x - 120.0f + ((float)N.dir * 20.0f + N.vx * 0.22f) / fm_maxf(cam_z, 1.0f) + g.panx;
    if (N.st == N_ROPE) tx = ropes[on_rope].x - 112.0f + (N.x - ropes[on_rope].x) * 0.35f + (float)N.dir * 14.0f + g.panx + (place == 6 && on_rope == 2 ? 58.0f : 0.0f);                    /* (the flower he is to land on, in the picture) */
    ty = (N.st == N_AIR ? fm_minf(N.y, g.camy + 190.0f) : N.y) - 168.0f + g.pany;
    if (N.st == N_SWIM) { float dp = fm_maxf(0.0f, N.y - FLOAT_Y); ty = RIVER_Y - 172.0f + dp * 1.12f + g.pany; if (cam_z > 1.0f) ty += (cam_z - 1.0f) * 34.0f * fm_minf(1.0f, dp * 0.02f); }
    if (cam_z > 1.0f && N.st != N_SWIM) ty -= (cam_z - 1.0f) * 26.0f;
    if (place == 2 && T.dark > 0.3f) ty += 34.0f * T.dark;
    if (V.cine > 0.0f && !place) {       /* she raises her arm to... what? */
        float t = CINE - V.cine;
        a = fm_minf(1.0f, dt * 2.3f);
        if (t > 1.7f && t < 5.4f) { tx = 323.0f - 120.0f; ty = 34.0f; }
        else if (t >= 5.4f && t < 9.0f) { tx = 330.0f; ty = 52.0f; }
        if (t > 2.3f && !V.told) { V.told = 1; app_say("GRANNY?", "SHE DOES NOT ANSWER"); g.msg_until = plat_ms() + 3000u; }
        if (t > 6.2f && V.told == 1) { V.told = 2; app_say("THE HUM HAS STOPPED", "ODA POINTS AT THE MOUNTAIN"); }
    }
    if (!place && (V.act == 6 || V.act == 7 || V.act == 9)) tx = 307.0f - 120.0f;
    if (place == CAVE && N.x < 400.0f && cave.st < 4) tx = cave.hold > 0.0f ? 176.0f : fm_minf(tx, N.x - 150.0f);         /* the hole, and what comes down before it */
    if (place == 2 && N.st == N_GROUND && fm_fabsf(N.x - 282.0f) < 26.0f) tx = 304.0f;
    if (place == 13 && N.x > 1990.0f && N.x < 2100.0f && N.y > 200.0f) { tx = 2058.0f; ty = 28.0f; }             /* at the second bell: both lifts, and all three floors */
    if (V.look > 0.0f && !place) { a = fm_minf(1.0f, dt * 3.0f); tx = STAKE_X - 120.0f; ty = V.look > 0.7f ? 232.0f : ty; }
    if (g.voice) { ty -= 26.0f * fm_minf(1.0f, g.done_t * 0.5f); }
    if (N.st == N_GONE) { tx = g.camx; ty = g.camy; }
    if (peer.k > 0.0f && N.st != N_GONE) {                                    /* his head at the top, the bottom of it at the bottom */
        ty = fm_maxf(ty, fm_minf(peer.foot + 18.0f - 200.0f - 40.0f / cam_z, N.y - 36.0f - 200.0f + 200.0f / cam_z)); tx += (float)peer.side * 34.0f * peer.k;
    }
    /* never past the ends of the world, however wide */
    m = cam_z < 1.0f ? 120.0f / cam_z - 120.0f : 0.0f;
    low = place >= 3 ? (place == HALL ? 346.0f : RIVER_Y < 900.0f ? 190.0f : room_low) : place == 1 ? 62.0f : fm_minf(250.0f, (place ? 467.0f : 489.0f) - (200.0f + 40.0f / cam_z));
    if (peer.k > 0.0f) low = fm_maxf(low, peer.foot + 18.0f - 200.0f - 40.0f / cam_z);
    tx = fm_clampf(tx, m, world_w - (float)SCR - m); ty = fm_clampf(ty, place == 10 ? -260.0f : -130.0f, low);
    if (fm_fabsf(tx - g.camx) > 260.0f && V.cine <= 0.0f && !V.seen) { g.camx = tx; g.camy = ty; }
    g.camx += (tx - g.camx) * a; g.camy += (ty - g.camy) * a * 0.9f;
    g.camx = fm_clampf(g.camx, m, world_w - (float)SCR - m);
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
        stamp(p->id, (float)p->x - ox, (float)p->y - oy, layer, p->flip, p->sway ? &w : 0);
    }
}
#define MANY(a, l) many(a, (int)(sizeof a / sizeof a[0]), l)

/* one of the Tall Ones: a hundred and more pixels of leg, and one pale light */
static void tall_one(float x, float y, float ph, float k, int look, float d)
{
    int jungle = place == 1 || place == 5 || place == 6 || place == 12;
    uint16_t c = c565(cmix(jungle ? (col_t){6, 20, 30} : (col_t){8, 8, 26}, jungle ? (col_t){34, 96, 80} : (col_t){56, 58, 92}, k)), e = c565(cmix(jungle ? (col_t){24, 60, 66} : (col_t){40, 42, 74}, jungle ? (col_t){60, 126, 100} : (col_t){86, 88, 124}, k));
    float bob = fm_sinf(ph * 12.566f) * 1.5f, hy = y - 74.0f + bob;
    for (int i = 0; i < 3; i++) {
        float fx, fy, kx, ky;
        gait(ph + (float)i * 0.333f, 15.0f, 9.0f, &fx, &fy);
        fx = fx * d + (float)(i - 1) * 5.0f;
        joint(x + (float)(i - 1) * 2.0f, hy, x + fx, y + fy, 40.0f, i == 1 ? 1.0f : -1.0f, &kx, &ky);
        limb(x + (float)(i - 1) * 2.0f, hy, 2.2f, kx, ky, 1.6f, c, e); limb(kx, ky, 1.6f, x + fx, y + fy, 1.1f, c, e);
    }
    limb(x, hy, 5.0f, x + 3.0f * d, hy - 32.0f, 3.0f, c, e);                     /* a cloak of a body, a long bent neck */
    limb(x + 3.0f * d, hy - 32.0f, 2.6f, x + 9.0f * d, hy - 45.0f, 2.0f, c, e); limb(x + 9.0f * d, hy - 45.0f, 4.0f, x + 14.0f * d, hy - 45.0f + (float)look * 2.0f, 3.2f, c, e);
    limb(x + 1.0f * d, hy - 26.0f, 1.5f, x + 5.0f * d, hy - 2.0f + bob, 1.0f, c, e);
    glow(x + 15.0f * d, hy - 45.0f + (float)look * 2.0f, 17.0f, look == 3 ? RGB(255, 190, 90) : RGB(206, 240, 236), look == 3 ? 0.9f : 0.55f);
    ell(x + 15.0f * d, hy - 45.0f + (float)look * 2.0f, 2.6f, 2.6f, RGB(236, 255, 246), 32);
}

static void falls(float x, float y)      /* the waterfall on the far cliff */
{
    int yy, xx, xa = (int)zx(x + 33.0f), xb = (int)zx(x + 55.0f), ya = (int)zy(y + 18.0f), yb = (int)zy(y + 180.0f);
    uint32_t c0 = spread(RGB(222, 244, 214)), c1 = spread(RGB(190, 226, 196));
    for (xx = xa < 0 ? 0 : xa; xx < xb && xx < SCR; xx++) {
        int k = (int)((float)(xx - xa) / (2.0f * Z));
        float sp_ = 0.55f + 0.09f * (float)(k * 5 % 4), o = g.t * sp_ + (float)k * 0.37f;
        for (yy = ya < by0 ? by0 : ya; yy < yb && yy < by1; yy++) {
            float q = (float)(yy - ya) / Z * 0.021f - o;
            q -= fm_floorf(q);
            cv_px[yy * SCR + xx] = mixs(cv_px[yy * SCR + xx], xx & 1 ? c0 : c1, (uint32_t)(12.0f + 11.0f * q));
        }
    }
    glow(x + 43.0f, y + 176.0f, 40.0f, RGB(214, 240, 210), 0.7f);
}

#define OUM_X (world_w > 2360.0f ? 104.0f / (world_w - 240.0f) : PAR[L_OUM])
static void ribbon(void)                 /* light from the Voice's mouth to the mountain. It looks like healing */
{
    float x0 = VOICE_X + 6.0f - g.camx, y0 = voice_g - 124.0f - g.camy, x1 = 206.0f - g.camx * OUM_X, y1 = 62.0f;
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

static void pollen(float cx, float cy)
{
    int i;
    float keep = Z;
    Z = 1.0f;
    for (i = 0; i < NMOTE; i++) {        /* pollen in the light */
        float z = 0.4f + g.mz[i] * 0.9f, x = g.mx[i] - cx * z, yy = g.my[i] - cy * z * 0.5f + 20.0f, tw = 0.55f + 0.45f * fm_sinf(g.t * 1.7f + (float)i * 1.9f);
        x -= fm_floorf(x / 260.0f) * 260.0f; yy -= fm_floorf(yy / 230.0f) * 230.0f;
        if (i % 6 == 0) glow(x, yy, 6.0f, RGB(255, 224, 130), 0.55f * tw);
        ell(x, yy, 0.6f + z * 0.55f, 0.6f + z * 0.55f, i % 6 == 0 ? RGB(255, 240, 180) : RGB(228, 244, 204), (uint32_t)(10.0f + 17.0f * tw));
    }
    Z = keep;
}

static void sky_draw(void)
{
    for (int y = by0; y < by1; y++) {    /* the sky */
        const uint16_t *s = sky_px + (y < SKY_H ? y : SKY_H - 1) * SCR;
        uint16_t *o = cv_px + y * SCR;
        for (int x = 0; x < SCR; x++) o[x] = s[x];
    }
}
static void backdrop(float cx, float cy)
{
    sky_draw();
    {                                    /* Oum. It breathes: nine seconds, two pixels */
        sway_t w = {0.0f, 0.0f, 0, 1.6f + 1.6f * fm_sinf(g.t * 0.7f)};
        stamp(S_OUM, -cx * OUM_X, 44.0f - cy * PAR[L_OUM], L_OUM, 0, &w);
    }
}
static void lantern(float x, float y)    /* hung from something, swinging a little */
{
    float a = 1.5f * fm_sinf(draw_t * 1.1f + x * 0.1f);
    if (x < -90.0f || x > 330.0f) return;
    stamp(S_LANTERN, x - 6.0f + a, y, L_PLAY, 0, 0);
    if (!g.dark) glow(x + a, y + 13.0f, 25.0f, RGB(255, 196, 100), 0.42f + 0.05f * fm_sinf(draw_t * 7.0f + x));
}
static void boat_draw(float cx, float cy)                                    /* and a lantern on a crook at its stern, so that it is found in the dark */
{
    float x = ferry.x - cx, y = ferry.y - cy, a = 0.10f * fm_sinf(draw_t * 1.3f) + ferry.vx * -0.004f, lx = x - 24.0f, ly = y - 27.0f;
    if (x < -110.0f || x > 350.0f) return;
    limb(x - 34.0f, y + 3.0f, 1.5f, x - 33.0f, y - 24.0f, 1.2f, RGB(70, 46, 30), RGB(196, 142, 84));
    limb(x - 33.0f, y - 24.0f, 1.2f, x - 29.5f, y - 29.0f, 1.0f, RGB(70, 46, 30), RGB(196, 142, 84)); limb(x - 29.5f, y - 29.0f, 1.0f, lx, ly - 1.0f, 0.9f, RGB(70, 46, 30), RGB(196, 142, 84));
    stamp(S_BOAT, x - 42.0f, y - 10.0f, L_PLAY, 0, 0);
    lx += 13.0f * fm_sinf(a);
    stamp(S_LANTERN, lx - 6.5f, ly, L_PLAY, 0, 0);
    ell(lx, ly + 13.5f, 2.6f, 3.4f, RGB(255, 236, 170), 26);
    { float k = place ? 0.5f : 1.0f, f = 0.05f * fm_sinf(draw_t * 7.0f); glow(lx, ly + 13.0f, 20.0f, RGB(255, 214, 124), (0.75f + f) * k); glow(lx + 8.0f, ly + 22.0f, 62.0f, RGB(255, 186, 92), (0.42f + f) * k); }
}
/* the lowest row of the screen where anything behind the ground still shows: below it nothing of the far layers is drawn */
static int behind_to(float cx, float cy)
{
    float low = 0.0f;
    for (int x = -4; x <= SCR + 4; x += 4) {
        float wx_ = cx + ZAX + ((float)x - ZAX) / Z, t = ground(wx_);
        if (place == 1) {
            if (wx_ > POOL0_X0 - 9.0f && wx_ < POOL0_X1 + 9.0f) t = POOL0_Y;
            else if ((wx_ > POOL1_X0 - 9.0f && wx_ < POOL1_X1 + 9.0f) || (wx_ > POOL2_X0 - 9.0f && wx_ < POOL2_X1 + 9.0f)) t = POOL1_Y;
        }
        if (t > low) low = t;
    }
    low = zy(low - cy) + 5.0f;
    return low < 0.0f ? 0 : low > (float)SCR ? SCR : (int)low;
}
static void him(float cx, float cy)      /* Nilo, his hum, and the lamp-shell he carries */
{
    int i;
    if (N.humming || g.hum_t > 0.0f)
        for (i = 0; i < 3; i++) {
            float r = 8.0f + g.ring[i] * 46.0f, a = (1.0f - g.ring[i]) * fm_minf(1.0f, g.hum_t * 2.0f);
            for (int k = 0; k < 26; k++) { float an = (float)k * 0.2417f + (float)i; ell(g.ringx - cx + r * fm_cosf(an), g.ringy - cy + r * fm_sinf(an), 0.9f, 0.9f, RGB(255, 236, 176), (uint32_t)(26.0f * a)); }
        }
    if (g.st != ST_TITLE) {
        if (!dog_off) dog_draw(cx, cy);
        nilo_draw(cx, cy);
        if (V.shell && N.st != N_GONE && !(place == 2 && g.voice)) { /* it lights his way */
            float d = (float)N.dir, x = N.x + d * (N.pose[P_H0X] + 1.0f) - cx, y = N.y + N.pose[P_H0Y] - cy, k = N.st == N_SWIM && N.y > FLOAT_Y + 6.0f ? 1.0f : 0.55f;
            limb(x, y, 3.1f, x + d * 1.5f, y + 0.4f, 2.6f, RGB(236, 160, 50), RGB(255, 244, 190));
            glow(x, y, 15.0f, RGB(255, 236, 170), 0.6f); glow(x, y, 58.0f, RGB(255, 206, 120), 0.34f * k);
        }
    }
}
static void bubbles(float cx, float cy)
{
    int i;
    for (i = 0; i < NBUB; i++) if (V.bl[i] > 0.0f) { ell(V.bx[i] - cx, V.by[i] - cy, 1.2f + 0.3f * (float)(i % 3), 1.2f + 0.3f * (float)(i % 3), RGB(200, 236, 244), 17); }
}
/* the river's face between w0 and w1: a mirror from above, less of one as he goes under */
static void face(float w0, float w1, int wy, float cx, float cy)
{
        int i, xa = (int)zx(w0 - cx), xb = (int)zx(w1 - cx);
        float see = fm_clampf((cy - (RIVER_Y - 172.0f)) / 46.0f, 0.0f, 1.0f);
        if (xb > 0 && xa < SCR) {
            water(xa, xb, wy, 2, 0.02f + 0.98f * see);
            Z = 1.0f;
            if (cy > RIVER_Y - 168.0f && wy > -4) for (i = 0; i < 9; i++) { float x = (float)((i * 61 + 13) % 260) - 10.0f + 6.0f * fm_sinf(g.t + (float)i); if (x > (float)xa && x + 30.0f < (float)xb) hline(x, x + 22.0f + (float)(i * 5 % 17), (float)(wy + 1 + (i & 1)), WATER_L, 15); }
            Z = zof(L_PLAY);
        }
    }
static void rings(float wyu, float cx)
{
    if ((N.wade || (N.st == N_SWIM && N.y < FLOAT_Y + 6.0f)) && g.st != ST_TITLE) {
        float r = N.phase * 2.0f, px = N.x - cx;
        r = fm_fabsf(N.vx) > 6.0f ? r - fm_floorf(r) : 0.4f + 0.2f * fm_sinf(g.t * 2.0f);
        hline(px - 8.0f - 14.0f * r, px + 9.0f + 14.0f * r, wyu + 1.0f, RGB(240, 226, 232), (uint32_t)(24.0f * (1.0f - r * 0.7f)));
        hline(px - 4.0f - 24.0f * r, px + 5.0f + 24.0f * r, wyu + 3.0f, WATER_L, (uint32_t)(15.0f * (1.0f - r)));
    }
}
static void hair(float cx, float cy)     /* close to: the wedge in his hand, and what is caught on it */
{
    float d = (float)N.dir, x = N.x + d * (N.pose[P_H0X] + 3.0f) - cx, y = N.y + N.pose[P_H0Y] - 2.0f - cy, px, py;
    limb(x - 4.0f, y + 1.0f, 2.6f, x + 9.0f * d, y - 1.5f, 1.0f, RGB(96, 66, 42), RGB(232, 190, 128));
    px = x + 2.0f; py = y;
    for (int i = 1; i <= 14; i++) { float k = (float)i / 14.0f, qx = x + 2.0f - d * 26.0f * k + 3.0f * fm_sinf(k * 6.0f - draw_t * 2.4f), qy = y + 13.0f * k + 3.0f * fm_sinf(k * 5.0f + draw_t * 1.7f); limb(px, py, 0.55f, qx, qy, 0.5f, RGB(236, 236, 244), RGB(255, 255, 255)); px = qx; py = qy; }
}
static void breath(float cx, float cy)
{
    int i;
    if (N.st == N_SWIM && N.breath < 0.55f && N.y > FLOAT_Y + 5.0f)          /* breath: beads that go out one by one */
        for (i = 0; i < 5; i++) { float an = -1.5708f + ((float)i - 2.0f) * 0.42f; ell(N.x - cx + 25.0f * fm_cosf(an), N.y - 24.0f - cy + 25.0f * fm_sinf(an), 2.0f, 2.0f, (float)i < N.breath * 9.0f ? RGB(210, 244, 255) : RGB(30, 70, 96), 28); }
    if (N.st == N_SWIM && N.breath < 0.22f && N.y > FLOAT_Y + 5.0f) { uint32_t a = (uint32_t)((0.22f - N.breath) * 60.0f); for (i = by0 * SCR; i < by1 * SCR; i++) cv_px[i] = mixs(cv_px[i], spread(RGB(2, 8, 22)), a); }
}
static void village_scene(void)
{
    static const int16_t LAMP[6][2] = {{66, 150}, {118, 160}, {232, 158}, {300, 148}, {386, 186}, {546, 186}};
    float cx = g.camx, cy = g.camy;
    int wy, keep = by1, i;
    float wyu = RIVER_Y - cy;            /* the river's face: where it is, and (wy) the row of the screen */
    Z = zof(L_PLAY); wy = (int)(zy(wyu) + 0.5f);
    uw_y = 9999;
    if (by1 > wy) by1 = wy < by0 ? by0 : wy;                                 /* the air */
    { int b = behind_to(cx, cy); if (by1 > b) by1 = b < by0 ? by0 : b; }
    if (by1 > by0) {
        backdrop(cx, cy);
        if (!g.dark && !V.wave) {        /* one can almost see it hum */
            float p = 0.5f + 0.5f * fm_sinf(g.t * 1.4f);
            Z = zof(L_OUM);
            glow(196.0f - cx * OUM_X, 96.0f - cy * PAR[L_OUM], 62.0f + 30.0f * V.glow, RGB(255, 206, 140), 0.16f + 0.16f * p + 0.6f * V.glow);
            if (V.glow > 0.02f) for (i = 0; i < 40; i++) { float an = 3.1416f + (float)(i % 20) * 0.1653f, r = (i < 20 ? 34.0f : 52.0f) + 74.0f * (1.0f - V.glow); ell(196.0f - cx * OUM_X + r * fm_cosf(an), 118.0f - cy * PAR[L_OUM] + r * 0.85f * fm_sinf(an), 1.2f, 1.2f, RGB(255, 236, 176), (uint32_t)(30.0f * V.glow)); }
        }
        stamp(S_HILLS, -cx * PAR[L_HILLS], 128.0f - cy * PAR[L_HILLS], L_HILLS, 0, 0);
        MANY(VFAR_, L_DIST);
        poll();
        Z = zof(L_MID);
        if (V.still) tall_one(g.tall_x - cx * PAR[L_MID], 214.0f - cy * PAR[L_MID], g.tall_x / 31.0f, 0.55f, 1, 1.0f);
        MANY(VMID_, L_MID);
        if (!g.dark && V.wave < 4) for (i = 0; i < 3; i++) { static const int16_t WN[3][2] = {{277, 152}, {434, 160}, {577, 156}}; glow((float)WN[i][0] - cx * PAR[L_MID], (float)WN[i][1] - cy * PAR[L_MID], 17.0f, RGB(255, 196, 110), 0.34f); }
        MANY(VBACK_, L_PLAY);
        Z = zof(L_PLAY);
        if (!g.dark) { glow(99.0f - cx, 162.0f - cy, 28.0f, RGB(255, 200, 110), 0.34f); glow(174.0f - cx, 170.0f - cy, 24.0f, RGB(255, 200, 110), 0.30f); glow(301.0f - cx, 160.0f - cy, 28.0f, RGB(255, 200, 110), 0.34f); }
    }
    by1 = keep; Z = zof(L_PLAY);
    { int b = behind_to(cx, cy); if (by1 > b) by1 = b < by0 ? by0 : b; under_back(wy, cx, cy); by1 = keep; }
    poll();
    uw_y = wy; uw_col = c565(deep_col(30.0f + fm_maxf(0.0f, cy - 62.0f) * 0.4f));
    for (int y = by0; y < by1; y++) {    /* under water the mist is the depth */
        int d = (int)((float)(y - wy) / Z);
        mist_of[L_UFAR][y] = mist_of[L_UPLAY][y] = (uint8_t)clamp((d * 16 + ((y & 1) ? 90 : 0)) / 200, 0, MISTS - 1);
    }
    MANY(VBED_, L_PLAY);
    plank(FAR_X0, FAR_X1 + 6.0f, FAR_Y, cx, cy); plank(PIER_X0, PIER_X1, PIER_Y, cx, cy);
    limb(FAR_X0 - cx - 1.0f, FAR_Y - cy + 3.0f, 1.6f, FAR_X0 - cx - 7.0f, FAR_Y - cy + 20.0f, 1.4f, RGB(84, 60, 54), RGB(200, 150, 104));       /* a board hangs from its broken end */
    for (i = 0; i < 2; i++) { float x = i ? 551.0f : 392.0f; limb(x - cx, PIER_Y - cy, 1.7f, x - cx, 184.0f - cy, 1.4f, RGB(46, 36, 44), RGB(150, 112, 86)); limb(x - cx, 185.0f - cy, 1.2f, x - 6.0f - cx, 186.0f - cy, 1.0f, RGB(46, 36, 44), RGB(150, 112, 86)); }
    for (i = cx > 70.0f ? (int)(cx - 70.0f) / GROUND_CH : 0; i < VGROUND_N && i * GROUND_CH < (int)cx + SCR + 70; i++) { int keep_u = uw_y, hi = (i + 1) * GROUND_CH / 2 - 1, n = (int)world_w / 2 - 1; if ((float)WALK_VILLAGE[i * GROUND_CH / 2] < RIVER_Y && (float)WALK_VILLAGE[hi > n ? n : hi] < RIVER_Y) uw_y = 9999; stamp(S_VGROUND0 + i, (float)(i * GROUND_CH) - cx, (float)CHUNK_Y[GROUND_N + i] - cy, L_PLAY, 0, 0); uw_y = keep_u; }
    for (i = 0; i < 6; i++) lantern((float)LAMP[i][0] - cx, (float)LAMP[i][1] - cy);
    folk_draw(cx, cy);
    if (V.act == 10 && plat_ms() > g.msg_until && fm_fabsf(N.x - 330.0f) < 95.0f && g.st != ST_TITLE) {                     /* a little picture of it: the river, and her lamp at the bottom */
        float x = fm_minf(334.0f - cx, 120.0f + 116.0f / Z - 30.0f), y = 146.0f - cy + fm_sinf(draw_t * 1.6f), dn = draw_t * 0.7f; dn -= fm_floorf(dn);
        ell(x, y, 29.0f, 23.0f, RGB(252, 244, 222), 32); ell(x - 10.0f, y + 25.0f, 3.4f, 2.6f, RGB(252, 244, 222), 32); ell(x - 13.0f, y + 31.0f, 2.0f, 1.6f, RGB(252, 244, 222), 32);
        for (i = 0; i < 25; i++) { float yy = y - 5.0f + (float)i, q = (yy - y) * (1.0f / 20.5f), hw; if (q >= 1.0f) break; hw = 26.0f * fm_sqrtf(1.0f - q * q); { uint16_t c_ = i < 2 ? RGB(150, 214, 236) : i < 12 ? RGB(44, 112, 150) : RGB(28, 78, 118); limb(x - hw, yy, 0.8f, x + hw, yy, 0.8f, c_, c_); } }
        glow(x, y + 13.0f, 15.0f, RGB(255, 214, 120), 0.8f); stamp(S_SHELL, x - 11.0f, y + 6.0f, L_PLAY, 0, 0);
        { float ay = y - 15.0f + 9.0f * dn; limb(x, ay - 4.0f, 1.3f, x, ay + 4.0f, 1.3f, RGB(236, 92, 20), RGB(255, 150, 50)); limb(x - 4.0f, ay + 1.0f, 1.2f, x, ay + 5.0f, 1.2f, RGB(236, 92, 20), RGB(255, 150, 50)); limb(x + 4.0f, ay + 1.0f, 1.2f, x, ay + 5.0f, 1.2f, RGB(236, 92, 20), RGB(255, 150, 50)); }
    }
    if (V.fall > 0.0f && !V.shell) {     /* the lamp-shell: falling, and then on the bed, its light going up through the water */
        float x, y;
        shell_at(V.fall, &x, &y); x -= cx; y -= cy;
        stamp(S_SHELL, x - 11.0f, y - 8.0f, L_PLAY, 0, 0);
        glow(x, y, 26.0f + 4.0f * fm_sinf(g.t * 2.0f), RGB(255, 210, 120), 0.75f);
        if (V.fall >= FALL) for (i = 0; i < 14; i++) { float k = draw_t * 0.16f + (float)i * 0.0714f; k -= fm_floorf(k); ell(x + 5.0f * fm_sinf(k * 11.0f + (float)i), y - 8.0f - k * (y - 8.0f - wyu), 2.2f, 2.2f, RGB(255, 226, 150), (uint32_t)(28.0f * (1.0f - k * 0.5f))); }
    }
    /* the boat and its rope */
    {
        float x0 = ferry.x - cx, y0 = ferry.y - cy + 12.0f, x1, y1, px = x0, py = y0, sl = ferry.tied ? 2.5f - 2.3f * fm_minf(1.0f, fm_fabsf(V.strain) * 0.2f + V.untie * 3.0f) : 4.0f, shake = V.held ? (rf() - 0.5f) * 3.0f * V.untie : 0.0f;
        if (ferry.tied) { x1 = STAKE_X - cx + shake; y1 = ground(STAKE_X) - cy - 19.0f - 13.0f * V.untie; }
        else { x1 = x0 + 7.0f * fm_sinf(g.t * 0.8f) - 10.0f; y1 = y0 + 62.0f; }                    /* it hangs from the boat now, stake and all */
        for (i = 1; i <= 16; i++) { float k = (float)i / 16.0f, x = x0 + (x1 - x0) * k + sl * fm_sinf(k * 5.0f + g.t * 0.9f) * k * (1.0f - k) * 4.0f, y = y0 + (y1 - y0) * k; limb(px, py, 1.0f, x, y, 1.0f, RGB(120, 92, 58), RGB(226, 190, 128)); px = x; py = y; }
        limb(x1, y1 - 1.0f, 3.6f, x1 - shake * 0.5f, y1 + 19.0f + (ferry.tied ? 13.0f * V.untie : 0.0f), 2.2f, RGB(92, 62, 40), RGB(222, 172, 112));
        limb(x1 - 3.4f, y1 + 2.0f, 1.8f, x1 + 3.4f, y1 + 2.0f, 1.8f, RGB(222, 146, 40), RGB(255, 230, 150));
        if (ferry.tied && V.still) glow(x1, y1 + 3.0f, 26.0f + 6.0f * fm_sinf(g.t * 3.0f), RGB(255, 214, 130), 0.65f);
        if (ferry.tied) for (i = -1; i < 2; i++) ell(STAKE_X - cx + 7.0f * (float)i, ground(STAKE_X) - cy + 1.0f, 6.0f, 3.0f, RGB(62, 74, 84), 32);          /* sand heaped round its foot */
    }
    boat_draw(cx, cy);
    things_draw(cx, cy);
    him(cx, cy);
    speaker(cx, cy);
    MANY(VBEDF_, L_PLAY);
    MANY(VFRONT_, L_PLAY);
    bubbles(cx, cy);
    if (wy < SCR) face(430.0f, 1240.0f, wy, cx, cy);
    rings(wyu, cx);
    if (wy > 40) pollen(cx, cy);
    MANY(VNEAR_, L_NEAR);
    breath(cx, cy);
    uw_y = 9999;
}

static void pods_draw(float cx, float cy)
{
    int i;
    for (i = 0; i < npods; i++) {            /* the flowers that listen */
        sway_t w = {1.0f - pods[i].open, (float)i, 0, 0.0f};
        float px = pods[i].x - cx, py = pods[i].y - cy;
        for (int st = 0; st < 220; st += 12) { float a = (float)st; limb(px + 3.0f * fm_sinf(a * 0.04f + (float)i), py + 22.0f + a, 2.0f, px + 3.0f * fm_sinf((a + 12.0f) * 0.04f + (float)i), py + 34.0f + a, 2.2f, RGB(12, 66, 50), RGB(86, 158, 66)); }
        if (g.hum_t > 0.0f && pods[i].hold > 0.0f) glow(px, py, 34.0f, RGB(255, 226, 170), 0.35f * fm_minf(1.0f, g.hum_t));
        if (pods[i].note < 5) for (int st = 0; st < 5; st++) ell(px + (float)(st - 2) * 6.0f, py + 30.0f - 2.0f * (float)st, st == pods[i].note ? 2.6f : 1.3f, st == pods[i].note ? 2.6f : 1.3f, st == pods[i].note ? RGB(255, 230, 140) : RGB(120, 140, 90), 30);      /* five dots, low to high: which note */
        stamp(S_POD0 + (int)(pods[i].open * 4.0f + 0.5f), px - 30.0f, py - 18.0f, L_PLAY, 0, &w);
    }
}
static void voice_draw(float cx, float cy)
{
    static const int8_t PIPE[9][2] = {{-22, -18}, {-6, -12}, {16, -12}, {33, -22}, {41, -45}, {35, -68}, {23, -90}, {12, -112}, {6, -124}};
    float x = VOICE_X - cx, y = voice_g - cy, t = choke < 0.7f ? choke / 0.7f : 0.0f, push = 4.0f * t * (1.0f - t), in = in_reach() ? 1.0f : 0.0f, wx, wy;
    int i;
    if (voice_x < 0.0f) return;
    stamp(S_VOICE, VOICE_X - 68.0f - cx + (push > 0.1f ? (rf() - 0.5f) * 1.6f * push : 0.0f), voice_g - 138.0f - cy, L_PLAY, 0, 0);
    if (g.voice) {                       /* free: the note runs up the pipe and out of the bell */
        for (i = 0; i < 9; i++) { float k = g.done_t * 7.0f - (float)i; if (k > 0.0f) glow(x + (float)PIPE[i][0], y + (float)PIPE[i][1], 15.0f + 2.0f * (float)i, RGB(255, 226, 140), fm_maxf(0.22f, 0.8f - 0.2f * k) * (horn_on ? 1.0f : 0.5f)); }
        glow(x + 6.0f, y - 125.0f, 56.0f, RGB(255, 226, 140), 0.75f * fm_minf(1.0f, g.done_t)); return;
    }
    /* jammed: every few breaths it tries. The light gets as far as the wedge, and no further */
    glow(x - 24.0f, y - 19.0f, 22.0f + 12.0f * push + 6.0f * in, RGB(255, 190, 90), 0.34f + 0.5f * push + 0.25f * in);
    wx = x - 41.0f - g.wedge * 17.0f + (push + (g.wedge > 0.0f ? 1.0f : 0.0f)) * (rf() - 0.5f) * 2.6f; wy = y - 22.0f - g.wedge * 3.0f + push * (rf() - 0.5f) * 1.6f;
    wedge_draw(wx, wy, 1.0f);
    for (i = 0; i < 6 && choke < 1.1f; i++) {   /* what does get out, round its edges */
        float k = choke / 1.1f, a = 2.5f + 0.27f * (float)i, r = 8.0f + 30.0f * k * (0.7f + 0.1f * (float)(i * 5 % 4));
        ell(x - 27.0f + r * fm_cosf(a), y - 20.0f - r * fm_sinf(a) * 0.8f + 9.0f * k * k, 1.5f * (1.0f - k) + 0.4f, 1.5f * (1.0f - k) + 0.4f, RGB(255, 232, 150), (uint32_t)(30.0f * (1.0f - k)));
    }
}

static const put_t SFAR_[] = {
    {S_TEMPLE, 80, 46, 0, 0}, {S_BANK, -20, 158, 0, 0}, {S_CROWN, -40, -22, 0, 0}, {S_THIN, 30, 6, 0, 0}, {S_BANK, 180, 162, 1, 0}, {S_THIN, 300, 2, 1, 0}, {S_CROWN, 262, -28, 1, 0}, {S_BANK, 370, 158, 0, 0}, {S_TEMPLE, 400, 52, 1, 0}, {S_BANK, 560, 162, 1, 0}, {S_THIN, 640, 0, 0, 0}, {S_CROWN, 600, -30, 0, 0}};
static const put_t SMID_[] = {
    {S_ELDER, -30, -50, 0, 0}, {S_BOUGH, -80, -56, 0, 2}, {S_PILLAR, 150, 56, 0, 0}, {S_PILLAR, 214, 84, 1, 0}, {S_BANK, 60, 186, 0, 0}, {S_PILLAR, 300, 48, 0, 0}, {S_BANK, 250, 188, 1, 0}, {S_TEMPLE, 372, 74, 0, 0}, {S_PILLAR, 590, 60, 0, 0}, {S_BANK, 430, 188, 0, 0}, {S_BANK, 610, 186, 1, 0},
    {S_PILLAR, 830, 40, 0, 0}, {S_PILLAR, 884, 66, 1, 0}, {S_PILLAR, 940, 52, 0, 0}, {S_BANK, 800, 188, 0, 0}, {S_GIANT, 1010, -46, 1, 0}, {S_BOUGH, 990, -56, 1, 2}, {S_BANK, 980, 184, 1, 0}, {S_ELDER, 1130, -44, 0, 0}, {S_BOUGH, 1110, -60, 0, 2}, {S_BANK, 1150, 180, 0, 0}};
static const put_t SBACK_[] = {
    {S_ELDER, -26, -96, 0, 0}, {S_BROAD, 70, 144, 0, 2}, {S_PILLAR, 176, 24, 0, 0}, {S_FERN, 206, 152, 0, 2}, {S_BELLS, 330, 74, 0, 1}, {S_REEDS, 372, 176, 0, 2}, {S_FERN2, 1184, 164, 0, 2}, {S_REEDS, 1228, 150, 1, 2}, {S_PILLAR, 2206, -16, 1, 0}, {S_FERN, 2236, 114, 0, 2}, {S_GIANT, 2388, -148, 1, 0}, {S_BROAD, 2420, 102, 1, 2}};
static const put_t SFRONT_[] = {{S_MEADOW, 30, 174, 0, 1}, {S_GRASS, 130, 176, 1, 1}, {S_MEADOW, 236, 170, 1, 1}, {S_CAP, 900, 117, 0, 0}, {S_CAP, 948, 117, 1, 0}, {S_MEADOW, 2222, 137, 0, 1}, {S_GRASS, 2300, 138, 1, 1}, {S_MEADOW, 2400, 137, 1, 1}};
static const put_t SBED_[] = {{S_KELP2, 560, 254, 0, 4}, {S_CLAM, 620, 348, 0, 0}, {S_KELP, 690, 282, 1, 5}, {S_KELP2, 780, 330, 0, 4}, {S_KELP, 846, 292, 0, 5}, {S_KELP, 1010, 284, 1, 5}, {S_KELP2, 1356, 292, 0, 4}, {S_KELP2, 1800, 306, 0, 4}, {S_KELP, 1838, 288, 1, 5}, {S_CLAM, 1940, 390, 0, 0}, {S_KELP, 1950, 300, 0, 5}, {S_KELP2, 2030, 346, 1, 4}, {S_KELP, 2100, 304, 0, 5}};

static void faces(int wy, float cx, float cy)                                /* the water's face, wherever there is water and no stone in front */
{
    float x0 = -1.0f;
    for (float x = cx - 60.0f; x <= cx + 304.0f; x += 3.0f) {
        int wet = x > 0.0f && ground(x) > RIVER_Y + 1.0f && !(place == 2 && x > ROOF_X0 && x < ROOF_X1) && x < world_w && x < cx + 301.0f;
        if (wet && place > 2) for (int i = 0; i < nbx; i++) if (bx_[i].kind == B_STONE && x > (float)bx_[i].x && x < (float)(bx_[i].x + bx_[i].w) && (float)bx_[i].y < RIVER_Y && (float)(bx_[i].y + bx_[i].h) > RIVER_Y) wet = 0;
        if (wet && x0 < 0.0f) x0 = x;
        if (!wet && x0 >= 0.0f) { face(x0, x, wy, cx, cy); x0 = -1.0f; }
    }
}
static void steps_scene(void)
{
    float cx = g.camx, cy = g.camy + (T.shake > 0.0f ? T.shake * 1.1f * fm_sinf(draw_t * 47.0f) : 0.0f), wyu = RIVER_Y - cy;
    int wy, keep = by1, i, b;
    Z = zof(L_PLAY); wy = (int)(zy(wyu) + 0.5f); uw_y = 9999;
    b = behind_to(cx, cy);
    if (by1 > wy) by1 = wy < by0 ? by0 : wy;
    if (by1 > b) by1 = b < by0 ? by0 : b;
    if (by1 > by0) {
        backdrop(cx, cy);
        stamp(S_HILLS, -cx * PAR[L_HILLS], 128.0f - cy * PAR[L_HILLS], L_HILLS, 0, 0);
        {                                /* the light the first Voice sent is still there, from the west */
            Z = zof(L_OUM);
            for (i = 0; i < 40; i++) { float k = (float)i / 39.0f, x = -30.0f + k * (206.0f - cx * OUM_X + 30.0f), y = 20.0f + 44.0f * k * k + 4.0f * fm_sinf(k * 8.0f - g.t * 1.6f); glow(x, y, 7.0f, RGB(255, 236, 170), 0.13f); ell(x, y, 0.8f, 0.8f, RGB(255, 250, 220), 16); }
        }
        MANY(SFAR_, L_DIST); MANY(SMID_, L_MID);
        Z = zof(L_PLAY);
        beams(cx);
        if (g.ribbon > 0.0f) ribbon();
        poll();
    }
    by1 = keep;
    if (by1 > b) by1 = b < by0 ? by0 : b;
    under_back(wy, cx, cy);
    by1 = keep;
    uw_y = wy; uw_col = c565(deep_col(30.0f + fm_maxf(0.0f, cy - RIVER_Y + 172.0f) * 0.4f));
    for (int y = by0; y < by1; y++) { int d = (int)((float)(y - wy) / Z); mist_of[L_UFAR][y] = mist_of[L_UPLAY][y] = (uint8_t)clamp((d * 16 + ((y & 1) ? 90 : 0)) / 200, 0, MISTS - 1); }
    poll();
    MANY(SBACK_, L_PLAY);
    for (i = 0; i < 3; i++) stamp(S_PILLAR, 1850.0f + 108.0f * (float)i - cx, 246.0f - cy, L_PLAY, i & 1, 0);      /* the hall's own, standing in the water */
    voice_draw(cx, cy);
    MANY(SBED_, L_PLAY);
    if (rise_y < 455.0f) wall(STONE_X0, rise_y, 1, 9, cx, cy);
    for (i = cx > 70.0f ? (int)(cx - 70.0f) / GROUND_CH : 0; i < SGROUND_N && i * GROUND_CH < (int)cx + SCR + 70; i++) { int keep_u = uw_y, hi = (i + 1) * GROUND_CH / 2 - 1, n = (int)world_w / 2 - 1; if ((float)WALK_STEPS[i * GROUND_CH / 2] < RIVER_Y && (float)WALK_STEPS[hi > n ? n : hi] < RIVER_Y) uw_y = 9999; stamp(S_SGROUND0 + i, (float)(i * GROUND_CH) - cx, (float)CHUNK_Y[GROUND_N + VGROUND_N + i] - cy, L_PLAY, 0, 0); uw_y = keep_u; }
    if (rise_y < 455.0f) stamp(S_CAP, STONE_X0 - cx, rise_y - 9.0f - cy, L_PLAY, 0, 0);
    if (cx > 600.0f && cx < 1060.0f) wall(900.0f, 134.0f, 2, 11, cx, cy);
    if (cx > 1080.0f && cx < 1860.0f) {  /* the temple he goes under: gate, slab, roof, and what is cut in its wall */
        for (i = 0; i < 4; i++) { float x = 1401.0f + (float)i * 3.6f - cx, up = 62.0f * gate_up; limb(x, 296.0f - cy, 1.3f, x, 364.0f - up - cy, 1.3f, RGB(92, 64, 34), RGB(232, 184, 96)); }
        for (i = 0; i < 3; i++) stamp(i & 1 ? S_STONE : S_STONE2, 1728.0f - cx, 294.0f + 24.0f * (float)i - 66.0f * slab_up - cy, L_PLAY, 0, 0);
        wall(ROOF_X0, ROOF_Y0, 8, 10, cx, cy);
        for (i = 0; i < 8; i++) stamp(S_CAP, ROOF_X0 + 48.0f * (float)i - cx, ROOF_Y0 - 9.0f - cy, L_PLAY, i & 1, 0);
        for (i = 0; i < 3; i++) { int k = ORDER[i]; carved(1694.0f + 34.0f * (float)i - cx, 176.0f - cy, k == 0 ? 14.0f : k == 1 ? 10.0f : 7.0f, T.all ? 1.0f : T.rung > i ? 1.0f : 0.12f + 0.08f * fm_sinf(draw_t * 1.5f + (float)i)); }
        limb(1674.0f - cx, 202.0f - cy, 1.2f, 1776.0f - cx, 202.0f - cy, 1.2f, RGB(120, 80, 34), RGB(214, 160, 76)); limb(1674.0f - cx, 150.0f - cy, 1.2f, 1776.0f - cx, 150.0f - cy, 1.2f, RGB(120, 80, 34), RGB(214, 160, 76));
    }
    for (i = 0; i < 2; i++) { wheel(WHEEL_X[i] - cx, ground(WHEEL_X[i]) - 24.0f - cy, T.spin[i]); if (T.level == river_y) glow(WHEEL_X[i] - cx, ground(WHEEL_X[i]) - 24.0f - cy, 26.0f, RGB(255, 214, 120), 0.28f); }
    if (cx > 1600.0f) bells_draw(cx, cy);
    stamp(S_PILLAR, 531.0f - cx, 170.0f - cy, L_PLAY, 0, 0);
    things_draw(cx, cy);
    boat_draw(cx, cy);
    him(cx, cy);
    if (g.voice && g.done_t > 0.4f && g.done_t < 5.4f) hair(cx, cy);
    MANY(SFRONT_, L_PLAY);
    bubbles(cx, cy);
    if (wy < SCR) {
        faces(wy, cx, cy);
        for (i = 0; i < 7; i++) { static const int16_t L[7][2] = {{470, 0}, {566, 1}, {740, 0}, {1070, 1}, {1330, 0}, {1880, 1}, {2040, 0}}; if (ground((float)L[i][0] + 20.0f) > RIVER_Y + 6.0f) stamp(L[i][1] ? S_PADS : S_LOTUS, (float)L[i][0] - cx + 2.0f * fm_sinf(draw_t * 0.5f + (float)i), RIVER_Y - cy - (L[i][1] ? 3.0f : 15.0f), L_PLAY, i & 1, 0); }
    }
    rings(wyu, cx);
    darkness(cx, cy);
    if (wy > 40) pollen(cx, cy);
    breath(cx, cy);
    uw_y = 9999;
}


/* a list of scenery that comes round again: places can be as long as they like */
static void many_round(const put_t *p, int n, int layer, float round)
{
    float ox = g.camx * PAR[layer], oy = g.camy * PAR[layer];
    ox -= fm_floorf(ox / round) * round;
    for (; n--; p++) {
        sway_t w = {(float)(p->sway % 100u), (float)p->x * 0.7f, p->sway >= 100u, 0.0f};
        float top = p->id == S_HANG || p->id == S_HANG2 ? fm_maxf(oy, 60.0f * PAR[layer]) : oy;       /* the ceiling stays over him */
        for (int k = 0; k < 2; k++) stamp(p->id, (float)p->x - ox + round * (float)k, (float)p->y - top, layer, p->flip, p->sway ? &w : 0);
    }
}
#define ROUND(a, l, r) many_round(a, (int)(sizeof a / sizeof a[0]), l, r)
static const put_t LFAR_[] = {{S_HANG, 0, -22, 0, 0}, {S_PILLAR, 60, 50, 0, 0}, {S_HANG2, 150, -10, 1, 0}, {S_TEMPLE, 170, 70, 0, 0}, {S_HANG, 260, -30, 1, 0}, {S_PILLAR, 420, 40, 1, 0}, {S_PILLAR, 470, 66, 0, 0}, {S_HANG, 480, -20, 0, 0}, {S_HANG2, 660, -14, 0, 0}, {S_PILLAR, 700, 54, 0, 0}, {S_BANK, 20, 172, 0, 0}, {S_BANK, 380, 176, 1, 0}, {S_BANK, 610, 172, 0, 0}};
static const put_t LMID_[] = {{S_HANG, 30, -34, 0, 0}, {S_PILLAR, 210, 44, 0, 0}, {S_HANG2, 330, -20, 1, 0}, {S_HANG, 520, -40, 1, 0}, {S_CORAL, 300, 146, 0, 1}, {S_BANK, 180, 186, 0, 0}, {S_PILLAR, 640, 30, 1, 0}, {S_PILLAR, 700, 74, 0, 0}, {S_BANK, 600, 184, 1, 0}, {S_CORAL, 760, 144, 1, 1}, {S_HANG, 860, -30, 0, 0}, {S_HANG2, 1010, -24, 0, 0}, {S_BANK, 960, 186, 0, 0}, {S_PILLAR, 1080, 50, 0, 0}, {S_HANG, 1150, -38, 1, 0}};
static const put_t LNEAR_[] = {{S_HANG, 200, -52, 0, 0}, {S_HANG2, 700, -34, 1, 0}, {S_HANG, 1300, -56, 1, 0}, {S_HANG2, 1900, -36, 0, 0}};
static const put_t RNEAR_[] = {{S_NEARLEAF, 300, -118, 0, 103}, {S_NEARLEAF, 1250, -128, 1, 103}, {S_NEARLEAF, 1900, -116, 0, 103}};
static uint32_t cell(int i, int k) { uint32_t h = (uint32_t)(i * 7919 + k * 104729 + place * 1299709); h ^= h >> 13; h *= 0x5bd1e995u; return h ^ h >> 15; }
static void growth(float cx, float cy, int front)                            /* what grows on each piece of ground: chosen by where it is, always the same */
{
    static const uint8_t BK[4][6] = {{S_REEDS, S_FERN, S_REEDS, S_FERN2, S_BROAD, S_REEDS}, {S_FERN, S_BROAD, S_FERN2, S_BROAD, S_REEDS, S_FERN}, {S_FERN, S_FERN2, S_BROAD, S_REEDS, S_FERN2, S_FERN}, {S_CORAL, S_TUBES, S_FERN2, S_CORAL, S_FERN, S_CORAL}};
    int i = cx > 170.0f ? (int)(cx - 170.0f) / KIT_W : 0, n = i + 7, th = ROOM->theme;
    for (; i < npc && i < n; i++) {
        uint32_t h = cell(i, 1);
        int flat = pc_[i].s < 4;
        if (!flat) continue;
        if (!front) {
            if (place == CAVE && i < 5) ; else if (th != 3 && h % 3u == 0u && (th != 2 || h % 2u)) { int id = h >> 4 & 1 ? S_GIANT : S_ELDER; float x = (float)(i * KIT_W) - 10.0f; stamp(id, x - cx, ground(x + 60.0f) - 290.0f - cy, L_PLAY, (int)(h >> 5 & 1), 0); }
            else if (th >= 2 && h % 3u == 1u) { float x = (float)(i * KIT_W) + (float)(h >> 6 & 31); stamp(S_PILLAR, x - cx, ground(x + 17.0f) - 166.0f - cy, L_PLAY, (int)(h >> 5 & 1), 0); }
        }
        for (int k = 0; k < 2; k++) {
            uint32_t q = cell(i, 5 + k + front * 9);
            int id = front ? (q & 1 ? S_MEADOW : S_GRASS) : BK[th][q % 6u];
            const stamp_t *s = &STAMPS[id];
            float x = (float)(i * KIT_W + (int)(q >> 8 & 63) - 8 + k * 40);
            sway_t w = {front ? 1.0f : 2.0f, x * 0.7f, 0, 0.0f};
            if (x < 0.0f) continue;
            stamp(id, x - cx, ground(x + (float)s->w * 0.5f) - (float)s->h + (front ? 3.0f : 2.0f) - cy, L_PLAY, (int)(q >> 15 & 1), &w);
        }
    }
}
static void lake_back(float cx, float cy)                                    /* far halls, and pale things drifting between them */
{
    ROUND(LFAR_, L_DIST, 800.0f); poll();
    Z = zof(L_DIST);
    for (int i = 0; i < 5; i++) {
        float x = (float)(i * 97 % 330) + 9.0f * fm_sinf(draw_t * 0.13f + (float)i) - cx * 0.3f + draw_t * (2.0f + (float)(i % 3)), y = 40.0f + (float)(i * 53 % 110) + 10.0f * fm_sinf(draw_t * 0.4f + (float)i * 2.0f) - cy * 0.3f;
        x -= fm_floorf((x + 40.0f) / 330.0f) * 330.0f;
        jelly(x, y, 0.42f + 0.12f * (float)(i % 3), 0.0f, (float)i, 1.0f, 15u);
    }
    ROUND(LMID_, L_MID, 1290.0f);
}
static void oum_wakes(float cx, float cy)                                    /* it was always there */
{
    float t = eye_t, k = smooth(fm_clampf((t - 4.0f) * 0.2f, 0.0f, 1.0f)), oz = zof(L_OUM), keep = cam_z, o, x, y, look;
    sway_t w = {0.0f, 0.0f, 0, 1.6f + 1.6f * fm_sinf(g.t * 0.7f)};
    sky_draw();
    oz += (1.75f - oz) * k; cam_z = 1.0f + (oz - 1.0f) / ZW[L_OUM];
    x = -cx * OUM_X + 84.0f * k; y = 44.0f - cy * PAR[L_OUM] + 13.0f * k;
    stamp(S_OUM, x, y, L_OUM, 0, &w);
    for (int yb = (int)(ZAY + (y + 127.0f - ZAY) * oz) - 1, q = yb + 1 < by0 ? by0 : yb + 1; k > 0.0f && yb >= by0 && q < by1; q++) for (int i = 0; i < SCR; i++) cv_px[q * SCR + i] = cv_px[yb * SCR + i];       /* its foot, down behind the grass */
    cam_z = keep; Z = oz; x += 86.0f; y += 82.0f;
    if (k > 0.0f) {
        o = smooth(fm_clampf((t - 10.0f) * 0.45f, 0.0f, 1.0f)); if (t > 19.4f && t < 20.0f) o *= fm_fabsf(t - 19.7f) * 3.3f;       /* it looks. It blinks */
        look = smooth(fm_clampf((t - 14.0f) * 0.7f, 0.0f, 1.0f));
        if (o > 0.0f) glow(x, y, 46.0f, RGB(255, 190, 90), 0.75f * o);
        k = smooth(fm_clampf((t - 7.6f) * 0.6f, 0.0f, 1.0f));               /* a fold in the hill, that was always a lid */
        ell(x, y, 17.0f, 2.0f + 9.0f * o, RGB(24, 28, 50), (uint32_t)((8.0f + 16.0f * o) * k));
        if (o > 0.02f) {
            float ry = 8.4f * o, px = x + 3.0f * look, py = y + 1.8f * look * o;
            ell(x, y, 14.5f, ry, RGB(236, 150, 44), 32); ell(x, y, 10.0f, ry * 0.86f, RGB(255, 206, 96), 28); ell(px, py, 2.6f, ry * 0.88f, RGB(10, 8, 18), 32); ell(px + 4.0f, y - ry * 0.4f, 1.6f, 1.3f * o, RGB(255, 252, 230), 32);
        }
        if (k > 0.4f) for (int i = 0; i < 9; i++) { float a = (float)(i - 4) / 4.0f, b = (float)(i - 3) / 4.0f, h = 8.0f * o + 1.0f; if (i < 8) { limb(x + a * 17.0f, y - h * (1.0f - a * a) + 1.0f, 1.3f, x + b * 17.0f, y - h * (1.0f - b * b) + 1.0f, 1.3f, RGB(44, 48, 76), o > 0.1f ? RGB(150, 146, 170) : RGB(96, 102, 134)); if (o > 0.05f) limb(x + a * 16.0f, y + (h + 1.0f) * (1.0f - a * a), 0.9f, x + b * 16.0f, y + (h + 1.0f) * (1.0f - b * b), 0.9f, RGB(30, 34, 58), RGB(110, 116, 148)); } }
    }
    Z = zof(L_PLAY);
}
/* the six gaps that he does not come back from: full of thorns, and red, so that nobody takes them for a way down */
static void thorns(float cx, float cy)
{
    int i, k, i0 = (int)cx / 10 - 8;
    if (zy(THORNS_Y - cy) > 240.0f) return;
    for (i = i0 < 0 ? 0 : i0; i < i0 + 50; i++) {
        uint32_t h = cell(i, 9);
        float x = (float)(i * 10) + (float)(h & 7), y = THORNS_Y + 4.0f + (float)(h >> 3 & 31), lean = (float)((int)(h >> 7 & 31) - 15), px = x - cx, py = y + 74.0f - cy;
        if (ground(x) < 396.0f || ground(x - 5.0f) < 396.0f || ground(x + 5.0f) < 396.0f) continue;
        for (k = 1; k < 6; k++) {
            float q = (float)k / 5.0f, nx = x + lean * q * q * 1.3f + 4.0f * fm_sinf(q * 4.0f + (float)i) - cx, ny = y + 74.0f * (1.0f - q) + (k == 5 ? 5.0f : 0.0f) - cy, s = k & 1 ? 1.0f : -1.0f;
            uint16_t c = c565(cmix((col_t){38, 14, 30}, (col_t){176, 44, 52}, q * q));
            limb(px, py, 4.4f - 3.2f * q, nx, ny, 4.0f - 3.2f * q, RGB(34, 12, 28), c);
            if (k > 2) limb(nx, ny, 1.3f, nx + s * 6.0f, ny - 5.0f, 0.5f, c, RGB(240, 120, 92));
            px = nx; py = ny;
        }
    }
}
static void room_scene(void)
{
    const room_t *r = ROOM;
    float cx = g.camx, cy = g.camy + (T.shake > 0.0f ? T.shake * 1.1f * fm_sinf(draw_t * 47.0f) : 0.0f), wyu = RIVER_Y - cy, ox;
    int wy, keep = by1, b, th = r->theme, i;
    Z = zof(L_PLAY); wy = RIVER_Y < 900.0f ? (int)(zy(wyu) + 0.5f) : 9999; uw_y = 9999;
    b = behind_to(cx, cy);
    if (by1 > wy) by1 = wy < by0 ? by0 : wy;
    if (by1 > b) by1 = b < by0 ? by0 : b;
    if (by1 > by0) {
        float keep_y = g.camy, off = place == 11 ? smooth(fm_clampf((eye_t - 3.0f) * 0.2f, 0.0f, 1.0f)) : 0.0f;
        if (th == 3) { sky_draw(); lake_back(cx, cy); }
        else {
        if (place == 11) oum_wakes(cx, cy); else backdrop(cx, cy);
        ox = cx * PAR[L_HILLS]; ox -= fm_floorf(ox / 118.0f) * 118.0f;
        cy -= off * 2400.0f; g.camy = cy;                                   /* everything in front of the mountain sinks out of the way */
        stamp(S_HILLS, -ox * (118.0f / 118.0f), 128.0f - cy * PAR[L_HILLS], L_HILLS, 0, 0);
        if (place == 11) g.camy = keep_y - off * 1000.0f;
        if (th == 0) { ROUND(VFAR_, L_DIST, 650.0f); poll(); ROUND(VMID_, L_MID, 1060.0f); }
        else if (th == 1) { ROUND(FAR_, L_DIST, 640.0f); poll(); ROUND(MID_, L_MID, 1190.0f); }
        else { ROUND(SFAR_, L_DIST, 800.0f); poll(); ROUND(SMID_, L_MID, 1290.0f); }
        cy += off * 2400.0f; g.camy = keep_y;
        }
        Z = zof(L_PLAY);
        if (wy >= SCR && place != 11) {                 /* below the far trees, where the ground is gone: green dark, deeper and deeper */
            float z = zof(L_MID), y0 = ZAY + (222.0f - cy * PAR[L_MID] - ZAY) * z;
            for (int y = (int)y0 < by0 ? by0 : (int)y0; y < by1; y++) {
                uint32_t a = (uint32_t)fm_clampf(((float)y - y0) * 1.5f, 0.0f, 32.0f), c = spread(c565(cmix(th == 1 ? (col_t){22, 74, 62} : (col_t){40, 44, 80}, th == 1 ? (col_t){3, 26, 30} : (col_t){8, 10, 28}, fm_clampf(((float)y - y0) * 0.013f, 0.0f, 1.0f))));
                for (int x = 0; x < SCR; x++) cv_px[y * SCR + x] = mixs(cv_px[y * SCR + x], c, a);
            }
        }
        if (th) beams(cx * (th == 3 ? 0.4f : 1.0f));
        if (g.ribbon > 0.0f) ribbon();
    }
    by1 = keep;
    if (wy < SCR) {
        if (by1 > b) by1 = b < by0 ? by0 : b;
        under_back(wy, cx, cy); if (place == HALL) hall_far(cx, cy);
        by1 = keep;
        uw_y = wy; uw_col = c565(deep_col(30.0f + fm_maxf(0.0f, cy - RIVER_Y + 172.0f) * 0.4f));
        for (int y = by0; y < by1; y++) { int d = (int)((float)(y - wy) / Z); mist_of[L_UFAR][y] = mist_of[L_UPLAY][y] = (uint8_t)clamp((d * 16 + ((y & 1) ? 90 : 0)) / 200, 0, MISTS - 1); }
    }
    poll();
    growth(cx, cy, 0);
    voice_draw(cx, cy);
    if (wy < SCR) for (i = cx > 90.0f ? (int)(cx - 90.0f) / KIT_W : 0; i < npc && i * KIT_W < (int)cx + 320; i++) if (pc_[i].s >= 6 && pc_[i].s < 8) {      /* weed on the river's bed */
        uint32_t h = cell(i, 3);
        sway_t w = {5.0f, (float)i, 0, 0.0f};
        float x = (float)(i * KIT_W + (int)(h & 31));
        if (h >> 9 & 3) stamp(h >> 8 & 1 ? S_KELP : S_KELP2, x - cx, ground(x + 20.0f) - (h >> 8 & 1 ? 100.0f : 59.0f) - cy, L_PLAY, (int)(h >> 7 & 1), &w); else stamp(S_CLAM, x - cx, ground(x + 10.0f) - 11.0f - cy, L_PLAY, 0, 0);
    }
    if (place == 5 || place == 6) thorns(cx, cy);
    pods_draw(cx, cy);
    if (place == CAVE) cave_back(cx, cy);
    if (place == HALL) hall_back(cx, cy);
    room_earth(cx, cy);
    if (place == CAVE) cave_front(cx, cy);
    poll();
    things_draw(cx, cy);
    hides_back(cx, cy);
    ropes_draw(cx, cy);
    if (place == HALL) hall_front(cx, cy); else if (wy < SCR) fish_draw(cx, cy);
    him(cx, cy);
    hides_draw(cx, cy);
    growth(cx, cy, 1);
    bubbles(cx, cy);
    if (wy < SCR) { faces(wy, cx, cy); rings(wyu, cx); }
    if (place == 11) for (i = 0; i < 3 && eye_t > 13.0f; i++) { static const int16_t TX[3] = {-124, -62, 152}; float q = fm_clampf(eye_t - 13.0f - 0.6f * (float)i, 0.0f, 5.0f), w = (float)TX[i] * (1.0f + (5.0f - q) * 0.34f); tall_one(N.x + w - cx, ground(N.x + w) - cy, w * 0.021f, 0.05f, q >= 5.0f ? 5 : 0, TX[i] < 0 ? 1.0f : -1.0f); }
    darkness(cx, cy);
    lake_lights(cx, cy);
    if (place == HALL) hall_fish(cx, cy);
    if (still_t > 0.0f) { still_draw(); dog_off = 1; him(cx, cy); dog_off = 0; }
    light_draw(cx, cy);
    pollen(cx, cy);
    if (th == 3) ROUND(LNEAR_, L_NEAR, 2300.0f); else if (th) ROUND(RNEAR_, L_NEAR, 2300.0f);
    breath(cx, cy);
    uw_y = 9999;
}

static void scene(void)                  /* the band by0 .. by1, back to front */
{
    float cx = g.camx, cy = g.camy;
    int i, keep = by1;
    if (place >= 3) { room_scene(); return; }
    if (place == 2) { steps_scene(); return; }
    if (!place) { village_scene(); return; }
    Z = zof(L_PLAY);
    { int b = behind_to(cx, cy); if (by1 > b) by1 = b < by0 ? by0 : b; }
    backdrop(cx, cy);
    stamp(S_HILLS, -cx * PAR[L_HILLS], 128.0f - cy * PAR[L_HILLS], L_HILLS, 0, 0);
    MANY(FAR_, L_DIST);
    Z = zof(L_DIST);
    falls(214.0f - cx * PAR[L_DIST], 34.0f - cy * PAR[L_DIST]);
    poll();
    Z = zof(L_MID);
    tall_one(g.tall_x - cx * PAR[L_MID], 214.0f - cy * PAR[L_MID], g.tall_x / 31.0f, 0.75f, g.tall_stop > 0.0f, 1.0f);
    MANY(MID_, L_MID);
    beams(cx);
    Z = zof(L_PLAY);
    if (g.ribbon > 0.0f) ribbon();
    by1 = keep;
    poll();
    MANY(BACK_, L_PLAY);
    voice_draw(cx, cy);
    pods_draw(cx, cy);
    for (i = cx > 70.0f ? (int)(cx - 70.0f) / GROUND_CH : 0; i < GROUND_N && i * GROUND_CH < (int)cx + SCR + 70; i++) stamp(S_GROUND0 + i, (float)(i * GROUND_CH) - cx, (float)CHUNK_Y[i] - cy, L_PLAY, 0, 0);
    poll();
    stamp(S_FALLEN, 721.0f - cx, 94.0f - cy, L_PLAY, 0, 0);
    stamp(S_LOG, wood.x - 25.0f - cx, wood.y - 41.0f - cy, L_PLAY, 0, 0);
    if (N.humming || g.hum_t > 0.0f)
        for (i = 0; i < 3; i++) {        /* rings of sound */
            float r = 8.0f + g.ring[i] * 46.0f, a = (1.0f - g.ring[i]) * fm_minf(1.0f, g.hum_t * 2.0f);
            for (int k = 0; k < 26; k++) { float an = (float)k * 0.2417f + (float)i; ell(g.ringx - cx + r * fm_cosf(an), g.ringy - cy + r * fm_sinf(an), 0.9f, 0.9f, RGB(255, 236, 176), (uint32_t)(26.0f * a)); }
        }
    things_draw(cx, cy);
    hides_back(cx, cy);
    ropes_draw(cx, cy);
    if (g.st != ST_TITLE) { dog_draw(cx, cy); nilo_draw(cx, cy); }
    hides_draw(cx, cy);
    MANY(FRONT_, L_PLAY);
    for (i = 0; i < 3; i++) {            /* the pools: everything drawn so far, upside down */
        float x0 = i == 2 ? POOL2_X0 : i ? POOL1_X0 : POOL0_X0, x1 = i == 2 ? POOL2_X1 : i ? POOL1_X1 : POOL0_X1;
        float wyu = (i ? POOL1_Y : POOL0_Y) - cy;
        int wy = (int)(zy(wyu) + 0.5f);
        if (zx(x1 - cx) < 0.0f || zx(x0 - cx) > 240.0f || wy >= SCR) continue;
        water((int)(zx(x0 - cx) + 4096.0f) - 4096, (int)(zx(x1 - cx) + 4096.0f) - 4096, wy, i, 0.0f);
        if (i) thorns(cx, cy);
        else { stamp(S_PADS, x0 + 70.0f - cx, wyu + 13.0f, L_PLAY, 0, 0); stamp(S_PADS, x0 + 168.0f - cx, wyu + 32.0f, L_PLAY, 1, 0); stamp(S_PADS, x0 + 8.0f - cx, wyu + 42.0f, L_PLAY, 1, 0); }
    }
    if (N.wade && g.st != ST_TITLE) {    /* rings on the water round his legs */
        float r = N.phase * 2.0f, px = N.x - cx;
        float wy = POOL0_Y - cy;
        r = fm_fabsf(N.vx) > 6.0f ? r - fm_floorf(r) : 0.4f + 0.2f * fm_sinf(g.t * 2.0f);
        hline(px - 6.0f - 12.0f * r, px + 7.0f + 12.0f * r, wy + 1.0f, RGB(214, 246, 226), (uint32_t)(24.0f * (1.0f - r * 0.7f)));
        hline(px - 3.0f - 20.0f * r, px + 4.0f + 20.0f * r, wy + 3.0f, RGB(170, 226, 206), (uint32_t)(15.0f * (1.0f - r)));
    }
    pollen(cx, cy);
    MANY(NEAR_, L_NEAR);
}

/* the carvings that were found, large, with a line each; and when there are all eight, what they are together */
static int n_found(void) { int i, n = 0; for (i = 0; i < 8; i++) n += found >> i & 1; return n; }
static void carvings(void)
{
    static const char *const W[9][2] = {{"THE HILL SLEEPS", ""}, {"THEY SANG TO IT", ""}, {"THEN CAME THE ROPES", ""}, {"IT WOKE, AND IT WEPT", ""}, {"THE TALL ONES CARRIED US", ""},
        {"WE LIVED IN ITS BREATH", ""}, {"ONE OF US HELD OUT A HAND", ""}, {"IT WALKED HERE, OUT OF THE SEA", ""}, {"IT WAS NEVER A HILL", "AND IT IS STILL WAITING"}};
    char b[40], *e;
    int i, j, n = n_found(), k = menu.at, have = k == 8 || (found >> k & 1u);
    dim_rows(0, 240, 31, RGB(6, 18, 24));
    b[0] = 0; put(b, sizeof b, "CARVINGS  "); e = b; while (*e) e++; e = num(e, (uint32_t)n); *e = 0; put(b, sizeof b, " OF 8");
    mid(12, &FONT_S, b, RGB(255, 246, 220));
    if (have) {
        wall(24.0f, 38.0f, 4, 5, 0.0f, 0.0f); dim_rows(38, 158, 15, RGB(20, 26, 30)); glow(120.0f, 98.0f, 96.0f, RGB(255, 196, 100), 0.3f);
        carve_z = 2.3f;
        carving(120.0f, 94.0f, k, 1.0f);
        carve_z = 1.0f;
        mid(168, &FONT_S, W[k][0], RGB(255, 214, 140)); mid(186, &FONT_S, W[k][1], RGB(255, 214, 140));
    } else {
        limb(24.0f, 38.0f, 1.0f, 216.0f, 38.0f, 1.0f, RGB(50, 70, 74), RGB(70, 92, 94)); limb(24.0f, 158.0f, 1.0f, 216.0f, 158.0f, 1.0f, RGB(50, 70, 74), RGB(70, 92, 94));
        limb(24.0f, 38.0f, 1.0f, 24.0f, 158.0f, 1.0f, RGB(50, 70, 74), RGB(70, 92, 94)); limb(216.0f, 38.0f, 1.0f, 216.0f, 158.0f, 1.0f, RGB(50, 70, 74), RGB(70, 92, 94));
        mid(90, &FONT_S, "NOT FOUND YET", RGB(120, 146, 146));
        for (i = 0; i < NPLACE; i++) if (PATH[i] > 2) for (j = 0; j < ROOMS[PATH[i] - 3].nobj; j++) if (ROOMS[PATH[i] - 3].obj[j].t == O_CARVE && ROOMS[PATH[i] - 3].obj[j].a == k) {
            b[0] = 0; put(b, sizeof b, "SOMEWHERE IN "); put(b, sizeof b, TITLES[i].chapter); mid(168, &FONT_S, b, RGB(150, 176, 172)); mid(186, &FONT_XS, TITLES[i].name, RGB(120, 146, 146)); }
    }
    for (i = 0; i < 8; i++) ell(64.0f + 16.0f * (float)i, 208.0f, i == k || k == 8 ? 4.6f : 3.0f, i == k || k == 8 ? 4.6f : 3.0f, found >> i & 1u ? RGB(255, 196, 100) : RGB(58, 78, 80), 32);
    mid(224, &FONT_XS, "LEFT, RIGHT: LOOK   PLAY: DONE", RGB(150, 190, 186));
}
static void hud(void)
{
    Z = 1.0f;
    uint32_t now = plat_ms();
    if (g.st == ST_TITLE && menu.on) ;
    else if (g.st == ST_TITLE) {
        dim_rows(28, 98, 9, place == 2 ? RGB(40, 62, 58) : place ? RGB(6, 44, 42) : RGB(40, 26, 64));
        title_word(44);
        limb(120.0f, 84.0f, 1.8f, 120.0f, 84.0f, 1.8f, RGB(255, 140, 40), RGB(255, 190, 90));
        dim_rows(178, 240, 20, place ? RGB(2, 22, 26) : RGB(14, 12, 34));
        mid(203, &FONT_M, "PRESS PLAY", RGB(255, 236, 190));
        {
            char b[40];
            b[0] = 0; put(b, sizeof b, TITLES[g.start].chapter); put(b, sizeof b, "  "); put(b, sizeof b, TITLES[g.start].name);
            mid(186, &FONT_S, b, RGB(255, 190, 110)); words(16, 186, &FONT_S, "<", g.start ? RGB(255, 236, 190) : RGB(90, 90, 110)); words(218, 186, &FONT_S, ">", g.start >= set.reached ? RGB(90, 90, 110) : RGB(255, 236, 190));
            if (open_t > 0.0f || shut_t > 0.0f) mid(222, &FONT_XS, open_t > 0.0f ? "EVERY PLACE IS OPEN" : "FINISH THIS PLACE TO OPEN THE NEXT", RGB(255, 206, 130));
            else mid(222, &FONT_XS, "SEL: SETTINGS   GLO: CARVINGS   V1.1", RGB(150, 190, 186));
        }
    } else {
        if (now < g.msg_until && !menu.on && g.msg[0][0] && g.fade < 0.5f) {
            dim_rows(8, 50, 17, RGB(2, 28, 30));
            mid(13, &FONT_S, g.msg[0], RGB(255, 246, 220)); mid(31, &FONT_S, g.msg[1], RGB(255, 190, 100));
        }
        if (g.fade > 0.0f) {
            uint32_t a = (uint32_t)(g.fade * 32.0f);
            for (int i = by0 * SCR; i < by1 * SCR; i++) cv_px[i] = mixs(cv_px[i], spread(RGB(0, 8, 10)), a);
        }
        if (g.st == ST_PAUSE && !menu.on) { dim_rows(88, 156, 24, RGB(2, 22, 26)); mid(100, &FONT_M, "PAUSED", RGB(255, 246, 220)); mid(130, &FONT_XS, "GLO: HINT   SEL BUTTON: SETTINGS", RGB(170, 206, 200)); if (ab.known) mid(144, &FONT_XS, "BLACK KEY NEXT TO DUCK: ABILITY", RGB(170, 206, 200)); }
    }
    if (menu.on == 2) carvings();
    else if (menu.on) {
        static const char *const W[NMOVE][3] = {{"KNOB: TWIST TO GO", "ONE TWIST AND HE WALKS, ONE MORE", "AND HE RUNS. TWIST BACK TO STOP"},
            {"KNOB: KEEP TURNING", "HE WALKS WHILE YOU TURN SELECT.", "FASTER: HE RUNS. STOP: HE STOPS"}, {"KEYS", "WHITE KEYS, LEFT END: 1ST LEFT,", "2ND DUCK, 3RD RIGHT. TAP TWICE: RUN"}};
        dim_rows(0, 240, 27, RGB(4, 24, 30));
        mid(22, &FONT_M, "SETTINGS", RGB(255, 246, 220)); mid(54, &FONT_XS, "HOW NILO MOVES", RGB(150, 190, 186));
        for (int i = 0; i < NMOVE; i++) {
            int on = i == set.move, y = 78 + i * 26;
            if (on) { limb(30.0f, (float)y + 8.0f, 11.0f, 210.0f, (float)y + 8.0f, 11.0f, RGB(196, 92, 24), RGB(236, 122, 36)); }
            mid(y, &FONT_S, W[i][0], on ? RGB(255, 250, 230) : RGB(150, 170, 172));
        }
        mid(164, &FONT_XS, W[set.move][1], RGB(255, 206, 130)); mid(180, &FONT_XS, W[set.move][2], RGB(255, 206, 130));
        mid(212, &FONT_XS, "TURN SELECT TO CHOOSE   PLAY: DONE", RGB(150, 190, 186));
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
#ifdef __EMSCRIPTEN__
    dt = fm_clampf((float)(plat_ms() - g.last) * 0.001f, 0.004f, 0.06f); g.last = plat_ms();   /* a browser: every frame it is asked for, 60 a second */
#else
    if (plat_ms() - g.last < 31u) return;
    g.last = plat_ms();
    dt = 0.032f;                         /* the simulator's frames are all alike */
#endif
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
            mx_under = 0.0f; mx_hum = 0.0f;
            mx_water = fm_minf(1.0f, w); mx_music = g.st == ST_TITLE ? 0.9f : 0.75f; mx_warm = g.ribbon; mx_leaves = 0.6f;
            if (place >= 3) { mx_water = RIVER_Y < 900.0f ? 0.5f : 0.05f; mx_music = 0.75f; mx_leaves = ROOM->theme ? 0.55f : 0.25f; mx_under = g.st != ST_TITLE && N.st == N_SWIM && N.y > FLOAT_Y + 8.0f ? 1.0f : 0.0f; }
            if (place >= 8 && place < 12) { mx_leaves = 0.0f; mx_water = 0.35f + 0.5f * T.shake; mx_music = 0.9f; }
            if (place == 11) { mx_water = 0.12f; mx_music = 0.0f; mx_hum = 0.0f; }
            if (place == 2) { mx_water = 0.55f + 0.35f * T.shake; mx_music = 0.8f; mx_leaves = 0.3f; mx_under = g.st != ST_TITLE && N.st == N_SWIM && N.y > FLOAT_Y + 8.0f ? 1.0f : 0.0f; }
            if (!place) {                /* the hum, and then nothing but the river */
                float c = N.x - 760.0f;
                mx_water = 0.35f + 0.5f / (1.0f + c * c * 0.000006f); mx_hum = V.still || V.wave ? 0.0f : 1.0f;
                mx_music = V.wave && !V.still ? 0.0f : !V.still ? 0.6f : V.since > 34.0f ? 0.42f : 0.0f; mx_leaves = V.still ? 0.12f : 0.45f;
                mx_under = g.st != ST_TITLE && V.cut < 0.5f && N.st == N_SWIM && N.y > FLOAT_Y + 8.0f ? 1.0f : 0.0f;
            }
        }
    }
    if (still_t > 0.0f) { mx_music = mx_leaves = mx_water = mx_hum = 0.0f; }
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
    plat_leds((menu.on ? 1u << B_PLAY | 1u << B_SEL : g.st == ST_TITLE ? 1u << B_PLAY | 1u << B_SEL | 1u << B_GLO : 1u << B_GLO) | g.btn, g.st == ST_PLAY ? (ab.light || ec.mode == 1 ? K_ABIL : 0u) | (set.move == MOVE_KEYS ? K_LEFT | K_RIGHT : 0u) | 1u << 23 | K_JUMP | K_CLOSE | K_GRAB | K_HUM : 0u);
    ann_tick(plat_ms());
    if (ann_on() && ann_where()) ann_say(g.st == ST_TITLE ? TITLES[g.start].name : g.spoken, 0, ANN_NOW);
}

/* =================================================================== start === */
void app_init(void)
{
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || (set.magic != SET_MAGIC && set.magic != SET_OLD) || set.last >= NPLACE || set.move >= NMOVE) { set.magic = SET_OLD; set.reached = set.last = 0; set.found = 0; }
    if (set.magic == SET_OLD) { set.magic = SET_MAGIC; set.move = MOVE_KEYS; }
}
void app_ui_init(void)
{
    if (set.reached >= NPLACE) set.reached = NPLACE - 1;
    if (set.last > set.reached) set.last = set.reached;                      /* 1.0 let one begin anywhere: what was not walked to is shut again */
    g.start = set.last; found = set.found;
    go_to(PATH[g.start]);
    for (int l = 0; l < NLAYER; l++)
        for (int y = 0; y < SCR; y++) mist_of[l][y] = (uint8_t)clamp((y * 16 + ((y & 1) ? 90 : 0)) / SCR, 0, MISTS - 1);
    for (int i = 0; i < NMOTE; i++) { g.mx[i] = rf() * 300.0f; g.my[i] = rf() * 230.0f; g.mz[i] = rf(); }
    for (int i = 0; i < 3; i++) g.ring[i] = (float)i / 3.0f;
    g.zuser = 1.0f;
    g.numbers = 1;                       /* (on while the scene is a test) */
    begin(); g.st = ST_TITLE; g.fade = 0.0f;
    g.frame_at = plat_ticks24();
}

int app_expect(const char *what, int *got)
{
#ifdef PLAT_HOST
    struct { const char *n; int v; } E[] = {{"start", g.start}, {"reached", set.reached}, {"river", (int)river_y}, {"eye", (int)eye_t}, {"move", set.move}, {"menu", menu.on}, {"page", menu.at}, {"zoom100", (int)(cam_z * 100.0f)}, {"state", g.st}, {"x", (int)N.x}, {"y", (int)N.y}, {"mode", N.st}, {"log", (int)wood.x}, {"wade", N.wade}, {"duck", N.ducked}, {"voice", g.voice}, {"pod", (int)(pods[0].open * 10.0f)}, {"run", N.run && N.vx * N.vx > 8100.0f}, {"vx", (int)N.vx}, {"sig", (int)sig_}, {"found", (int)found}, {"npc", npc}, {"hid", hidden()}, {"level", (int)river_y}, {"rung", T.rung}, {"all", T.all}, {"open", hall.open}, {"fish", T.hits}, {"rise", (int)rise_y}, {"zoom", (int)(cam_z * 100.0f + 0.5f)}, {"place", place}, {"shell", V.shell}, {"listen", listening()}, {"act", V.act}, {"quake", (int)(T.shake * 100.0f)}, {"told", plat_ms() < g.msg_until && g.msg[0][0] ? (int)g.msg[0][0] : 0}, {"peek", peek.t > 0.0f ? peek.k + 1 : 0}, {"camx", (int)g.camx}, {"eat", (int)(shoal[0].eat * 9.0f) * 100 + (int)(shoal[1].eat * 9.0f) * 10 + (int)(shoal[2].eat * 9.0f)}, {"where", place}, {"homes", shoal[0].rest * 100 + shoal[1].rest * 10 + shoal[2].rest}, {"peer", (int)(peer.k * 10.0f)}, {"foot", (int)peer.foot}, {"cave", cave.st}, {"place14", place == CAVE}, {"pairlit", (ch_[5].soft | ch_[5].lit) != 0}, {"pair5", ch_[5].at}, {"tilt", (int)(on_rope >= 0 ? ropes[on_rope].a * 57.3f : 0.0f)}, {"line", V.line}, {"look", V.look > 0.0f}, {"held", V.held}, {"tune", tune.n}, {"back", tune.back}, {"glow", V.glow > 0.3f}, {"cut", V.cut > 0.0f}, {"wave", V.wave}, {"still", V.still}, {"seen", V.seen}, {"tied", ferry.tied}, {"boat", (int)ferry.x}, {"onboat", N.on_boat}, {"breath", (int)(N.breath * 100.0f)}, {"spent", N.spent}, {"cine", V.cine > 0.0f}, {"rope", on_rope}, {"angle", on_rope < 0 ? 0 : (int)(ropes[on_rope].a * 100.0f)}, {"hands", (int)rope_s}, {"go", g.go}, {"rest", N.vx * N.vx < 16.0f}, {"gone", g.gone > 0.0f}, {"onlog", N.on_log}};
    if (!strncmp(what, "at", 2) && what[2] >= '0' && what[2] <= '9') { float x = (float)atoi(what + 2); nilo_put(x, ground(x), 1); on_rope = -1; g.go = 0; g.kn_ago = 9.0f; g.fade = 0.0f; g.camx = fm_clampf(x - 96.0f, 0, world_w - (float)SCR); g.camy = N.y - 168.0f; g.msg_until = 0; g.spoken_hint = 9; g.told = 255; g.shot = 9.0f; *got = 1; return 1; }
    if (!strncmp(what, "duet", 4)) { au_duet = atoi(what + 4); *got = 1; return 1; }
    if (!strcmp(what, "dogbad")) { *got = dog_bad; return 1; }
    if (!strncmp(what, "eve", 3)) { V.act = atoi(what + 3); g.msg_until = 0; if (!place) { dg.lost = 0; dog_begin(); if (V.act > 12) { nilo_put(52.0f, ground(52.0f), 1); g.sx = 52.0f; dog_begin(); } } *got = 1; return 1; }
    if (!strncmp(what, "walkby", 6)) { set.move = (uint8_t)atoi(what + 6); *got = 1; return 1; }
    if (!strcmp(what, "lost")) { *got = dg.lost; return 1; }
    if (!strncmp(what, "show", 4)) { *got = ear[atoi(what + 4)].show; return 1; }
    if (!strncmp(what, "miss", 4)) { *got = ear[atoi(what + 4)].miss; return 1; }
    if (!strncmp(what, "sing", 4)) { au_sing = atoi(what + 4); *got = 1; return 1; }
    if (!strncmp(what, "oK", 2)) { *got = (int)(ob[atoi(what + 2)].k * 100.0f + 0.5f); return 1; }
    if (!strncmp(what, "toX", 3) || !strncmp(what, "runX", 4)) { au_run = what[0] == 'r'; au_x = (float)atoi(what + 3 + au_run); *got = 1; return 1; }
    if (!strncmp(what, "jumpX", 5)) { au_j = (float)atoi(what + 5); *got = 1; return 1; }
    if (!strncmp(what, "tX", 2)) { int k = atoi(what + 2), x = atoi(strchr(what, '_') + 1); ob[k].x = (float)(x < 0 ? -x : x); ob[k].vx = x < 0 ? -1.0f : 1.0f; ob[k].st = 0; *got = 1; return 1; }
    if (!strncmp(what, "yX", 2)) { *got = fm_fabsf(N.y - (float)atoi(what + 2)) < 4.0f; return 1; }
    if (!strncmp(what, "oY", 2)) { *got = fm_fabsf(ob[atoi(strchr(what, '_') + 1)].y - (float)atoi(what + 2)) < 4.0f; return 1; }
    if (!strncmp(what, "goto", 4)) { g.start = atoi(what + 4); go_to(PATH[g.start]); begin(); g.st = ST_PLAY; g.fade = 0.0f; *got = 1; return 1; }
    if (!strcmp(what, "knot") || !strcmp(what, "behind")) { int kn = what[0] == 'k'; nilo_put(kn ? ferry.x - 8.0f : ferry.x - 46.0f, kn ? 392.0f : FLOAT_Y, 1); N.st = N_SWIM; g.go = 0; *got = 1; return 1; }
    if (what[0] == 'o' && what[1] == 'b' && what[2] >= '0' && what[2] <= '9') { *got = (int)ob[atoi(what + 2)].x; return 1; }
    if (what[0] == 'o' && what[1] == 'y') { *got = (int)ob[atoi(what + 2)].y; return 1; }
    if (what[0] == 'o' && what[1] == 's') { *got = ob[atoi(what + 2)].st; return 1; }
    if (!strncmp(what, "bell", 4)) { nilo_put(BELLS[what[4] - 48].x - 6.0f, BELLS[what[4] - 48].y + 20.0f, 1); N.st = N_SWIM; bell_ring(what[4] - 48); *got = 1; return 1; }
    if (!strncmp(what, "swim", 4)) { nilo_put((float)atoi(what + 4), FLOAT_Y, 1); N.st = N_SWIM; g.go = 0; g.camx = N.x - 120.0f; *got = 1; return 1; }
    if (!strncmp(what, "dive", 4)) { nilo_put((float)atoi(what + 4), 348.0f, 1); N.st = N_SWIM; g.go = 0; g.camx = N.x - 120.0f; g.camy = 160.0f; *got = 1; return 1; }
    if (!strncmp(what, "hush", 4)) { V.shell = V.still = V.seen = 1; V.since = 9.0f; *got = 1; return 1; }
    if (!strncmp(what, "log", 3) && what[3]) { wood.x = (float)atoi(what + 3); *got = 1; return 1; }
    for (unsigned i = 0; i < sizeof E / sizeof E[0]; i++) if (!strcmp(what, E[i].n)) { *got = E[i].v; return 1; }
    if (!strncmp(what, "carvings", 8)) { found = (uint16_t)atoi(what + 8); *got = 1; return 1; }
    if (!strncmp(what, "shy", 3)) { int k = what[4] - '0'; *got = (int)(what[3] == 'x' ? shoal[k].x : shoal[k].y); return 1; }
    if (!strcmp(what, "hallout")) { g.side = 4; *got = 1; return 1; }
    if (!strcmp(what, "hall")) { g.side = 3; *got = 1; return 1; }
    if (!strncmp(what, "wet", 3)) { const char *u = strchr(what, '_'); nilo_put((float)atoi(what + 3), (float)atoi(u + 1), 1); N.st = N_SWIM; g.camx = N.x - 120.0f; g.camy = N.y - 160.0f; *got = 1; return 1; }
    if (!strncmp(what, "put", 3)) { int o = atoi(what + 3); const char *u = strchr(what, '_'); ob[o].x = (float)atoi(u + 1); ob[o].y = ground(ob[o].x); *got = 1; return 1; }
    if (!strncmp(what, "oh", 2)) { *got = (int)ob[atoi(what + 2)].y; return 1; }
    if (!strncmp(what, "ox", 2)) { *got = (int)ob[atoi(what + 2)].x; return 1; }
    if (!strncmp(what, "et", 2)) { ec.t = (float)atoi(what + 2) * 0.1f; ec.pop = 0; *got = ec.mode == 2; return 1; }
    if (!strcmp(what, "ecx")) { *got = ec.on ? (int)ec.x + (ec.hum + 1) * 10000 : -1; return 1; }
    if (!strcmp(what, "dog")) { *got = dg.a < 0.5f ? -1 : (int)(fm_fabsf(N.x - dg.x) + fm_fabsf(N.y - dg.y)); return 1; }
    if (!strcmp(what, "st0")) { *got = still_t <= 0.0f; return 1; }
    if (!strncmp(what, "em", 2)) { *got = ec.mode == atoi(what + 2); return 1; }
    if (!strncmp(what, "has", 3)) { uint32_t m = (uint32_t)atoi(what + 3); *got = (sig_ & m) == m; return 1; }
    if (!strncmp(what, "past", 4)) { *got = N.x > (float)atoi(what + 4); return 1; }
#endif
    (void)what; (void)got;
    return 0;
}

/* what the platform's own screens write with: 0 the body, 1 a heading, 2 the big one */
static const felucca_font_t *app_face(int face) { return face == 2 ? &APP_BIG_FONT : &FONT_S; }
__attribute__((unused)) static int32_t app_sys_h(int face) { return app_face(face)->h; }
__attribute__((unused)) static int32_t app_sys_w(int face, const char *s) { return text_w(app_face(face), s); }
__attribute__((unused)) static void app_sys_text(int32_t x, int32_t y, int face, const char *s, uint16_t c) { cv_text(x, y, app_face(face), s, c); }
