/* SPDX-License-Identifier: GPL-3.0-or-later
 * UNDERHUM: the Still Village. Its people, the river and what is under it, and the evening the hum stops. */
typedef struct { int16_t x, y; uint8_t kind; int8_t dir; } folk_t;
enum { F_ODA, F_SWEEP, F_FISH, F_CHILD, F_CARRY, F_SIT };
static const folk_t FOLK[] = {{318, 221, F_ODA, 1}, {96, 223, F_SWEEP, 1}, {540, PIER_Y, F_FISH, 1}, {178, 222, F_CHILD, -1}, {246, 221, F_CARRY, -1}, {26, 223, F_SIT, 1}};
#define NBUB 14
#define NFISH 7
static struct {
    int still;                           /* 0 the hum goes on, 1 it has stopped */
    int shell;                           /* he has it */
    int told;                            /* the look at the mountain has had its words */
    int seen;                            /* he has come up and seen them */
    float since, cine, untie, tale;      /* since it stopped; the look back at the village; the knot; how long at Oda's side */
    int act;                             /* the evening before: 0 its first words, 1 Woof is off, 2 the crate in the way, 3 a hand for the man, 4 thanks, 5 Oda calls, 6 with her, 7 their song, 8 the mountain's answer, 9 her shell slips, 10 to the river, 11 in it, 12 at the shell; 13 none of that */
    int line, held;                      /* which of her words; his hands are on the stake */
    float fall, tug, look, strain, lookgap, hop;     /* the shell on its way down; he shoves at the tied boat, and is shown why; the boat, let go */
    int wave;                            /* how many layers of the picture have gone still, from the mountain down */
    float cut, tstop, glow;              /* the look at the village while he is under water; the moment they stopped in; the mountain answering */
    float bx[NBUB], by[NBUB], bl[NBUB], bub;
    float fx[NFISH], fy[NFISH], fv[NFISH], fw[NFISH];
} V;
/* what he hums of an evening, and the mountain's answer: the same notes, as far apart as he set them */
#define NTUNE 12
static struct { int n, last, all, back; float t, quiet, at[NTUNE]; uint8_t key[NTUNE]; } tune;       /* back: it is answering */
#define SHELL_X 836.0f
#define STAKE_X 905.0f                   /* what holds the boat: a stake in the riverbed */
#define FALL 5.2f                        /* the shell: a hop or two down the bank, and along with the river to the bottom */
#define CINE 10.0f                       /* the look back: Nilo, then Oda's hand, then what she seems to point at */

static void bubble(float x, float y)
{
    static int k;
    k = (k + 1) % NBUB; V.bx[k] = x; V.by[k] = y; V.bl[k] = 1.0f;
}
static void shell_at(float t, float *x, float *y)
{
    float u = fm_clampf(t * (1.0f / FALL), 0.0f, 1.0f), k, lim;
    if (u < 0.24f) { k = u * (1.0f / 0.24f); *x = 331.0f + 112.0f * k; *y = 205.0f + (ground(*x) - 209.0f) * fm_minf(1.0f, k * 3.0f) - 17.0f * fm_fabsf(fm_sinf(k * 9.42f)) * (1.1f - k); return; }
    k = (u - 0.24f) * (1.0f / 0.76f); *x = 443.0f + (SHELL_X - 443.0f) * k * (2.0f - k); *y = 238.0f + (ground(SHELL_X) - 246.0f) * k + 4.0f * fm_sinf(k * 17.0f) * (1.0f - k);
    lim = ground(*x) - 8.0f; if (*y > lim) *y = lim;
}
static void village_begin(void)
{
    river_y = 234.0f; ferry_lo = 640.0f; ferry_hi = 1151.0f;
    V.still = V.shell = V.seen = 0; V.told = 0; V.since = V.cine = V.untie = V.tale = V.cut = V.tstop = V.glow = 0.0f; V.act = place ? 13 : 0; V.line = V.held = 0; V.fall = V.tug = V.look = V.strain = V.lookgap = V.hop = 0.0f; V.wave = 0; memset(&tune, 0, sizeof tune); tune.last = -1;
    for (int i = 0; i < NBUB; i++) V.bl[i] = 0.0f;
    for (int i = 0; i < NFISH; i++) { V.fx[i] = 560.0f + 95.0f * (float)i; V.fy[i] = 290.0f + (float)(i * 37 % 80); V.fv[i] = i & 1 ? 14.0f : -14.0f; }
    ferry.x = 905.0f; ferry.tied = 1; ferry.vx = 0.0f;
}

