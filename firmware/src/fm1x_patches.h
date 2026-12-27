/* SPDX-License-Identifier: GPL-3.0-only */
/* 32 sounds made for FM1x, faded and a little out of tune: eight tape pads, eight one-oscillator basses with a sub,
 * eight airy leads, eight arpeggios. Each is the INIT sound plus what it changes: {parameter, scene 1, scene 2};
 * {COM | common, value, 0}. With SCENE on MORPH the mod wheel goes from the first value to the second.
 *
 * The tape: LFO 1 on S&H SM (a smoothed random) bends the pitch of all voices together, as a worn capstan does: PITCH
 * +8 is some 20 cents, +12 some 40, +16 some 75. LFO 2's triangle at ~7 Hz adds the flutter. */
#pragma once
typedef struct { uint8_t p, a, b; } ov_t;
#define S(p, v) {p, v, v}
#define M(p, a, b) {p, a, b}
#define C(p, v) {COM | (p), v, 0}
#define END {NONE, 0, 0}
#define WOW(sp, a, b) S(P_L1W, 6), S(P_L1S, sp), M(P_L1P, 64 + (a), 64 + (b))
#define FLUT(a, b) S(P_L2S, 95), M(P_L2P, a, b)
#define ADSR(a, d, s, r) S(P_AA, a), S(P_AD, d), S(P_AS, s), S(P_AR, r)
#define FENV(dep, a, d, s, r) S(P_FDEP, dep), S(P_FA, a), S(P_FD, d), S(P_FS, s), S(P_FR, r)
#define VARI(t, rate, dep, mix) C(C_VT, t), C(C_VRATE, rate), C(C_VDEP, dep), C(C_VMIX, mix)
#define DLY(t, time, fb, mix) C(C_DT, t), C(C_DTIME, time), C(C_DFB, fb), C(C_DMIX, mix)
#define REV(t, time, mix) C(C_RT, t), C(C_RTIME, time), C(C_RMIX, mix)
#define EQ(l, m, h) C(C_EQL, l), C(C_EQM, m), C(C_EQH, h)
#define ARP(pat_, rate, oct, gate, sw) C(C_ARPON, 1), C(C_ARPT, pat_), C(C_ARPSUB, rate), C(C_ARPOCT, oct), C(C_GATE, gate), C(C_SWING, sw)
#define SUBOSC(pit, lev) S(P_V2W, 1), S(P_V2PW, 64), S(P_V2PIT, pit), S(P_V2FIN, 64), S(P_M2, lev)
#define MORPH C(C_SCENE, 2)

