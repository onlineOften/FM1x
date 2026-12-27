/* SPDX-License-Identifier: GPL-3.0-only */
/* FM1x: a ten-voice virtual analog synthesizer for the M-VAVE FM-1, built after the architecture of the late-90s
 * analog-modelling keyboards (above all the Yamaha AN1x): two oscillators with sync, FM and ring modulation, six filter
 * types, three envelopes, two LFOs, two scenes that morph, a four-track Free EG, an arpeggiator, a 16-step sequencer
 * and variation / delay / reverb / EQ. An independent work: no code, samples, presets or artwork of Yamaha's.
 *
 * On Dinghy (zvenson), Felucca's platform (Leo Kuroshita, Huegelton Instruments) and SLOOP's changes (isod89): see
 * LICENSING.md. The panel: MANUAL.md. */
#include <stdint.h>
static void app_idle(void);
static void clock_rt(uint32_t st);
#define LCD_IDLE app_idle
#define MIDI_RT_HOOK(st) clock_rt(st)
#define LCD_MIRROR 1
#define APP_NAME "FM1x"
#define STORE_MAGIC 0x58314D46u                 /* "FM1X" */
#include "platform.c"
#if BOARD_SMK37
#error "FM1x is made for the FM-1's panel"
#endif

static void fm1x_clock_tick(uint32_t tick, uint32_t ofs);
#define CLOCK_TICK(tick, ofs) fm1x_clock_tick(tick, ofs)
#include "kit_clock.h"
static void ev_put(uint32_t what, uint32_t note, uint32_t vel);
static void fm1x_cc(uint32_t n, uint32_t v);
static void fm1x_program(uint32_t n);
#define MIDI_NOTE(on, note, vel) ev_put((on) ? 1u : 0u, note, vel)
#define MIDI_PANIC() ev_put(2, 0, 0)
#define MIDI_CC(n, v) fm1x_cc(n, v)
#define MIDI_PROGRAM(n) fm1x_program(n)
#include "kit_midi.h"
static int32_t bend_q12_now;
#include "fm1x_params.h"
#include "fm1x_engine.h"
#include "fm1x_fx.h"
#include "fm1x_patches.h"
#include "fm1x_ui.h"
#include "kit_mirror.h"
#define BACKUP_TAG0 'F'
#define BACKUP_TAG1 'X'
#define BACKUP_STOP() (ev_put(2, 0, 0), clock_stop())
#include "kit_backup.h"

/* ---- the audio ISR */
static int32_t vbuf[2u * HALF_FRAMES];
static volatile uint32_t load_us;               /* the render's time, smoothed */

static void app_audio(int32_t *out, uint32_t n)
{
    uint32_t f, i, tk = 0;
    int32_t vol = midi_vol_q15();
#ifndef DINGHY_HOST
    uint32_t t0 = fm1_ticks();
#endif
    tq_n = 0;
    clock_audio(n);
    bend_q12_now = bend_q12();
    ev_run();
    fe_block(n);
    eff_block();
    for (i = 0; i < 2u * n; i++) vbuf[i] = 0;
    for (f = 0; f < n; f += CTL) {
        while (tk < tq_n && tq[tk].ofs < f + CTL) fm1x_tick(tq[tk++].tick);
        lfo_tick(0); lfo_tick(1);
        for (i = 0; i < NV; i++)
            if (vx[i].used) vox_render(&vx[i], vbuf + 2u * f);
    }
    for (i = 0; i < 2u * n; i++) vbuf[i] = vbuf[i] * 3 >> 2;   /* (ten loud voices meet the soft limit at the end) */
    fx_vari(vbuf, n);
    fx_delay(vbuf, n);
    fx_reverb(vbuf, n);
    fx_eq(vbuf, n);
    for (i = 0; i < 2u * n; i++) {              /* no DC: narrow pulses and drive leave some (a 3.4 Hz high pass) */
        static int32_t dc[2];
        dc[i & 1u] += vbuf[i] - (dc[i & 1u] >> 11);
        vbuf[i] -= dc[i & 1u] >> 11;
    }
    for (i = 0; i < n; i++) {
        int32_t l = soft(clampi(vbuf[2u * i], -98000, 98000)) * 9 >> 3, r = soft(clampi(vbuf[2u * i + 1u], -98000, 98000)) * 9 >> 3;
        out[2u * i] += (l >> 1) * vol >> 14; out[2u * i + 1u] += (r >> 1) * vol >> 14;
    }
    if (scope_n < SCOPE || (scope_n >= SCOPE + 1u && scope_n < 2u * SCOPE)) {
        /* wait for a rising zero crossing, then every second frame */
        static int32_t was;
        for (i = 0; i < n && scope_n != SCOPE; i += 2u) {
            int32_t v = (out[2u * i] + out[2u * i + 1u]) >> 1;
            if (scope_n > SCOPE) { if ((was < 0 && v >= 0) || ++scope_n >= 2u * SCOPE - 1u) scope_n = 0; }
            if (scope_n < SCOPE) { scope[scope_n] = s16(v); scope_n = scope_n + 1u; }
            was = v;
        }
    }
#ifndef DINGHY_HOST
    /* the load guard: 256 frames are 5805 us. Too close to that and a voice goes, a sound that never breaks up beats a
     * tenth voice; with room again it comes back */
    t0 = (fm1_ticks() - t0) / FM1_TICKS_PER_US;
    load_us = (load_us * 7u + t0) >> 3;
    {
        static uint32_t calm;
        if (t0 > 4500u && nv_max > 4u) { nv_max = nv_max - 1u; vx[nv_max].used = 0; calm = 0; }
        else if (load_us < 3300u) { if (++calm > 340u && nv_max < NV) { nv_max = nv_max + 1u; calm = 0; } }
        else calm = 0;
    }
#endif
}

