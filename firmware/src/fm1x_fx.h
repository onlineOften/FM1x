/* SPDX-License-Identifier: GPL-3.0-only */
/* FM1x's effects, in the order of the panel: variation > delay > reverb > 3-band EQ. Stereo, Q15 in int32. */
#pragma once
#define DL 32768u                               /* delay: 0.74 s a side */
static int16_t dl_l[DL] __attribute__((section(".pool")));
static int16_t dl_r[DL] __attribute__((section(".pool")));
static int16_t md[2048] __attribute__((section(".pool")));
static int16_t rv[4][4096] __attribute__((section(".pool")));
static int16_t rap[2][1024] __attribute__((section(".pool")));

static inline int16_t s16(int32_t v) { return (int16_t)(v > 32767 ? 32767 : v < -32767 ? -32767 : v); }
static inline int32_t tap(const int16_t *b, uint32_t mask, uint32_t w, uint32_t d8)   /* d8: frames, Q8 */
{
    uint32_t i = w - (d8 >> 8);
    int32_t a = b[i & mask], c = b[(i - 1u) & mask];
    return a + ((c - a) * (int32_t)(d8 & 255u) >> 8);
}
static inline int32_t soft(int32_t x)            /* Q15, a cubic knee up to 1.5 */
{
    x = x > 49151 ? 49151 : x < -49151 ? -49151 : x;
    x >>= 3;
    return (x - (((x * x >> 12) * x >> 12) * 607 >> 12)) * 8;
}

static uint32_t fx_lfo, md_w;
static int32_t ap_l[4], ap_r[4], fx_fbl, fx_fbr, tone_l, tone_r, wah_e, wah_1[2], wah_2[2];
static void fx_vari(int32_t *b, uint32_t n)
{
    uint32_t t = pat.c[C_VT], i, w = md_w, step = T_LFO[pat.c[C_VRATE]] / CTL, d = pat.c[C_VDEP];
    int32_t mix = pat.c[C_VMIX], dry = t >= 6u ? 127 - mix : 127 - (mix >> 1), l, r, x, a, c, e;
    if (!t) return;
    a = c = e = 0;
    for (i = 0; i < n; i++) {
        l = b[2u * i]; r = b[2u * i + 1u];
        fx_lfo += step;
        if (!(i & 15u)) {                       /* the sweeps: every 16 frames */
            a = sinq(fx_lfo); c = sinq(fx_lfo + 0x40000000u); e = sinq(fx_lfo + 0xAAAAAAAAu);
            if (t == 1u) { a = 160000 + a * (int32_t)d / 100; c = 150000 + c * (int32_t)d / 100; }
            else if (t == 2u) { a = 190000 + a * (int32_t)d / 120; c = 160000 + sinq(fx_lfo + 0x55555555u) * (int32_t)d / 120; e = 175000 + e * (int32_t)d / 120; }
            else if (t == 3u) { a = 35000 + (a * (int32_t)d >> 7); c = 35000 + (c * (int32_t)d >> 7); }
            else if (t == 4u) { a = 15000 + (a * (int32_t)d >> 9) * 3 / 2; c = 15000 + (c * (int32_t)d >> 9) * 3 / 2; }
            else if (t == 5u) { e = a; a = 40000 + (a * (int32_t)d >> 8); c = 40000 - (e * (int32_t)d >> 8); }
        }
        switch (t) {
        case 1: case 2: case 3: case 5:
            x = (l + r) >> 1;
            if (t == 3u) x += fx_fbl * (int32_t)(d >> 1) >> 7;
            md[++w & 2047u] = s16(x >> 1);
            x = tap(md, 2047u, w, (uint32_t)a) * 2;
            r = r * dry >> 7; l = l * dry >> 7;
            fx_fbl = x;
            if (t == 5u) { l += (x * mix >> 7) * (40000 + e * 3 / 4) >> 16; r += (tap(md, 2047u, w, (uint32_t)c) * 2 * mix >> 7) * (40000 - e * 3 / 4) >> 16; break; }
            l += x * mix >> 7;
            x = tap(md, 2047u, w, (uint32_t)c) * 2;
            r += x * mix >> 7;
            if (t == 2u) { x = tap(md, 2047u, w, (uint32_t)e) * mix >> 7; l += x; r += x; }
            break;
        case 4: {                               /* four all-passes a side */
            uint32_t k;
            int32_t yl = l + (fx_fbl >> 1), yr = r + (fx_fbr >> 1), q;
            for (k = 0; k < 4u; k++) {
                q = ap_l[k] - mulq(yl, a, 15); ap_l[k] = yl + mulq(q, a, 15); yl = q;
                q = ap_r[k] - mulq(yr, c, 15); ap_r[k] = yr + mulq(q, c, 15); yr = q;
            }
            fx_fbl = clampi(yl, -60000, 60000); fx_fbr = clampi(yr, -60000, 60000);
            l = (l * dry + yl * mix) >> 7; r = (r * dry + yr * mix) >> 7;
            break;
        }
        case 6: case 7: {                       /* DRIVE: a soft knee; DISTORT: harder, then a duller tone */
            int32_t g = t == 6u ? 64 + (int32_t)d * 5 : 200 + (int32_t)d * 20;
            int32_t yl = soft(clampi(mulq(l, g, 6), -98000, 98000)), yr = soft(clampi(mulq(r, g, 6), -98000, 98000));
            tone_l += (yl - tone_l) * (t == 6u ? 24000 : 14000) >> 15;
            tone_r += (yr - tone_r) * (t == 6u ? 24000 : 14000) >> 15;
            l = (l * dry + (tone_l * 5 >> 3) * mix) >> 7; r = (r * dry + (tone_r * 5 >> 3) * mix) >> 7;
            break;
        }
        default: {                              /* WAH: a band pass that follows how loud you play */
            int32_t f, h;
            x = l < 0 ? -l : l;
            wah_e += (x - wah_e) >> (x > wah_e ? 7 : 12);
            f = clampi(1300 + (wah_e * (int32_t)d >> 7), 1300, 16000);
            h = l - wah_2[0] - (wah_1[0] >> 1); wah_1[0] += mulq(h, f, 15); wah_2[0] += mulq(wah_1[0], f, 15);
            l = (l * dry + wah_1[0] * mix) >> 7;
            h = r - wah_2[1] - (wah_1[1] >> 1); wah_1[1] += mulq(h, f, 15); wah_2[1] += mulq(wah_1[1], f, 15);
            r = (r * dry + wah_1[1] * mix) >> 7;
        }
        }
        b[2u * i] = l; b[2u * i + 1u] = r;
    }
    md_w = w;
}

