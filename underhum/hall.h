/* The deep hall, under the temple: a whole flooded house. Far down a round door, and old weed has it by the rim: three strands. The fish that eat such weed are up
 * and down the hall, and they are shy: they flee from him and from his light, whichever way that is. So: get to the far side of them, and push, gently. In the tall
 * weed they feel safe, and stay; that is where he can leave them, and breathe */
#define HALL 15
#define DOOR_X 960.0f
#define BED_Y 562.0f
#define CUR_X0 846.0f                    /* warm water, rising: it carries off whatever swims through */
#define CUR_X1 878.0f
#define NSHY 12                          /* three shoals of four */
static struct { float x, y, vx, vy; } shy[NSHY];
static struct { float x, y, vx, vy, sulk, eat; int rest, at; } shoal[3];     /* the middle of each, which is what moves; where it feels at home; whether it eats */
static struct { float panic, roll; int open; } hall;
static const float REST[7][2] = {{292.0f, 524.0f}, {590.0f, 300.0f}, {1092.0f, 296.0f}, {628.0f, 528.0f}, {762.0f, 508.0f}, {1096.0f, 526.0f}, {420.0f, 372.0f}};
static const float STRAND[3][2] = {{928.0f, 492.0f}, {994.0f, 492.0f}, {960.0f, 524.0f}};

