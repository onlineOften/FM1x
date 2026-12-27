/* SPDX-License-Identifier: GPL-3.0-only */
/* FM1x's panel: a blue body, a pale green display window, four knobs. 240 x 240, drawn in strips, only what changed. */
#pragma once
#define C_INK RGB(20, 46, 34)                   /* on the display window */
#define C_INK2 RGB(112, 150, 112)
#define C_LCD RGB(196, 230, 176)
#define C_BODY RGB(26, 62, 148)
#define C_BODY2 RGB(16, 40, 104)
#define C_EDGE RGB(92, 140, 226)
#define C_KNOB RGB(26, 28, 38)
#define C_SILVER RGB(206, 214, 226)
#define C_SOFT RGB(150, 178, 226)
#define C_HOT RGB(255, 196, 64)                 /* the pointer of the knob last turned, REC */

static uint16_t mix565(uint16_t a, uint16_t b, uint32_t t)   /* t 0..15: a .. b */
{
    uint32_t r = ((a >> 11) * (15u - t) + (b >> 11) * t) / 15u, g = ((a >> 5 & 63u) * (15u - t) + (b >> 5 & 63u) * t) / 15u;
    return (uint16_t)(r << 11 | g << 5 | ((a & 31u) * (15u - t) + (b & 31u) * t) / 15u);
}
static int32_t ink(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c, uint16_t bg)   /* cv_text on any ground */
{
    uint16_t ramp[16];
    uint32_t a;
    for (a = 0; a < 16u; a++) ramp[a] = mix565(bg, c, a);
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), gx, gy, w = f->bw[gi], bpr = (w + 1u) / 2u;
        const uint8_t *gd = f->data + f->off[gi];
        for (gy = 0; gy < f->h; gy++)
            for (gx = 0; gx < w; gx++) {
                uint32_t v = gd[gy * bpr + gx / 2u];
                v = (gx & 1u) ? (v & 15u) : (v >> 4);
                if (v) cv_pset(x - f->pad + (int32_t)gx, y + (int32_t)gy, ramp[v]);
            }
        x += f->adv[gi];
    }
    return x;
}
static void ink_mid(int32_t x, int32_t y, int32_t w, const felucca_font_t *f, const char *s, uint16_t c, uint16_t bg)
{
    ink(x + (w - text_w(f, s)) / 2, y, f, s, c, bg);
}

/* ---- pages: four knobs each */
enum { PG_HOME, PG_VCO1, PG_SYNC, PG_FM, PG_VCO2, PG_MIX, PG_MIX2, PG_VCF, PG_VCF2, PG_FEG, PG_AEG, PG_PEG, PG_LFO1, PG_LFO1B,
       PG_LFO2, PG_VARI, PG_DLY, PG_REV, PG_EQ, PG_ARP, PG_ARP2, PG_STEP, PG_STEP2, PG_SEQ, PG_FEG4, PG_FETGT, PG_FESET, PG_VOICE,
       PG_GLO, NPAGE };