/* ---- sounds: 32 of ours, 64 of the player's */
static void patch_check(patch_t *d)             /* (from the flash: nothing out of range reaches the ISR) */
{
    uint32_t i, k;
    for (i = 0; i < NP; i++)
        for (k = 0; k < 2u; k++) if (d->s[k][i] > PI_S[i].max) d->s[k][i] = INIT_S[i];
    for (i = 0; i < NC; i++) if (d->c[i] > PI_C[i].max) d->c[i] = INIT_C[i];
    for (i = 0; i < 16u; i++) { d->sn[i] &= 127u; d->sv[i] &= 127u; if (d->sg[i] > 200u) d->sg[i] = 60; }
    d->name[NAMELEN] = 0;
}
static void patch_load(uint32_t n)
{
    static patch_t t;
    uint32_t i;
    n %= NFACT + NUSER;
    if (n < NFACT) patch_factory(&t, n);
    else {
        uint32_t u = n - NFACT;
        if (blob_load(u / 8u, bank, sizeof bank) || !bank[u % 8u].name[0]) patch_factory(&t, NFACT);
        else { t = bank[u % 8u]; patch_check(&t); }
    }
    fm1_irq_off();
    pat = t;
    for (i = 0; i < 4u; i++) { fe_val[i] = 0; fe_live[i] = 0; }
    fe_on = 0; fe_rec = 0;
    fm1_irq_on();
    ev_put(3, 0, 0);
    set.pre = (uint8_t)n;
    edited = 0; rec_on = 0;
}
static int patch_save(uint32_t u)
{
    if (blob_load(u / 8u, bank, sizeof bank)) memset(bank, 0, sizeof bank);
    bank[u % 8u] = pat;
    if (!bank[u % 8u].name[0]) put(bank[u % 8u].name, "SOUND");
    return blob_save(u / 8u, bank, sizeof bank);
}
_Static_assert(sizeof(patch_t) * 8u <= SECTOR_MAX, "eight sounds must fit a blob");