static void hall_begin(void)
{
    memset(&hall, 0, sizeof hall); memset(shoal, 0, sizeof shoal);
    for (int i = 0; i < 3; i++) { shoal[i].rest = i; shoal[i].x = REST[i][0]; shoal[i].y = REST[i][1]; }
    for (int i = 0; i < NSHY; i++) { shy[i].x = REST[i / 4][0]; shy[i].y = REST[i / 4][1]; shy[i].vx = 1.0f; shy[i].vy = 0.0f; }
}
static int fish_no(float x, float y) { return y < RIVER_Y + 14.0f || y > ground(x) - 9.0f || thing_block(x, y - 8.0f, y + 8.0f, 0, -1); }
static void hall_step(float dt)
{
    int i, k;
    float ly = N.y - 16.0f;
    if (N.st == N_SWIM && fm_fabsf(N.vx) > 74.0f) hall.panic = 0.5f; else hall.panic = fm_maxf(0.0f, hall.panic - dt);
    if (N.st == N_SWIM && N.x > CUR_X0 && N.x < CUR_X1 && N.y > FLOAT_Y + 12.0f) N.y -= 40.0f * dt;
    if (N.st == N_SWIM && ((N.x > CUR_X0 - 12.0f && N.x < CUR_X1 + 12.0f) || fm_fabsf(N.x - 372.0f) < 22.0f || (N.x > 690.0f && N.x < 834.0f && N.y > 424.0f && N.y < 462.0f))) { N.breath = fm_minf(1.0f, N.breath + dt * 0.7f); N.spent = 0; }      /* bubbles; and what is caught under the broken roof */
    if (rf() < dt * 5.0f) bubble(372.0f + rf() * 10.0f - 5.0f, BED_Y - 6.0f);
    if (rf() < dt * 16.0f) bubble(CUR_X0 + rf() * 32.0f, BED_Y - 4.0f - 180.0f * rf());
    for (i = 0; i < 3; i++) {
        int full = shoal[i].eat >= 1.0f, r = shoal[i].rest;
        float x = shoal[i].x, y = shoal[i].y, dx = x - N.x, dy = y - ly, q = fm_sqrtf(dx * dx + dy * dy) + 0.01f, reach = hall.panic > 0.0f ? 104.0f : 62.0f, tx = REST[r][0], ty = REST[r][1], v = 13.0f, vx, vy, s;
        float wx = STRAND[i][0] - x, wy = STRAND[i][1] - y;
        s = fm_sqrtf(wx * wx + wy * wy); shoal[i].at = 0; shoal[i].sulk -= dt;
        if (full) { float a = draw_t * 0.5f + 2.1f * (float)i; tx = DOOR_X + 74.0f * fm_cosf(a); ty = 440.0f + 26.0f * fm_sinf(a * 1.7f); v = 46.0f; }
        else if (N.st == N_SWIM && hall.panic > 0.0f && q < reach) shoal[i].sulk = 2.2f;
        if (!full && shoal[i].sulk > 0.0f) v = 80.0f;                         /* somebody in a hurry: off to where it is safe, and no thought of food */
        else if (!full && N.st == N_SWIM && q < reach) {                      /* the light! Away from it; along the wall, if there is one */
            v = 46.0f + 104.0f * (1.0f - q / reach); tx = x + dx / q * 90.0f; ty = y + dy / q * 90.0f;
            if (fish_no(x + (dx > 0.0f ? 10.0f : -10.0f), y)) { tx = x; ty = y + (dy < 0.0f ? -90.0f : 90.0f); }
            else if (fish_no(x, y + (dy > 0.0f ? 8.0f : -8.0f))) { ty = y; tx = x + (dx < 0.0f ? -90.0f : 90.0f); }
        } else if (!full && s < 76.0f) { v = 44.0f; tx = STRAND[i][0]; ty = STRAND[i][1]; shoal[i].at = s < 9.0f; }
        else if (!full) for (k = 0; k < 7; k++) { float a = REST[k][0] - x, b = REST[k][1] - y; if (a * a + b * b < 58.0f * 58.0f) { shoal[i].rest = k; if (k != r) v = 30.0f; } }
        dx = tx - x; dy = ty - y; q = fm_sqrtf(dx * dx + dy * dy) + 0.01f; v = fm_minf(v, q * 3.0f);
        shoal[i].vx += (dx / q * v - shoal[i].vx) * fm_minf(1.0f, dt * 5.0f); shoal[i].vy += (dy / q * v - shoal[i].vy) * fm_minf(1.0f, dt * 5.0f);
        vx = shoal[i].vx * dt; vy = shoal[i].vy * dt; if (!full && x > CUR_X0 && x < CUR_X1 && y > RIVER_Y + 60.0f) vy -= 74.0f * dt;
        if (!fish_no(x + vx, y)) x += vx; else { shoal[i].vx = 0.0f; if (vy < 0.2f * dt && vy > -0.2f * dt) vy = -20.0f * dt; }
        if (!fish_no(x, y + vy)) y += vy; else { shoal[i].vy = 0.0f; if (!full && q > 40.0f && fm_fabsf(vx) < 4.0f * dt) { float e = tx > x ? 24.0f * dt : -24.0f * dt; if (!fish_no(x + e, y)) x += e; } }
        shoal[i].x = x; shoal[i].y = y;
        if (shoal[i].at && !full) {
            if ((int)(shoal[i].eat * 7.0f) != (int)((shoal[i].eat + dt * 0.3f) * 7.0f)) { snd(SND_NOISE, 2100.0f, 0.10f, 26.0f, 900.0f); bubble(x + rf() * 30.0f - 15.0f, y - 10.0f); }
            shoal[i].eat += dt * 0.3f;
            if (shoal[i].eat >= 1.0f) { shoal[i].eat = 1.0f; snd(SND_TRI, 98.0f, 0.3f, 200.0f, -20.0f); snd(SND_SINE, 587.3f + 110.0f * (float)i, 0.10f, 700.0f, 0.0f); for (k = 0; k < 5; k++) bubble(DOOR_X - 40.0f + 20.0f * (float)k, y - 12.0f * rf()); }
        }
    }
    for (i = 0; i < NSHY; i++) {         /* and each keeps to its own, a little loosely; at the weed they stand along the strand */
        int g_ = i / 4, eats = shoal[g_].at && shoal[g_].eat < 1.0f;
        float k_ = (float)(i % 4), a = draw_t * (0.8f + 0.15f * k_) + (float)i * 1.7f, wide = hall.panic > 0.0f ? 1.8f : 1.0f;
        float tx = shoal[g_].x + (eats ? 15.0f * (k_ - 1.5f) : (14.0f * (k_ - 1.5f) + 6.0f * fm_sinf(a)) * wide), ty = shoal[g_].y + (eats ? (g_ == 1 ? 9.0f : g_ ? 0.0f : -9.0f) * (k_ - 1.5f) + 1.5f * fm_sinf(draw_t * 9.0f + k_) : (float)(i * 5 % 13 - 6) * 1.6f * wide + 3.0f * fm_cosf(a));
        float vx = (tx - shy[i].x) * 4.0f;
        shy[i].x += vx * dt; shy[i].y = fm_minf(shy[i].y + (ty - shy[i].y) * 4.0f * dt, BED_Y - 6.0f);
        if (eats) shy[i].vx = i & 1 ? -1.0f : 1.0f; else if (vx > 7.0f || vx < -7.0f) shy[i].vx = vx;
    }
    if (!hall.open && shoal[0].eat + shoal[1].eat + shoal[2].eat >= 3.0f) { hall.open = 1; snd(SND_TRI, 73.4f, 0.4f, 500.0f, 0.0f); snd(SND_NOISE, 900.0f, 0.3f, 300.0f, 0.0f); }
    if (hall.open && hall.roll < 1.0f) {                                     /* nothing holds it now: the door rolls aside */
        hall.roll = fm_minf(1.0f, hall.roll + dt * 0.36f); T.shake = 0.8f;
        if (rf() < dt * 9.0f) snd(SND_NOISE, 260.0f + 90.0f * rf(), 0.28f, 120.0f, 0.0f);
        if (rf() < dt * 14.0f) bubble(DOOR_X + 112.0f * hall.roll + rf() * 80.0f - 40.0f, BED_Y - 6.0f);
    } else T.shake = fm_maxf(0.0f, T.shake - dt * 1.6f);
    T.dark += ((N.st == N_SWIM && N.y > FLOAT_Y + 16.0f ? 0.16f : 0.0f) - T.dark) * fm_minf(1.0f, dt * 2.0f);
}

