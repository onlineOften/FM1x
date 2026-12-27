/* SPDX-License-Identifier: GPL-3.0-only */
/* FM1x's parameters: what a patch is, what each value means, how the panel shows it. */
#pragma once

/* ---- a scene (two in every patch) */
enum {
    P_V1W, P_V1PW, P_V1EDGE, P_V1PIT, P_V1FIN, P_SYNC, P_SYNP, P_SYNM, P_SYND, P_FMD, P_FMS,
    P_V2W, P_V2PW, P_V2EDGE, P_V2PIT, P_V2FIN,
    P_M1, P_M2, P_RING, P_NOISE, P_FB, P_HPF, P_LEVEL, P_AVEL,
    P_FTYP, P_CUT, P_RES, P_FDEP, P_FKEY, P_FVEL, P_PORT,
    P_FA, P_FD, P_FS, P_FR, P_AA, P_AD, P_AS, P_AR, P_PD, P_PDEP, P_PDST,
    P_L1W, P_L1S, P_L1DLY, P_L1P, P_L1F, P_L1A, P_L1PW, P_L2S, P_L2PW, P_L2P,
    NP
};
/* ---- common to the patch */
enum {
    C_POLY, C_LAYER, C_DET, C_SCENE, C_MORPH,
    C_VT, C_VRATE, C_VDEP, C_VMIX, C_DT, C_DTIME, C_DFB, C_DMIX, C_RT, C_RTIME, C_RMIX, C_EQL, C_EQM, C_EQH,
    C_ARPON, C_ARPT, C_ARPSUB, C_ARPOCT, C_GATE, C_SWING, C_HOLD, C_SEQON, C_SEQLEN, C_SEQLOOP, C_SEQAMT,
    C_FELEN, C_FELOOP, C_FET1, C_FET2, C_FET3, C_FET4,
    NC
};
#define COM 0x80u                               /* a parameter reference: a scene's, or COM | common */
#define NONE 0xFFu
#define FEN 48u                                 /* Free EG: points a track */
#define NAMELEN 12u

typedef struct {
    uint8_t s[2][NP];
    uint8_t c[NC];
    int8_t fe[4][FEN];                          /* Free EG: -64..63 */
    uint8_t sn[16], sv[16], sg[16];             /* sequencer: note (60 = the key held), velocity (0 = rest), gate % */
    int8_t sc[16];                              /* and the control lane (the cutoff), -64..63 */
    char name[NAMELEN + 1u];
} patch_t;

enum { K_NUM, K_BIP, K_ENUM, K_SEMI, K_OCT, K_PCT };
typedef struct { const char *name; uint8_t max, kind; const char *const *en; } pinfo_t;