static uint32_t dl_w, dl_t = 8000u << 8;
static int32_t dl_dl, dl_dr;
static void fx_delay(int32_t *b, uint32_t n)
{
    static const uint8_t DIV[4][2] = {{1, 4}, {1, 2}, {3, 4}, {1, 1}};   /* of a quarter: 1/16, 1/8, 1/8D, 1/4 */
    uint32_t ty = pat.c[C_DT], i, goal, w = dl_w;
    int32_t mix = pat.c[C_DMIX], fb = pat.c[C_DFB] * 120 / 127, l, r, tl, tr, lp = ty == 2u ? 9000 : 20000;
    if (ty >= 3u) goal = clock_quarter() * DIV[ty - 3u][0] / DIV[ty - 3u][1];
    else goal = 440u + pat.c[C_DTIME] * 250u;
    while (goal > DL - 200u) goal >>= 1;        /* (longer than the memory: half of it, still in time) */
    goal <<= 8;
    for (i = 0; i < n; i++) {
        if (!(i & 15u)) dl_t += (uint32_t)((int32_t)(goal - dl_t) >> 6);   /* a turned knob bends the echoes like tape */
        l = b[2u * i]; r = b[2u * i + 1u];
        w++;
        tl = tap(dl_l, DL - 1u, w, dl_t); tr = tap(dl_r, DL - 1u, w, dl_t);
        dl_dl += (tl - dl_dl) * lp >> 15; dl_dr += (tr - dl_dr) * lp >> 15;
        if (ty == 1u) { dl_l[w & (DL - 1u)] = s16(((l + r) >> 2) + (dl_dr * fb >> 7)); dl_r[w & (DL - 1u)] = s16(dl_dl * fb >> 7); }
        else { dl_l[w & (DL - 1u)] = s16((l >> 1) + (dl_dl * fb >> 7)); dl_r[w & (DL - 1u)] = s16((r >> 1) + (dl_dr * fb >> 7)); }
        b[2u * i] = l + (tl * mix >> 6); b[2u * i + 1u] = r + (tr * mix >> 6);
    }
    dl_w = w;
}