static uint32_t want_draw, want_all, set_dirty, set_t;
static void fm1x_program(uint32_t n) { patch_load(n); if (saving) { saving = 0; want_all = 1; } want_draw = 1; set_dirty = 1; set_t = fm1_ms; }
static void fm1x_cc(uint32_t n, uint32_t v)       /* the usual numbers; the list: MANUAL.md */
{
    static const uint8_t MAP[][2] = {
        {5, P_PORT}, {16, P_V1PW}, {17, P_V1EDGE}, {18, P_SYNP}, {19, P_FMD}, {20, P_M1}, {21, P_M2}, {22, P_RING}, {23, P_NOISE},
        {24, P_FB}, {25, P_HPF}, {26, P_FDEP}, {27, P_FA}, {28, P_FD}, {29, P_FS}, {30, P_FR}, {71, P_RES}, {72, P_AR}, {73, P_AA},
        {74, P_CUT}, {75, P_AD}, {76, P_L1S}, {77, P_L1P}, {78, P_L1DLY}, {79, P_AS}, {91, COM | C_RMIX}, {93, COM | C_VMIX},
        {94, COM | C_DMIX}, {95, COM | C_MORPH}};
    uint32_t i;
    for (i = 0; i < sizeof MAP / sizeof MAP[0]; i++)
        if (MAP[i][0] == n) { uint32_t m = pinfo(MAP[i][1])->max; *pval(MAP[i][1]) = (uint8_t)(m >= 127u ? v : v * m / 127u); want_draw = 1; edited = 1; }
}

static uint32_t idle_ok;
static void app_idle(void) { if (idle_ok) midi_poll(1); }

#define KEY0 53u                                /* key 0 = F3 */
static void go(uint32_t group)                  /* a group's button: its first page, again: the next one */
{
    uint32_t i, p = page;
    if (PAGES[page].group == group)
        for (i = 0; i < NPAGE; i++) { p = (p + 1u) % NPAGE; if (PAGES[p].group == group) break; }
    else for (p = 0; PAGES[p].group != group; ) p++;
    page = p;
}