static const char *const E_WAVE[] = {"SAW", "PULSE", "SAW2", "MIX", "SINE"};
static const char *const E_ONOFF[] = {"OFF", "ON"};
static const char *const E_SYM[] = {"FIXED", "PEG", "FEG", "LFO1", "LFO2"};
static const char *const E_FMS[] = {"VCO2", "SINE", "SUB", "NOISE"};
static const char *const E_FTYP[] = {"LPF24", "LPF18", "LPF12", "BPF", "HPF12", "BEF"};
static const char *const E_PDST[] = {"BOTH", "VCO1", "VCO2"};
static const char *const E_LFO[] = {"SINE", "TRI", "SAW UP", "SAW DN", "SQUARE", "S&H", "S&H SM", "TRI +", "SQU +", "SAW DN+"};
static const char *const E_POLY[] = {"POLY", "MONO", "LEGATO"};
static const char *const E_LAYER[] = {"SINGLE", "UNISON", "DUAL", "SPLIT"};
static const char *const E_SCENE[] = {"SCENE1", "SCENE2", "MORPH"};
static const char *const E_VARI[] = {"OFF", "CHORUS", "ENSEMB", "FLANGE", "PHASER", "ROTARY", "DRIVE", "DISTORT", "WAH"};
static const char *const E_DLY[] = {"STEREO", "CROSS", "TAPE", "T.1/16", "T.1/8", "T.1/8D", "T.1/4"};
static const char *const E_REV[] = {"ROOM", "PLATE", "HALL", "BASIN"};
static const char *const E_ARPT[] = {"UP", "DOWN", "UPDOWN", "DOWNUP", "RANDOM", "ORDER", "CHORD", "PEDAL", "STAIR", "OCTAVE"};
static const char *const E_SUB[] = {"1/4", "1/4T", "1/8D", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
static const uint8_t SUB_TICKS[8] = {24, 16, 18, 12, 8, 6, 4, 3};
static const char *const E_LOOP[] = {"FORWARD", "REVERSE", "ALTERN", "ONCE"};
static const char *const E_FELEN[] = {"1 BEAT", "2 BEAT", "1 BAR", "2 BARS", "4 BARS", "8 BARS"};
static const uint8_t FE_BEATS[6] = {1, 2, 4, 8, 16, 32};

static const pinfo_t PI_S[NP] = {
    {"WAVE", 4, K_ENUM, E_WAVE}, {"WIDTH", 127, K_NUM, 0}, {"EDGE", 127, K_NUM, 0}, {"PITCH", 127, K_SEMI, 0},
    {"FINE", 127, K_BIP, 0}, {"SYNC", 1, K_ENUM, E_ONOFF}, {"RATIO", 60, K_NUM, 0}, {"MODSRC", 4, K_ENUM, E_SYM},
    {"AMOUNT", 127, K_BIP, 0}, {"FM DEP", 127, K_NUM, 0}, {"FM SRC", 3, K_ENUM, E_FMS},
    {"WAVE", 4, K_ENUM, E_WAVE}, {"WIDTH", 127, K_NUM, 0}, {"EDGE", 127, K_NUM, 0}, {"PITCH", 127, K_SEMI, 0},
    {"FINE", 127, K_BIP, 0},
    {"VCO 1", 127, K_NUM, 0}, {"VCO 2", 127, K_NUM, 0}, {"RING", 127, K_NUM, 0}, {"NOISE", 127, K_NUM, 0},
    {"FEEDBK", 127, K_NUM, 0}, {"HPF", 127, K_NUM, 0}, {"LEVEL", 127, K_NUM, 0}, {"VEL", 127, K_NUM, 0},
    {"TYPE", 5, K_ENUM, E_FTYP}, {"CUTOFF", 127, K_NUM, 0}, {"RESO", 127, K_NUM, 0}, {"FEG", 127, K_BIP, 0},
    {"KEYTRK", 127, K_NUM, 0}, {"VEL", 127, K_NUM, 0}, {"PORTA", 127, K_NUM, 0},
    {"ATTACK", 127, K_NUM, 0}, {"DECAY", 127, K_NUM, 0}, {"SUST", 127, K_NUM, 0}, {"REL", 127, K_NUM, 0},
    {"ATTACK", 127, K_NUM, 0}, {"DECAY", 127, K_NUM, 0}, {"SUST", 127, K_NUM, 0}, {"REL", 127, K_NUM, 0},
    {"DECAY", 127, K_NUM, 0}, {"DEPTH", 127, K_BIP, 0}, {"TARGET", 2, K_ENUM, E_PDST},
    {"WAVE", 9, K_ENUM, E_LFO}, {"SPEED", 127, K_NUM, 0}, {"DELAY", 127, K_NUM, 0}, {"PITCH", 127, K_BIP, 0},
    {"FILTER", 127, K_BIP, 0}, {"AMP", 127, K_NUM, 0}, {"PWM", 127, K_NUM, 0},
    {"SPEED", 127, K_NUM, 0}, {"PWM", 127, K_NUM, 0}, {"PITCH", 127, K_NUM, 0},
};
static const pinfo_t PI_C[NC] = {
    {"MODE", 2, K_ENUM, E_POLY}, {"LAYER", 3, K_ENUM, E_LAYER}, {"DETUNE", 127, K_NUM, 0}, {"SCENE", 2, K_ENUM, E_SCENE},
    {"MORPH", 127, K_NUM, 0},
    {"TYPE", 8, K_ENUM, E_VARI}, {"RATE", 127, K_NUM, 0}, {"DEPTH", 127, K_NUM, 0}, {"MIX", 127, K_NUM, 0},
    {"TYPE", 6, K_ENUM, E_DLY}, {"TIME", 127, K_NUM, 0}, {"FEEDBK", 127, K_NUM, 0}, {"MIX", 127, K_NUM, 0},
    {"TYPE", 3, K_ENUM, E_REV}, {"TIME", 127, K_NUM, 0}, {"MIX", 127, K_NUM, 0},
    {"LOW", 127, K_BIP, 0}, {"MID", 127, K_BIP, 0}, {"HIGH", 127, K_BIP, 0},
    {"ARP", 1, K_ENUM, E_ONOFF}, {"PATT", 9, K_ENUM, E_ARPT}, {"RATE", 7, K_ENUM, E_SUB}, {"OCTAVE", 3, K_OCT, 0},
    {"GATE", 200, K_PCT, 0}, {"SWING", 100, K_PCT, 0}, {"HOLD", 1, K_ENUM, E_ONOFF},
    {"SEQ", 1, K_ENUM, E_ONOFF}, {"LENGTH", 15, K_OCT, 0}, {"LOOP", 2, K_ENUM, E_LOOP}, {"TO CUT", 127, K_NUM, 0},
    {"LENGTH", 5, K_ENUM, E_FELEN}, {"LOOP", 3, K_ENUM, E_LOOP},
    {"TRK 1", NP, K_NUM, 0}, {"TRK 2", NP, K_NUM, 0}, {"TRK 3", NP, K_NUM, 0}, {"TRK 4", NP, K_NUM, 0},
};
static const pinfo_t *pinfo(uint32_t ref) { return ref & COM ? &PI_C[(ref & 0x7Fu) % NC] : &PI_S[ref % NP]; }
/* a switch cannot be half way: morphing takes it from the nearer scene */
static int is_switch(uint32_t p) { return PI_S[p].kind == K_ENUM; }

static const uint8_t INIT_S[NP] = {
    0, 64, 127, 64, 64, 0, 12, 0, 64, 0, 0,
    0, 64, 127, 64, 68,
    100, 0, 0, 0, 0, 0, 100, 40,
    0, 90, 20, 64, 40, 0, 0,
    0, 60, 0, 40, 2, 70, 110, 38, 50, 64, 0,
    0, 78, 0, 64, 64, 0, 0, 50, 0, 0,
};
static const uint8_t INIT_C[NC] = {
    0, 0, 40, 0, 0, 0, 50, 64, 64, 0, 70, 50, 0, 2, 70, 20, 64, 64, 64,
    0, 0, 5, 0, 60, 0, 0, 0, 15, 0, 0,
    2, 3, NP, NP, NP, NP,                       /* (a track on NP: off) */
};