/* one of them: a robe, a head, two arms, and something to do. Still: grey, stopped in the middle of it, a small light in the chest */
static void person(float x, float y, int kind, int dir, float t, float grey)
{
    static const col_t ROBE[6] = {{148, 40, 54}, {92, 98, 60}, {62, 84, 120}, {190, 116, 46}, {120, 66, 96}, {70, 104, 92}};
    static const float TALLNESS[6] = {30, 36, 24, 23, 37, 23};
    const col_t G = {104, 108, 130}, D = {40, 42, 62};
    float d = (float)dir, h = TALLNESS[kind], lean = kind == F_ODA ? 5.0f : kind == F_SWEEP ? 3.0f : 1.0f, br = fm_sinf(t * 1.7f + x) * 0.5f * (1.0f - grey), sw = fm_sinf(t * 2.2f);
    col_t rb = cmix(ROBE[kind], G, grey * 0.82f), rl = cmix(cmix(ROBE[kind], (col_t){255, 206, 150}, kind == F_ODA ? 0.24f : 0.45f), (col_t){150, 156, 182}, grey * 0.85f), sk = cmix((col_t){172, 108, 78}, G, grey * 0.8f), sl = cmix((col_t){236, 172, 122}, (col_t){160, 166, 190}, grey * 0.85f);
    col_t hr = cmix(kind == F_ODA ? (col_t){206, 200, 206} : (col_t){34, 26, 38}, D, grey * 0.5f);
    uint16_t R = c565(rb), L = c565(rl), S = c565(sk), SL = c565(sl), H = c565(hr), HL = c565(cmix(hr, (col_t){220, 214, 224}, 0.35f)), W = c565(cmix((col_t){120, 84, 56}, G, grey * 0.6f));
    float hx = x + d * lean, hy = y - h + 4.0f + br, sx = x + d * lean * 0.6f, sy = y - h + 11.5f + br, bw = kind == F_CHILD ? 3.6f : 5.4f;
    int sit = kind == F_FISH || kind == F_SIT;
    if (kind == F_CHILD) {               /* in the middle of a skip */
        float ph = t * 2.0f, k = fm_sinf(ph * 3.14159f);
        limb(x, y - 9.0f, 1.8f, x + d * 5.0f * k, y - 1.0f - 2.0f * fm_maxf(k, 0.0f), 1.3f, S, SL); limb(x, y - 9.0f, 1.8f, x - d * 5.0f * k, y - 1.0f - 2.0f * fm_maxf(-k, 0.0f), 1.3f, S, SL);
    } else if (sit) { limb(x - d, y - 3.5f, 2.6f, x + d * 8.0f, y - 3.0f, 2.2f, R, L); limb(x + d * 8.0f, y - 3.0f, 2.0f, x + d * 9.0f, y + (kind == F_FISH ? 5.0f : 0.0f), 1.5f, S, SL); }
    limb(sx, sy, 3.3f, x - d * 0.5f, y - (sit ? 3.5f : kind == F_CHILD ? 9.0f : bw - 0.6f), sit ? 4.4f : bw, R, L);
    if (kind == F_ODA) {                 /* a full skirt, a shawl; a ring of tools at her belt, a long white braid */
        uint16_t sh = c565(cmix((col_t){196, 160, 104}, D, grey * 0.55f)), sl_ = c565(cmix((col_t){255, 234, 188}, (col_t){176, 182, 204}, grey * 0.85f)), ft = c565(cmix((col_t){58, 34, 36}, G, grey * 0.5f));
        limb(x - 3.0f, y - 1.0f, 1.5f, x - 3.0f + d * 2.0f, y - 0.8f, 1.2f, ft, ft); limb(x + 3.0f, y - 1.0f, 1.5f, x + 3.0f + d * 2.0f, y - 0.8f, 1.2f, ft, ft);
        limb(sx - d * 0.6f, y - 15.0f, 4.4f, x - 2.6f, y - 6.2f, 4.6f, R, L); limb(sx - d * 0.6f, y - 15.0f, 4.4f, x + 2.6f, y - 6.2f, 4.6f, R, L);
        limb(x - 6.2f, y - 3.2f, 1.1f, x + 6.2f, y - 3.2f, 1.1f, sh, sl_);                                          /* its hem */
        limb(sx - d * 1.6f, sy + 0.6f, 4.0f, sx + d * 1.4f, sy + 4.4f, 3.2f, sh, sl_); limb(sx - d * 2.0f, sy + 3.0f, 2.6f, sx - d * 3.4f, sy + 8.0f, 0.9f, sh, sl_);
        limb(x + d * 1.5f, y - 13.0f, 0.8f, x + d * 5.0f, y - 12.0f, 0.8f, W, L); limb(x + d * 4.6f, y - 11.0f, 0.8f, x + d * 4.9f, y - 7.0f, 1.0f, W, W);
        limb(hx - d * 3.4f, hy + 1.0f, 1.4f, sx - d * 4.4f, sy + 9.0f, 0.9f, H, HL);
    }
    limb(sx, sy - 1.0f, 1.5f, hx, hy + 1.0f, 1.5f, S, S);
    limb(hx, hy, 3.9f, hx + d * 0.6f, hy + 0.7f, 3.3f, S, SL);
    limb(hx - d * 1.6f, hy - 1.0f, 3.4f, hx - d * 1.9f, hy + 0.8f, 2.4f, H, HL); limb(hx - d * 0.6f, hy - 2.9f, 2.1f, hx + d * 2.0f, hy - 2.8f, 1.3f, H, HL);
    if (kind == F_CARRY || kind == F_ODA) limb(hx - d * 2.6f, hy - 3.6f, 2.2f, hx - d * 2.9f, hy - 4.2f, 1.6f, H, HL);
    if (kind == F_ODA && grey < 0.5f) {  /* eyes that have smiled a lot, a warm cheek, a smile */
        limb(hx + d * 1.5f, hy + 0.5f, 0.5f, hx + d * 2.6f, hy - 0.3f, 0.5f, RGB(52, 26, 34), RGB(52, 26, 34)); limb(hx + d * 2.6f, hy - 0.3f, 0.5f, hx + d * 3.3f, hy + 0.5f, 0.45f, RGB(52, 26, 34), RGB(52, 26, 34));
        ell(hx + d * 1.4f, hy + 2.0f, 1.3f, 0.9f, RGB(238, 122, 104), 20); limb(hx + d * 2.3f, hy + 2.8f, 0.4f, hx + d * 3.6f, hy + 2.3f, 0.4f, RGB(150, 52, 56), RGB(150, 52, 56));
    } else limb(hx + d * 2.4f, hy + 0.2f, 0.6f, hx + d * 2.4f, hy + 0.9f, 0.6f, H, H);
    /* arms */
    if (kind == F_ODA) {
        if (grey > 0.5f) {               /* one arm raised to the mountain. Its palm is open */
            limb(sx, sy, 1.9f, sx + d * 6.5f, sy - 5.0f, 1.6f, R, L); limb(sx + d * 6.5f, sy - 5.0f, 1.3f, sx + d * 11.0f, sy - 11.5f, 1.2f, S, SL);
            limb(sx + d * 11.0f, sy - 12.0f, 1.1f, sx + d * 11.6f, sy - 15.5f, 0.7f, S, SL); limb(sx + d * 11.4f, sy - 12.0f, 0.9f, sx + d * 13.2f, sy - 14.8f, 0.6f, S, SL); limb(sx + d * 10.6f, sy - 12.0f, 0.9f, sx + d * 9.6f, sy - 14.9f, 0.6f, S, SL);
        } else if (!place && V.act < 10) {                                      /* her lamp in one hand; the other sets his scarf right */
            float fuss = V.act == 6 && V.line > 0 ? 1.0f : 0.0f, up = V.act == 5 ? 6.0f + 3.0f * fm_sinf(t * 7.0f) : 0.0f, qx = sx + d * (8.0f + 9.0f * fuss), qy = sy + 3.0f - 2.0f * fuss - up - fuss * (1.0f + 1.6f * fm_sinf(t * 6.0f));
            if (V.fall <= 0.0f) { limb(sx + d * 9.0f, sy + 9.0f, 3.0f, sx + d * 10.5f, sy + 9.4f, 2.5f, RGB(236, 160, 50), RGB(255, 244, 190)); glow(sx + d * 10.0f, sy + 9.0f, 12.0f, RGB(255, 236, 170), 0.6f); glow(sx + d * 10.0f, sy + 9.0f, 40.0f, RGB(255, 206, 120), 0.4f); }
            limb(sx, sy + 1.0f, 1.9f, sx + d * 4.0f, sy + 6.0f, 1.6f, R, L); limb(sx + d * 4.0f, sy + 6.0f, 1.3f, sx + d * 8.5f, sy + 7.6f, 1.1f, S, SL);
            limb(sx, sy, 1.9f, (sx + qx) * 0.5f, sy + 2.0f - up * 0.4f, 1.6f, R, L); limb((sx + qx) * 0.5f, sy + 2.0f - up * 0.4f, 1.3f, qx, qy, 1.1f, S, SL);
        } else { float p = fm_sinf(t * 0.9f) * 2.0f; limb(sx, sy, 1.9f, sx + d * 5.0f, sy + 4.0f, 1.6f, R, L); limb(sx + d * 5.0f, sy + 4.0f, 1.3f, sx + d * 12.0f, sy + 3.0f + p, 1.1f, S, SL); }
    } else if (kind == F_SWEEP) {
        float bx = x + d * (9.0f + 4.0f * sw);
        limb(sx + d * 5.0f, sy + 1.0f, 0.8f, bx, y - 3.0f, 0.8f, W, L); limb(bx, y - 4.5f, 1.2f, bx + d * 1.5f, y - 0.8f, 2.2f, W, L);
        limb(sx, sy, 1.8f, sx + d * 6.0f + sw, sy + 5.0f, 1.3f, R, L); limb(sx, sy + 1.0f, 1.6f, sx + d * 6.5f + sw * 1.4f, sy + 9.0f, 1.2f, S, SL);
    } else if (kind == F_FISH) {
        limb(sx, sy, 1.7f, sx + d * 7.0f, sy + 4.0f, 1.2f, R, L); limb(sx + d * 6.0f, sy + 4.0f, 0.8f, sx + d * 30.0f, sy - 9.0f + sw * 0.7f, 0.5f, W, L);
        limb(sx + d * 30.0f, sy - 9.0f + sw * 0.7f, 0.35f, sx + d * 31.0f, y + 15.0f, 0.35f, RGB(200, 200, 210), RGB(220, 220, 230));
    } else if (kind == F_CARRY) {
        limb(hx - 5.0f, hy - 6.5f, 2.4f, hx + 5.0f, hy - 6.5f, 2.4f, W, L); ell(hx, hy - 9.0f, 5.0f, 2.2f, c565(cmix((col_t){220, 130, 60}, G, grey * 0.8f)), 32);
        limb(sx, sy, 1.8f, sx + d * 5.0f, sy - 4.0f, 1.5f, R, L); limb(sx + d * 5.0f, sy - 4.0f, 1.2f, hx + d * 4.5f, hy - 5.0f, 1.0f, S, SL);
    } else { limb(sx, sy, 1.6f, sx + d * 4.0f, sy + 5.0f - (kind == F_CHILD ? 7.0f : 0.0f), 1.2f, R, L); }
    if (grey > 0.0f) glow(sx, sy + 3.0f, 8.0f, RGB(255, 214, 140), grey * (0.5f + 0.18f * fm_sinf(draw_t * 0.8f + x)));
}
static float grey_now(void) { return V.still ? fm_minf(1.0f, V.since * 2.0f) : 0.0f; }
static float folk_x(int i, float t, float *dir)
{
    float x = (float)FOLK[i].x, u = t * 0.16f;
    *dir = (float)FOLK[i].dir;
    if (i == F_ODA && !place && V.act > 4 && V.act < 11 && N.x < 318.0f && !(V.act == 9 && V.line == 1)) *dir = -1.0f;                        /* she turns to him */
    if (FOLK[i].kind == F_CHILD) { u -= fm_floorf(u); *dir = u < 0.5f ? 1.0f : -1.0f; x += (u < 0.5f ? u : 1.0f - u) * 96.0f - 24.0f; }       /* to and fro */
    return x;
}
static void folk_draw(float cx, float cy)
{
    float k = grey_now(), t = V.still ? V.tstop : draw_t;
    for (unsigned i = 0; i < sizeof FOLK / sizeof FOLK[0]; i++) {
        float dir, x = folk_x((int)i, t, &dir) - cx, tt = t;
        if (x < -100.0f || x > 340.0f) continue;
        person(x, (float)FOLK[i].y - cy, FOLK[i].kind, dir > 0.0f ? 1 : -1, tt, k);
    }
}

