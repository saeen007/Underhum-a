/* SPDX-License-Identifier: GPL-3.0-or-later
 * UNDERHUM: the score and the sounds. Everything is made of five notes, D F G A C, so whatever he hums fits. */
enum { SND_SINE, SND_TRI, SND_NOISE };
typedef struct { uint32_t ph, inc; int32_t slide; float amp, decay, lp; uint8_t kind; } voice_t;
#define NV 8
#define NEV 16
static voice_t vo_[NV];
static struct { uint32_t inc; int32_t slide; float amp, decay; uint8_t kind; } evq[NEV];
static volatile uint32_t ev_w, ev_r;
/* set by the main loop */
static volatile float mx_music, mx_water, mx_leaves = 0.5f, mx_warm;   /* 0..1 */
static volatile int hum_note = -1;       /* a key 0..26, or -1 */
static volatile float mx_under, mx_hum;  /* his ears are under water; the mountain's hum */
static float under_now, under_l, under_r, under_l2, under_r2, mount_now;
static uint32_t mount_ph;
static volatile int horn_on;             /* the old Voice sounds */
static volatile uint32_t horn_inc = 7150000u;                                /* its note: D, and at the Steps F */

#define RV 22050u                        /* the echo runs at half the rate */
static int16_t rv_line[1187 + 1307 + 1439 + 1553 + 389 + 127] PLAT_POOL;
static int16_t dl_line[8820] PLAT_POOL;
static const uint16_t RVL[6] = {1187, 1307, 1439, 1553, 389, 127};
static uint32_t rv_i[6], dl_i;
static float rv_lp[4];

static void snd(int kind, float hz, float amp, float ms, float slide)
{   /* hz, how loud 0..1, how long (ms to about a third), hz a second it slides */
    uint32_t w = ev_w;
    if (w - ev_r >= NEV) return;
    evq[w % NEV].kind = (uint8_t)kind;
    evq[w % NEV].inc = (uint32_t)(hz * 97391.5f);
    evq[w % NEV].slide = (int32_t)(slide * 2.2084f);
    evq[w % NEV].amp = amp;
    evq[w % NEV].decay = 1.0f - 1000.0f / (ms * 44100.0f);
    ev_w = w + 1u;
}

static float midi_hz(float m) { return 440.0f * fm_exp2f((m - 69.0f) * (1.0f / 12.0f)); }

/* the chords: four notes each, only D F G A C */
static const uint8_t CHORDS[6][4] = {{38, 45, 53, 60}, {41, 48, 57, 67}, {43, 50, 57, 62}, {36, 48, 55, 65}, {38, 50, 57, 65}, {45, 52 + 1, 60, 67}};
static const uint8_t PENTA[11] = {62, 65, 67, 69, 72, 74, 77, 79, 81, 84, 86};
static struct { uint32_t ph[2], inc; float amp, to; } pad_[4];
static struct { uint32_t ph, vib, inc; float amp, to; } flu;
static struct { uint32_t ph, vib, inc; float amp; } humv;
static struct { uint32_t ph, ph2; float amp; } horn;
static uint32_t mu_nz = 0x1234567u, mu_t, mu_chord, mu_next = 88200, mu_note = 6, mu_left, mu_pl = 40000;
static float gain_now, wind_lp, leaf_lp, water_lp, water_l2, pad_lp, echo_out[2], rv_in, cr_ph, breeze, music_now, hum_hz;
static uint32_t cr_t;

static uint32_t mu_rnd(void) { mu_nz = mu_nz * 1664525u + 1013904223u; return mu_nz >> 8; }
static inline float tri(uint32_t ph) { int32_t p = (int32_t)ph; return (float)(p < 0 ? ~p : p) * 9.313e-10f - 1.0f; }
static inline float rounded(uint32_t ph) { float y = tri(ph); return y * (1.5f - 0.5f * y * y); }