enum { G_HOME, G_EDIT, G_ENV, G_LFO, G_FX, G_ARP, G_SEQ, G_FREE, G_GLO, NGROUP };
#define R(x) (COM | (x))
typedef struct { const char *title; uint8_t group, k[4]; } page_t;
static const page_t PAGES[NPAGE] = {
    {"PLAY", G_HOME, {P_CUT, P_RES, P_FDEP, R(C_MORPH)}},
    {"VCO 1", G_EDIT, {P_V1W, P_V1PW, P_V1EDGE, P_V1PIT}},
    {"SYNC", G_EDIT, {P_SYNC, P_SYNP, P_SYNM, P_SYND}},
    {"FM", G_EDIT, {P_FMD, P_FMS, P_V1FIN, P_V2FIN}},
    {"VCO 2", G_EDIT, {P_V2W, P_V2PW, P_V2EDGE, P_V2PIT}},
    {"MIXER", G_EDIT, {P_M1, P_M2, P_RING, P_NOISE}},
    {"VCA", G_EDIT, {P_FB, P_LEVEL, P_AVEL, P_PORT}},
    {"VCF", G_EDIT, {P_FTYP, P_CUT, P_RES, P_FDEP}},
    {"VCF 2", G_EDIT, {P_HPF, P_FKEY, P_FVEL, NONE}},
    {"FILTER EG", G_ENV, {P_FA, P_FD, P_FS, P_FR}},
    {"AMP EG", G_ENV, {P_AA, P_AD, P_AS, P_AR}},
    {"PITCH EG", G_ENV, {P_PD, P_PDEP, P_PDST, NONE}},
    {"LFO 1", G_LFO, {P_L1W, P_L1S, P_L1DLY, P_L1P}},
    {"LFO 1 TO", G_LFO, {P_L1F, P_L1A, P_L1PW, NONE}},
    {"LFO 2", G_LFO, {P_L2S, P_L2PW, P_L2P, NONE}},
    {"VARIATION", G_FX, {R(C_VT), R(C_VRATE), R(C_VDEP), R(C_VMIX)}},
    {"DELAY", G_FX, {R(C_DT), R(C_DTIME), R(C_DFB), R(C_DMIX)}},
    {"REVERB", G_FX, {R(C_RT), R(C_RTIME), R(C_RMIX), NONE}},
    {"EQ", G_FX, {R(C_EQL), R(C_EQM), R(C_EQH), NONE}},
    {"ARPEGGIO", G_ARP, {R(C_ARPON), R(C_ARPT), R(C_ARPSUB), R(C_ARPOCT)}},
    {"ARP FEEL", G_ARP, {R(C_GATE), R(C_SWING), R(C_HOLD), NONE}},
    {"STEP", G_SEQ, {NONE, NONE, NONE, NONE}},   /* (drawn and turned by hand: ui_step) */
    {"STEP CTRL", G_SEQ, {NONE, NONE, R(C_SEQAMT), NONE}},
    {"SEQUENCER", G_SEQ, {R(C_SEQON), R(C_SEQLEN), R(C_SEQLOOP), R(C_ARPSUB)}},
    {"FREE EG", G_FREE, {NONE, NONE, NONE, NONE}},
    {"FREE EG TO", G_FREE, {R(C_FET1), R(C_FET2), R(C_FET3), R(C_FET4)}},
    {"FREE EG SET", G_FREE, {R(C_FELEN), R(C_FELOOP), NONE, NONE}},
    {"VOICE", G_GLO, {R(C_POLY), R(C_LAYER), R(C_DET), R(C_SCENE)}},
    {"GLOBAL", G_GLO, {NONE, NONE, NONE, NONE}},
};
static const uint8_t GROUP_BTN[NGROUP] = {BTN_HOME, BTN_EDIT, BTN_ENV, BTN_LFO, BTN_FX, BTN_ARP, BTN_SEQ, BTN_SEL, BTN_GLO};

/* ---- the state */
#define SET_VER 1u
static struct { uint8_t ver, oct, ch, sync_int, tempo, tune, pre, pad; } set = {SET_VER, 0, 0, 0, 120, 64, 0, 0};
#define NUSER 64u                               /* user sounds: 8 a blob */
static uint32_t page, ui_step, ui_hot = 9, edited, saving, save_to, rec_on;
static patch_t bank[8];                         /* one blob, on its way */

static uint32_t edit_scene(void)                /* the scene the knobs turn */
{
    uint32_t s = pat.c[C_SCENE];
    return s == 2u ? (midi_mod ? midi_mod : pat.c[C_MORPH]) >= 64u : s;
}
static uint8_t *pval(uint32_t ref) { return ref & COM ? &pat.c[(ref & 0x7Fu) % NC] : &pat.s[edit_scene()][ref % NP]; }

