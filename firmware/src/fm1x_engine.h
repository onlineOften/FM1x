/* SPDX-License-Identifier: GPL-3.0-only */
/* FM1x's sound: ten virtual analog voices, two scenes, Free EG, arpeggiator, sequencer. Runs in the audio ISR.
 * Integers only; the main loop talks to it through the event queue (ev_put) and the patch. */
#pragma once
#include "fm1x_tables.h"

#define NV 10u                                  /* voices */
#define CTL 32u                                 /* control tick, frames */
#define ONE20 1048576                           /* 1.0 in the filter: Q20 */

static patch_t pat;                             /* the sound being played and edited */
static uint8_t eff[2][NP];                      /* what each layer plays now: scene, morph, Free EG applied */
static volatile int32_t tune_q12;               /* master tune, 1/4096 semitone */
static volatile uint32_t nv_max = NV;           /* voices allowed (the load guard lowers it) */
static volatile uint32_t morph_wheel;           /* the mod wheel morphs (SCENE = MORPH) */

static int32_t clampi(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline int32_t mulq(int32_t a, int32_t b, uint32_t s) { return (int32_t)(((int64_t)a * b) >> s); }
static int32_t sinq(uint32_t ph)                /* Q15 */
{
    uint32_t i = ph >> 23, f = ph >> 8 & 0x7FFFu;
    return T_SIN[i] + (((T_SIN[i + 1u] - T_SIN[i]) * (int32_t)f) >> 15);
}
static uint32_t inc_of(int32_t p)               /* 1/4096 semitone -> phase step */
{
    uint32_t n, f;
    p = clampi(p, 0, 139 * 4096);
    n = (uint32_t)p >> 12; f = (uint32_t)p & 4095u;
    return T_INC[n] + (uint32_t)(((uint64_t)(T_INC[n + 1u] - T_INC[n]) * f) >> 12);
}

/* ---- voices */
typedef struct { uint32_t st; int32_t lv; } env_t;   /* st 0 release, 1 attack, 2 decay; lv Q24 */
typedef struct {
    uint8_t gate, note, vel, part, used;
    int8_t det;                                 /* unison: -64..63 of DETUNE */
    uint32_t age;
    int32_t pit, pit_to;                        /* 1/4096 semitone: gliding, its goal */
    int32_t panl, panr;                         /* Q7 */
    uint32_t phm, ph1, ph2;                     /* VCO1 master, VCO1 (slave), VCO2 */
    int32_t pv1, pv2, e1a, e1b, e2a, e2b, hp, z1, z2, z3, z4, fb, cut;
    env_t a, f;
    int32_t peg;                                /* Q15, 32767 falling to 0 */
    int32_t amp;                                /* Q15, the last block's end */
    uint32_t l1t;                               /* LFO1's delay, control ticks since the key */
} vox_t;
static vox_t vx[NV];
static uint32_t vx_age;

static void env_tick(env_t *e, uint32_t a, uint32_t d, uint32_t s, uint32_t r)
{
    if (e->st == 1u) {
        e->lv += T_ATK[a];
        if (e->lv >= 16777216) { e->lv = 16777216; e->st = 2; }
    } else if (e->st == 2u) e->lv += mulq((int32_t)(s * s) * 1040 - e->lv, T_DEC[d], 24);   /* (127^2 * 1040 = 1.0) */
    else { e->lv -= mulq(e->lv, T_DEC[r], 24); if (e->lv < 1200) e->lv = 0; }
}

static void vox_start(vox_t *v, uint32_t note, uint32_t vel, uint32_t part, int32_t det, int32_t pan, uint32_t retrig)
{
    const uint8_t *e = eff[part];
    int32_t p = (int32_t)note * 4096;
    if (!e[P_PORT] || !v->used) v->pit = p;
    v->pit_to = p;
    v->note = (uint8_t)note; v->vel = (uint8_t)vel; v->part = (uint8_t)part; v->det = (int8_t)det;
    v->panl = 64 - pan; v->panr = 64 + pan;
    v->gate = 1;
    if (retrig || !v->used) {
        if (!v->used || !v->a.lv) {
            v->pv1 = v->pv2 = v->e1a = v->e1b = v->e2a = v->e2b = v->hp = v->z1 = v->z2 = v->z3 = v->z4 = v->fb = v->amp = 0;
            v->a.lv = 0; v->cut = -1;
            v->ph1 = v->phm = 0; v->ph2 = (uint32_t)(det + 64) * 0x01F3A5C7u;   /* (unison voices start apart) */
        }
        v->a.st = v->f.st = 1; v->f.lv = 0;
        v->peg = 32767; v->l1t = 0;
    }
    v->used = 1; v->age = ++vx_age;
}
static vox_t *vox_pick(uint32_t note)           /* a free voice, else the quietest released one, else the oldest */
{
    uint32_t i, best = 0xFFFFFFFFu, lim = nv_max;
    vox_t *p = &vx[0];
    for (i = 0; i < lim; i++) {
        vox_t *v = &vx[i];
        uint32_t s = !v->used ? 0u : !v->gate ? (v->note == note ? 1u : 2u + ((uint32_t)v->a.lv >> 8)) : 0x40000000u + (v->age & 0x3FFFFFFFu);
        if (s < best) { best = s; p = v; }
    }
    return p;
}

/* ---- notes: how keys become voices */
static uint8_t mono_n[16], mono_v[16];
static uint32_t mono_c;
static uint32_t part_of(uint32_t note, uint32_t *n) /* DUAL: both, SPLIT: below / from middle C; returns the first part */
{
    uint32_t l = pat.c[C_LAYER];
    *n = l == 2u ? 2u : 1u;
    return l == 3u && note >= 60u;
}
static void sound_on(uint32_t note, uint32_t vel)
{
    uint32_t n, p = part_of(note, &n), i, uni = pat.c[C_LAYER] == 1u, mono = pat.c[C_POLY];
    if (!mono) {
        for (i = 0; i < n; i++) {
            if (uni) {
                vox_start(vox_pick(note), note, vel, 0, -40, -36, 1);
                vox_start(vox_pick(note), note, vel, 0, 40, 36, 1);
            } else vox_start(vox_pick(note), note, vel, p + i, 0, n == 2u ? (i ? 20 : -20) : 0, 1);
        }
        return;
    }
    {
        static const int8_t DET[5] = {0, -30, 34, -62, 60}, PAN[5] = {0, -34, 34, -58, 58};
        uint32_t legato = mono == 2u && mono_c > 1u, k = uni ? 5u : n;
        for (i = 0; i < k && i < nv_max; i++)
            vox_start(&vx[i], note, vel, uni ? 0u : p + i, uni ? DET[i] : 0, uni ? PAN[i] : 0, !(legato && vx[i].gate));
    }
}
static void sound_off(uint32_t note)
{
    uint32_t i;
    for (i = 0; i < NV; i++)
        if (vx[i].gate && vx[i].note == note) { vx[i].gate = 0; vx[i].a.st = vx[i].f.st = 0; }
}
static void out_on(uint32_t note, uint32_t vel)  /* a note after the arpeggiator / sequencer */
{
    if (note > 127u) return;
    if (pat.c[C_POLY]) {
        uint32_t i, j;
        for (i = j = 0; i < mono_c; i++) if (mono_n[i] != note) { mono_n[j] = mono_n[i]; mono_v[j++] = mono_v[i]; }
        mono_c = j < 15u ? j : 15u;
        mono_n[mono_c] = (uint8_t)note; mono_v[mono_c++] = (uint8_t)vel;
    }
    sound_on(note, vel);
}
static void out_off(uint32_t note)
{
    if (pat.c[C_POLY]) {
        uint32_t i, j, top = mono_c && mono_n[mono_c - 1u] == note;
        for (i = j = 0; i < mono_c; i++) if (mono_n[i] != note) { mono_n[j] = mono_n[i]; mono_v[j++] = mono_v[i]; }
        mono_c = j;
        if (top && mono_c) { mono_c++; sound_on(mono_n[mono_c - 2u], mono_v[mono_c - 2u]); mono_c--; return; }   /* back to the key still held */
        if (!top && mono_c) return;
    }
    sound_off(note);
}

/* ---- the Free EG: four drawn tracks */
static volatile uint32_t fe_rec;                /* 1: the knobs write the tracks */
static volatile int32_t fe_live[4];
static volatile uint32_t fe_idx;                /* where it is, for the screen */
static uint32_t fe_pos, fe_on, fe_dir;
static int32_t fe_val[4];
static void fe_start(void) { fe_pos = 0; fe_on = 1; fe_dir = 0; }
static void fe_block(uint32_t n)
{
    uint32_t tot = clock_quarter() * FE_BEATS[pat.c[C_FELEN] % 6u], step, at, f, k, i, j;
    if (!fe_on) return;                         /* (holds its last value) */
    step = tot / FEN;                           /* frames a point */
    fe_pos += n;
    if (fe_pos >= step * FEN) {
        uint32_t lp = pat.c[C_FELOOP];
        if (lp == 3u) { fe_on = 0; fe_pos = step * FEN - 1u; }
        else { fe_pos -= step * FEN; if (fe_pos >= step * FEN) fe_pos = 0; if (lp == 2u) fe_dir ^= 1u; }
    }
    at = fe_pos;
    if (pat.c[C_FELOOP] == 1u || fe_dir) at = step * FEN - 1u - at;
    i = at / step; f = (at - i * step) * 256u / step;
    if (i >= FEN) i = FEN - 1u;
    j = i + 1u < FEN ? i + 1u : i;
    for (k = 0; k < 4u; k++) {
        if (fe_rec) pat.fe[k][i] = (int8_t)fe_live[k];
        fe_val[k] = pat.fe[k][i] + (((pat.fe[k][j] - pat.fe[k][i]) * (int32_t)f) >> 8);
    }
    fe_idx = i;
}

/* ---- arpeggiator and sequencer (on the clock's ticks) */
static uint8_t ar_n[16], ar_v[16];              /* keys held, in the order they came */
static uint32_t ar_c, ar_step, ar_down, ar_auto; /* ar_down: keys physically down (HOLD) */
static struct { uint8_t note, left; } offs[24];  /* notes to end, ticks left */
static volatile uint32_t sq_pos;                /* the step playing (the screen) */
static uint32_t sq_n;
static int32_t sq_ctl;                          /* the control lane's cutoff offset, 1/4096 semitone */
static uint32_t sq_rand = 0x2545F491u;

static uint32_t rnd(void) { sq_rand ^= sq_rand << 13; sq_rand ^= sq_rand >> 17; sq_rand ^= sq_rand << 5; return sq_rand; }
static void step_note(uint32_t note, uint32_t vel, uint32_t ticks)
{
    uint32_t i, k = 0;
    if (note > 127u) return;
    for (i = 0; i < 24u; i++) if (offs[i].left && offs[i].note == note) { offs[i].left = 0; out_off(note); }
    for (i = 0; i < 24u; i++) if (!offs[i].left) { k = i; break; }
    if (offs[k].left) out_off(offs[k].note);
    offs[k].note = (uint8_t)note; offs[k].left = (uint8_t)(ticks ? ticks > 255u ? 255u : ticks : 1u);
    out_on(note, vel);
}
static void steps_stop(void)
{
    uint32_t i;
    for (i = 0; i < 24u; i++) if (offs[i].left) { offs[i].left = 0; out_off(offs[i].note); }
    sq_ctl = 0;
}
static void arp_step(uint32_t sub)
{
    uint8_t s[16], sv[16];
    uint32_t n = ar_c, i, j, oct = pat.c[C_ARPOCT] + 1u, tot, k, t = pat.c[C_ARPT], g = sub * pat.c[C_GATE] / 100u;
    if (!n) return;
    for (i = 0; i < n; i++) { s[i] = ar_n[i]; sv[i] = ar_v[i]; }
    if (t != 5u)
        for (i = 1; i < n; i++)
            for (j = i; j && s[j - 1u] > s[j]; j--) { uint8_t x = s[j]; s[j] = s[j - 1u]; s[j - 1u] = x; x = sv[j]; sv[j] = sv[j - 1u]; sv[j - 1u] = x; }
    tot = n * oct;
    k = ar_step;
    if (t == 6u) {                              /* CHORD: all of them, octave by octave */
        for (i = 0; i < n; i++) step_note(s[i] + 12u * (k % oct), sv[i], g);
        ar_step++;
        return;
    }
    switch (t) {
    case 1: k = tot - 1u - k % tot; break;
    case 2: case 3: {
        uint32_t per = tot > 1u ? 2u * tot - 2u : 1u;
        k %= per;
        if (k >= tot) k = per - k;
        if (t == 3u) k = tot - 1u - k;
        break;
    }
    case 4: k = rnd() % tot; break;
    case 7: k = k & 1u ? (k / 2u) % tot : 0u; break;                     /* PEDAL: the lowest between the others */
    case 8: { uint32_t q = k % (3u * tot); k = (q / 3u + q % 3u) % tot; break; }   /* STAIR: 1 2 3, 2 3 4, ... */
    case 9: { uint32_t q = k % (2u * n); step_note(s[q / 2u] + (q & 1u) * 12u, sv[q / 2u], g); ar_step++; return; }
    default: k %= tot;
    }
    step_note(s[k % n] + 12u * (k / n), sv[k % n], g);
    ar_step++;
}
static void seq_step(uint32_t sub)
{
    uint32_t len = pat.c[C_SEQLEN] + 1u, k = sq_n++, lp = pat.c[C_SEQLOOP];
    if (lp == 1u) k = len - 1u - k % len;
    else if (lp == 2u && len > 1u) { k %= 2u * len; if (k >= len) k = 2u * len - 1u - k; }
    else k %= len;
    sq_pos = k;
    sq_ctl = pat.sc[k] * (int32_t)pat.c[C_SEQAMT] * 32;
    if (pat.sv[k]) {
        int32_t root = ar_c ? ar_n[ar_c - 1u] : 48, note = root + (int32_t)pat.sn[k] - 60;
        step_note((uint32_t)clampi(note, 0, 127), pat.sv[k], sub * pat.sg[k] / 100u);
    }
}
static void fm1x_tick(uint32_t tick)              /* 24 a quarter */
{
    uint32_t sub = SUB_TICKS[pat.c[C_ARPSUB] & 7u], i, ph, sw;
    for (i = 0; i < 24u; i++) if (offs[i].left && !--offs[i].left) out_off(offs[i].note);
    if (!pat.c[C_ARPON] && !pat.c[C_SEQON]) return;
    ph = tick % (2u * sub);                     /* swing: every second step comes late */
    sw = sub * pat.c[C_SWING] / 200u;
    if (ph != 0u && ph != sub + sw) return;
    if (pat.c[C_SEQON]) seq_step(sub);
    else arp_step(sub);
}
static struct { uint32_t tick, ofs; } tq[48];    /* this audio block's ticks */
static uint32_t tq_n;
static void fm1x_clock_tick(uint32_t tick, uint32_t ofs)
{
    if (tq_n < 48u) { tq[tq_n].tick = tick; tq[tq_n++].ofs = ofs; }
}

/* keys and MIDI: the main loop writes, the ISR takes */
#define EVQ 128u
static volatile uint32_t evq[EVQ], ev_w, ev_r;
static void ev_put(uint32_t what, uint32_t note, uint32_t vel)   /* what: 0 off, 1 on, 2 all off, 3 new patch */
{
    if (ev_w - ev_r >= EVQ) return;
    evq[ev_w % EVQ] = what << 16 | (note & 127u) << 8 | (vel & 127u);
    ev_w = ev_w + 1u;
}
static uint32_t stepped(void) { return pat.c[C_ARPON] || pat.c[C_SEQON]; }
static uint32_t was_stepped;
static void ev_silence(uint32_t hard)
{
    uint32_t i;
    steps_stop();
    ar_c = ar_down = mono_c = 0;
    for (i = 0; i < NV; i++) { vx[i].gate = 0; vx[i].a.st = vx[i].f.st = 0; if (hard) vx[i].used = 0; }
    if (ar_auto) { clk_req = 2; ar_auto = 0; }
}
static void ev_run(void)
{
    if (stepped() != was_stepped) { was_stepped = stepped(); ev_silence(0); }
    while (ev_r != ev_w) {
        uint32_t e = evq[ev_r % EVQ], what = e >> 16, note = e >> 8 & 127u, vel = e & 127u, i, j;
        ev_r = ev_r + 1u;
        if (what == 2u || what == 3u) { ev_silence(what == 2u); continue; }
        if (what == 1u) {
            if (!ar_down) {
                fe_start();
                if (stepped()) {
                    if (pat.c[C_HOLD]) ar_c = 0;
                    ar_step = 0;
                    if (!clk_run) { clk_req = 1; ar_auto = 1; sq_n = 0; }   /* keys start it, letting go ends it */
                }
            }
            ar_down++;
            for (i = j = 0; i < ar_c; i++) if (ar_n[i] != note) { ar_n[j] = ar_n[i]; ar_v[j++] = ar_v[i]; }
            ar_c = j < 15u ? j : 15u;
            ar_n[ar_c] = (uint8_t)note; ar_v[ar_c++] = (uint8_t)vel;
            if (!stepped()) out_on(note, vel);
        } else {
            if (ar_down) ar_down--;
            if (!(pat.c[C_HOLD] && stepped())) {
                for (i = j = 0; i < ar_c; i++) if (ar_n[i] != note) { ar_n[j] = ar_n[i]; ar_v[j++] = ar_v[i]; }
                ar_c = j;
                if (!ar_c && ar_auto) { clk_req = 2; ar_auto = 0; steps_stop(); }
            }
            if (!stepped()) out_off(note);
        }
    }
}

/* ---- what the scenes give now */
static void eff_block(void)
{
    uint32_t p, sc = pat.c[C_SCENE], lay = pat.c[C_LAYER];
    int32_t m = pat.c[C_MORPH], k;
    if (sc == 2u && midi_mod) m = (int32_t)midi_mod;
    for (p = 0; p < NP; p++) {
        int32_t a = pat.s[0][p], b = pat.s[1][p], v;
        if (lay >= 2u) { eff[0][p] = (uint8_t)a; eff[1][p] = (uint8_t)b; continue; }
        v = sc == 0u ? a : sc == 1u ? b : is_switch(p) ? (m < 64 ? a : b) : a + ((b - a) * m + 63) / 127;
        eff[0][p] = eff[1][p] = (uint8_t)v;
    }
    for (k = 0; k < 4; k++) {
        p = pat.c[C_FET1 + k];
        if (p >= NP || is_switch(p)) continue;
        eff[0][p] = (uint8_t)clampi(eff[0][p] + fe_val[k], 0, PI_S[p].max);
        eff[1][p] = (uint8_t)clampi(eff[1][p] + fe_val[k], 0, PI_S[p].max);
    }
}

/* ---- LFOs (one set per layer: the scenes have their own speeds) */
static uint32_t l1ph[2], l2ph[2];
static int32_t l1v[2], l2v[2], sh_a[2], sh_b[2];   /* Q15 */
static void lfo_tick(uint32_t s)
{
    uint32_t o = l1ph[s], ph = l1ph[s] += T_LFO[eff[s][P_L1S]];
    int32_t x = (int32_t)(ph >> 16), tri = x < 32768 ? x * 2 - 32768 : 98303 - x * 2;
    if (ph < o) { sh_a[s] = sh_b[s]; sh_b[s] = (int32_t)(rnd() >> 16) - 32768; }
    switch (eff[s][P_L1W]) {
    case 0: x = sinq(ph); break;
    case 1: x = tri; break;
    case 2: x = x - 32768; break;
    case 3: x = 32767 - x; break;
    case 4: x = x < 32768 ? 32767 : -32767; break;
    case 5: x = sh_b[s]; break;
    case 6: x = sh_a[s] + (((sh_b[s] - sh_a[s]) >> 1) * (x >> 1) >> 14); break;
    case 7: x = (tri + 32768) >> 1; break;
    case 8: x = x < 32768 ? 32767 : 0; break;
    default: x = (65535 - x) >> 1;
    }
    l1v[s] = x;
    l2ph[s] += T_LFO[eff[s][P_L2S]];
    x = (int32_t)(l2ph[s] >> 16);
    l2v[s] = x < 32768 ? x * 2 - 32768 : 98303 - x * 2;
}

/* ---- the oscillator: slope * phase + a step at the pulse width, its edges band-limited (polyBLEP, one sample late) */
typedef struct { int32_t sl, c1, c2, h0, hp; uint32_t pw, inc, sh, r, sine; } osc_t;
static void osc_set(osc_t *o, uint32_t wave, int32_t pwq, uint32_t inc)   /* pwq: Q15 */
{
    pwq = clampi(pwq, 1300, 31400);
    o->pw = (uint32_t)pwq << 17;
    o->sine = wave == 4u;
    switch (wave) {
    case 1: o->sl = 0; o->c1 = 32767; o->c2 = -32767; break;
    case 2: o->sl = 65536; o->c1 = -pwq; o->c2 = -32767 - pwq; break;      /* two saws, WIDTH apart */
    case 3: o->sl = 32768; o->c1 = 0; o->c2 = -32767; break;
    default: o->sl = 65536; o->c1 = o->c2 = -32767; break;
    }
    o->h0 = o->c1 - (o->sl + o->c2);
    o->hp = o->c2 - o->c1;
    if (inc > 0x40000000u) inc = 0x40000000u;
    if (inc < 65536u) inc = 65536u;               /* a phase step (0.7 Hz), no address */
    o->inc = inc;
    for (o->sh = 0; inc >> o->sh > 32767u; ) o->sh++;
    o->r = (1u << 30) / (inc >> o->sh);
}
static inline int32_t osc_val(const osc_t *o, uint32_t ph)
{
    if (o->sine) return sinq(ph);
    return (int32_t)(((uint32_t)o->sl * (ph >> 17)) >> 15) + (ph < o->pw ? o->c1 : o->c2);
}
static inline int32_t frac(const osc_t *o, uint32_t past)   /* how long ago the edge was, of a sample: Q15 */
{
    uint32_t a = past >> o->sh;
    if (a >= 32767u) return 32767;
    a = (a * (o->r >> 4)) >> 11;
    return a > 32767u ? 32767 : (int32_t)a;
}
static inline void blep(int32_t h, int32_t t, int32_t *prev, int32_t *cur)
{
    int32_t u = 32767 - t;
    *prev += (h >> 1) * ((t * t) >> 16) >> 14;
    *cur -= (h >> 1) * ((u * u) >> 16) >> 14;
}
static inline void osc_edges(const osc_t *o, uint32_t old, uint32_t ph, int32_t *prev, int32_t *cur)
{
    if (ph < old) {                             /* around */
        if (old < o->pw) blep(o->hp, frac(o, ph - o->pw), prev, cur);
        blep(o->h0, frac(o, ph), prev, cur);
        if (ph >= o->pw) blep(o->hp, frac(o, ph - o->pw), prev, cur);
    } else if (old < o->pw && ph >= o->pw) blep(o->hp, frac(o, ph - o->pw), prev, cur);
}
static inline int32_t sat20(int32_t x)          /* a soft limit at about 1.0 (Q20): the filter's drive */
{
    x = x > 1572864 ? 1572864 : x < -1572864 ? -1572864 : x;
    x >>= 8;
    return (x - (((x * x >> 12) * x >> 12) * 607 >> 12)) * 256;
}

static void vox_render(vox_t *v, int32_t *out)
{
    const uint8_t *e = eff[v->part];
    osc_t o1, o2;
    uint32_t i, m_inc, sync = e[P_SYNC], fms = e[P_FMS], typ = e[P_FTYP], vel = v->vel;
    int32_t l1, l2 = l2v[v->part], fenv, pit, p1, p2, pm, x, g, k, k1, a1, a2, a3, b1, b2, b3, amp, da, ec1, ec2, hc;
    int32_t m1 = e[P_M1], m2 = e[P_M2], mr = e[P_RING], mn = e[P_NOISE], fbk = e[P_FB], fm = e[P_FMD], fmq, use2;
    int32_t two = typ == 0u || typ == 1u;

    /* envelopes, LFO 1's fade in */
    env_tick(&v->a, e[P_AA], e[P_AD], e[P_AS], e[P_AR]);
    env_tick(&v->f, e[P_FA], e[P_FD], e[P_FS], e[P_FR]);
    v->peg -= mulq(v->peg, T_DEC[e[P_PD]], 24) + (v->peg > 0);
    if (v->peg < 0) v->peg = 0;
    fenv = v->f.lv >> 9;
    l1 = l1v[v->part];
    if (e[P_L1DLY]) {
        uint32_t t = v->l1t++, d = (uint32_t)e[P_L1DLY] * e[P_L1DLY] / 4u + 1u;   /* up to ~3 s, then a fade as long */
        l1 = t < d ? 0 : t < 2u * d ? l1 * (int32_t)((t - d) * 256u / d) >> 8 : l1;
    }

    /* pitch */
    if (v->pit != v->pit_to) {
        int32_t d = v->pit_to - v->pit;
        if (!e[P_PORT]) v->pit = v->pit_to;
        else { x = mulq(d, T_DEC[(e[P_PORT] * 3u) >> 2], 24); v->pit = x ? v->pit + x : v->pit_to; }
    }
    x = (int32_t)e[P_L1P] - 64;                 /* square law: fine near the middle, an octave at the end */
    pit = v->pit + tune_q12 + bend_q12_now + (v->det * (int32_t)pat.c[C_DET] >> 2);
    pit += (x < 0 ? -x * x : x * x) * 12 * l1 >> 15;
    x = e[P_L2P];
    pit += (x * x >> 4) * l2 >> 15;
    if (pat.c[C_SCENE] != 2u) pit += (int32_t)midi_mod * 16 * l2 >> 15;   /* the mod wheel: vibrato, unless it morphs */
    x = (((int32_t)e[P_PDEP] - 64) * 3072) * (v->peg >> 7) >> 8;
    p1 = pit + ((int32_t)e[P_V1PIT] - 64) * 4096 + ((int32_t)e[P_V1FIN] - 64) * 32 + (e[P_PDST] != 2u ? x : 0);
    p2 = pit + ((int32_t)e[P_V2PIT] - 64) * 4096 + ((int32_t)e[P_V2FIN] - 64) * 32 + (e[P_PDST] != 1u ? x : 0);
    pm = p1;
    m_inc = inc_of(pm);
    if (sync) {
        int32_t s = e[P_SYNM] == 1u ? v->peg : e[P_SYNM] == 2u ? fenv : e[P_SYNM] == 3u ? l1 : e[P_SYNM] == 4u ? l2 : 0;
        p1 += (int32_t)e[P_SYNP] * 4096 + ((((int32_t)e[P_SYND] - 64) * 3072) * (s >> 7) >> 8);
        if (p1 < pm) p1 = pm;
    }
    x = (l1 * (int32_t)e[P_L1PW] >> 8) + (l2 * (int32_t)e[P_L2PW] >> 8);
    osc_set(&o1, e[P_V1W], (int32_t)e[P_V1PW] * 256 + x, inc_of(p1));
    osc_set(&o2, e[P_V2W], (int32_t)e[P_V2PW] * 256 + x, inc_of(p2));
    use2 = m2 || mr || (fm && fms < 2u);
    fmq = fm * fm >> 2;                         /* 0..4032: up to ~8 x the carrier's own frequency */
    ec1 = e[P_V1EDGE] >= 127u ? 0 : T_P1[clampi((p1 >> 12) + 2 + (e[P_V1EDGE] * 3 >> 2), 0, 140)];
    ec2 = e[P_V2EDGE] >= 127u ? 0 : T_P1[clampi((p2 >> 12) + 2 + (e[P_V2EDGE] * 3 >> 2), 0, 140)];
    hc = e[P_HPF] ? T_P1[clampi(16 + (int32_t)e[P_HPF], 0, 140)] : 0;

    /* the filter: cutoff in 1/4096 semitone, smoothed */
    x = ((int32_t)e[P_CUT] + 5) * 4096 + sq_ctl;
    k = 128 - ((127 - (int32_t)vel) * (int32_t)e[P_FVEL] >> 7);
    x += (((int32_t)e[P_FDEP] - 64) * 48 * k) * (fenv >> 5) >> 10;
    x += (((int32_t)e[P_L1F] - 64) * 3072) * (l1 >> 7) >> 8;
    x += ((v->pit >> 7) - 60 * 32) * (int32_t)e[P_FKEY];
    x = clampi(x, 0, 132 * 4096);
    v->cut = v->cut < 0 ? x : v->cut + ((x - v->cut) >> 1);
    i = (uint32_t)v->cut >> 12;
    g = T_G[i] + mulq(T_G[i + 1u] - T_G[i], v->cut & 4095, 12);
    x = e[P_RES];
    k = 2097152 - x * 16384 + (x * x);          /* Q20: 2.0 .. 0.03 */
    if (k < 26000) k = 26000;
    k1 = two ? 1500000 : k;
    a1 = (int32_t)(0xFFFFFFFFu / (uint32_t)((ONE20 + mulq(g, g + k, 20)) >> 4)) >> 0;   /* Q16 */
    a2 = mulq(g, a1, 16); a3 = mulq(g, a2, 20);     /* Q20 */
    b1 = (int32_t)(0xFFFFFFFFu / (uint32_t)((ONE20 + mulq(g, g + k1, 20)) >> 4));
    b2 = mulq(g, b1, 16); b3 = mulq(g, b2, 20);

    /* the amplifier */
    x = 128 - ((127 - (int32_t)vel) * (int32_t)e[P_AVEL] >> 7);
    amp = (v->a.lv >> 9) * x >> 7;
    amp = amp * (int32_t)e[P_LEVEL] >> 7;
    if (e[P_L1A]) amp = amp * (256 - ((l1 + 32768) * (int32_t)e[P_L1A] >> 15)) >> 8;
    if (amp < 0) amp = 0;
    if (amp > 32767) amp = 32767;
    da = (amp - v->amp) / (int32_t)CTL;

    for (i = 0; i < CTL; i++) {
        int32_t s1, s2 = 0, c, in, v1, v2, v3, y;
        uint32_t old, inc = o1.inc;
        if (use2) {
            old = v->ph2; v->ph2 += o2.inc;
            c = osc_val(&o2, v->ph2);
            if (!o2.sine) osc_edges(&o2, old, v->ph2, &v->pv2, &c);
            s2 = v->pv2; v->pv2 = c;
            if (ec2) { v->e2a += (s2 - v->e2a) * ec2 >> 15; v->e2b += (v->e2a - v->e2b) * ec2 >> 15; s2 = v->e2b; }
        }
        if (fm) {                               /* linear FM of VCO1 (the slave when SYNC is on) */
            int64_t d;
            int32_t md = fms == 0u ? s2 : fms == 1u ? sinq(v->ph2) : fms == 2u ? sinq(v->phm >> 1) : (int32_t)(rnd() >> 16) - 32768;
            d = (int64_t)inc + (((int64_t)inc * (md * (fmq >> 2))) >> 22);
            inc = d < 65536 ? 65536u : d > 0x40000000 ? 0x40000000u : (uint32_t)d;
        }
        old = v->ph1; v->ph1 += inc;
        if (sync || fms == 2u) { uint32_t mo = v->phm; v->phm += m_inc;
            if (sync && v->phm < mo) {          /* the master came around: the slave starts again */
                int32_t t = (int32_t)(v->phm / (m_inc >> 15));
                uint32_t at, back;
                if (t > 32767) t = 32767;
                back = (inc >> 15) * (uint32_t)t;
                at = v->ph1 - back;
                x = osc_val(&o1, at);
                v->ph1 = back;
                c = osc_val(&o1, back);
                blep((o1.sine ? 0 : o1.c1) - x, t, &v->pv1, &c);
                goto synced;
            }
        }
        c = osc_val(&o1, v->ph1);
        if (!o1.sine) osc_edges(&o1, old, v->ph1, &v->pv1, &c);
    synced:
        s1 = v->pv1; v->pv1 = c;
        if (ec1) { v->e1a += (s1 - v->e1a) * ec1 >> 15; v->e1b += (v->e1a - v->e1b) * ec1 >> 15; s1 = v->e1b; }

        in = s1 * m1 + s2 * m2;                 /* the mixer: Q22 */
        if (mr) in += ((s1 >> 1) * (s2 >> 1) >> 13) * mr;
        if (mn) in += ((int32_t)(rnd() >> 16) - 32768) * mn;
        in >>= 2;
        if (fbk) in += v->fb * fbk >> 6;
        if (hc) { v->hp += mulq(in - v->hp, hc, 15); in -= v->hp; }
        in = sat20(in >> 1);

        if (two) {                              /* LPF24 / LPF18: a gentle stage, then the resonant one */
            v3 = in - v->z4;
            v1 = mulq(v->z3, b1, 16) + mulq(v3, b2, 20);
            v2 = v->z4 + mulq(v->z3, b2, 20) + mulq(v3, b3, 20);
            v->z3 = 2 * v1 - v->z3; v->z4 = 2 * v2 - v->z4;
            in = typ ? v2 + (v1 >> 1) : v2;     /* (LPF18: a zero gives a pole back) */
        }
        v3 = in - v->z2;
        v1 = mulq(v->z1, a1, 16) + mulq(v3, a2, 20);
        v2 = v->z2 + mulq(v->z1, a2, 20) + mulq(v3, a3, 20);
        v->z1 = clampi(2 * v1 - v->z1, -9000000, 9000000);
        v->z2 = clampi(2 * v2 - v->z2, -9000000, 9000000);
        switch (typ) {
        case 3: y = v1; break;
        case 4: y = in - mulq(k, v1, 20) - v2; break;
        case 5: y = in - mulq(k, v1, 20); break;
        default: y = v2;
        }
        y = sat20(y >> 1) >> 5;                 /* Q15 */
        v->fb = y * 32 >> 1;
        v->amp += da;
        y = y * v->amp >> 15;
        out[2u * i] += y * v->panl >> 6;
        out[2u * i + 1u] += y * v->panr >> 6;
    }
    v->amp = amp;
    if (!v->gate && !v->a.lv) { v->used = 0; v->amp = 0; }
}

static int fm1x_quiet(void)
{
    uint32_t i;
    for (i = 0; i < NV; i++) if (vx[i].used) return 0;
    return 1;
}