#define OV(n) static const ov_t n[]
/* ---- tape pads */
OV(F00) = {S(P_M2,96),S(P_V2FIN,71),M(P_CUT,72,88),S(P_RES,18),FENV(74,84,90,70,88),ADSR(80,90,118,92),WOW(66,9,15),FLUT(50,90),VARI(2,46,64,76),REV(2,86,46),EQ(72,64,40),MORPH,END};
OV(F01) = {S(P_V1W,1),S(P_V1PW,50),S(P_V2W,1),S(P_V2PW,76),S(P_M2,90),S(P_V2FIN,72),M(P_CUT,78,92),S(P_FTYP,2),S(P_HPF,34),S(P_L1PW,40),ADSR(72,90,120,86),WOW(60,10,16),FLUT(40,80),VARI(1,40,70,60),REV(1,80,40),EQ(64,70,38),MORPH,END};
OV(F02) = {S(P_V1W,2),S(P_V2W,0),S(P_M2,84),S(P_V2FIN,58),M(P_CUT,66,82),S(P_RES,34),S(P_NOISE,5),FENV(80,92,96,50,92),ADSR(86,92,116,96),WOW(72,8,14),FLUT(70,110),VARI(2,38,70,70),DLY(2,96,46,18),REV(2,92,44),EQ(60,74,34),MORPH,END};
OV(F03) = {S(P_V2PIT,52),S(P_M2,84),S(P_V2FIN,69),M(P_CUT,70,86),S(P_RES,24),FENV(76,96,100,60,96),ADSR(90,96,120,100),WOW(52,8,13),VARI(4,20,50,44),REV(2,100,56),EQ(74,62,46),MORPH,END};
OV(F04) = {S(P_M2,100),S(P_V2FIN,74),M(P_CUT,74,86),S(P_RES,22),ADSR(76,90,120,92),WOW(74,12,20),FLUT(80,120),VARI(2,50,80,80),REV(2,88,44),EQ(70,66,36),C(C_FET1,P_V2FIN),C(C_FET2,P_CUT),C(C_FELEN,4),C(C_FELOOP,2),MORPH,END};
OV(F05) = {S(P_V1W,4),S(P_V2W,1),S(P_V2PW,40),S(P_V2EDGE,60),S(P_M1,90),S(P_M2,64),S(P_V2FIN,70),M(P_CUT,84,102),S(P_HPF,38),S(P_NOISE,4),ADSR(94,96,122,104),WOW(56,9,14),FLUT(40,70),VARI(1,34,80,70),DLY(1,110,50,22),REV(3,96,60),EQ(56,66,56),MORPH,END};
OV(F06) = {S(P_V1W,3),S(P_M2,90),S(P_V2FIN,70),M(P_CUT,76,94),S(P_RES,28),FENV(84,40,88,40,80),ADSR(52,92,104,84),WOW(64,8,14),FLUT(60,90),VARI(2,54,70,84),REV(1,84,36),EQ(74,66,42),MORPH,END};
OV(F07) = {S(P_V1W,2),S(P_V1PW,40),S(P_V2W,3),S(P_V2PIT,71),S(P_M2,46),S(P_V2FIN,67),M(P_CUT,68,84),S(P_RES,20),FENV(72,90,96,60,92),ADSR(82,92,118,94),WOW(68,9,15),VARI(1,44,66,64),DLY(2,88,52,20),REV(2,92,48),EQ(70,68,36),MORPH,END};
/* ---- basses: one oscillator, a square sub, a quick filter */
OV(F08) = {SUBOSC(52,54),M(P_CUT,58,78),S(P_RES,34),FENV(90,0,52,20,30),ADSR(1,70,100,22),S(P_FKEY,40),C(C_POLY,2),S(P_PORT,16),REV(0,30,4),EQ(67,67,54),MORPH,END};
OV(F09) = {S(P_V1W,1),S(P_V1PW,64),SUBOSC(52,47),M(P_CUT,64,82),S(P_RES,48),FENV(88,0,46,10,24),ADSR(1,64,84,20),C(C_POLY,2),S(P_PORT,24),REV(0,30,4),EQ(65,69,52),MORPH,END};
OV(F10) = {S(P_V1W,1),S(P_V1PW,34),S(P_L2PW,30),S(P_L2S,52),SUBOSC(40,57),M(P_CUT,62,80),S(P_RES,26),FENV(84,0,58,30,30),ADSR(1,76,110,24),C(C_POLY,2),S(P_PORT,20),VARI(6,50,20,40),REV(0,30,3),EQ(67,65,50),MORPH,END};
OV(F11) = {S(P_M1,60),SUBOSC(52,74),M(P_CUT,51,67),S(P_RES,12),FENV(78,0,60,30,34),ADSR(3,80,116,28),WOW(58,5,9),C(C_POLY,2),S(P_PORT,28),EQ(69,63,44),REV(0,30,3),MORPH,END};
OV(F12) = {S(P_M1,127),S(P_V1W,3),SUBOSC(52,40),M(P_CUT,56,72),M(P_RES,78,96),FENV(92,0,44,0,22),S(P_FVEL,40),ADSR(1,66,90,18),C(C_POLY,2),S(P_PORT,22),DLY(4,70,36,10),REV(0,30,4),EQ(67,67,54),MORPH,END};
OV(F13) = {SUBOSC(52,51),M(P_CUT,60,74),S(P_RES,40),S(P_L1W,1),S(P_L1S,66),M(P_L1F,70,84),ADSR(2,80,120,26),C(C_POLY,2),S(P_PORT,24),VARI(6,50,30,40),EQ(67,67,48),REV(0,30,4),MORPH,END};
OV(F14) = {SUBOSC(52,43),M(P_CUT,68,84),S(P_RES,20),FENV(80,0,62,40,34),ADSR(4,84,118,30),C(C_POLY,2),S(P_PORT,52),S(P_L1DLY,60),S(P_L1P,68),S(P_L1S,86),VARI(1,40,30,30),REV(0,40,6),EQ(65,69,48),MORPH,END};
OV(F15) = {S(P_V1W,1),S(P_V1EDGE,70),SUBOSC(52,61),M(P_CUT,54,70),S(P_RES,16),FENV(94,0,34,0,20),ADSR(0,62,70,22),C(C_POLY,2),S(P_PORT,8),EQ(69,63,50),REV(0,30,3),MORPH,END};
/* ---- airy leads */
OV(F16) = {S(P_V1W,4),S(P_V2W,1),S(P_V2PW,64),S(P_V2EDGE,50),S(P_V2FIN,66),S(P_M2,34),S(P_NOISE,8),S(P_HPF,44),M(P_CUT,84,100),ADSR(48,80,116,64),S(P_L1W,0),S(P_L1S,89),S(P_L1DLY,56),M(P_L1P,69,73),C(C_POLY,2),S(P_PORT,34),DLY(2,92,54,34),REV(2,90,50),EQ(58,66,54),MORPH,END};
OV(F17) = {S(P_V1W,0),S(P_V2W,1),S(P_V2FIN,72),S(P_M2,76),S(P_HPF,48),M(P_CUT,78,96),S(P_RES,22),ADSR(40,80,114,58),S(P_L1S,88),S(P_L1DLY,50),M(P_L1P,69,74),C(C_POLY,2),S(P_PORT,42),VARI(2,46,60,60),DLY(5,80,50,34),REV(2,86,44),EQ(56,68,48),MORPH,END};
OV(F18) = {S(P_V1W,4),S(P_V2W,4),S(P_V2PIT,76),S(P_FMD,16),S(P_FMS,0),S(P_M2,20),S(P_NOISE,6),S(P_HPF,40),M(P_CUT,90,108),ADSR(56,84,112,76),WOW(62,7,12),VARI(1,38,70,60),DLY(1,104,56,36),REV(3,90,54),EQ(56,64,58),MORPH,END};
OV(F19) = {S(P_M1,127),S(P_V1W,1),S(P_V1PW,24),S(P_L2S,44),S(P_L2PW,24),S(P_HPF,56),M(P_CUT,82,100),S(P_RES,14),ADSR(44,80,116,60),WOW(70,7,12),C(C_POLY,2),S(P_PORT,36),VARI(1,42,60,56),DLY(2,84,50,32),REV(2,88,46),EQ(52,68,54),MORPH,END};
OV(F20) = {S(P_V1W,4),S(P_NOISE,7),S(P_HPF,40),M(P_CUT,88,104),ADSR(36,80,120,52),S(P_L1W,0),S(P_L1S,91),S(P_L1DLY,40),M(P_L1P,71,77),C(C_POLY,2),S(P_PORT,54),S(P_FB,24),DLY(2,100,58,38),REV(2,94,50),EQ(54,66,50),MORPH,END};
OV(F21) = {S(P_M1,127),S(P_V1W,2),S(P_V1EDGE,60),S(P_V2W,4),S(P_M2,60),S(P_V2FIN,69),S(P_NOISE,6),S(P_HPF,46),M(P_CUT,76,94),FENV(78,60,84,60,80),ADSR(66,86,116,80),WOW(60,8,13),VARI(2,40,64,64),DLY(1,96,48,26),REV(3,88,52),EQ(56,66,52),MORPH,END};
OV(F22) = {S(P_V2FIN,74),S(P_M2,90),S(P_V1EDGE,80),S(P_V2EDGE,80),S(P_HPF,50),M(P_CUT,80,96),S(P_RES,18),ADSR(50,84,112,66),S(P_L1S,87),S(P_L1DLY,54),M(P_L1P,68,73),C(C_POLY,1),C(C_LAYER,1),C(C_DET,34),S(P_PORT,38),VARI(2,48,60,50),DLY(5,80,46,28),REV(2,86,44),EQ(54,68,48),MORPH,END};
OV(F23) = {S(P_V1W,1),S(P_V1PW,46),S(P_V1EDGE,54),S(P_V2W,4),S(P_V2PIT,76),S(P_M2,26),S(P_NOISE,8),S(P_FTYP,3),M(P_CUT,72,84),S(P_RES,30),ADSR(70,88,118,84),WOW(64,8,14),S(P_L2S,92),S(P_L2P,60),VARI(1,44,70,64),DLY(2,90,44,24),REV(3,92,54),EQ(60,70,50),MORPH,END};
/* ---- arpeggios: hold a chord */
OV(F24) = {S(P_M1,127),S(P_V2FIN,70),S(P_M2,76),M(P_CUT,62,80),S(P_RES,30),FENV(86,0,60,10,54),ADSR(3,70,30,62),WOW(66,8,14),FLUT(50,80),VARI(1,44,60,56),DLY(5,80,58,42),REV(2,80,34),EQ(66,68,42),ARP(2,5,1,70,0),MORPH,END};
OV(F25) = {S(P_V1W,4),S(P_V2W,4),S(P_V2PIT,88),S(P_FMD,14),S(P_FMS,0),S(P_M2,10),M(P_CUT,92,110),ADSR(1,76,0,72),WOW(60,8,14),VARI(1,40,70,56),DLY(4,80,56,40),REV(1,76,36),EQ(58,68,48),ARP(8,3,0,80,0),MORPH,END};
OV(F26) = {S(P_V1W,1),S(P_V1PW,44),S(P_L1PW,30),S(P_V2W,0),S(P_V2FIN,69),S(P_M2,50),M(P_CUT,66,84),S(P_RES,38),FENV(84,0,54,10,46),ADSR(2,66,20,56),WOW(72,8,13),VARI(2,50,60,60),DLY(5,80,62,44),REV(2,78,32),EQ(64,70,40),ARP(0,6,1,60,0),MORPH,END};
OV(F27) = {S(P_V1W,4),S(P_V2W,1),S(P_V2EDGE,56),S(P_V2PIT,76),S(P_M2,30),M(P_CUT,84,100),FENV(76,0,50,0,50),ADSR(1,72,0,68),WOW(64,9,15),VARI(1,42,64,50),DLY(1,72,64,46),REV(3,84,44),EQ(56,68,50),ARP(4,5,1,60,30),MORPH,END};
OV(F28) = {S(P_M1,127),S(P_V1W,1),S(P_V1PW,64),S(P_V1EDGE,64),S(P_NOISE,3),S(P_HPF,38),M(P_CUT,74,90),FENV(82,0,44,0,40),ADSR(1,60,0,50),WOW(78,11,18),FLUT(80,110),DLY(2,60,50,32),REV(0,70,30),EQ(56,72,40),ARP(7,3,0,50,20),MORPH,END};
OV(F29) = {S(P_M1,127),S(P_V2FIN,71),S(P_M2,80),M(P_CUT,61,81),S(P_RES,44),FENV(88,0,56,0,50),ADSR(2,68,10,58),WOW(62,8,13),VARI(2,46,60,56),DLY(5,80,54,40),REV(2,82,34),EQ(68,68,42),C(C_SEQON,1),C(C_ARPSUB,5),C(C_SEQAMT,40),MORPH,END};
OV(F30) = {S(P_M1,127),S(P_V1W,3),S(P_V2W,4),S(P_V2PIT,76),S(P_M2,44),M(P_CUT,67,85),S(P_RES,26),FENV(82,0,62,10,56),ADSR(2,74,20,66),WOW(68,10,16),FLUT(60,90),VARI(1,38,70,60),DLY(4,80,58,40),REV(2,84,38),EQ(64,70,38),C(C_SEQON,1),C(C_ARPSUB,3),C(C_SEQAMT,30),MORPH,END};
OV(F31) = {S(P_V1W,2),S(P_V2W,1),S(P_V2PIT,52),S(P_V2FIN,66),S(P_M2,60),M(P_CUT,60,78),S(P_RES,28),FENV(80,20,70,30,60),ADSR(12,80,60,72),WOW(56,8,13),VARI(2,44,66,64),DLY(5,80,50,36),REV(2,90,42),EQ(70,66,42),ARP(1,3,1,90,0),MORPH,END};