static char *put(char *p, const char *a) { while (*a) *p++ = *a++; *p = 0; return p; }
static char *put_i(char *p, int32_t v)
{
    char b[12];
    uint32_t n = 0, u = (uint32_t)(v < 0 ? -v : v);
    if (v < 0) *p++ = '-';
    do { b[n++] = (char)('0' + u % 10u); u /= 10u; } while (u);
    while (n) *p++ = b[--n];
    *p = 0;
    return p;
}
static const char *const NOTE[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static void val_text(char *s, uint32_t ref, int32_t v)
{
    const pinfo_t *pi = pinfo(ref);
    if (ref >= R(C_FET1) && ref <= R(C_FET4)) { put(s, v >= (int32_t)NP ? "OFF" : PI_S[v].name); return; }
    switch (pi->kind) {
    case K_ENUM: put(s, pi->en[v > pi->max ? 0 : v]); break;
    case K_BIP: case K_SEMI: v -= 64; if (v > 0) *s++ = '+'; put_i(s, v); break;
    case K_OCT: put_i(s, v + 1); break;
    case K_PCT: put(put_i(s, v), "%"); break;
    default: put_i(s, v);
    }
}

/* a knob's name, text and turn (0..127) on this page; 0 = no knob here */
static int knob_info(uint32_t k, char *name, char *txt, uint32_t *turn)
{
    uint32_t ref = PAGES[page].k[k];
    *name = *txt = 0; *turn = 0;
    if (page == PG_STEP || (page == PG_STEP2 && k < 2u)) {
        if (k == 0u) { put(name, "STEP"); put_i(txt, (int32_t)ui_step + 1); *turn = ui_step * 127u / 15u; }
        else if (page == PG_STEP2) { put(name, "CTRL"); put_i(txt, pat.sc[ui_step]); *turn = (uint32_t)(pat.sc[ui_step] + 64); }
        else if (k == 1u) { int32_t d = (int32_t)pat.sn[ui_step] - 60; put(name, "NOTE"); if (d > 0) *txt++ = '+'; put_i(txt, d); *turn = pat.sn[ui_step]; }
        else if (k == 2u) { put(name, "VELOC"); if (pat.sv[ui_step]) put_i(txt, pat.sv[ui_step]); else put(txt, "REST"); *turn = pat.sv[ui_step]; }
        else { put(name, "GATE"); put(put_i(txt, pat.sg[ui_step]), "%"); *turn = pat.sg[ui_step] * 127u / 200u; }
        return 1;
    }
    if (page == PG_FEG4) {
        uint32_t t = pat.c[C_FET1 + k];
        if (t >= NP) put(name, "OFF"); else put(name, PI_S[t].name);
        put_i(txt, fe_rec ? fe_live[k] : fe_val[k]);
        *turn = (uint32_t)((fe_rec ? fe_live[k] : fe_val[k]) + 64);
        return 1;
    }
    if (page == PG_GLO) {
        static const char *const N[4] = {"CHAN", "SYNC", "TEMPO", "TUNE"};
        put(name, N[k]);
        if (k == 0u) { if (set.ch) put_i(txt, set.ch); else put(txt, "OMNI"); *turn = set.ch * 127u / 16u; }
        else if (k == 1u) { put(txt, set.sync_int ? "INTERN" : "AUTO"); *turn = set.sync_int * 127u; }
        else if (k == 2u) { put_i(txt, set.tempo); *turn = (set.tempo - 40u) * 127u / 200u; }
        else { put_i(txt, (int32_t)set.tune - 64); *turn = set.tune; }
        return 1;
    }
    if (ref == NONE) return 0;
    put(name, pinfo(ref)->name);
    val_text(txt, ref, *pval(ref));
    *turn = *pval(ref) * 127u / pinfo(ref)->max;
    return 1;
}
static void bump(uint8_t *v, int32_t e, int32_t lo, int32_t hi) { *v = (uint8_t)clampi((int32_t)*v + e, lo, hi); }
static int knob_turn(uint32_t k, int32_t e)     /* 1: something changed */
{
    uint32_t ref = PAGES[page].k[k];
    if (page == PG_STEP || (page == PG_STEP2 && k < 2u)) {
        if (k == 0u) ui_step = (uint32_t)clampi((int32_t)ui_step + e, 0, 15);
        else if (page == PG_STEP2) pat.sc[ui_step] = (int8_t)clampi(pat.sc[ui_step] + e, -64, 63);
        else if (k == 1u) bump(&pat.sn[ui_step], e, 24, 96);
        else if (k == 2u) bump(&pat.sv[ui_step], e * 3, 0, 127);
        else bump(&pat.sg[ui_step], e * 5, 5, 200);
        if (k) edited = 1;
        return 1;
    }
    if (page == PG_FEG4) { fe_live[k] = clampi(fe_live[k] + e * 3, -64, 63); if (fe_rec) edited = 1; return 1; }
    if (page == PG_GLO) {
        if (k == 0u) bump(&set.ch, e, 0, 16);
        else if (k == 1u) { set.sync_int = e > 0; clock_set_sync(set.sync_int); }
        else if (k == 2u) { bump(&set.tempo, e, 40, 240); clk_tempo = set.tempo; }
        else bump(&set.tune, e, 0, 127);
        return 2;
    }
    if (ref == NONE) return 0;
    {
        const pinfo_t *pi = pinfo(ref);
        uint32_t fast = pi->max > 20u && !(ref >= R(C_FET1) && ref <= R(C_FET4)) && pi->kind != K_SEMI && ref != P_SYNP;
        if (fast && (e > 1 || e < -1)) e *= 3;  /* turned quickly: bigger steps */
        bump(pval(ref), e, ref == R(C_GATE) ? 5 : 0, pi->max);
        edited = 1;
    }
    return 1;
}

/* ---- drawing */
static void draw_head(void)
{
    char s[24];
    uint32_t y;
    cv_begin(240, 30, C_BODY);
    for (y = 0; y < 30u; y++) cv_rect(0, (int32_t)y, 240, 1, mix565(C_EDGE, C_BODY, y < 15u ? y : 15u));
    cv_rect(0, 0, 240, 1, C_SILVER);
    ink(10, 8, &FONT_S, "FM1x", C_WHITE, C_BODY);
    put(s, PAGES[page].title);
    ink(230 - text_w(&FONT_S, s), 8, &FONT_S, s, C_SILVER, C_BODY);
    cv_blit(0, 0);
}

#define LCD_Y 30u
#define SCOPE 212u
static volatile int16_t scope[SCOPE];
static volatile uint32_t scope_n = SCOPE;       /* the ISR fills it up to SCOPE, the screen starts it again */

static void env_curve(int32_t a, int32_t d, int32_t s, int32_t r, int32_t y0, int32_t h)
{
    int32_t x0 = 14, x1 = x0 + 4 + a * 48 / 127, x2 = x1 + 6 + d * 56 / 127, x3 = x2 + 34, x4 = x3 + 4 + r * 56 / 127;
    int32_t top = y0, bot = y0 + h, sy = bot - s * h / 127, i, px = x1, py = top;
    for (i = 0; i < 2; i++) cv_line(x0, bot - i, x1, top - i, C_INK);
    for (i = 1; i <= 8; i++) {                  /* the decay bends */
        int32_t t = 8 - i, x = x1 + (x2 - x1) * i / 8, y = sy + (top - sy) * t * t / 64;
        cv_line(px, py, x, y, C_INK); cv_line(px, py - 1, x, y - 1, C_INK); px = x; py = y;
    }
    cv_line(x2, sy, x3, sy, C_INK); cv_line(x2, sy - 1, x3, sy - 1, C_INK);
    px = x3; py = sy;
    for (i = 1; i <= 8; i++) {
        int32_t t = 8 - i, x = x3 + (x4 - x3) * i / 8, y = bot + (sy - bot) * t * t / 64;
        cv_line(px, py, x, y, C_INK); cv_line(px, py - 1, x, y - 1, C_INK); px = x; py = y;
    }
    for (i = 14; i < 226; i += 6) cv_pset(i, bot + 2, C_INK2);
}

static void draw_graph(int32_t y0, int32_t h)   /* what the page is about */
{
    const uint8_t *e = pat.s[edit_scene()];
    int32_t i, py = 0, mid = y0 + h / 2;
    switch (page) {
    case PG_FEG: env_curve(e[P_FA], e[P_FD], e[P_FS], e[P_FR], y0, h - 4); return;
    case PG_AEG: env_curve(e[P_AA], e[P_AD], e[P_AS], e[P_AR], y0, h - 4); return;
    case PG_VCO1: case PG_VCO2: case PG_SYNC: case PG_FM: {
        osc_t o;
        uint32_t two = page == PG_VCO2, r = page == PG_SYNC && e[P_SYNC] ? 256u + e[P_SYNP] * 28u : 256u;
        osc_set(&o, e[two ? P_V2W : P_V1W], e[two ? P_V2PW : P_V1PW] * 256, 1u << 24);
        for (i = 0; i < 212; i++) {
            uint32_t ph = (uint32_t)i * 40521000u, sub = (ph >> 8) * r;
            int32_t y;
            if (page == PG_FM) sub += (uint32_t)(sinq(ph * 2u) * (int32_t)e[P_FMD]) * 512u;
            y = mid - osc_val(&o, sub) * (h / 2 - 3) / 32768;
            if (i) { cv_line(13 + i, py, 14 + i, y, C_INK); cv_line(13 + i, py + 1, 14 + i, y + 1, C_INK); }
            py = y;
        }
        return;
    }
    case PG_VCF: case PG_VCF2: {                /* a sketch of the response, not a measurement */
        int32_t t = e[P_FTYP], c = 14 + e[P_CUT] * 212 / 140, res = e[P_RES], sl = t == 0 ? 5 : t == 1 ? 4 : 3;
        for (i = 0; i < 212; i++) {
            int32_t x = 14 + i, d = x - c, ad = d < 0 ? -d : d, y = 14, bump_ = ad < 12 ? (12 - ad) * res / 110 : 0;
            if (t <= 2 && d > 0) y += d * sl / 3;
            if (t == 3) y += ad;
            if (t == 4 && d < 0) y += -d;
            if (t == 5) { y += ad < 14 ? (14 - ad) * 2 : 0; bump_ = 0; }
            y = y0 + clampi(y - bump_, 0, h - 1);
            if (i) { cv_line(x - 1, py, x, y, C_INK); cv_line(x - 1, py + 1, x, y + 1, C_INK); }
            py = y;
        }
        return;
    }
    case PG_STEP: case PG_STEP2: case PG_SEQ:
        for (i = 0; i < 16; i++) {
            int32_t x = 16 + i * 13, v = page == PG_STEP2 ? pat.sc[i] + 64 : pat.sv[i], n = page == PG_STEP2 ? 0 : (pat.sn[i] - 60) / 3;
            uint32_t past = (uint32_t)i > pat.c[C_SEQLEN], now = clk_run && pat.c[C_SEQON] && (uint32_t)i == sq_pos;
            cv_rect(x, y0 + h - 5 - v * (h - 10) / 127, 10, v * (h - 10) / 127 + 1, past ? C_INK2 : C_INK);
            if (page != PG_STEP2 && v) cv_rect(x, y0 + h - 5 - v * (h - 10) / 254 - n, 10, 2, C_LCD);
            if ((uint32_t)i == ui_step && page != PG_SEQ) cv_rect(x, y0 + h - 2, 10, 2, C_INK);
            if (now) cv_rect(x + 3, y0 - 2, 4, 3, C_INK);
        }
        return;
    case PG_FEG4: case PG_FETGT: case PG_FESET: {
        uint32_t k;
        for (k = 0; k < 4u; k++) {
            uint16_t c = k == 0u ? C_INK : k == 1u ? RGB(20, 80, 190) : k == 2u ? RGB(170, 60, 40) : RGB(96, 112, 60);
            if (pat.c[C_FET1 + k] >= NP && page != PG_FEG4) continue;
            for (i = 0; i < (int32_t)FEN; i++) {
                int32_t y = mid - pat.fe[k][i] * (h / 2 - 2) / 64;
                if (i) cv_line(14 + (i - 1) * 9 / 2, py, 14 + i * 9 / 2, y, c);
                py = y;
            }
        }
        cv_rect(14 + (int32_t)fe_idx * 9 / 2, y0, 1, h, fe_rec ? RGB(200, 40, 30) : C_INK2);
        return;
    }
    default: break;
    }
    if (scope_n >= SCOPE) {                     /* everywhere else: the sound itself */
        for (i = 0; i < (int32_t)SCOPE; i++) {
            int32_t y = mid - clampi(scope[i] * (h / 2) / 15000, -h / 2, h / 2 - 1);
            if (i) { cv_line(13 + i, py, 14 + i, y, C_INK); cv_line(13 + i, py + 1, 14 + i, y + 1, C_INK); }
            py = y;
        }
    }
}

static uint32_t sum_glo(void) { return set.pre; }
static void draw_lcd(uint32_t what)             /* 1: the name and status, 2: the graph */
{
    char s[40], *p;
    uint32_t n = sum_glo();
    if (what & 1u) {
        cv_begin(240, 54, C_BODY);
        cv_rect(6, 2, 228, 52, C_BODY2); cv_rect(8, 4, 224, 50, C_LCD);
        {
            p = s;
            if (n < NFACT) { *p++ = 'A'; *p++ = (char)('1' + n / 8u); *p++ = (char)('1' + n % 8u); }
            else { n -= NFACT; *p++ = 'U'; *p++ = (char)('1' + n / 8u); *p++ = (char)('1' + n % 8u); }
            *p++ = edited ? '*' : ' '; *p = 0;
            ink(14, 14, &FONT_S, s, C_INK, C_LCD);
            {
                const felucca_font_t *f = text_w(&FONT_L, pat.name) > 178 ? &FONT_S : &FONT_L;
                ink(48, f == &FONT_L ? 5 : 14, f, pat.name, C_INK, C_LCD);
            }
            p = put(s, E_SCENE[pat.c[C_SCENE] % 3u]); *p++ = ' ';
            p = put(p, E_LAYER[pat.c[C_LAYER] & 3u]); *p++ = ' ';
            p = put(p, pat.c[C_SEQON] ? "SEQ " : pat.c[C_ARPON] ? "ARP " : "");
            put_i(p, (int32_t)((clock_bpm10() + 5u) / 10u));
            ink(14, 37, &FONT_S, s, C_INK, C_LCD);
        }
        cv_blit(0, LCD_Y);
    }
    if (what & 2u) {
        cv_begin(240, 60, C_BODY);
        cv_rect(6, 0, 228, 58, C_BODY2); cv_rect(8, 0, 224, 56, C_LCD);
        cv_rect(14, 1, 212, 1, C_INK2);
        draw_graph(6, 46);
        cv_blit(0, LCD_Y + 54u);
    }
}

static void draw_knob(uint32_t k)
{
    char name[16], txt[16];
    uint32_t turn, a, i;
    int32_t x, y, on = knob_info(k, name, txt, &turn), cx = 30, cy = 42;
    cv_begin(60, 96, C_BODY);
    for (i = 0; i < 16u; i++) cv_rect(0, 80 + (int32_t)i, 60, 1, mix565(C_BODY, C_BODY2, i));
    if (on) {
        ink_mid(0, 3, 60, &FONT_S, name, C_WHITE, C_BODY);
        for (i = 0; i <= 10u; i++) {            /* the scale: eleven dots, lit up to the value */
            a = (uint32_t)(0x60000000u - i * 0x13333333u) + 0x40000000u;
            x = cx + (sinq(a + 0x40000000u) * 21 >> 15); y = cy - (sinq(a) * 21 >> 15);
            cv_rect(x - 1, y - 1, 2, 2, i * 127u <= turn * 10u + 5u ? (k == ui_hot ? C_HOT : C_SILVER) : C_BODY2);
        }
        for (y = -15; y <= 15; y++)
            for (x = -15; x <= 15; x++) {
                int32_t d = x * x + y * y;
                if (d <= 232) cv_pset(cx + x, cy + y, d > 196 ? RGB(70, 76, 96) : d > 150 ? RGB(44, 48, 62) : C_KNOB);
            }
        a = 0x60000000u - turn * 0x01839930u + 0x40000000u;
        for (i = 4; i < 14u; i++) {
            x = cx + (sinq(a + 0x40000000u) * (int32_t)i >> 15); y = cy - (sinq(a) * (int32_t)i >> 15);
            cv_rect(x - 1, y - 1, 2, 2, k == ui_hot ? C_HOT : C_WHITE);
        }
        ink_mid(0, 65, 60, &FONT_S, txt, k == ui_hot ? C_HOT : C_SOFT, C_BODY);
    }
    cv_blit(k * 60u, 144);
}

/* ---- SAVE: the slot and the name on one screen. The 27 keys type A..Z and space (OCT+: digits and signs) */
static char nm[NAMELEN + 1u];                   /* the name being typed, padded with spaces */
static uint32_t nm_cur, nm_fresh, nm_num;       /* the cursor; 1: the first letter replaces the old name; digits */
static char nm_there[NAMELEN + 1u];             /* what the slot holds now ("" = free) */
static const char NM_SET[2][28] = {"ABCDEFGHIJKLMNOPQRSTUVWXYZ ", "0123456789-+.#&/!?'()*=<>_ "};

static uint32_t nm_len(void)
{
    uint32_t n = NAMELEN;
    while (n && nm[n - 1u] == ' ') n--;
    return n;
}
static void nm_slot(void)                       /* look into the slot chosen */
{
    uint32_t i;
    nm_there[0] = 0;
    if (!blob_load(save_to / 8u, bank, sizeof bank))
        for (i = 0; i <= NAMELEN; i++) nm_there[i] = i < NAMELEN ? bank[save_to % 8u].name[i] : 0;
}
static void nm_open(void)
{
    uint32_t i, end = 0;
    for (i = 0; i < NAMELEN; i++) {
        if (!pat.name[i]) end = 1;
        nm[i] = end ? ' ' : pat.name[i];
    }
    nm[NAMELEN] = 0;
    nm_cur = nm_len() < NAMELEN ? nm_len() : NAMELEN - 1u;
    nm_fresh = 1; nm_num = 0;
    save_to = set.pre >= NFACT ? set.pre - NFACT : 0;
    nm_slot();
    saving = 1;
}
static void nm_key(uint32_t k)
{
    uint32_t i;
    if (nm_fresh) { for (i = 0; i < NAMELEN; i++) nm[i] = ' '; nm_cur = 0; nm_fresh = 0; }
    nm[nm_cur] = NM_SET[nm_num][k % 27u];
    if (nm_cur < NAMELEN - 1u) nm_cur++;
}
static void nm_back(void)                       /* the letter under the cursor, else the one before it */
{
    nm_fresh = 0;
    if (nm[nm_cur] == ' ' && nm_cur) nm_cur--;
    nm[nm_cur] = ' ';
}
static void nm_take(void)                       /* into the sound, without the spaces at the end */
{
    uint32_t i, n = nm_len();
    for (i = 0; i <= NAMELEN; i++) pat.name[i] = i < n ? nm[i] : 0;
    if (!n) put(pat.name, "SOUND");
}
static void draw_name(uint32_t what)            /* 1: the head and the slot, 2: the name, 4: the keys */
{
    char s[40], *p;
    uint32_t k, w;
    if (what & 1u) {
        cv_begin(240, 30, C_BODY);
        for (k = 0; k < 30u; k++) cv_rect(0, (int32_t)k, 240, 1, mix565(C_EDGE, C_BODY, k < 15u ? k : 15u));
        cv_rect(0, 0, 240, 1, C_SILVER);
        ink(10, 8, &FONT_S, APP_NAME, C_WHITE, C_BODY);
        ink(230 - text_w(&FONT_S, "NAME & SAVE"), 8, &FONT_S, "NAME & SAVE", C_SILVER, C_BODY);
        cv_blit(0, 0);
        cv_begin(240, 50, C_BODY);
        cv_rect(6, 2, 228, 48, C_BODY2); cv_rect(8, 4, 224, 46, C_LCD);
        p = put(s, "TO U"); *p++ = (char)('1' + save_to / 8u); *p++ = (char)('1' + save_to % 8u); *p = 0;
        ink(16, 8, &FONT_S, s, C_INK, C_LCD);
        ink(16, 27, &FONT_S, nm_there[0] ? "REPLACES" : "FREE SLOT", C_INK, C_LCD);
        if (nm_there[0]) ink(88, 27, &FONT_S, nm_there, C_INK, C_LCD);
        ink(224 - text_w(&FONT_S, "PRESETS=SLOT"), 8, &FONT_S, "PRESETS=SLOT", C_INK2, C_LCD);
        cv_blit(0, 30);
    }
    if (what & 2u) {
        cv_begin(240, 62, C_BODY);
        cv_rect(6, 0, 228, 60, C_BODY2); cv_rect(8, 0, 224, 58, C_LCD);
        for (k = 0; k < NAMELEN; k++) {         /* twelve places of 18 px */
            int32_t x = 12 + (int32_t)k * 18;
            char c[2];
            uint32_t cur = k == nm_cur;
            c[0] = nm[k]; c[1] = 0;
            if (cur) cv_rect(x, 6, 18, 40, C_INK);
            ink_mid(x, 10, 18, &FONT_L, c, cur ? C_LCD : C_INK, cur ? C_INK : C_LCD);
            cv_rect(x + 1, 49, 16, 2, cur ? C_INK : C_INK2);
        }
        cv_blit(0, 80);
    }
    if (what & 4u) {
        cv_begin(240, 56, C_BODY);                /* (a canvas holds 240 x 64: the keys, then the hints) */
        for (k = 0, w = 0; k < 27u; k++) {      /* the FM-1's keys, what each one types on it */
            static const uint32_t BLACK = 0x54Au;
            uint32_t blk = BLACK >> ((53u + k) % 12u) & 1u;
            char c[2];
            c[0] = NM_SET[nm_num][k]; c[1] = 0;
            if (blk) continue;
            cv_rect((int32_t)w * 15, 2, 14, 52, C_SILVER);
            if (c[0] == ' ') cv_rect((int32_t)w * 15 + 2, 46, 10, 2, C_INK);
            else ink_mid((int32_t)w * 15, 36, 14, &FONT_S, c, C_KNOB, C_SILVER);
            w++;
        }
        for (k = 0, w = 0; k < 27u; k++) {
            char c[2];
            if (!(0x54Au >> ((53u + k) % 12u) & 1u)) { w++; continue; }
            c[0] = NM_SET[nm_num][k]; c[1] = 0;
            cv_rect((int32_t)w * 15 - 6, 2, 11, 31, C_KNOB);
            ink_mid((int32_t)w * 15 - 6, 12, 11, &FONT_S, c, C_WHITE, C_KNOB);
        }
        cv_blit(0, 142);
        cv_begin(240, 42, C_BODY);
        ink_mid(0, 3, 240, &FONT_S, nm_num ? "OCT- DELETE   OCT+ LETTERS" : "OCT- DELETE   OCT+ NUMBERS", C_SOFT, C_BODY);
        ink_mid(0, 22, 240, &FONT_S, "SAVE = OK     HOME = CANCEL", C_WHITE, C_BODY);
        cv_blit(0, 198);
    }
}

/* ---- the splash: the name at power-on; HOME held for 5 s: the same with the QR code (https://li.sten.to/drip-133) */
#define QR_N 29
static const uint32_t QR[QR_N] = {              /* a row each, bit 0 = left, 1 = dark */
    0x1FC2F77Fu, 0x104CE141u, 0x174C715Du, 0x175ECE5Du, 0x174CAD5Du, 0x10426641u,
    0x1FD5557Fu, 0x00105800u, 0x1D3FEDF9u, 0x0DA84118u, 0x041640F3u, 0x13D2CAABu,
    0x105C75E2u, 0x1FC01C29u, 0x145ED0EBu, 0x14E96B11u, 0x029C94CDu, 0x0D8A1313u,
    0x130D66DBu, 0x0641AB17u, 0x0FF423C3u, 0x03172700u, 0x0359AD7Fu, 0x091D3341u,
    0x0BFBB35Du, 0x081D595Du, 0x1DA50C5Du, 0x1728C841u, 0x007F1D7Fu,
};
static void ink_big(int32_t y, const felucca_font_t *f, const char *s, int32_t k, uint16_t c)   /* centred, k times the size */
{
    int32_t x = (240 - text_w(f, s) * k) / 2;
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), gx, gy, w = f->bw[gi], bpr = (w + 1u) / 2u;
        const uint8_t *gd = f->data + f->off[gi];
        for (gy = 0; gy < f->h; gy++)
            for (gx = 0; gx < w; gx++) {
                uint32_t v = gd[gy * bpr + gx / 2u];
                v = (gx & 1u) ? (v & 15u) : (v >> 4);
                if (v > 7u) cv_rect(x + ((int32_t)gx - f->pad) * k, y + (int32_t)gy * k, k, k, c);
            }
        x += f->adv[gi] * k;
    }
}
static void draw_splash(uint32_t qr)
{
    int32_t top, i, j;
    for (top = 0; top < 240; top += 60) {       /* four strips of one picture */
        cv_begin(240, 60, C_BODY);
        cv_oy = -top;
        if (qr) {                               /* 5 px a module, with the 4 white modules around it that a scanner wants */
            ink_big(0, &FONT_S, APP_NAME, 2, C_WHITE);
            ink_mid(0, 33, 240, &FONT_S, "by drip-133", C_SILVER, C_BODY);
            cv_rect(27, 53, 185, 185, C_WHITE);
            for (j = 0; j < QR_N; j++)
                for (i = 0; i < QR_N; i++)
                    if (QR[j] >> i & 1u) cv_rect(47 + i * 5, 73 + j * 5, 5, 5, C_BLACK);
        } else {
            for (i = 0; i < 40; i++) cv_rect(0, i, 240, 1, mix565(C_EDGE, C_BODY, (uint32_t)i * 15u / 39u));
            for (i = 0; i < 40; i++) cv_rect(0, 200 + i, 240, 1, mix565(C_BODY, C_BODY2, (uint32_t)i * 15u / 39u));
            ink_big(52, &FONT_S, APP_NAME, 5, C_WHITE);
            cv_rect(24, 138, 192, 34, C_BODY2); cv_rect(26, 140, 188, 30, C_LCD);
            ink_mid(0, 147, 240, &FONT_S, "by drip-133", C_INK, C_LCD);
        }
        cv_oy = 0;
        cv_blit(0, (uint32_t)top);
    }
}