static void plank(float x0, float x1, float y, float cx, float cy)           /* a deck, end to end, on posts that go down into the river */
{
    float x;
    for (x = x0 + 8.0f; x < x1 - 2.0f; x += 40.0f) {
        float sx = x - cx, yb = ground(x) - cy;
        if (sx > -70.0f && sx < 310.0f) limb(sx, y - cy + 3.0f, 2.5f, sx + 1.0f, yb + 4.0f, 2.7f, RGB(46, 36, 44), RGB(140, 104, 82));
    }
    for (x = x0; x < x1; x += 9.0f) {
        float sx = x - cx;
        if (sx < -80.0f || sx > 310.0f) continue;
        limb(sx + 1.0f, y - cy + 1.6f, 1.7f, sx + 7.2f, y - cy + 1.6f, 1.7f, RGB(84, 60, 54), RGB(208, 156, 108));
    }
    limb(x0 - cx, y - cy + 4.6f, 1.2f, x1 - cx, y - cy + 4.6f, 1.2f, RGB(38, 28, 40), RGB(70, 52, 54));
}

/* under the surface: wy the screen's row of it */
#define GOLD_WATER (place == 2 || place == 7)
static col_t deep_col(float d)           /* the water's own colour, d below the surface */
{
    float k = fm_clampf(d * (1.0f / 190.0f), 0.0f, 1.0f);
    col_t a = GOLD_WATER ? (col_t){58, 128, 112} : V.still ? (col_t){20, 52, 78} : (col_t){34, 92, 116}, b = GOLD_WATER ? (col_t){6, 46, 58} : V.still ? (col_t){2, 10, 26} : (col_t){4, 24, 48};
    k = 1.0f - (1.0f - k) * (1.0f - k);
    return cmix(a, b, k);
}
static void fish_draw(float cx, float cy)
{
    int k;
    for (k = 0; k < NFISH; k++) {
        float x_ = V.fx[k] - cx, y_ = V.fy[k] - cy, d = V.fv[k] > 0.0f ? 1.0f : -1.0f;
        uint16_t c = c565(cmix(deep_col(V.fy[k] - 234.0f), (col_t){250, 190, 130}, V.still ? 0.25f : GOLD_WATER ? 0.75f : 0.5f));
        if (x_ < -80.0f || x_ > 320.0f) continue;
        limb(x_ + d * 2.5f, y_, 1.7f, x_ - d * 2.0f, y_, 0.9f, c, c); limb(x_ - d * 3.0f, y_, 0.5f, x_ - d * 5.0f, y_ + 1.8f * fm_sinf(draw_t * 11.0f + (float)k), 1.3f, c, c);
    }
}
static void under_back(int wy, float cx, float cy)
{
    int y, x, k, keep = by0;
    for (y = wy < by0 ? by0 : wy; y < by1; y++) {
        float d = (float)(y - wy) / Z;
        uint16_t c0 = swap16(c565(deep_col(d))), c1 = swap16(c565(deep_col(d + 7.0f))), *o = cv_px + y * SCR;
        for (x = 0; x < SCR; x++) o[x] = (x ^ y) & 1 ? c0 : c1;
    }
    if (wy >= by1) return;
    if (by0 < wy) by0 = wy;
    /* light from the windows, down through the water: gold until the hum stops, then only a little of the sky */
    {
        static const float BB[2][5][3] = {{{610, 24, 0.7f}, {700, 15, 0.5f}, {808, 34, 1.0f}, {960, 16, 0.45f}, {1090, 20, 0.5f}}, {{600, 44, 0.9f}, {760, 26, 0.7f}, {1320, 34, 0.7f}, {1850, 46, 0.9f}, {2020, 60, 1.0f}}};
        const float (*B)[3] = BB[GOLD_WATER];
        uint32_t cs = V.still ? spread(RGB(120, 160, 190)) : spread(RGB(255, 214, 140));
        for (k = 0; k < 5; k++)
            for (y = by0; y < by1; y++) {
                float d = (float)(y - wy) / Z, xl = zx(B[k][0] - cx + d * 0.13f + 2.0f * fm_sinf(d * 0.05f + draw_t * 0.8f + (float)k)), wd = Z * B[k][1] * (0.7f + d * 0.004f), f = B[k][2] * (V.still ? 0.35f : 1.0f) * (1.0f - d / 210.0f) * 9.0f;
                int xa = (int)xl, n = (int)wd;
                if (f <= 0.3f || xl < -wd - 2.0f) continue;
                for (x = xa < 0 ? 0 : xa; x < xa + n && x < SCR; x++) {
                    int q = x - xa < xa + n - x ? x - xa : xa + n - x;
                    uint32_t a = (uint32_t)(f * (q >= 5 ? 1.0f : (float)q * 0.2f) + (((x ^ y) & 1) ? 0.5f : 0.0f));
                    if (a) cv_px[y * SCR + x] = mixs(cv_px[y * SCR + x], cs, a);
                }
            }
    }
    {                                    /* a far bed and far weed, slower than the near ones */
        static const int16_t K[8][3] = {{60, 0, 0}, {150, 1, 1}, {230, 0, 0}, {330, 1, 1}, {410, 0, 1}, {500, 1, 0}, {590, 0, 0}, {680, 0, 1}};
        float px = GOLD_WATER ? cx * 0.5f - fm_floorf(cx * 0.5f / 700.0f) * 700.0f : cx * 0.5f, py = (cy - 62.0f) * 0.62f;
        for (k = 0; k < 8; k++) {
            sway_t w = {5.0f, (float)k, 0, 0.0f};
            stamp(K[k][1] ? S_KELP2 : S_KELP, (float)K[k][0] - px, (K[k][1] ? 262.0f : 220.0f) - py, L_UFAR, K[k][2], &w);
        }
        stamp(S_HILLS, 90.0f - px, 286.0f - py, L_UFAR, 0, 0); stamp(S_HILLS, 430.0f - px, 290.0f - py, L_UFAR, 1, 0);
    }
    if (!place) fish_draw(cx, cy);
    by0 = keep;
}