static const ov_t *const FACT[] = {F00,F01,F02,F03,F04,F05,F06,F07,F08,F09,F10,F11,F12,F13,F14,F15,
                                   F16,F17,F18,F19,F20,F21,F22,F23,F24,F25,F26,F27,F28,F29,F30,F31};
static const char *const FACT_NAME[] = {
    "FADED REEL", "SCHOOLROOM", "OLD NEWSREEL", "PINE VALLEY", "WARPED SPOOL", "LAKE MIST", "SUMMER '74", "SLIDESHOW",
    "SUB & SAW", "RUBBER BAND", "PULSE FLOOR", "DUSTY SUB", "TIN SQUELCH", "SLOW WOBBLE", "LONG GLIDE", "CLAY THUMP",
    "PAPER FLUTE", "KITE STRING", "BREATH GLASS", "THIN LIGHT", "TAPE WHISTLE", "CLOUD PIPE", "SEA GLASS", "FAR VOICES",
    "CAROUSEL", "PLAYGROUND", "CUT GRASS", "BEAD CURTAIN", "WIND-UP TOY", "SCIENCE HOUR", "TEST CARD", "LONG DRIVE"};
static const uint8_t FACT_LV[] = {36,34,56,24,37,54,61,99,118,103,67,94,127,77,122,127,84,93,101,127,79,127,56,109,127,101,67,96,127,127,127,101};   /* evened out by measurement */
#define NFACT (sizeof FACT / sizeof FACT[0])
#undef S
#undef M
#undef C
#undef END
#undef ARP
#undef MORPH