static void score(void)                  /* once a block: what plays next */
{
    int k;
    mu_t += APP_BLOCK;
    if (mu_t >= mu_chord) {              /* a chord every nine seconds or so, one voice at a time into the next */
        static uint32_t c;
        c = (c + 1u + mu_rnd() % 3u) % 6u;
        for (k = 0; k < 4; k++) { pad_[k].inc = (uint32_t)(midi_hz((float)CHORDS[c][k]) * 97391.5f); pad_[k].amp *= 0.35f; pad_[k].to = 1.0f; }
        mu_chord = mu_t + 44100u * 9u;
    }
    if (mu_t + 100000u >= mu_chord) for (k = 0; k < 4; k++) pad_[k].to = 0.35f;
    if (mu_t >= mu_next) {               /* a breath of tune: a few steps along the five notes, then a long rest */
        if (!mu_left) { mu_left = 3u + mu_rnd() % 4u; mu_note = 2u + mu_rnd() % 6u; }
        else {
            int s = (int)(mu_rnd() % 5u) - 2;
            if (!s) s = 1;
            s += (int)mu_note;
            mu_note = (uint32_t)(s < 0 ? 1 : s > 8 ? 7 : s);
        }
        mu_left--;
        flu.inc = (uint32_t)(midi_hz((float)PENTA[mu_note]) * 97391.5f);
        flu.to = 1.0f;
        mu_next = mu_t + (mu_left ? 20000u + (mu_rnd() % 3u) * 17000u : 44100u * (5u + mu_rnd() % 5u));
        if (!mu_left) flu.to = 0.99f;
    }
    if (flu.to > 0.0f && mu_next - mu_t < 9000u) flu.to = 0.0f;
    if (flu.to == 0.99f && flu.amp > 0.9f) flu.to = 0.0f;
    if (mu_t >= mu_pl) {                 /* wooden drops */
        float m = music_now * (0.11f + 0.06f * (float)(mu_rnd() & 1u));
        if (m > 0.004f) snd(SND_SINE, midi_hz((float)PENTA[mu_rnd() % 7u]), m, 190.0f, 0.0f);
        mu_pl = mu_t + 22050u * (1u + mu_rnd() % 5u);
    }
    if ((mu_rnd() & 1023u) == 3u && mx_leaves > 0.3f) snd(SND_SINE, 2300.0f + (float)(mu_rnd() % 900u), 0.05f, 70.0f, (mu_rnd() & 1u) ? 5200.0f : -4200.0f);  /* a bird */
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    float gain = (float)master_q12 / 4096.0f * 8300000.0f * 0.9f, wet = 0.0f;
    uint32_t i, k, pkt;
    int hn = hum_note;
    while (plat_midi_in(&pkt, 0)) ;
    score();
    while (ev_r != ev_w) {               /* a new sound takes the quietest voice */
        voice_t *v = &vo_[0];
        for (k = 1; k < NV; k++) if (vo_[k].amp < v->amp) v = &vo_[k];
        k = ev_r % NEV;
        v->ph = 0; v->inc = evq[k].inc; v->slide = evq[k].slide; v->amp = evq[k].amp; v->decay = evq[k].decay; v->kind = evq[k].kind; v->lp = 0;
        ev_r = ev_r + 1u;
    }
    if (hn >= 0) { float hz = midi_hz(53.0f + (float)hn); hum_hz = humv.amp < 0.02f ? hz : hum_hz + (hz - hum_hz) * 0.25f; humv.inc = (uint32_t)(hum_hz * 97391.5f); }
    breeze += (0.35f + 0.3f * fm_sin_turns((float)(mu_t >> 8 & 0xFFFu) * (1.0f / 4096.0f)) - breeze) * 0.02f;
    for (i = 0; i < n; i++) {
        float s = 0.0f, e = 0.0f, x, y, l, r_;
        mu_nz = mu_nz * 1664525u + 1013904223u;
        x = (float)(int32_t)mu_nz * (1.0f / 2147483648.0f);
        gain_now += (gain - gain_now) * 0.004f;
        music_now += (mx_music - music_now) * (mx_music < 0.01f ? 0.0002f : 0.00002f);
        under_now += (mx_under - under_now) * 0.0004f; mount_now += (mx_hum - mount_now) * (mx_hum < 0.01f ? 0.0006f : 0.00003f);
        /* the pad: four slow voices, a little out of tune with themselves */
        y = 0.0f;
        for (k = 0; k < 4; k++) {
            pad_[k].amp += (pad_[k].to - pad_[k].amp) * 0.000022f;
            pad_[k].ph[0] += pad_[k].inc; pad_[k].ph[1] += pad_[k].inc + (pad_[k].inc >> 8);
            y += (tri(pad_[k].ph[0]) + tri(pad_[k].ph[1])) * pad_[k].amp;
        }
        pad_lp += (y - pad_lp) * (0.085f + 0.09f * mx_warm);
        y = pad_lp * 0.10f * music_now;
        s += y; e += y * 0.6f;
        /* the flute, more breath than note */
        flu.amp += (flu.to - flu.amp) * (flu.to > flu.amp ? 0.00016f : 0.00006f);
        if (flu.amp > 0.001f) {
            flu.vib += 460000u;
            flu.ph += flu.inc + (uint32_t)(int32_t)(tri(flu.vib) * (float)(flu.inc >> 8));
            y = (rounded(flu.ph) + 0.18f * tri(flu.ph * 2u) + leaf_lp * 0.35f) * flu.amp * 0.15f * music_now;
            s += y; e += y * 1.5f;
        }
        /* his hum: a small warm voice */
        humv.amp += ((hn >= 0 ? 1.0f : 0.0f) - humv.amp) * (hn >= 0 ? 0.0006f : 0.00025f);
        if (humv.amp > 0.001f) {
            humv.vib += 500000u;
            humv.ph += humv.inc + (uint32_t)(int32_t)(tri(humv.vib) * (float)(humv.inc >> 7) * humv.amp);
            y = (rounded(humv.ph) + 0.42f * rounded(humv.ph * 2u) + 0.16f * rounded(humv.ph * 3u) + leaf_lp * 0.12f) * humv.amp * 0.25f;
            s += y; e += y * 0.9f;
        }
        /* the Voice: the lowest D there is, and its brothers */
        horn.amp += ((horn_on ? 1.0f : 0.0f) - horn.amp) * 0.00003f;
        if (horn.amp > 0.001f) {
            horn.ph += horn_inc; horn.ph2 += horn_inc + 22000u;           /* 73.4 Hz */
            y = (tri(horn.ph) + tri(horn.ph2) + 0.5f * rounded(horn.ph * 2u) + 0.35f * rounded(horn.ph2 * 3u) + 0.3f * rounded(horn.ph * 4u)) * horn.amp * 0.17f;
            s += y; e += y * 0.5f;
        }
        if (mount_now > 0.002f) {        /* the mountain, humming: D, and D, and A, as slow as breathing */
            mount_ph += 7150000u;
            y = (0.55f * tri(mount_ph) + 0.8f * rounded(mount_ph * 2u) + 0.5f * rounded(mount_ph * 3u) + 0.34f * rounded(mount_ph * 4u)) * mount_now * 0.085f * (0.72f + 0.28f * fm_sin_turns((float)(mu_t >> 4 & 0x7FFFu) * (1.0f / 32768.0f)));
            s += y; e += y * 0.4f;
        }
        for (k = 0; k < NV; k++) {
            voice_t *v = &vo_[k];
            if (v->amp < 0.0004f) continue;
            v->ph += v->inc;
            if (v->slide < 0 && v->inc < 5000000u + (uint32_t)-v->slide) v->slide = 0;   /* a falling sound stops at 50 Hz: past nothing it would come round as a shriek */
            v->inc += (uint32_t)v->slide;
            if (v->kind == SND_NOISE) { v->lp += (x - v->lp) * (float)(v->inc >> 16) * (1.0f / 16384.0f); y = v->lp * 1.6f; }
            else y = v->kind == SND_SINE ? rounded(v->ph) : tri(v->ph);
            y *= v->amp; s += y; e += y * 0.45f;
            v->amp *= v->decay;
        }
        /* leaves, wind, water */
        wind_lp += (x - wind_lp) * 0.006f; leaf_lp += (x - leaf_lp) * 0.18f;
        s += wind_lp * 0.16f + leaf_lp * 0.028f * breeze * mx_leaves;
        water_lp += (x - water_lp) * 0.06f; water_l2 += (water_lp - water_l2) * 0.02f;
        s += (water_lp - water_l2) * 0.13f * mx_water;
        if (++cr_t >= 61000u) cr_t = 0;
        if (cr_t < 14000u && cr_t % 2000u < 900u) {              /* an insect */
            float q = (float)(cr_t % 2000u) * (1.0f / 900.0f);
            cr_ph += 3900.0f / 44100.0f; if (cr_ph >= 1.0f) cr_ph -= 1.0f;
            s += 0.011f * mx_leaves * q * (1.0f - q) * 4.0f * fm_sin_turns(cr_ph);
        }
        /* the valley's echo, every other sample */
        rv_in += e * 0.5f;
        if (i & 1u) {
            int16_t *ln = rv_line, *q;
            float in = rv_in + (float)dl_line[dl_i] * (0.34f / 16000.0f), o1 = 0.0f, o2 = 0.0f, v;
            q = &dl_line[dl_i]; *q = (int16_t)(fm_clampf(rv_in + (float)*q * (0.38f / 16000.0f), -1.9f, 1.9f) * 16000.0f);
            if (++dl_i >= 8820u) dl_i = 0;
            for (k = 0; k < 4; k++) {
                q = &ln[rv_i[k]]; v = (float)*q * (1.0f / 12000.0f);
                rv_lp[k] += (v - rv_lp[k]) * 0.55f;
                *q = (int16_t)(fm_clampf(in * 0.5f + rv_lp[k] * 0.86f, -2.6f, 2.6f) * 12000.0f);
                if (k & 1u) o2 += v; else o1 += v;
                if (++rv_i[k] >= RVL[k]) rv_i[k] = 0;
                ln += RVL[k];
            }
            wet = o1 + o2;
            for (k = 4; k < 6; k++) {
                q = &ln[rv_i[k]]; v = (float)*q * (1.0f / 8000.0f); y = wet + v * 0.5f;
                *q = (int16_t)(fm_clampf(y, -4.0f, 4.0f) * 8000.0f); wet = v - y * 0.5f;
                if (++rv_i[k] >= RVL[k]) rv_i[k] = 0;
                ln += RVL[k];
            }
            echo_out[0] = wet * 0.5f + o1 * 0.3f; echo_out[1] = wet * 0.5f + o2 * 0.3f;
            rv_in = 0.0f;
        }
        l = s + echo_out[0]; r_ = s + echo_out[1];
        if (under_now > 0.004f) {        /* everything far away, through water */
            float c = 1.0f - 0.77f * under_now, d_ = 0.14f * under_now;    /* softened, never shut out: a small speaker has nothing below 300 Hz */
            under_l += (l - under_l) * c; under_l2 += (under_l - under_l2) * c; under_r += (r_ - under_r) * c; under_r2 += (under_r - under_r2) * c;
            y = (water_lp - water_l2) * 0.10f * under_now;                      /* the water itself, close to his ears */
            l = under_l2 * (1.0f + 0.12f * under_now) + l * d_ + y; r_ = under_r2 * (1.0f + 0.12f * under_now) + r_ * d_ + y;
        } else { under_l = under_l2 = l; under_r = under_r2 = r_; }
        l = fm_clampf(l, -1.4f, 1.4f); r_ = fm_clampf(r_, -1.4f, 1.4f);          /* the loudest moments bend, never clip */
        lr[2 * i] = (int32_t)((l - l * l * l * 0.17f) * gain_now);
        lr[2 * i + 1] = (int32_t)((r_ - r_ * r_ * r_ * 0.17f) * gain_now);
    }
}

void app_panic(void)
{
    ev_r = ev_w;
    for (int k = 0; k < NV; k++) vo_[k].amp = 0.0f;
    hum_note = -1; horn_on = 0;
}