static void river_step(float dt);
static void village_step(float dt)
{
    int i;
    if (V.still) V.since += dt;
    river_step(dt);
    for (i = 0; i < NFISH; i++) {        /* they mind their own business, away from him */
        float dx = V.fx[i] - N.x, dy = V.fy[i] - (N.y - 18.0f), want = V.fv[i] > 0.0f ? 14.0f : -14.0f;
        if (dx * dx + dy * dy < 1500.0f && N.st == N_SWIM) want = dx > 0.0f ? 80.0f : -80.0f;
        if (V.fx[i] < 560.0f) want = 14.0f;
        if (V.fx[i] > 1215.0f) want = -14.0f;
        V.fv[i] += (want - V.fv[i]) * fm_minf(1.0f, dt * 5.0f); V.fx[i] += V.fv[i] * dt; V.fy[i] += 3.0f * fm_sinf(draw_t + (float)i * 1.7f) * dt;
    }
}
static void river_step(float dt)          /* bubbles, and the boat on the water */
{
    int i;
    for (i = 0; i < NBUB; i++) if (V.bl[i] > 0.0f) { V.by[i] -= (26.0f + 3.0f * (float)(i % 5)) * dt; V.bx[i] += 9.0f * fm_sinf(draw_t * 5.0f + (float)i) * dt; if (V.by[i] < RIVER_Y + 2.0f) V.bl[i] = 0.0f; }
    if (N.st == N_SWIM && N.y - 20.0f > RIVER_Y) { V.bub -= dt; if (V.bub < 0.0f) { V.bub = N.breath < 0.3f ? 0.22f : 0.7f + rf() * 1.2f; bubble(N.x + (float)N.dir * 9.0f, N.y - 24.0f); if (rf() < 0.5f) snd(SND_SINE, 320.0f + rf() * 260.0f, 0.07f, 45.0f, 1400.0f); } }
    /* the boat: it rides the water, and stays where its rope lets it */
    ferry.y = RIVER_Y - 6.0f + 0.9f * fm_sinf(draw_t * 1.3f) + (N.on_boat ? 1.5f : 0.0f) - 9.0f * V.hop * fm_fabsf(fm_sinf(V.hop * 9.0f));
    if (ferry.tied) ferry.x = STAKE_X + 3.0f * fm_sinf(draw_t * 0.4f) + V.strain;
}
static int V_shell_held(void) { return place != 1 && place != 5 && place != 6 && place != 12 && V.shell; }