/* the step patterns: 60 = the key held, velocity 0 = a rest. The first is every sound's until you write your own */
static const uint8_t SQ_N[3][16] = {
    {60, 67, 72, 70, 60, 67, 75, 72, 60, 67, 74, 70, 63, 67, 70, 67},
    {60, 72, 67, 75, 74, 67, 70, 62, 60, 72, 67, 79, 77, 70, 74, 67},
    {60, 64, 71, 67, 74, 71, 76, 66, 60, 64, 71, 78, 74, 67, 71, 62}};
static const uint8_t SQ_V[3][16] = {
    {110, 0, 90, 80, 100, 0, 90, 70, 110, 0, 90, 80, 100, 80, 0, 70},
    {110, 80, 0, 100, 80, 90, 0, 70, 105, 80, 0, 100, 85, 0, 90, 70},
    {110, 80, 95, 0, 100, 80, 90, 70, 105, 0, 95, 85, 100, 0, 90, 75}};

static void patch_factory(patch_t *d, uint32_t n)   /* n = NFACT: the INIT sound (an empty user slot) */
{
    const ov_t *o;
    const char *name = n < NFACT ? FACT_NAME[n] : "EMPTY";
    uint32_t i, k, q = n == 29u ? 1u : n == 30u ? 2u : 0u;
    for (i = 0; i < NP; i++) d->s[0][i] = d->s[1][i] = INIT_S[i];
    for (i = 0; i < NC; i++) d->c[i] = INIT_C[i];
    for (i = 0; i < 16u; i++) { d->sn[i] = SQ_N[q][i]; d->sv[i] = SQ_V[q][i]; d->sg[i] = 70; d->sc[i] = (int8_t)((int32_t)(i * 5u % 16u) * 6 - 40); }
    for (k = 0; k < 4u; k++)
        for (i = 0; i < FEN; i++) d->fe[k][i] = 0;
    if (n == 4u)                                /* WARPED SPOOL: a drawn drift of the second oscillator, a slow swell */
        for (i = 0; i < FEN; i++) {
            d->fe[0][i] = (int8_t)((int32_t)((i * 7u + (i / 5u) * 11u) % 13u) - 6);
            d->fe[1][i] = (int8_t)(i < 24u ? (int32_t)i / 2 - 4 : 20 - (int32_t)i / 2);
        }
    if (n < NFACT) {
        for (o = FACT[n]; o->p != NONE; o++)
            if (o->p & COM) d->c[o->p & 0x7Fu] = o->a;
            else { d->s[0][o->p] = o->a; d->s[1][o->p] = o->b; }
        d->s[0][P_LEVEL] = d->s[1][P_LEVEL] = FACT_LV[n];
    }
    for (i = 0; i < NAMELEN && name[i]; i++) d->name[i] = name[i];
    for (; i <= NAMELEN; i++) d->name[i] = 0;
}