static uint32_t rv_w;
static int32_t rv_d[4];
static void fx_reverb(int32_t *b, uint32_t n)   /* two all-passes into a four-line feedback network */
{
    static const uint16_t LEN[4][4] = {{809, 1013, 1259, 1483}, {1327, 1601, 1873, 2203}, {2203, 2647, 3109, 3631}, {2887, 3307, 3677, 4049}};
    static const uint16_t DAMP[4] = {15000, 24000, 17000, 9000};
    const uint16_t *L = LEN[pat.c[C_RT] & 3u];
    uint32_t i, w = rv_w;
    int32_t mix = pat.c[C_RMIX], g = 14500 + pat.c[C_RTIME] * 14 / 1, dp = DAMP[pat.c[C_RT] & 3u];
    if (g > 16350) g = 16350;                   /* (Q15: half, the network's own gain is 2) */
    for (i = 0; i < n; i++) {
        int32_t x = (b[2u * i] + b[2u * i + 1u]) >> 3, y, o0, o1, o2, o3, s, d;
        w++;
        y = rap[0][(w - 347u) & 1023u]; s = x - (y * 5 >> 3); rap[0][w & 1023u] = s16(s); x = y + (s * 5 >> 3);
        y = rap[1][(w - 557u) & 1023u]; s = x - (y * 5 >> 3); rap[1][w & 1023u] = s16(s); x = y + (s * 5 >> 3);
        o0 = rv[0][(w - L[0]) & 4095u]; o1 = rv[1][(w - L[1]) & 4095u]; o2 = rv[2][(w - L[2]) & 4095u]; o3 = rv[3][(w - L[3]) & 4095u];
        rv_d[0] += (o0 - rv_d[0]) * dp >> 15; rv_d[1] += (o1 - rv_d[1]) * dp >> 15;
        rv_d[2] += (o2 - rv_d[2]) * dp >> 15; rv_d[3] += (o3 - rv_d[3]) * dp >> 15;
        s = rv_d[0] + rv_d[1]; d = rv_d[2] + rv_d[3];
        rv[0][w & 4095u] = s16(x + mulq(s + d, g, 15));
        rv[1][w & 4095u] = s16(x + mulq(rv_d[0] - rv_d[1] + rv_d[2] - rv_d[3], g, 15));
        rv[2][w & 4095u] = s16(mulq(s - d, g, 15) - x);
        rv[3][w & 4095u] = s16(mulq(rv_d[0] - rv_d[1] - rv_d[2] + rv_d[3], g, 15) - x);
        b[2u * i] += (o0 + o2) * mix >> 6; b[2u * i + 1u] += (o1 + o3) * mix >> 6;
    }
    rv_w = w;
}

static int32_t eq_l[2], eq_h[2];
static void fx_eq(int32_t *b, uint32_t n)       /* low (250 Hz) / mid / high (3.5 kHz), +-12 dB or so */
{
    int32_t gl = pat.c[C_EQL], gm = pat.c[C_EQM], gh = pat.c[C_EQH];
    uint32_t i, c;
    if (gl == 64 && gm == 64 && gh == 64) return;
    gl = gl < 64 ? gl + 16 : 80 + (gl - 64) * 3; gm = gm < 64 ? gm + 16 : 80 + (gm - 64) * 3; gh = gh < 64 ? gh + 16 : 80 + (gh - 64) * 3;   /* Q80 */
    for (i = 0; i < n; i++)
        for (c = 0; c < 2u; c++) {
            int32_t x = b[2u * i + c];
            eq_l[c] += mulq(x * 16 - eq_l[c], 1146, 15); eq_h[c] += mulq(x * 16 - eq_h[c], 12867, 15);
            b[2u * i + c] = ((eq_l[c] >> 4) * gl + ((eq_h[c] - eq_l[c]) >> 4) * gm + (x - (eq_h[c] >> 4)) * gh) / 80;
        }
}