/* ------------------------------------------------------------ drawing it --- */
static void hall_far(float cx, float cy) /* what stood here: far off in the water, slower than what is near */
{
    float px = cx * 0.55f, py = (cy - 60.0f) * 0.72f;
    int i;
    for (i = 0; i < 4; i++) { static const int16_t X[4] = {250, 420, 640, 700}; stamp(S_PILLAR, (float)X[i] - px, 150.0f + (float)(i * 37 % 60) - py, L_UFAR, i & 1, 0); stamp(S_PILLAR, (float)X[i] - px, 312.0f + (float)(i * 37 % 60) - py, L_UFAR, i & 1, 0); }
    stamp(S_TEMPLE, 440.0f - px, 306.0f - py, L_UFAR, 0, 0); stamp(S_TEMPLE, 120.0f - px, 322.0f - py, L_UFAR, 1, 0);
}
static float door_lit(void) { return (0.70f + 0.10f * (shoal[0].eat + shoal[1].eat + shoal[2].eat)) * (0.92f + 0.08f * fm_sinf(draw_t * 1.7f)); }      /* there is light behind it: more, the less weed is left */
static void hall_back(float cx, float cy)
{
    static const int16_t P[6][2] = {{330, 222}, {330, 392}, {698, 424}, {792, 424}, {1112, 262}, {1112, 414}};
    float x = DOOR_X - cx, y = 422.0f - cy, r = 112.0f * hall.roll, a = r / 46.0f, lit;
    col_t e, f;
    int i, k;
    for (i = 0; i < 6; i++) stamp(S_PILLAR, (float)P[i][0] - cx, (float)P[i][1] - cy, L_PLAY, i & 1, 0);
    if (x < -260.0f || x > 500.0f) return;
    lit = door_lit();
    glow(x, y + 84.0f, 118.0f, RGB(255, 190, 90), 0.30f * lit);                 /* seen from far off */
    f = cmix((col_t){2, 10, 18}, (col_t){255, 246, 200}, lit);
    for (k = 0; k < 6; k++) {                                                  /* hot by the stone, and fading outward */
        float w = 52.0f - 1.6f * (float)k; int m;
        e = cmix((col_t){96, 44, 10}, (col_t){255, 232, 150}, 0.2f * (float)k); e = cmix((col_t){2, 10, 18}, e, lit);
        ell(x, y + 82.0f, w, k ? 50.0f - 3.4f * (float)k : 52.0f, c565(e), 32);
        for (m = -1; m < 2; m += 2) limb(x + (float)m * (w - 5.0f), y + 84.0f, 5.0f, x + (float)m * (w - 5.0f), y + 136.0f - 7.0f * (float)k, 5.0f, c565(e), c565(e));
        if (k < 3) limb(x - w + 6.0f, y + 134.0f - (float)k, 6.0f, x + w - 6.0f, y + 134.0f - (float)k, 6.0f, c565(e), c565(e));
    }
    stamp(S_PORTAL, x - 74.0f, y, L_PLAY, 0, 0); stamp(S_PORTAL, x, y, L_PLAY, 1, 0);
    stamp(S_GATE, x - 47.0f + r, y + 46.0f, L_PLAY, 0, 0);
    {                                                                         /* and through the old cracks in the stone, which turn with it */
        static const int8_t C[8][4] = {{-7, -40, -11, -27}, {-11, -27, -4, -17}, {33, -23, 23, -15}, {23, -15, 19, -4}, {-41, 9, -28, 6}, {-28, 6, -19, 13}, {17, 37, 13, 25}, {13, 25, 19, 16}};
        float co = fm_cosf(a), si = fm_sinf(a), gx = x + r, gy = y + 93.0f;
        for (k = 0; k < 8; k++) {
            float ax = (float)C[k][0], ay = (float)C[k][1], bx = (float)C[k][2], by = (float)C[k][3];
            limb(gx + ax * co - ay * si, gy + ax * si + ay * co, k & 1 ? 0.8f : 1.3f, gx + bx * co - by * si, gy + bx * si + by * co, k & 1 ? 0.4f : 0.8f, c565(f), c565(f));
            if (!(k & 1)) glow(gx + ax * co - ay * si, gy + ax * si + ay * co, 15.0f, RGB(255, 200, 100), 0.5f * lit);
        }
    }
    if (hall.roll > 0.0f) for (k = 0; k < 5; k++) { float t = a + 1.2566f * (float)k; ell(x + r + 35.5f * fm_cosf(t), y + 93.0f + 35.5f * fm_sinf(t), 3.0f, 3.0f, RGB(10, 30, 38), 24); }
}
static void hall_front(float cx, float cy)
{
    static const int16_t O[3][2] = {{-60, 24}, {-60, 26}, {-62, 60}}, H_[3] = {122, 118, 70};
    float x = DOOR_X - cx, y = 422.0f - cy;
    int i, k, keep = by0;
    for (i = 0; i < npc; i++) if (pc_[i].s == 5) for (k = 1; k < 4; k++) {   /* the cliffs go on down: their lower part, again and again */
        float cy_ = (float)(pc_[i].y - KIT_0) + 118.0f * (float)k - cy; int top = (int)zy(cy_ + 56.0f);
        if (top > by0) by0 = top;
        if (by0 < by1) stamp(S_KIT5, (float)(i * KIT_W) - (pc_[i].flip ? 0.0f : 8.0f) - cx, cy_, L_PLAY, pc_[i].flip, 0);
        by0 = keep;
    }
    for (i = 0; i < 3; i++) if (shoal[i].eat < 1.0f) {                        /* eaten from the top down */
        float top = y + (float)O[i][1], j = shoal[i].at ? 1.0f * fm_sinf(draw_t * 23.0f) : 0.0f;
        int cut = (int)zy(top + (float)H_[i] * shoal[i].eat);
        if (shoal[i].eat > 0.0f && cut > by0) by0 = cut;
        if (by0 < by1) stamp(S_STRAND0 + i, x + (float)O[i][0] + j, top, L_PLAY, 0, 0);
        by0 = keep;
    }
    if (x > -200.0f && x < 440.0f) {                                          /* the light spills out into the water, in slow shafts */
        static const int8_t R[7][2] = {{-49, -22}, {-37, -38}, {-19, -49}, {2, -53}, {22, -48}, {39, -36}, {50, -20}};
        float lit = door_lit();
        for (i = 0; i < 7; i++) {
            float w = lit * (0.55f + 0.45f * fm_sinf(draw_t * 0.9f + 2.1f * (float)i));
            int n = i > 1 && i < 5 ? 8 : 4;
            for (k = 0; k < n; k++) { float d = 0.92f + 0.27f * (float)k; glow(x + (float)R[i][0] * d, y + 86.0f + (float)R[i][1] * d, 13.0f + 5.0f * (float)k, RGB(255, 206, 110), w * 0.62f * (1.0f - (float)k / (float)n)); }
        }
        glow(x, y + 88.0f, 92.0f, RGB(255, 184, 84), 0.20f * lit);
    }
    for (i = 0; i < 7; i++) if (REST[i][1] > 500.0f) for (k = 0; k < 4; k++) {                      /* tall weed, thick enough to feel safe in */
        sway_t w = {6.0f, (float)(i * 3 + k), 0, 0.0f};
        stamp(k & 1 ? S_KELP2 : S_KELP, REST[i][0] - 58.0f + 25.0f * (float)k - cx, BED_Y + 4.0f - (k & 1 ? 62.0f : 104.0f) - cy, L_PLAY, k >> 1, &w);
    }
}
static void hall_fish(float cx, float cy)
{
    int i, keep = uw_y;
    for (i = 0; i < NSHY; i++) {
        float x = shy[i].x - cx, y = shy[i].y - cy;
        if (x < -40.0f || x > 330.0f) continue;
        glow(x, y, 9.0f, shoal[i / 4].eat >= 1.0f ? RGB(255, 214, 120) : RGB(150, 230, 240), 0.3f);
        uw_y = 9999; stamp(((int)(draw_t * (shy[i].vx > 30.0f || shy[i].vx < -30.0f ? 11.0f : 5.0f)) + i) & 1 ? S_FISH1 : S_FISH0, x - 9.5f, y - 5.5f, L_PLAY, shy[i].vx < 0.0f, 0); uw_y = keep;
    }
}