static void app_main(void)
{
    uint32_t prev = 0, k, t_scope = 0, all = 0, note_seen = 0, bpm_seen = 0;
    uint8_t held[27] = {0};
    uint32_t splash = 1, t_splash = 0, t_home = 0, home_was = 0;   /* splash: 1 the power-on one, 2 the QR code */
    uint32_t typed = 0;                         /* keys that typed a letter: letting go ends no note */
    if (settings_load(&set, sizeof set) || set.ver != SET_VER) {
        set.ver = SET_VER; set.oct = set.ch = set.sync_int = 0; set.tempo = 120; set.tune = 64; set.pre = 0;
    }
    if ((int8_t)set.oct < -2 || (int8_t)set.oct > 2) set.oct = 0;
    if (set.ch > 16u) set.ch = 0;
    if (set.tempo < 40u || set.tempo > 240u) set.tempo = 120;
    if (set.pre >= NFACT + NUSER) set.pre = 0;
    if (set.tune > 127u) set.tune = 64;
    set.sync_int &= 1u;
    midi_ch = set.ch;
    clk_tempo = set.tempo;
    clock_set_sync(set.sync_int);
    patch_load(set.pre);
    scope_n = 0;
    draw_splash(0);
    t_splash = fm1_ms;

    for (;;) {
        uint32_t keys, down, up, rel, b, knobs = 0, lcd = 0;
        int32_t oct = (int8_t)set.oct, e;
        uint32_t base = (uint32_t)((int32_t)KEY0 + 12 * oct);
        if (mirror_poll()) all = 1;
        if (backup_poll()) { platform_poll(); continue; }
        platform_poll();
        clock_poll();

        keys = fm1_in.notes;
        down = keys & ~prev; up = prev & ~keys; prev = keys;
        for (k = 0; k < 27u; k++) {
            if (down >> k & 1u && saving) { nm_key(k); typed |= 1u << k; lcd |= 2; }
            else if (down >> k & 1u) {
                held[k] = (uint8_t)(base + k);
                key_note(1, held[k], 100);
                if (rec_on && page == PG_STEP) {   /* step entry: C4 = the key you will hold */
                    pat.sn[ui_step] = held[k]; if (!pat.sv[ui_step]) pat.sv[ui_step] = 100;
                    ui_step = (ui_step + 1u) % (pat.c[C_SEQLEN] + 1u);
                    edited = 1; lcd = 3; knobs = 15;
                }
            }
            if (up >> k & 1u) { if (typed >> k & 1u) typed &= ~(1u << k); else key_note(0, held[k], 0); }
        }

        b = fm1_input_edges(&rel);
        {                                       /* HOME held for 5 s (once a press) */
            uint32_t home = fm1_in.buttons >> BTN_HOME & 1u;
            if (home && !home_was) t_home = fm1_ms;
            if (home && home_was != 2u && fm1_ms - t_home >= 5000u) { splash = 2; saving = 0; rec_on = fe_rec = 0; home_was = 2; draw_splash(1); }
            else if (!home || !home_was) home_was = home;
        }
        if (splash) {                           /* the keys and MIDI play on; a button or a knob ends it */
            uint32_t turned = 0;
            for (k = 0; k < 7u; k++) if (fm1_enc_take(k)) turned = 1;
            if (all) { all = 0; draw_splash(splash == 2u); }   /* (FM-1 Mirror joined) */
            if ((b && !(splash == 2u && b == 1u << BTN_HOME && fm1_ms - t_home >= 5000u)) || turned || (splash == 1u && fm1_ms - t_splash > 2500u)) { splash = 0; all = 1; }
            b = 0;
            midi_poll(0);
            if (splash) continue;
        }
        if (saving) {                           /* the name screen has the panel to itself */
            uint32_t ok = b >> BTN_SAVE & 1u;
            if (b & (1u << BTN_OCT_DOWN)) { nm_back(); lcd |= 2; }
            if (b & (1u << BTN_OCT_UP)) { nm_num ^= 1u; lcd |= 4; }
            if ((e = fm1_enc_take(ENC_KNOB1)) != 0) { nm_cur = (uint32_t)clampi((int32_t)nm_cur + e, 0, (int32_t)NAMELEN - 1); nm_fresh = 0; lcd |= 2; }
            if ((e = fm1_enc_take(ENC_KNOB2)) != 0) { nm[nm_cur] = (char)(32 + ((nm[nm_cur] - 32 + e % 64 + 64) & 63)); nm_fresh = 0; lcd |= 2; }
            if ((e = fm1_enc_take(ENC_PRESETS)) != 0) { save_to = (uint32_t)clampi((int32_t)save_to + e, 0, (int32_t)NUSER - 1); nm_slot(); lcd |= 1; }
            for (k = 0; k < 7u; k++) (void)fm1_enc_take(k);   /* (the other knobs: nothing, now or later) */
            if (b & (1u << BTN_HOME)) { saving = 0; all = 1; }
            else if (ok) {                      /* (the write stops the sound for a moment: silence first) */
                uint32_t t0 = fm1_ms;
                nm_take();
                ev_put(2, 0, 0); clock_stop();
                while (fm1_ms - t0 < 60u) platform_poll();
                ok = !patch_save(save_to);
                saving = 0; all = 1;
                if (ok) { set.pre = (uint8_t)(NFACT + save_to); edited = 0; set_dirty = 1; set_t = fm1_ms; }
                else edited = 1;
            }
            b = 0;
        }
        if (b & (1u << BTN_OCT_DOWN) && oct > -2) { set.oct = (uint8_t)(oct - 1); set_dirty = 1; set_t = fm1_ms; }
        if (b & (1u << BTN_OCT_UP) && oct < 2) { set.oct = (uint8_t)(oct + 1); set_dirty = 1; set_t = fm1_ms; }
        if (b & (1u << BTN_PLAY)) { if (!clk_run) { sq_n = 0; ar_step = 0; } clock_toggle(); }
        for (k = 0; k < NGROUP; k++)
            if (b >> GROUP_BTN[k] & 1u) { go(k); rec_on = 0; fe_rec = 0; ui_hot = 9; all = 1; }
        if (b & (1u << BTN_REC)) {
            if (page == PG_STEP) rec_on ^= 1u;
            else if (PAGES[page].group == G_FREE) {   /* arm: the next key starts the tracks, the knobs draw them */
                page = PG_FEG4; fe_rec ^= 1u; rec_on = fe_rec; all = 1;
                if (fe_rec) {
                    static const uint8_t TGT[4] = {P_CUT, P_RES, P_FMD, P_V1PW};
                    uint32_t any = 0;
                    for (k = 0; k < 4u; k++) { fe_live[k] = pat.fe[k][0]; any |= pat.c[C_FET1 + k] < NP; }
                    if (!any) for (k = 0; k < 4u; k++) pat.c[C_FET1 + k] = TGT[k];   /* nothing assigned yet: the useful four */
                }
            } else { clock_tap(); set.tempo = (uint8_t)clk_tempo; set_dirty = 1; set_t = fm1_ms; lcd |= 1; }
        }
        if (b & (1u << BTN_SAVE)) { nm_open(); rec_on = fe_rec = 0; all = 1; }
        if ((e = fm1_enc_take(ENC_PRESETS)) != 0) {
            { patch_load((uint32_t)((int32_t)(set.pre + NFACT + NUSER) + e % (int32_t)(NFACT + NUSER))); set_dirty = 1; set_t = fm1_ms; all = 1; }
        }
        if ((e = fm1_enc_take(ENC_ALGORITHM)) != 0) { page = (uint32_t)clampi((int32_t)page + e, 0, (int32_t)NPAGE - 1); rec_on = fe_rec = 0; ui_hot = 9; all = 1; }
        if ((e = fm1_enc_take(ENC_SELECT)) != 0) { bump(&pat.c[C_SCENE], e > 0 ? 1 : -1, 0, 2); edited = 1; lcd = 3; knobs = 15; }
        for (k = 0; k < 4u; k++)
            if ((e = fm1_enc_take(ENC_KNOB1 + k)) != 0) {
                int r;
                if (ui_hot < 4u && ui_hot != k) knobs |= 1u << ui_hot;
                ui_hot = k;
                r = knob_turn(k, e);
                if (r) { knobs |= k == 0u && page <= PG_STEP2 && page >= PG_STEP ? 15u : 1u << k; lcd |= 3; }
                if (r == 2) { set_dirty = 1; set_t = fm1_ms; }
            }
        midi_ch = set.ch;
        tune_q12 = ((int32_t)set.tune - 64) * 64;   /* +-1 semitone */
        midi_poll(0);
        if (want_draw) { want_draw = 0; if (!saving) { lcd = 3; knobs = 15; } }
        if (want_all) { want_all = 0; all = 1; }

        /* the lights */
        for (k = 0; k < 27u; k++) {
            uint32_t i, on = 0;
            for (i = 0; i < NV; i++) if (vx[i].used && vx[i].gate && vx[i].note == base + k) on = 1;
            fm1_led_key(KEY_LED(k), (int)on);
        }
        for (k = 0; k < NGROUP; k++) fm1_led_key(GROUP_BTN[k], PAGES[page].group == k);
        if (PAGES[page].group != G_ARP) fm1_led_key_glow(BTN_ARP, pat.c[C_ARPON]);
        if (PAGES[page].group != G_SEQ) fm1_led_key_glow(BTN_SEQ, pat.c[C_SEQON]);
        fm1_led_key(BTN_OCT_DOWN, oct < 0); fm1_led_key(BTN_OCT_UP, oct > 0);
        fm1_led_key(BTN_SAVE, (int)saving); fm1_led_key(BTN_REC, (int)rec_on);
        fm1_led_key(BTN_PLAY, (int)clk_run);

        /* the screen */
        idle_ok = 1;
        if (saving) {
            if (all) { lcd = 7; all = 0; }
            if (lcd) draw_name(lcd);
            idle_ok = 0;
            continue;
        }
        if (all) { draw_head(); lcd_fill(0, 140, 240, 4, C_BODY); lcd = 3; knobs = 15; all = 0; }
        if (clock_bpm10() / 10u != bpm_seen) { bpm_seen = clock_bpm10() / 10u; lcd |= 1; }
        if (fm1_ms - t_scope > 50u) {           /* the moving part of the graph: 20 times a second at most */
            uint32_t live = PAGES[page].group == G_SEQ ? clk_run : PAGES[page].group == G_FREE ? fe_on || fe_rec : scope_n == SCOPE && (!fm1x_quiet() || note_seen);
            t_scope = fm1_ms;
            note_seen = !fm1x_quiet();
            if (live) { lcd |= 2; if (page == PG_FEG4) knobs = 15; }
        }
        if (lcd) draw_lcd(lcd);
        if (lcd & 2u && scope_n == SCOPE) scope_n = SCOPE + 1u;
        for (k = 0; k < 4u; k++) if (knobs >> k & 1u) draw_knob(k);
        idle_ok = 0;

        if (set_dirty && fm1x_quiet() && !clk_run && fm1_ms - set_t > 2000u) {
            settings_save(&set, sizeof set);
            set_dirty = 0;
        }
    }
}
