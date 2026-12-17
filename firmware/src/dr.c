/* SPDX-License-Identifier: GPL-3.0-only
 * Double Rainbow (joshbartlettband-web/Double-Rainbow), built on Melodee. Double Rainbow's own code lives here, kept
 * in as few files as possible so Melodee's updates merge easily (DOUBLE-RAINBOW.md).
 *
 * The startup screen: a double moonbow over dark hills, drawn from (x, y) in two canvas strips (no picture stored).
 * True to the real thing: the bows' centre is below the horizon (the point opposite the moon, which is behind you,
 * so no moon in the sky); the primary bow is red outside, violet inside; the secondary, wider and fainter, has its
 * colours the other way round; the sky is a little brighter inside the primary and darker between the two
 * (Alexander's band). Pixel-art finish: ordered dither between the sky's steps. */

#define DR_RGB(r, g, b) RGB(r, g, b)
/* Double Rainbow's state lives in the pool (app.ld: the same on-chip RAM, zeroed at boot like .bss), not in .bss:
 * .bss is Melodee's, 96 KB and nearly full; the pool has room */
#define DR_POOL __attribute__((section(".pool")))

/* the bows: centre (DR_CX, DR_CY), each band 2 px wide; radii outward (primary violet .. red, secondary red .. violet) */
#define DR_CX 120
#define DR_CY 212
#define DR_R1 100                 /* the primary's inner edge (violet) */
#define DR_R2 132                 /* the secondary's inner edge (red) */
#define DR_BAND 2
#define DR_HORIZON 152            /* the hills rise above this; the title sits on the flat ground below */
#define DR_GROUND DR_RGB(18, 11, 28)

static const uint8_t DR_BOW[6][3] = {      /* violet, blue, green, yellow, orange, red: inside to outside */
    {160, 112, 230}, {100, 150, 236}, {120, 206, 140}, {240, 214, 120}, {240, 160, 96}, {232, 96, 104},
};
static const uint8_t DR_BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

static uint32_t dr_hash(uint32_t x, uint32_t y)
{
    uint32_t h = x * 374761393u + y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

/* the hills' top edge at column x: two slow waves, never below DR_HORIZON - 2 (the title's ground stays flat) */
static int32_t dr_hill(int32_t x)
{
    static const int8_t SIN[32] = {0, 2, 3, 5, 6, 7, 8, 8, 8, 8, 8, 7, 6, 5, 3, 2,
                                   0, -2, -3, -5, -6, -7, -8, -8, -8, -8, -8, -7, -6, -5, -3, -2};   /* 8 sin */
    int32_t t = DR_HORIZON - 12 + SIN[(x * 32 / 150) & 31] + SIN[((x + 37) * 32 / 70) & 31] / 2;
    return t > DR_HORIZON - 2 ? DR_HORIZON - 2 : t;
}

static uint16_t dr_mix(const uint8_t *a, uint32_t r, uint32_t g, uint32_t b, uint32_t pct)   /* a over (r g b) */
{
    return DR_RGB((a[0] * pct + r * (100u - pct)) / 100u, (a[1] * pct + g * (100u - pct)) / 100u,
                  (a[2] * pct + b * (100u - pct)) / 100u);
}

static uint16_t dr_pixel(int32_t x, int32_t y)
{
    int32_t dx = x - DR_CX, dy = y - DR_CY, d2 = dx * dx + dy * dy, top = dr_hill(x);
    uint32_t r, g, b, step, t;
    if (y > top) {                                       /* the hills: a moonlit rim, then dark */
        if (y == top + 1)
            return DR_RGB(58, 38, 78);
        if (y > top + 1 && y < DR_HORIZON + 4 && dr_hash((uint32_t)x, (uint32_t)y) % 97u == 0u)
            return DR_RGB(255, 214, 110);                /* a firefly */
        return DR_GROUND;
    }
    /* the sky: 12 steps from deep indigo (top) to plum (horizon), dithered between them */
    t = (uint32_t)(y * 12 * 16 / DR_HORIZON);
    step = t / 16u + ((t & 15u) > DR_BAYER[y & 3][x & 3] ? 1u : 0u);
    r = 14u + step * 3u;
    g = 10u + step * 14u / 10u;
    b = 32u + step * 36u / 10u;
    if (d2 < DR_R1 * DR_R1) {                            /* brighter inside the primary bow */
        r += 6u; g += 5u; b += 8u;
    } else if (d2 >= (DR_R1 + 6 * DR_BAND) * (DR_R1 + 6 * DR_BAND) && d2 < DR_R2 * DR_R2) {
        r -= r > 20u ? 5u : 0u; g -= g > 14u ? 4u : 0u; b -= 6u;    /* Alexander's dark band */
    }
    {
        int32_t k;
        for (k = 0; k < 6; k++) {                        /* the primary: violet (inner) .. red (outer) */
            int32_t a = DR_R1 + k * DR_BAND, z = a + DR_BAND;
            if (d2 >= a * a && d2 < z * z)
                return dr_mix(DR_BOW[k], r, g, b, 78u);
        }
        for (k = 0; k < 6; k++) {                        /* the secondary: red (inner) .. violet (outer), fainter */
            int32_t a = DR_R2 + k * DR_BAND, z = a + DR_BAND;
            if (d2 >= a * a && d2 < z * z)
                return dr_mix(DR_BOW[5 - k], r, g, b, 42u);
        }
    }
    {                                                    /* stars, sparser near the horizon and on the bows' glow */
        uint32_t h = dr_hash((uint32_t)x, (uint32_t)y);
        if (h % (240u + (uint32_t)y * 4u) == 0u)
            return (h >> 9) & 1u ? DR_RGB(243, 233, 198) : DR_RGB(150, 136, 180);
    }
    return DR_RGB(r, g, b);
}

#include "dr_name.c"                     /* the kid's name: kept in the settings (also editor.c's NAME) */
static const aafont_t *dr_name_font(const char *s)   /* the big letters when the name fits */
{
    return text_w(&AF_L, s) <= 224 ? &AF_L : &AF_M;
}

/* the startup screen (main.c, in place of Melodee's), drawn once in two strips; a kept name is greeted in the sky */
static void dr_splash(void)
{
    uint32_t half, x, y;
    char name[DR_NAME_MAX + 1];
    uint32_t named = dr_name_load(name);
    for (half = 0; half < 2u; half++) {
        uint32_t y0 = half * 120u;
        cv_begin(240, 120, DR_GROUND);
        for (y = 0; y < 120u; y++)
            for (x = 0; x < 240u; x++)
                cv_px[y * 240u + x] = swap16(dr_pixel((int32_t)x, (int32_t)(y0 + y)));
        if (!half && named) {                            /* HELLO, and the name under it, over the bows */
            const aafont_t *f = dr_name_font(name);
            cv_text(120 - text_w(&AF_M, "HELLO") / 2, 14, &AF_M, "HELLO", DR_RGB(63, 224, 197));
            cv_text(120 - text_w(f, name) / 2, 36, f, name, DR_RGB(255, 205, 96));
        }
        if (half) {                                      /* the title on the flat ground (rows 152..239) */
            cv_text_c(120, 156 - 120, &AF_L, "DOUBLE", DR_RGB(255, 205, 96), DR_GROUND);
            cv_text_c(120, 186 - 120, &AF_L, "RAINBOW", DR_RGB(255, 205, 96), DR_GROUND);
            cv_text_c(120, 221 - 120, &AF_S, "BUILT ON MELODEE", DR_RGB(156, 140, 180), DR_GROUND);
        }
        cv_blit(0, y0);
    }
    lcd_sync();
}

/* ------------------------------------------------------------------ the cast --- */
/* A character is an engine and a sound, four named knobs (macros) that each move up to three real settings,
 * a name, the engine's tag and a line of personality. A knob runs 0..100; each of its routes maps that linearly
 * from lo to hi onto a Prophet program field (DR_P5) or a track parameter (DR_TP, t->p[]). "under" is what EDIT
 * held shows ("what the knobs move"): one or two lines, split at '|', each at most 51 px of AF_S (dr_text_check). */
#define ENGI_NOISE 11u                       /* engines.c ENGINES[] */
#define ENGI_PHASE 2u
#define ENGI_LOFI 3u
#define ENGI_VOICE 5u
#define ENGI_ANALOG 0u
enum { DR_NONE, DR_P5, DR_TP, DR_PRESET, DR_CORE };   /* DR_PRESET: the knob picks the engine's preset (lo .. hi), a step
                                                         * a detent; DR_CORE: a parameter of track 3, the core (DR_CORES) */
typedef struct { uint8_t kind, id; int16_t lo, hi; } dr_route_t;
typedef struct { const char *name, *under; uint8_t def; dr_route_t r[3]; } dr_macro_t;
typedef struct {
    const char *name, *tag, *line;
    uint8_t engine, preset;                  /* the engine, and the preset the sound starts from */
    int8_t e[8];                             /* P_E0..P_E7 (DR_E_KEEP: the preset's) */
    uint8_t env[4];                          /* ATK DEC SUS REL (0, 0, 0, 0: the preset's) */
    uint8_t level, chor, rev;                /* P_LEVEL (half dB steps), the chorus and reverb sends */
    dr_macro_t m[4];
    uint8_t glow[3];                         /* the horizon's colour while it sounds (0, 0, 0: the moonbow's bands) */
} dr_char_t;
#define DR_E_KEEP {-128, -128, -128, -128, -128, -128, -128, -128}
#define DR_NCHAR 37u
#define DR_ECHO 14u                          /* (her ECHO knob is code: dr_frame schedules the repeats) */

/* VESPER: our own Prophet program, a warm pad that opens slowly. Saw A and saw + pulse B a little apart, the SSI
 * filter (the older one, saturating sooner: the warmth), half key tracking, velocity on the filter and the
 * amplifier, a slow triangle LFO on both oscillators' pitch (its amount: DRIFT). The knobs set the rest. */
static void dr_vesper_program(p5_patch_t *p)
{
    static const uint8_t F[][2] = {
        {P5_FREQ_A, 24}, {P5_FREQ_B, 24}, {P5_FINE_B, 18}, {P5_SAW_A, 1}, {P5_SAW_B, 1}, {P5_PULSE_B, 1},
        {P5_PW_A, 64}, {P5_PW_B, 76}, {P5_KEY_B, 1}, {P5_LEVEL_A, 120}, {P5_LEVEL_B, 104}, {P5_NOISE, 6},
        {P5_CUTOFF, 70}, {P5_RESONANCE, 20}, {P5_KEY_FILTER, 1}, {P5_FILTER_REV, 0},
        {P5_LFO_RATE, 66}, {P5_LFO_TRI, 1}, {P5_WHEEL_FREQ_A, 1}, {P5_WHEEL_FREQ_B, 1},
        {P5_VEL_FILTER, 1}, {P5_VEL_AMP, 1}, {P5_ENV_FILTER, 40},
        {P5_ATTACK_FILTER, 40}, {P5_DECAY_FILTER, 74}, {P5_SUSTAIN_FILTER, 62}, {P5_RELEASE_FILTER, 84},
        {P5_ATTACK_AMP, 36}, {P5_DECAY_AMP, 100}, {P5_SUSTAIN_AMP, 118}, {P5_RELEASE_AMP, 88},
        {P5_RELEASE_ON, 1}, {P5_UNISON_COUNT, 5}, {P5_BEND, 2},
    };
    uint32_t i;
    p5_patch_init(p);
    p->raw[P5_LEVEL_A] = 0;                  /* (p5_patch_init's defaults, then ours) */
    p->raw[P5_CUTOFF] = 0;
    for (i = 0; i < NELEM(F); i++)
        p->raw[F[i][0]] = F[i][1];
    memset(p->raw + P5_NAME, ' ', P5_NAME_LEN);
    memcpy(p->raw + P5_NAME, "VESPER", 6);
}

static const dr_char_t DR_CAST[DR_NCHAR] = {
    {"VESPER", "PROPHET", "Every note is her final scene.", ENGI_PROPHET, 0, DR_E_KEEP, {0, 0, 0, 0}, 101, 22, 40, {
        {"GLOW", "CUTOFF", 55, {{DR_P5, P5_CUTOFF, 30, 108}}},
        {"BITE", "RESO|ENV AMT", 30, {{DR_P5, P5_RESONANCE, 4, 78}, {DR_P5, P5_ENV_FILTER, 12, 92}}},
        {"BLOOM", "ATTACK|RELEASE", 35, {{DR_P5, P5_ATTACK_AMP, 4, 96}, {DR_P5, P5_ATTACK_FILTER, 10, 100},
                                           {DR_P5, P5_RELEASE_AMP, 55, 118}}},
        {"DRIFT", "VINTAGE|VIBRATO", 30, {{DR_P5, P5_VINTAGE, 0, 120}, {DR_P5, P5_LFO_INITIAL, 0, 30},
                                            {DR_P5, P5_FINE_B, 6, 48}}},
    }, {255, 170, 80}},                                         /* her lantern eyes */
    /* SHARD: Melodee's own FM6 BELL (tools/gen_fm6_patches.py; of its eight voices the one the ratio and level move
     * furthest), through the engine's four macros: low SHINE is a soft glassy piano, high a cutting bell */
    {"SHARD", "FM6", "Sharp, clear, honest to a fault.", ENGI_FM6, 1, DR_E_KEEP, {0, 0, 0, 0}, 112, 26, 46, {
        {"SHINE", "MOD|LEVEL", 45, {{DR_TP, P_E0 + 2, -44, 18}}},
        {"METAL", "MOD|RATIO", 25, {{DR_TP, P_E0 + 3, -4, 12}}},
        {"RING", "MOD|DECAY", 60, {{DR_TP, P_E0 + 4, -40, 60}}},
        {"TWIST", "DETUNE", 15, {{DR_TP, P_E0 + 6, 0, 110}}},
    }, {0, 0, 0}},                                              /* his prism: the bands */
    /* SQUALL: NOISE's META source: a 127-step register sequence once per period of the key, an airy storm-hiss
     * that still carries the tune (measured: 76 % of its energy on the note's harmonics, against 20 % for filtered
     * white noise, which never sings), through a low-pass that follows the key. GUST swells it with the LFO (the
     * drift would wander the pitch), HOWL shortens the sequence from hiss to a buzzing howl, RUMBLE darkens it,
     * SPARK drives the track's distortion (META's last value would shift the pitch). {MODE, COLR, FREQ, RES, TRK,
     * LEN, DRFT, CLK} */
    {"SQUALL", "NOISE", "Escaped from a jar. Still mad.", ENGI_NOISE, 0, {3 /* META */, 64, 60, 40, 127, 0, 0, 0},
     {40, 90, 110, 80}, 108, 0, 60, {
        {"GUST", "LFO|TO LEVEL", 35, {{DR_TP, P_LD_AMP, 0, 100}, {DR_TP, P_LRATE, 30, 72}}},
        {"HOWL", "SEQ|LENGTH", 20, {{DR_TP, P_E0 + 5, 0, 112}}},
        {"RUMBLE", "FREQ|COLOR", 35, {{DR_TP, P_E0 + 2, 84, 30}, {DR_TP, P_E0 + 1, 40, 112}}},
        {"SPARK", "DIST", 10, {{DR_TP, P_DIST, 0, 90}}},
    }, {255, 226, 110}},                                        /* his bolt */
    /* WICK: VOICE (formants: a buzz shaped into vowels), from its CHOIR AAH, quicker to speak and a little
     * breathy. VOWEL walks AH .. OO, TALK has her move between two vowels by herself, TREMBLE is her nerves
     * (vibrato, a step of the LFO's pitch depth is about 19 cents, and tremolo). {VOWL VOWL2 TALK SHIFT | BUZZ BRTH Q RAND} */
    {"WICK", "VOICE", "Sings when nervous. So, always.", ENGI_VOICE, 0, {-128, -128, -128, 0, 52, -128, 70, 6},
     {14, 90, 112, 70}, 96, 24, 50, {
        {"VOWEL", "AH|TO OO", 20, {{DR_TP, P_E0, 0, 127}}},
        {"TALK", "MORPH|VOWEL 2", 0, {{DR_TP, P_E0 + 2, 0, 96}, {DR_TP, P_E0 + 1, 40, 120}}},
        {"BREATH", "BREATH", 20, {{DR_TP, P_E0 + 5, 4, 110}}},
        {"TREMBLE", "VIBRATO|SHAKE", 30, {{DR_TP, P_LD_PIT, 0, 2}, {DR_TP, P_LD_AMP, 0, 46}, {DR_TP, P_LRATE, 58, 84}}},
    }, {255, 214, 140}},                                        /* her flame */
    /* TOCK: the DRUM engine's 808 kit (the keys are the kit, General MIDI: the first C the kick, D the snare,
     * F# the closed hat, A# the open one). {KIT TUNE TONE DECY | SNAP ACC KICK DRV} */
    {"TOCK", "DRUM", "Keeps time. Keeps grudges.", ENGI_DRUM, 0, DR_E_KEEP, {0, 0, 0, 0}, 108, 0, 16, {
        {"TUNE", "TUNE", 50, {{DR_TP, P_E0 + 1, 30, 100}}},
        {"BOOM", "DECAY", 44, {{DR_TP, P_E0 + 3, 20, 120}}},
        {"SNAP", "SNAP|TONE", 50, {{DR_TP, P_E0 + 4, 20, 120}, {DR_TP, P_E0 + 2, 40, 100}}},
        {"GRIT", "DRIVE", 0, {{DR_TP, P_E0 + 7, 0, 100}}},
    }, {63, 224, 197}},                                         /* his clock face */
    /* MOTE: LOFI's PULSE LD, an old game console's square wave. DUTY thins the pulse, SHAPE changes the wave
     * (pulse, triangle, saw),
     * ZAP sweeps each note's pitch, CHIRP turns a held key into an arpeggio (off, octaves, major, minor).
     * {CHIP WAVE DUTY CRSH | SWP VIB ARP TONE} */
    {"MOTE", "LOFI", "Small. Loud. Probably your fault.", ENGI_LOFI, 0, DR_E_KEEP, {0, 0, 0, 0}, 100, 0, 24, {
        {"DUTY", "PULSE|WIDTH", 50, {{DR_TP, P_E0 + 2, 64, 8}}},
        {"SHAPE", "WAVE|SHAPE", 0, {{DR_TP, P_E0 + 1, 0, 2}}},
        {"ZAP", "PITCH|SWEEP", 0, {{DR_TP, P_E0 + 4, 0, 80}}},
        {"CHIRP", "ARP", 0, {{DR_TP, P_E0 + 6, 0, 3}}},
    }, {255, 120, 120}},                                        /* his grin */
    /* MURK: PHASE, Casio's phase distortion (the CZ-1 engine plays whole tones and has no settings to turn), from
     * its STRING: a sine read unevenly bends into brighter waves. BEND is how far (DCW), SWELL how much each note's
     * bend rises and falls, TIDE steps through the eight waves (SAW SQR PLS DSIN SPLS, then the
     * CZ's watery resonant three: RSAW RTRI RTRP), DEPTH the sub below.
     * {WAVE WAVE2 DCW ENV | DTN LINE SUB EG} */
    {"MURK", "PHASE", "Bends the light. Bends the rules.", ENGI_PHASE, 2, DR_E_KEEP, {60, 96, 104, 90}, 96, 40, 70, {
        {"BEND", "DCW", 40, {{DR_TP, P_E0 + 2, 16, 116}}},
        {"SWELL", "DCW|ENV", 40, {{DR_TP, P_E0 + 3, 0, 127}}},
        {"TIDE", "WAVE|SHAPE", 70, {{DR_TP, P_E0, 0, 7}}},
        {"DEPTH", "SUB", 20, {{DR_TP, P_E0 + 6, 0, 110}}},
    }, {110, 230, 214}},                                        /* her glow */
    /* BOG: ANALOG's ACID, the TB-303's squelch: one saw, a resonant low-pass and a short envelope sweeping it, mono
     * with a slide. SQUISH is the cutoff, GOO the resonance, GULP how far and how long the envelope sweeps it, GRIT
     * the drive. {WAVE DTN MIX NOIS | CUT RES DRV KTR} */
    {"BOG", "ANALOG", "Squelch is a love language.", ENGI_ANALOG, 4, DR_E_KEEP, {0, 0, 0, 0}, 116, 0, 18, {
        {"SQUISH", "CUTOFF", 40, {{DR_TP, P_E0 + 4, 16, 100}}},
        {"GOO", "RESO", 60, {{DR_TP, P_E0 + 5, 40, 125}}},
        {"GULP", "ENV AMT|DECAY", 50, {{DR_TP, P_ED_FLT, 18, 63}, {DR_TP, P_DEC, 34, 99}}},   /* the squelch: 30 % slower, deeper */
        {"GRIT", "DRIVE", 20, {{DR_TP, P_E0 + 6, 0, 110}}},
    }, {170, 240, 90}},                                         /* his throat */
    /* HUSH: ANALOG's PWM STR, a string machine: a pulse whose width sweeps, a second one detuned against it, a
     * gentle filter. DUSK darkens, FLUTTER detunes, HOLLOW mixes the two, WINGS is how slowly she arrives and
     * leaves. */
    {"HUSH", "ANALOG", "Writes everything down. Says nothing.", ENGI_ANALOG, 3, DR_E_KEEP, {0, 0, 0, 0}, 100, 50, 64, {
        {"DUSK", "CUTOFF", 56, {{DR_TP, P_E0 + 4, 30, 110}}},
        {"FLUTTER", "DETUNE", 14, {{DR_TP, P_E0 + 1, 0, 60}}},
        {"HOLLOW", "OSC MIX", 30, {{DR_TP, P_E0 + 2, 0, 127}}},
        {"WINGS", "ATTACK|RELEASE", 50, {{DR_TP, P_ATK, 4, 110}, {DR_TP, P_REL, 40, 118}}},
    }, {214, 196, 240}},                                        /* her ink */
    /* TUMBLER: FM6's DX TINE, the DX7's electric piano (the sound of a thousand 80s ballads). BARK is the tine's
     * modulator level (soft to barking), CLANG the modulator's ratio (a bell, then a gong), RING the modulator's decay, SHEEN the chorus every
     * electric piano of the time went through. {ALG FB MLVL MRAT | MEG VMOD DTUN -} */
    {"TUMBLER", "FM6", "Opens anything. Asks no one.", ENGI_FM6, 8, DR_E_KEEP, {0, 0, 0, 0}, 106, 40, 40, {
        {"BARK", "MOD|LEVEL", 50, {{DR_TP, P_E0 + 2, -40, 40}}},
        {"CLANG", "MOD|RATIO", 26, {{DR_TP, P_E0 + 3, -2, 6}}},
        {"RING", "MOD|DECAY", 50, {{DR_TP, P_E0 + 4, -40, 40}}},
        {"SHEEN", "CHORUS", 40, {{DR_TP, P_CHOR, 0, 110}}},
    }, {230, 190, 90}},                                         /* his brass */
    /* GLINT: the CZ-1 and Double Rainbow's own 16 tones for it (tools/own_sounds.py; the engine has no settings
     * to turn, a tone is all of it). TONE picks one (its name on the line), the rest are the track's effects:
     * SHINE the chorus, GRIT the distortion, SPACE the reverb. */
    {"GLINT", "CZ-1", "Takes the best part of everything.", ENGI_CZ, 1, DR_E_KEEP, {0, 0, 0, 0}, 94, 30, 40, {
        {"TONE", "CZ-1|TONES", 1, {{DR_PRESET, 0, 1, 16}}},
        {"SHINE", "CHORUS", 28, {{DR_TP, P_CHOR, 0, 110}}},
        {"GRIT", "DIST", 0, {{DR_TP, P_DIST, 0, 80}}},
        {"SPACE", "REVERB", 36, {{DR_TP, P_REV, 0, 110}}},
    }, {120, 200, 230}},                                        /* her sheen */
    /* HERMIT: his own brass (tools/own_sounds.py, PROPHET program 2), two saws through the filter, the envelope
     * opening it like a breath. The knobs start where the program has them: BLARE the cutoff, BITE the envelope
     * amount, SWELL the filter's attack, GROWL the resonance and the vintage drift. */
    {"HERMIT", "PROPHET", "Lives in a horn. Plays it, too.", ENGI_PROPHET, 2, DR_E_KEEP, {0, 0, 0, 0}, 116, 20, 36, {
        {"BLARE", "CUTOFF", 26, {{DR_P5, P5_CUTOFF, 10, 88}}},
        {"BITE", "ENV AMT", 68, {{DR_P5, P5_ENV_FILTER, 40, 127}}},
        {"SWELL", "ATTACK", 34, {{DR_P5, P5_ATTACK_FILTER, 0, 100}, {DR_P5, P5_ATTACK_AMP, 0, 50}}},
        {"GROWL", "RESO|VINTAGE", 10, {{DR_P5, P5_RESONANCE, 0, 90}, {DR_P5, P5_VINTAGE, 40, 127}}},
    }, {255, 150, 90}},                                         /* his claws */
    /* BURROW: ANALOG's SUB BASS on a saw, mono, with a slide: the note under the note. DEEP darkens it, THUMP
     * gives each note a soft filter kick, GROWL the drive, DIG how slowly he slides from one held note to the next
     * (Melodee's glide). {WAVE DTN MIX NOIS | CUT RES DRV KTR} */
    {"BURROW", "ANALOG", "Digs where the low notes go.", ENGI_ANALOG, 7, {0, -128, -128, -128, 40, 10, 20, -128},
     {0, 0, 0, 0}, 99, 0, 12, {
        {"DEEP", "DARKER", 40, {{DR_TP, P_E0 + 4, 90, 20}}},
        {"THUMP", "ENV AMT|DECAY", 30, {{DR_TP, P_ED_FLT, 0, 50}, {DR_TP, P_DEC, 40, 72}}},
        {"GROWL", "DRIVE", 15, {{DR_TP, P_E0 + 6, 0, 100}}},
        {"DIG", "SLIDE", 0, {{DR_TP, P_GLIDE, 0, 70}}},
    }, {248, 176, 72}},                                         /* his lantern */
    /* PIP: FM6's MARIMBA (Melodee's own: the DX7's rang out too fast to hear over the others): a struck bar. KNOCK is the mallet (the modulator's level: the tap's
     * brightness), WOOD the bar (the modulator's ratio), RING how long the tap rings, ROOM the reverb. */
    {"PIP", "FM6", "Taps everything twice.", ENGI_FM6, 5, DR_E_KEEP, {0, 0, 0, 0}, 127, 10, 34, {
        {"KNOCK", "MOD|LEVEL", 50, {{DR_TP, P_E0 + 2, -40, 40}}},
        {"WOOD", "MOD|RATIO", 25, {{DR_TP, P_E0 + 3, -2, 6}}},
        {"RING", "MOD|DECAY", 85, {{DR_TP, P_E0 + 4, -40, 40}}},
        {"ROOM", "REVERB", 30, {{DR_TP, P_REV, 0, 110}}},
    }, {217, 55, 48}},                                          /* his crest */
    /* ECHO: VOICE's WHISPER, given more buzz so it holds a tune: a breathy choir that is mostly fog. VOWEL shapes
     * it, WHISPER trades the buzz for breath, ECHO brings each note back softer a moment later (code: dr_echo, Melodee
     * has no delay), FADE is how slowly a note leaves. {VOWEL VOWL2 TALK SHIFT | BUZZ BREATH Q RAND} */
    {"ECHO", "VOICE", "Says what you said. Later.", ENGI_VOICE, 3, {10, -128, 0, -128, 80, 40, 70, -128},
     {40, 90, 110, 80}, 90, 30, 70, {
        {"VOWEL", "AH|TO OO", 15, {{DR_TP, P_E0, 0, 127}}},
        {"WHISPER", "MORE|BREATH", 30, {{DR_TP, P_E0 + 5, 10, 120}, {DR_TP, P_E0 + 4, 100, 30}}},
        {"ECHO", "REPEATS", 40, {{DR_NONE, 0, 0, 0}}},
        {"FADE", "RELEASE", 50, {{DR_TP, P_REL, 30, 120}}},
    }, {205, 235, 225}},                                        /* her eyes */
    /* FORK: FM6's TUBULAR, a struck bar that rings: nearly a pure tone. PURITY is how few harmonics ride on it (the
     * modulator's level, turned down), RING how long it sings, DRIFT how far its tuning wanders (two forks a little
     * apart beat against each other), CLANG the strike (the modulator's ratio). */
    {"FORK", "FM6", "A, and nothing else.", ENGI_FM6, 23, DR_E_KEEP, {0, 0, 0, 0}, 106, 20, 50, {
        {"PURITY", "MOD|LEVEL", 40, {{DR_TP, P_E0 + 2, 30, -44}}},
        {"RING", "RELEASE", 50, {{DR_TP, P_REL, 30, 127}}},
        {"DRIFT", "DETUNE", 0, {{DR_TP, P_E0 + 6, 0, 110}}},
        {"CLANG", "MOD|RATIO", 25, {{DR_TP, P_E0 + 3, -4, 8}}},
    }, {106, 229, 225}},                                        /* his eyes */
    /* ANTS: ANALOG's STRINGS, a section of many that nearly agree. COLONY is the chorus, SWARM how far apart the
     * voices are tuned, MARCH their shared vibrato, HUM how bright the whole choir sounds. */
    {"ANTS", "ANALOG", "We are one. We are many.", ENGI_ANALOG, 11, DR_E_KEEP, {0, 0, 0, 0}, 98, 90, 40, {
        {"COLONY", "CHORUS", 70, {{DR_TP, P_CHOR, 10, 110}}},
        {"SWARM", "DETUNE", 40, {{DR_TP, P_E0 + 1, 5, 110}}},
        {"MARCH", "VIBRATO", 20, {{DR_TP, P_LD_PIT, 0, 2}, {DR_TP, P_LRATE, 40, 84}}},
        {"HUM", "CUTOFF", 56, {{DR_TP, P_E0 + 4, 30, 110}}},
    }, {0, 0, 0}},                                              /* (the moonbow: no light of their own) */
    /* RABBIT: FM6's GLASS PAD, a warm bed with a thin bell of metal on top. WARM is how plain the bell is (the
     * modulator's ratio, low), SHEEN how much metal rings (its level), BLOOM how slowly it arrives and leaves, MOON
     * the reverb. */
    {"RABBIT", "FM6", "Warm. Mostly.", ENGI_FM6, 16, DR_E_KEEP, {0, 0, 0, 0}, 118, 40, 60, {
        {"WARM", "MOD|RATIO", 50, {{DR_TP, P_E0 + 3, 8, -3}}},
        {"SHEEN", "MOD|LEVEL", 46, {{DR_TP, P_E0 + 2, -44, 30}}},
        {"BLOOM", "ATTACK|RELEASE", 40, {{DR_TP, P_ATK, 10, 110}, {DR_TP, P_REL, 40, 120}}},
        {"MOON", "REVERB", 50, {{DR_TP, P_REV, 0, 110}}},
    }, {219, 221, 236}},                                        /* her charm */
    /* TOP: PHASE's ORGAN, a tone with no decay at all (full sustain, a long release): it never stops. SPIN is the
     * wobble's speed, LEAN how far it leans each way, WHIRR how bright it spins, REV how slowly it gets going. */
    {"TOP", "PHASE", "Cannot stop. Tried.", ENGI_PHASE, 1, DR_E_KEEP, {0, 127, 127, 100}, 80, 40, 50, {
        {"SPIN", "LFO|SPEED", 40, {{DR_TP, P_LRATE, 20, 100}}},
        {"LEAN", "LFO|PITCH", 25, {{DR_TP, P_LD_PIT, 0, 3}}},
        {"WHIRR", "DCW", 40, {{DR_TP, P_E0 + 2, 10, 110}}},
        {"REV", "ATTACK", 0, {{DR_TP, P_ATK, 0, 100}}},
    }, {192, 88, 64}},                                          /* his bands */
    /* CAIRN: NOISE's DUST, the impulses only, through a resonant filter that follows the key: each key is a stone
     * struck, pitched. Under it, on track 3, his core (DR_CORES): a kalimba, the stones' ring. CLACK is
     * the stones' pitch (the filter), SCATTER how many fall, ROLL how long each rings, CORE how loud the ring is. */
    {"CAIRN", "NOISE", "Balanced. Don't breathe.", ENGI_NOISE, 1, {1, 40, 70, 66, 127, 105, 0, 16},
     {0, 80, 60, 50}, 127, 0, 30, {
        {"CLACK", "FREQ", 50, {{DR_TP, P_E0 + 2, 40, 110}}},
        {"SCATTER", "DENSITY", 70, {{DR_TP, P_E0 + 5, 20, 127}}},
        {"ROLL", "DECAY", 60, {{DR_TP, P_DEC, 20, 100}}},
        {"CORE", "TRACK 3|LEVEL", 70, {{DR_CORE, P_LEVEL, 40, 127}}},
    }, {107, 134, 43}},                                         /* his moss */
    /* STRAY: FM6's SYNC LEAD, a bright lead that carries a tune: the voice a toy hero would have. HEROIC is how much
     * the wave is bent (the modulator's level), PLASTIC how hollow it rings (the ratio), CAPE the vibrato, SEARCH how
     * far each note slides up into place (Melodee's glide). */
    {"STRAY", "FM6", "Looking for where he goes.", ENGI_FM6, 17, DR_E_KEEP, {0, 0, 0, 0}, 118, 20, 30, {
        {"HEROIC", "MOD|LEVEL", 46, {{DR_TP, P_E0 + 2, -30, 40}}},
        {"PLASTIC", "MOD|RATIO", 25, {{DR_TP, P_E0 + 3, -4, 8}}},
        {"CAPE", "VIBRATO", 20, {{DR_TP, P_LD_PIT, 0, 3}, {DR_TP, P_LRATE, 50, 84}}},
        {"SEARCH", "SLIDE", 0, {{DR_TP, P_GLIDE, 0, 60}}},
    }, {0, 0, 0}},                                              /* (plastic: no light) */
    /* TUPPENCE: ANALOG's SAW LEAD with a slow, soft start: a bow drawn across a string. BOW is how slowly the note
     * speaks, SCRAPE how much the bow bites (the filter's resonance), SWAY the vibrato, BODY the cello's wood (the
     * cutoff). */
    {"TUPPENCE", "ANALOG", "Plays what she can reach.", ENGI_ANALOG, 0, DR_E_KEEP, {40, 90, 115, 60}, 100, 30, 50, {
        {"BOW", "ATTACK", 40, {{DR_TP, P_ATK, 0, 90}}},
        {"SCRAPE", "RESO", 30, {{DR_TP, P_E0 + 5, 5, 100}}},
        {"SWAY", "VIBRATO", 30, {{DR_TP, P_LD_PIT, 0, 2}, {DR_TP, P_LRATE, 50, 80}}},
        {"BODY", "CUTOFF", 56, {{DR_TP, P_E0 + 4, 30, 110}}},
    }, {0, 0, 0}},
    /* GLOAM: the Keeper's logbook, with a castle growing out of its pages. FM6's BELLS, a tower's bells. CREAK is a slow wobble, TOLL how hard the bells are struck (the modulator's
     * level), TOWER how many are stacked (detune), MIST the reverb. */
    {"GLOAM", "FM6", "The Keeper's log. It writes back.", ENGI_FM6, 11, DR_E_KEEP, {0, 0, 0, 0}, 104, 30, 70, {
        {"CREAK", "LFO|PITCH", 20, {{DR_TP, P_LD_PIT, 0, 3}, {DR_TP, P_LRATE, 10, 40}}},
        {"TOLL", "MOD|LEVEL", 40, {{DR_TP, P_E0 + 2, -40, 40}}},
        {"TOWER", "DETUNE", 20, {{DR_TP, P_E0 + 6, 0, 110}}},
        {"MIST", "REVERB", 60, {{DR_TP, P_REV, 20, 127}}},
    }, {250, 206, 112}},                                        /* its windows */
    /* TINKER: FM6's CLAVINET, a hammer on a string: a click, then a ring. CLICK is how bright the click is (the
     * modulator's level), TOOLS which tool is out (the ratio: scissors, file, opener), SNAP how short it is, SPRING the
     * release. */
    {"TINKER", "FM6", "Always a tool for it.", ENGI_FM6, 13, DR_E_KEEP, {0, 0, 0, 0}, 120, 10, 30, {
        {"CLICK", "MOD|LEVEL", 50, {{DR_TP, P_E0 + 2, -40, 40}}},
        {"TOOLS", "MOD|RATIO", 25, {{DR_TP, P_E0 + 3, -4, 8}}},
        {"SNAP", "MOD|DECAY", 50, {{DR_TP, P_E0 + 4, -40, 30}}},
        {"SPRING", "RELEASE", 40, {{DR_TP, P_REL, 10, 90}}},
    }, {0, 0, 0}},
    /* DOZE: LOFI's WAVE LEAD, slow to start and slow to go: an old record, half asleep. WOW sways the pitch slowly,
     * DUST crushes the wave (fewer steps: the dust), TONE is how bright, SLEEPY how slowly each note yawns in and
     * fades. {CHIP WAVE DUTY CRSH | SWP VIB ARP TONE} */
    {"DOZE", "LOFI", "Slow. Gets there anyway.", ENGI_LOFI, 3, DR_E_KEEP, {50, 90, 110, 90}, 111, 20, 50, {
        {"WOW", "LFO|PITCH", 40, {{DR_TP, P_LD_PIT, 0, 2}, {DR_TP, P_LRATE, 20, 40}}},
        {"DUST", "CRUSH", 30, {{DR_TP, P_E0 + 3, 0, 90}}},
        {"TONE", "TONE", 40, {{DR_TP, P_E0 + 7, 20, 110}}},
        {"SLEEPY", "ATTACK|RELEASE", 40, {{DR_TP, P_ATK, 10, 90}, {DR_TP, P_REL, 40, 120}}},
    }, {211, 169, 92}},                                         /* his horn */
    /* KITE: VOICE's VOX LEAD, an airy oo, the wind through a paper kite. GUST makes it come and go (tremolo),
     * BREEZE adds breath, VOWEL walks AH .. OO, TAIL is the release. {VOWL VOWL2 TALK SHIFT | BUZZ BRTH Q RAND} */
    {"KITE", "VOICE", "Goes where the wind says.", ENGI_VOICE, 1, DR_E_KEEP, {10, 90, 110, 60}, 105, 30, 50, {
        {"GUST", "LFO|TO LEVEL", 30, {{DR_TP, P_LD_AMP, 0, 60}, {DR_TP, P_LRATE, 40, 80}}},
        {"BREEZE", "BREATH", 40, {{DR_TP, P_E0 + 5, 10, 110}}},
        {"VOWEL", "AH|TO OO", 60, {{DR_TP, P_E0, 0, 127}}},
        {"TAIL", "RELEASE", 40, {{DR_TP, P_REL, 20, 110}}},
    }, {0, 0, 0}},
    /* BRAMBLE: the DRUM engine's 808 kit tuned up and cut short: bottle caps, a thimble, a tin can. TINK tunes it
     * (up: smaller), RATTLE is the decay, SPIKE the snap and the tone, CRUNCH the drive. {KIT TUNE TONE DECY | SNAP
     * ACC KICK DRV} */
    {"BRAMBLE", "DRUM", "Every spike a drumstick.", ENGI_DRUM, 0, DR_E_KEEP, {0, 0, 0, 0}, 108, 0, 20, {
        {"TINK", "TUNE", 70, {{DR_TP, P_E0 + 1, 30, 120}}},
        {"RATTLE", "DECAY", 30, {{DR_TP, P_E0 + 3, 10, 100}}},
        {"SPIKE", "SNAP|TONE", 60, {{DR_TP, P_E0 + 4, 20, 120}, {DR_TP, P_E0 + 2, 40, 110}}},
        {"CRUNCH", "DRIVE", 30, {{DR_TP, P_E0 + 7, 0, 100}}},
    }, {0, 0, 0}},
    /* HOLLOW: his own flute (tools/own_sounds.py, PROPHET program 3): a soft wave and a breath of noise through the
     * filter, as air rings in a bottle. BREATH is the noise, RING the resonance (the jar singing back), TONE the cutoff, SWELL
     * the attack. */
    {"HOLLOW", "PROPHET", "Empty. For now.", ENGI_PROPHET, 3, DR_E_KEEP, {0, 0, 0, 0}, 127, 20, 60, {
        {"BREATH", "NOISE", 30, {{DR_P5, P5_NOISE, 0, 90}}},
        {"RING", "RESO", 30, {{DR_P5, P5_RESONANCE, 0, 100}}},
        {"TONE", "CUTOFF", 50, {{DR_P5, P5_CUTOFF, 20, 100}}},
        {"SWELL", "ATTACK", 10, {{DR_P5, P5_ATTACK_AMP, 0, 90}, {DR_P5, P5_ATTACK_FILTER, 0, 90},
                                 {DR_P5, P5_SUSTAIN_AMP, 127, 100}}},   /* (held: full, as a breath is) */
    }, {250, 200, 104}},                                        /* its eyes */
    /* FLITTER: the CZ-1 playing Double Rainbow's own ACCORDION (tone 7, tools/own_sounds.py). The engine has nothing
     * to turn, so the knobs are the bellows and the room: PUMP works the bellows (tremolo), REEDS spreads them (chorus), WIGGLE a
     * vibrato, CAVE the reverb (the rafters). */
    {"FLITTER", "CZ-1", "Upside down. Still in tune.", ENGI_CZ, 7, DR_E_KEEP, {0, 0, 0, 0}, 111, 50, 40, {
        {"PUMP", "LFO|TO LEVEL", 30, {{DR_TP, P_LD_AMP, 0, 50}, {DR_TP, P_LRATE, 50, 80}}},
        {"REEDS", "CHORUS", 50, {{DR_TP, P_CHOR, 0, 120}}},
        {"WIGGLE", "VIBRATO", 20, {{DR_TP, P_LD_PIT, 0, 2}}},
        {"CAVE", "REVERB", 40, {{DR_TP, P_REV, 0, 110}}},
    }, {0, 0, 0}},
    /* MOSSBACK: PHASE's BRASS, slow to open: an old horn in the hills. MOSS is the bend (DCW: brighter), GROW how much
     * each note's bend opens as it plays, AGE the detune, DEEP the sub below. {WAVE WAVE2 DCW ENV | DTN LINE SUB EG} */
    {"MOSSBACK", "PHASE", "Older than the hills. Ask him.", ENGI_PHASE, 0, DR_E_KEEP, {60, 100, 110, 80}, 93, 30, 50, {
        {"MOSS", "DCW", 40, {{DR_TP, P_E0 + 2, 16, 110}}},
        {"GROW", "DCW|ENV", 40, {{DR_TP, P_E0 + 3, 0, 127}}},
        {"AGE", "DETUNE", 20, {{DR_TP, P_E0 + 4, 0, 90}}},
        {"DEEP", "SUB", 30, {{DR_TP, P_E0 + 6, 0, 110}}},
    }, {0, 0, 0}},
    /* SPINDLE: FM6's HARP, her web strung across the shelf. PLUCK is how bright the pick is (the modulator's level),
     * SILK spreads the strings (detune), RING how long each hangs, DEW the reverb. */
    {"SPINDLE", "FM6", "Every thread in tune.", ENGI_FM6, 18, DR_E_KEEP, {0, 0, 0, 0}, 120, 20, 50, {
        {"PLUCK", "MOD|LEVEL", 46, {{DR_TP, P_E0 + 2, -40, 30}}},
        {"SILK", "DETUNE", 20, {{DR_TP, P_E0 + 6, 0, 110}}},
        {"RING", "RELEASE", 50, {{DR_TP, P_REL, 20, 110}}},
        {"DEW", "REVERB", 40, {{DR_TP, P_REV, 0, 110}}},
    }, {204, 170, 109}},                                        /* her golden strings */
    /* EMBER: ANALOG's SINE KEY held, a theremin: a pure tone that slides. SWOOP is the slide, WAVER the vibrato,
     * GLOW the drive (an edge on the sine), FADE how softly each note comes and goes. */
    {"EMBER", "ANALOG", "Hums to find her light.", ENGI_ANALOG, 5, DR_E_KEEP, {30, 90, 120, 80}, 97, 20, 50, {
        {"SWOOP", "SLIDE", 50, {{DR_TP, P_GLIDE, 0, 70}}},
        {"WAVER", "VIBRATO", 40, {{DR_TP, P_LD_PIT, 0, 3}, {DR_TP, P_LRATE, 50, 84}}},
        {"GLOW", "DRIVE", 20, {{DR_TP, P_E0 + 6, 0, 110}}},
        {"FADE", "ATTACK|RELEASE", 30, {{DR_TP, P_ATK, 0, 80}, {DR_TP, P_REL, 30, 110}}},
    }, {248, 193, 132}},                                        /* her lamp */
    /* LATCH: the CZ-1 playing Double Rainbow's own MUSIC BOX (tone 10, tools/own_sounds.py). Nothing to turn in the
     * engine, so: WINDUP the spring (tremolo), WOBBLE the wind-down (a slow pitch waver), SHINE the chorus, LID the
     * reverb. */
    {"LATCH", "CZ-1", "Winds herself down now.", ENGI_CZ, 10, DR_E_KEEP, {0, 0, 0, 0}, 127, 30, 50, {
        {"WINDUP", "LFO|TO LEVEL", 20, {{DR_TP, P_LD_AMP, 0, 50}, {DR_TP, P_LRATE, 40, 80}}},
        {"WOBBLE", "LFO|PITCH", 20, {{DR_TP, P_LD_PIT, 0, 3}}},
        {"SHINE", "CHORUS", 30, {{DR_TP, P_CHOR, 0, 120}}},
        {"LID", "REVERB", 40, {{DR_TP, P_REV, 0, 110}}},
    }, {0, 0, 0}},
    /* THISTLE: LOFI's ARP 8BIT, a chord blown into seeds of notes. SCATTER is the arpeggio, FLUFF the tone, DRIFT a
     * vibrato, BREEZE the reverb. {CHIP WAVE DUTY CRSH | SWP VIB ARP TONE} */
    {"THISTLE", "LOFI", "Make a wish. Hear it.", ENGI_LOFI, 2, DR_E_KEEP, {0, 0, 0, 0}, 100, 20, 40, {
        {"SCATTER", "ARP", 60, {{DR_TP, P_E0 + 6, 0, 3}}},
        {"FLUFF", "TONE", 50, {{DR_TP, P_E0 + 7, 20, 110}}},
        {"DRIFT", "VIBRATO", 20, {{DR_TP, P_LD_PIT, 0, 2}, {DR_TP, P_LRATE, 40, 70}}},
        {"BREEZE", "REVERB", 40, {{DR_TP, P_REV, 0, 110}}},
    }, {0, 0, 0}},
    /* LUMEN: FM6's DX MARIMBA with a longer ring and the motor on: a vibraphone. MOTOR is the pulse (tremolo),
     * MALLET how hard it is struck (the modulator's level), RING the decay, NIGHT the reverb. */
    {"LUMEN", "FM6", "Only out at night.", ENGI_FM6, 12, DR_E_KEEP, {0, 110, 40, 90}, 127, 20, 60, {
        {"MOTOR", "LFO|TO LEVEL", 40, {{DR_TP, P_LD_AMP, 0, 50}, {DR_TP, P_LRATE, 40, 76}}},
        {"MALLET", "MOD|LEVEL", 40, {{DR_TP, P_E0 + 2, -40, 30}}},
        {"RING", "DECAY|RELEASE", 60, {{DR_TP, P_DEC, 30, 110}, {DR_TP, P_REL, 30, 110}}},
        {"NIGHT", "REVERB", 50, {{DR_TP, P_REV, 0, 110}}},
    }, {0, 0, 0}},                                              /* (his fins: the moonbow) */
    /* COPPER: VOICE with all buzz and no breath, sharp peaks: a robot. ROBOT is the buzz and how sharp the peaks are,
     * WORDS how fast it talks between two vowels, WIRE moves the voice up or down, VOWEL picks the first.
     * {VOWL VOWL2 TALK SHIFT | BUZZ BRTH Q RAND} */
    {"COPPER", "VOICE", "Says what he heard.", ENGI_VOICE, 1, {20, 100, 40, 0, 127, 0, 110, 0}, {5, 80, 115, 40},
     100, 10, 30, {
        {"ROBOT", "BUZZ|SHARP", 70, {{DR_TP, P_E0 + 4, 40, 127}, {DR_TP, P_E0 + 6, 40, 127}}},
        {"WORDS", "TALK", 40, {{DR_TP, P_E0 + 2, 0, 100}}},
        {"WIRE", "SHIFT", 50, {{DR_TP, P_E0 + 3, -12, 12}}},
        {"VOWEL", "AH|TO OO", 20, {{DR_TP, P_E0, 0, 127}}},
    }, {67, 158, 135}},                                         /* his eyes */
    /* BELLOWS: ANALOG's square through a closing filter, with a little noise: a harmonica. PUFF is the hands round it
     * opening and closing (tremolo), BREATH the noise, REED the cutoff, BEND how far each note slides in.
     * {WAVE DTN MIX NOIS | CUT RES DRV KTR} */
    {"BELLOWS", "ANALOG", "Puffs up to play.", ENGI_ANALOG, 0, {1, 8, 40, 15, 70, 20, 20, 64}, {20, 80, 110, 40},
     102, 20, 30, {
        {"PUFF", "LFO|TO LEVEL", 30, {{DR_TP, P_LD_AMP, 0, 50}, {DR_TP, P_LRATE, 50, 84}}},
        {"BREATH", "NOISE", 30, {{DR_TP, P_E0 + 3, 0, 70}}},
        {"REED", "CUTOFF", 50, {{DR_TP, P_E0 + 4, 30, 110}}},
        {"BEND", "SLIDE", 20, {{DR_TP, P_GLIDE, 0, 50}}},
    }, {0, 0, 0}},
};

static struct {
    uint8_t ch;                              /* the character on track 1 */
    uint8_t mv[DR_NCHAR][4];                 /* each character's knobs, 0..100 (kept while switching) */
    uint8_t av[DR_NCHAR][DRA_N];             /* .. and their arps (seq.c dr_arp.c: dra.p while they are out) */
    uint8_t ready;
} dr DR_POOL;

/* Each character's own arp, to suit their beat: SHAPE RATE RANGE GATE, STEPS HITS CHANCE BURST, SOURCE SPICE
 * LOOP EVOLVE, SWING HUMAN ACCENT LEAP (dr_arp.c says what each does; RATE 0..4 is 1/8 1/8T 1/16 1/16T 1/32, LOOP
 * 1..4 is 4 to 16 notes) */
#define U DRA_UP
#define D DRA_DOWN
#define B DRA_BOUNCE
#define W DRA_WALK
#define J DRA_JUMP
#define K DRA_KEYS
#define A DRA_AUTO
static const uint8_t DR_ARPS[DR_NCHAR][DRA_N] = {
    {B, 1, 2, 80, 12, 9, 100, 0, K, 20, 0, 20, 0, 30, 30, 10},  /* Vesper: up and back in triplets, slow and long */
    {U, 2, 2, 45, 16, 16, 100, 0, K, 0, 0, 20, 0, 0, 50, 0},  /* Shard: straight sixteenths, clean */
    {J, 2, 2, 30, 16, 11, 85, 20, K, 40, 0, 20, 0, 30, 40, 30},  /* Squall: anywhere, gusts and stutters */
    {W, 0, 1, 70, 8, 6, 95, 0, K, 30, 2, 15, 0, 50, 30, 0},  /* Wick: a nervous little tune that repeats */
    {U, 2, 1, 35, 16, 7, 100, 15, K, 0, 4, 10, 0, 0, 70, 0},  /* Tock: drum fills, seven in sixteen */
    {U, 4, 3, 50, 16, 16, 100, 0, K, 0, 0, 20, 0, 0, 40, 0},  /* Mote: the old game console's fast arpeggio */
    {W, 1, 2, 95, 12, 7, 80, 0, A, 40, 4, 25, 0, 40, 20, 10},  /* Murk: drifts by herself */
    {D, 0, 1, 90, 8, 5, 90, 10, K, 10, 0, 20, 40, 20, 40, 0},  /* Bog: down and squelchy */
    {W, 1, 2, 60, 6, 4, 85, 0, K, 25, 2, 10, 0, 30, 20, 0},  /* Hush: a few soft notes, watching */
    {B, 2, 2, 40, 16, 12, 90, 20, K, 10, 0, 20, 20, 30, 50, 10},  /* Tumbler: tumbling up and down */
    {J, 2, 3, 35, 16, 9, 90, 15, K, 30, 3, 20, 0, 20, 40, 20},  /* Glint: snatches the bright ones */
    {U, 0, 1, 85, 8, 3, 100, 0, K, 0, 0, 20, 0, 10, 60, 0},  /* Hermit: three slow brass notes in eight */
    {U, 0, 1, 70, 16, 5, 100, 0, K, 0, 2, 5, 0, 10, 60, 0},  /* Burrow: a bass that digs in */
    {B, 2, 2, 30, 16, 13, 100, 10, K, 10, 0, 20, 0, 20, 40, 0},  /* Pip: mallets, busy */
    {W, 1, 2, 40, 12, 5, 80, 0, K, 20, 0, 20, 0, 30, 30, 0},  /* Echo: sparse, her repeats fill it in */
    {U, 1, 2, 60, 12, 12, 100, 0, K, 0, 0, 20, 0, 0, 30, 0},  /* Fork: every triplet rings */
    {W, 2, 1, 40, 16, 16, 75, 20, K, 20, 4, 30, 0, 40, 30, 10},  /* Ants: a busy line that keeps changing */
    {B, 0, 2, 90, 8, 8, 100, 0, A, 20, 4, 15, 20, 30, 30, 0},  /* Rabbit: warm and by herself */
    {U, 3, 3, 50, 12, 12, 100, 0, A, 10, 3, 20, 0, 0, 20, 10},  /* Top: spins up by itself, and never stops */
    {J, 2, 2, 30, 16, 9, 80, 30, K, 20, 0, 20, 0, 40, 30, 20},  /* Cairn: stones falling */
    {B, 2, 2, 55, 16, 11, 95, 5, K, 15, 4, 20, 30, 20, 50, 0},  /* Stray: a hero's riff */
    {W, 0, 1, 85, 8, 5, 90, 0, K, 20, 2, 10, 0, 40, 30, 0},  /* Tuppence: a slow bowed line */
    {D, 1, 2, 90, 12, 5, 85, 0, A, 30, 4, 20, 0, 20, 40, 0},  /* Gloam: bells from the tower, by themselves */
    {U, 3, 2, 25, 16, 10, 90, 25, K, 10, 0, 20, 0, 10, 50, 10},  /* Tinker: clicks and snaps */
    {W, 0, 1, 95, 8, 4, 90, 0, K, 20, 2, 10, 30, 30, 30, 0},  /* Doze: a lazy, swung few notes */
    {B, 2, 2, 50, 16, 12, 90, 10, K, 20, 0, 20, 0, 30, 40, 20},  /* Kite: up and down on the wind */
    {U, 2, 1, 30, 16, 9, 100, 30, K, 0, 4, 15, 20, 20, 70, 0},  /* Bramble: fills, with rolls */
    {W, 1, 2, 90, 12, 5, 80, 0, A, 30, 4, 20, 0, 30, 20, 10},  /* Hollow: hums to itself */
    {B, 2, 2, 50, 12, 12, 100, 0, K, 10, 0, 20, 0, 20, 60, 0},  /* Flitter: a squeezebox run */
    {D, 0, 1, 95, 8, 3, 100, 0, K, 10, 0, 20, 0, 20, 40, 0},  /* Mossback: three slow notes, down */
    {U, 2, 3, 40, 16, 12, 100, 0, K, 10, 0, 20, 0, 10, 40, 0},  /* Spindle: up the strings */
    {W, 0, 1, 95, 8, 4, 85, 0, A, 30, 3, 20, 20, 30, 20, 20},  /* Ember: hums by herself, looking */
    {D, 2, 2, 50, 16, 12, 100, 0, K, 0, 4, 0, 0, 0, 30, 0},  /* Latch: the same tune, round and round */
    {J, 3, 3, 25, 16, 10, 70, 40, K, 40, 0, 30, 0, 40, 30, 30},  /* Thistle: seeds on the wind */
    {B, 1, 2, 70, 12, 9, 95, 0, K, 10, 2, 15, 20, 20, 40, 0},  /* Lumen: rolling mallets, at night */
    {U, 2, 1, 40, 16, 8, 100, 10, K, 20, 4, 20, 0, 0, 60, 10},  /* Copper: beeps and words */
    {B, 1, 1, 70, 12, 8, 95, 0, K, 10, 2, 15, 40, 30, 50, 0},  /* Bellows: a shuffle, in and out */
};
#undef U
#undef D
#undef B
#undef W
#undef J
#undef K
#undef A

/* the arp's twelve settings on the knob cards, four at a time (ARP steps through the groups): name, range, step */
static const struct { const char *name; uint8_t lo, hi, step; } DRA_K[DRA_N] = {
    {"SHAPE", 0, 4, 1}, {"RATE", 0, 4, 1}, {"RANGE", 1, 4, 1}, {"GATE", 10, 100, 5},
    {"STEPS", 2, 16, 1}, {"HITS", 1, 16, 1}, {"CHANCE", 0, 100, 5}, {"BURST", 0, 100, 5},
    {"SOURCE", 0, 2, 1}, {"SPICE", 0, 100, 5}, {"LOOP", 0, 4, 1}, {"EVOLVE", 0, 100, 5},
    {"SWING", 0, 100, 5}, {"HUMAN", 0, 100, 5}, {"ACCENT", 0, 100, 5}, {"LEAP", 0, 100, 5},
};
#define DRA_NGRP (DRA_N / 4u)
static const char *const DRA_GROUP[DRA_NGRP] = {"ARP: NOTES", "ARP: RHYTHM", "ARP: CHANGE", "ARP: FEEL"};

/* setting k's value v as the card shows it */
static void dra_text(uint32_t k, uint32_t v, char *s)
{
    static const char *const SHAPE[5] = {"UP", "DOWN", "BOUNCE", "WALK", "JUMP"};
    static const char *const RATE[5] = {"1/8", "1/8T", "1/16", "1/16T", "1/32"};
    static const char *const SRC[3] = {"KEYS", "HOLD", "AUTO"};
    if (k == DRA_SHAPE)
        str_cpy(s, SHAPE[v % 5u], 8);
    else if (k == DRA_RATE)
        str_cpy(s, RATE[v % 5u], 8);
    else if (k == DRA_SOURCE)
        str_cpy(s, SRC[v % 3u], 8);
    else if (k == DRA_LOOP && !v)
        str_cpy(s, "OFF", 8);
    else {
        fmt_int(s, (int32_t)(k == DRA_LOOP ? v * 4u : v));
        if (k == DRA_RANGE)
            str_cpy(s + str_len(s), " OCT", 5);
        else if (k != DRA_STEPS && k != DRA_HITS && k != DRA_LOOP)
            str_cpy(s + str_len(s), "%", 2);
    }
}

/* one knob of the character on track 1: its routes, from its value */
static void dr_macro_apply(track_t *t, uint32_t k, uint32_t m)
{
    const dr_macro_t *mc = &DR_CAST[k].m[m];
    int32_t v = dr.mv[k][m];
    uint32_t r;
    for (r = 0; r < 3u && mc->r[r].kind; r++) {
        const dr_route_t *rt = &mc->r[r];
        int32_t x = rt->lo + ((rt->hi - rt->lo) * v + (rt->hi > rt->lo ? 50 : -50)) / 100;   /* (rounded) */
        if (rt->kind == DR_PRESET)                       /* (dr_load picks it) */
            continue;
        if (rt->kind == DR_P5)
            p5_edit_value(t, rt->id, x);
        else {
            track_t *tt = rt->kind == DR_CORE ? &trk[2] : t;
            const param_desc_t *d = track_desc(tt, rt->id);
            tt->p[rt->id] = (int16_t)clamp(x, d->min, d->max);
        }
    }
}

/* The cores: a second sound on track 3 that plays every note of track 1 (voice.c dr_core), for a character that
 * needs a pitched heart under it. Cairn's stones clatter around a kalimba's ring. A table so any character can have
 * one: the engine, its preset by name, the transpose in semitones (P_TRANS: the sequencer's; live notes keep
 * their pitch) and the level (a DR_CORE knob may move it). */
typedef struct { uint8_t ch, engine; const char *preset; int8_t trans; uint8_t level; } dr_core_t;
static const dr_core_t DR_CORES[] = {
    {19, ENGI_FM6, "KALIMBA", 0, 100},                   /* Cairn: a stone's ring under the clatter */
};

static void dr_core_load(uint32_t k);

/* the character k onto track 1 (Melodee's own load path: the engine, its preset, then ours), selected */
static void dr_load(uint32_t k)
{
    const dr_char_t *c = &DR_CAST[k % DR_NCHAR];
    track_t *t = &trk[0];
    uint32_t i, preset;
    if (!dr.ready) {
        uint32_t j, m;
        for (j = 0; j < DR_NCHAR; j++)
            for (m = 0; m < 4u; m++)
                dr.mv[j][m] = DR_CAST[j].m[m].def;
        memcpy(dr.av, DR_ARPS, sizeof dr.av);
        dr.ready = 1;
    }
    dr.ch = (uint8_t)(k % DR_NCHAR);
    memcpy(dra.p, dr.av[dr.ch], DRA_N);                  /* (their arp: bytes, the ISR reads them as they land) */
    song.sel = 0;
    set_engine_of(t, c->engine);
    preset = c->preset;
    for (i = 0; i < 4u; i++)                             /* (a knob that picks the preset: its tone) */
        if (c->m[i].r[0].kind == DR_PRESET)
            preset = dr.mv[dr.ch][i];
    apply_preset_to(t, preset);
    dr_core_load(dr.ch);
    fm1_irq_off();
    if (c->engine == ENGI_PROPHET && !c->preset) {       /* (Vesper: our own program; others a factory one) */
        dr_vesper_program(p5_patch_of(t));
        p5_track_accept(t);
    }
    for (i = 0; i < 8u; i++)
        if (c->e[i] != -128)
            t->p[P_E0 + i] = c->e[i];
    if (c->env[0] | c->env[1] | c->env[2] | c->env[3]) {
        t->p[P_ATK] = c->env[0];
        t->p[P_DEC] = c->env[1];
        t->p[P_SUS] = c->env[2];
        t->p[P_REL] = c->env[3];
    }
    t->p[P_LEVEL] = c->level;
    t->p[P_CHOR] = c->chor;
    t->p[P_REV] = c->rev;
    for (i = 0; i < 4u; i++)
        dr_macro_apply(t, dr.ch, i);
    fm1_irq_on();
}

/* ------------------------------------------------------------- the mode --- */
/* Double Rainbow's own screen, from power-on: the character on track 1 (keys play it as always: seq.c
 * keyboard_block reads the keys in the audio ISR), its four knobs, EDIT held for what they move, SCL for its
 * codex. HOME and SAVE held 3 s together: full Melodee, as it would have started (until the next power-on).
 *   main.c: dr_boot() after project_boot(); each pass, dr_frame() instead of Melodee's UI while it returns 1. */
#include "dr_art.h"                          /* DR_SPRITES (tools/art/gen_dr_art.py) */
#define DR_BG DR_RGB(16, 11, 34)
#define DR_SURF DR_RGB(38, 26, 62)
#define DR_TEXT DR_RGB(246, 234, 210)
#define DR_GOLD DR_RGB(255, 205, 96)
#define DR_TEAL DR_RGB(63, 224, 197)
#define DR_MID DR_RGB(176, 162, 196)
#define DR_DIM DR_RGB(120, 106, 150)
#define DR_PLUM DR_RGB(58, 38, 78)
#define DR_H_HEAD 22                         /* rows: header 0..21, line 22..37, scene 38..197, cards 198..239 */
#define DR_Y_LINE 22
#define DR_Y_SCENE 38
#define DR_Y_CARDS 198
#define DR_HOLD_MS 3000u                     /* HOME + SAVE: to Melodee */

static void project_boot(void);              /* project.c (included after this file) */

/* the codex, three pages: the Keeper's ledger, the engine's story, something to try (firmware/src/dr_codex.inc,
 * packed by tools/gen_dr_text.py: dr_tx reads a line). Lines: */
enum { DRX_ENTRY, DRX_WHEN, DRX_LORE, DRX_TITLE = 8, DRX_SUB, DRX_BODY, DRX_TIP = 16 };
#include "dr_codex.h"
_Static_assert(DR_TXT_NCHAR == DR_NCHAR, "the codex has a page for every character");

/* line j (DRX_*) of character k's codex, unpacked (two at a time may be in use: the second call's buffer is the
 * other one) */
static const char *dr_tx(uint32_t k, uint32_t j)
{
    static char buf[2][40];
    static uint32_t which;
    char *o = buf[which++ & 1u];
    uint32_t pos = DR_TXT_AT[k % DR_NCHAR], n = 0;
    for (;;) {
        uint32_t code = 0, first = 0, idx = 0, len, b;
        for (len = 0; len < 15u; len++) {
            code |= (DR_TXT[pos >> 3] >> (7u - (pos & 7u))) & 1u;
            pos++;
            if (code - first < DR_TXT_HUFF[len])
                break;
            idx += DR_TXT_HUFF[len];
            first = (first + DR_TXT_HUFF[len]) << 1;
            code <<= 1;
        }
        b = DR_TXT_HUFF[15u + idx + code - first];
        if (!b) {
            if (!j--)
                break;
            continue;
        }
        if (!j && n < sizeof buf[0] - 1u)
            o[n++] = (char)b;
    }
    o[n] = 0;
    return o;
}


static struct {
    uint8_t on, codex, page, under, dirty;   /* dirty: DR_D_* */
    uint8_t sounding;                        /* the horizon is tracing the wave (and needs one more flat redraw) */
    uint8_t drum;                            /* a drum character: the lane last struck + 1 (Melodee's live notes skip drums) */
    uint32_t wave_ms, sweep_t0;              /* sweep_t0: Shard's light began (0 = none) */
    uint8_t amp;                             /* the sound's level, 0..255 (the horizon's peak, held and falling) */
    uint8_t glow, bob;                       /* as drawn: the glow (0..15), the floaters' rise (0..4 px) */
    uint8_t shut, squash;                    /* as drawn: the eyes shut (a blink), the squash (0..4 px, on a note) */
    uint32_t blink_ms, squash_t0;            /* the next blink; the squash's note (0 none) */
    uint32_t note_sig, combo_t0, msg_t0;
    char msg[40];
    uint8_t name_on, name_cur, name_lit;     /* YOUR NAME is open (HOME held, ALGORITHM); the place being changed; drawn lit */
    char name_ed[DR_NAME_MAX + 1];           /* .. the name as it is being written: 10 letters or spaces */
    uint8_t agrp, astep;                     /* the arp's group on the cards (0: the character's knobs); its step drawn */
    uint32_t arp_t0;                         /* ARP pressed (0 not): a long hold turns the arp off */
    uint8_t jar;                             /* the battery jar as drawn (dr_jar_state), so it redraws on a change */
} drm DR_POOL;
/* the beat (below, after the LEDs: dr_beat_*) */
static struct {
    uint8_t beat, on, ready, shift;          /* shift: the bass's move from C, + 5 (0 .. 11) */
    uint8_t seq_turned;                      /* SELECT turned while SEQ is held: the tempo, not the next beat */
    int16_t bpm0;                            /* Melodee's tempo before the first beat (put back on leaving) */
    uint32_t q;                              /* the dance: the beat of the bar last seen (seq.c beat_n), + 1 */
    uint32_t tap_t;                          /* REC, the tap tempo: the last tap (0 none), */
    uint16_t tap_iv[3];                      /* .. the last three gaps between taps, newest first, */
    uint8_t tap_n;                           /* .. and the taps counted (1 .. 4) */
} drb DR_POOL;

/* track 3 the core of character k, or back to Melodee's own sound when it has none */
static void dr_core_load(uint32_t k)
{
    const engine_t *e;
    const dr_core_t *c = 0;
    track_t *t = &trk[2];
    uint32_t i, p = 0;
    for (i = 0; i < sizeof DR_CORES / sizeof DR_CORES[0]; i++)
        if (DR_CORES[i].ch == k)
            c = &DR_CORES[i];
    if (!c && !dr_core)
        return;
    dr_core = 0;
    undo_depth++;
    if (!c) {
        set_engine_of(t, TRK_DEF[2][0]);
        apply_preset_to(t, TRK_DEF[2][1]);
        t->p[P_MUTE] = (uint8_t)drb.on;                  /* (the beat rests track 3) */
    } else {
        set_engine_of(t, c->engine);
        e = ENGINES[c->engine];
        for (i = 0; i < e->npresets; i++) {              /* (by name; the DX banks pad theirs with spaces) */
            const char *a = e->presets[preset_orig(e, i)].name, *b = c->preset;
            while (*b && *a == *b)
                a++, b++;
            while (*a == ' ')
                a++;
            if (!*a && !*b)
                p = i;
        }
        apply_preset_to(t, p);
        track_defaults_steps(t);                         /* (no pattern of its own: the core only follows) */
        t->p[P_TRANS] = c->trans;
        t->p[P_LEVEL] = c->level;
        t->p[P_MUTE] = 0;
        dr_core = 1;
    }
    undo_depth--;
}
enum { DR_D_HEAD = 1, DR_D_LINE = 2, DR_D_SCENE = 4, DR_D_CARDS = 8, DR_D_NOTE = 16, DR_D_ALL = 31 };

/* the scene's background at (x, y): the sky, a faint moonbow, the hill. The hill's edge is the horizon, and it
 * traces the live waveform (dr_wave, from Melodee's scope: audio.c scope_buf) while the character sounds: a line
 * in the character's glow over the dark ground; silent, it lies flat on the hill. */
#define DR_Y_WAVE 154                        /* the rows the horizon can reach: DR_Y_WAVE .. DR_Y_CARDS - 1 */
#define DR_WAVE_PX 10                        /* the wave's height either way */
static int8_t dr_wave[240] DR_POOL;
static int32_t dr_scene_hill(int32_t x)
{
    int32_t d = x - 120;
    int32_t t = 168 + d * d / 900;
    return t > 186 ? 186 : t;
}
static uint16_t dr_glow(int32_t x)
{
    const uint8_t *g = DR_CAST[dr.ch].glow;
    if (!(g[0] | g[1] | g[2]))                           /* Shard: the bands, drifting along */
        g = DR_BOW[5 - (uint32_t)((x + (int32_t)(fm1_ms / 40u)) / 40) % 6u];
    return DR_RGB(g[0], g[1], g[2]);
}
static uint16_t dr_scene_px(int32_t x, int32_t y)
{
    int32_t top = dr_scene_hill(x) + dr_wave[x], dx = x - 120, dy = y - 214, d2 = dx * dx + dy * dy, k;
    uint32_t r, g, b, t, step;
    if (y > top) {
        if (y == top + 1)
            return dr_wave[x] || drm.sounding ? dr_glow(x) : DR_PLUM;
        if (y == top + 2 && (dr_wave[x] || drm.sounding)) {   /* a softer row under it: it reads across a room */
            uint16_t c = dr_glow(x);
            uint8_t rgb[3] = {(uint8_t)((c >> 11) << 3), (uint8_t)(((c >> 5) & 63u) << 2), (uint8_t)((c & 31u) << 3)};
            return dr_mix(rgb, 18, 11, 28, 45u);
        }
        return DR_GROUND;
    }
    t = (uint32_t)((y - DR_Y_SCENE) * 8 * 16 / (186 - DR_Y_SCENE));
    step = t / 16u + ((t & 15u) > DR_BAYER[y & 3][x & 3] ? 1u : 0u);
    r = 14u + step * 3u;
    g = 10u + step * 3u / 2u;
    b = 32u + step * 4u;
    for (k = 0; k < 6; k++) {                            /* the moonbow, faint: violet inside .. red outside */
        int32_t a = 104 + 2 * k, z = a + 2;
        if (d2 >= a * a && d2 < z * z)
            return dr_mix(DR_BOW[k], r, g, b, 32u);
    }
    {
        uint32_t h = dr_hash((uint32_t)x, (uint32_t)y);
        if (h % 260u == 0u)
            return (h >> 9) & 1u ? DR_RGB(243, 233, 198) : DR_RGB(130, 116, 160);
    }
    return DR_RGB(r, g, b);
}

/* the horizon's wave from Melodee's scope (audio.c scope_buf, every other sample of the output, as HOME's
 * graph_scope reads it): from a rising zero crossing, so it stands still; 1 when it changed. Below a whisper it lies
 * flat; louder, it scales with the sound (a quiet note a small ripple, a loud chord the full DR_WAVE_PX) */
static int dr_wave_update(void)
{
    /* read in place (no copy: RAM is short): from the oldest sample on, past the 64 oldest, which the audio ISR may
     * be writing over while this runs (it writes at scope_w; a half's render is 32 of them) */
#define DR_SCOPE(i) ((int32_t)scope_buf[(w + 64u + (i)) & (SCOPE_N - 1u)])
    uint32_t w = scope_w, i, trig = 0, changed = 0;
    int32_t peak = 0, x, m, gate, lo;
    for (i = 0; i < SCOPE_N - 64u; i++) {
        int32_t v = DR_SCOPE(i);
        if (v > peak)
            peak = v;
        else if (-v > peak)
            peak = -v;
    }
    for (i = 1; i < SCOPE_N - 64u - 240u; i++)
        if (DR_SCOPE(i - 1u) < 0 && DR_SCOPE(i) >= 0) {
            trig = i;
            break;
        }
    /* the scope is taken after MASTER (squared: half way is a quarter), so its thresholds move with it: the same
     * note draws the same wave at any volume */
    m = (int32_t)song.master_q12 > 16 ? (int32_t)song.master_q12 : 16;
    gate = 400 * m >> 12;
    lo = 12000 * m >> 12;
    {                                                    /* (the glow's level: up at once, down slowly) */
        int32_t a = peak > gate ? peak * 255 / (lo > 1 ? lo : 1) : 0;
        a = a > 255 ? 255 : a;
        drm.amp = (uint8_t)(a > drm.amp ? a : drm.amp * 7 / 8);
    }
    for (x = 0; x < 240; x++) {
        int32_t v = 0;
        if (peak > (gate > 3 ? gate : 3)) {
            int32_t full = peak > lo ? peak : lo;     /* (quiet: smaller; loud: auto-scaled to the full height) */
            v = -DR_SCOPE(trig + (uint32_t)x) * DR_WAVE_PX / full;
        }
        if (v != dr_wave[x]) {
            dr_wave[x] = (int8_t)v;
            changed = 1;
        }
    }
    return (int)changed;
#undef DR_SCOPE
}

/* where the character stands: Squall and Murk float */
static void dr_sprite_at(uint32_t k, int32_t *x, int32_t *y)
{
    const dr_sprite_t *s = &DR_SPRITES[k];
    *x = 120 - s->w / 2;
    *y = k == 2u || k == 6u ? 68 + drm.bob : 174 - s->h; /* (Squall and Murk float, rising and falling) */
}

/* Shard's light: each note sends a band of spectrum across the glass of his chest, the moonlight caught inside him.
 * A lens round his chest (sprite pixels), the band's six colours two pixels each, crossing it diagonally in
 * DR_SWEEP_MS, each half the glass's own colour (light inside it, not paint on it); the outline stays. */
#define DR_SWEEP_MS 560u
#define DR_SWEEP_Y0 108                      /* the screen rows it can touch: DR_SWEEP_Y0 .. + DR_SWEEP_H - 1 */
#define DR_SWEEP_H 42
static const uint16_t DR_SPECTRUM[6] = {DR_RGB(236, 72, 72), DR_RGB(250, 150, 50), DR_RGB(250, 222, 70),
                                        DR_RGB(90, 206, 96), DR_RGB(70, 140, 240), DR_RGB(156, 96, 230)};
static int32_t dr_sweep_pos(void)            /* where the band is (-1000: none) */
{
    int32_t t = (int32_t)(fm1_ms - drm.sweep_t0);       /* (signed: t0 may be fm1_ms | 1, a millisecond ahead) */
    if (!drm.sweep_t0 || dr.ch != 1u || t >= (int32_t)DR_SWEEP_MS)
        return -1000;
    if (t < 0)
        t = 0;
    return -32 + t * 76 / (int32_t)DR_SWEEP_MS;
}
static uint16_t dr_sweep_px(int32_t pos, int32_t x, int32_t y, uint16_t c)   /* Shard's pixel (x, y), its colour c */
{
    int32_t dx = x - 26, dy = y - 62, k;
    if (pos == -1000 || dx * dx * 256 / 169 + dy * dy * 256 / 256 >= 256)
        return c;
    k = (dx + dy - pos + 12) / 2;            /* (lines of dx + dy: rising to his left, as the light in his glass) */
    return k >= 0 && k < 6 ? (uint16_t)(((DR_SPECTRUM[5 - k] & 0xF7DEu) >> 1) + ((c & 0xF7DEu) >> 1)) : c;   /* (half glass) */
}

/* The animations, drawn from the painted sprites in code (no frames stored):
 *   the glow: the colours each sprite marks (tools/art/gen_dr_art.py: eyes, a flame, a bolt, a throat) brighten
 *     with the sound, and breathe slowly when it is quiet; only their rows are redrawn, when the level changes
 *   the float: Squall and Murk rise and fall 4 px, about every 3 s
 *   the blink: every few seconds the eyes shut for a moment (the sprite's eye boxes and their shut pixels:
 *     tools/art/dr_eyes.py), now and then twice
 *   the squash: each note presses the character down 4 px, top first, and it springs back over 0.2 s
 *   Shard's light: above. */
static uint32_t dr_wave8(uint32_t ph)        /* 0..255: a smooth rise and fall, ph 0..255 a period */
{
    static const uint8_t S[17] = {0, 2, 10, 22, 38, 57, 79, 103, 128, 152, 176, 198, 217, 233, 245, 253, 255};
    ph &= 255u;
    return ph < 128u ? S[ph >> 3] : S[(255u - ph) >> 3];
}
static uint32_t dr_glow_level(void)          /* the glow to draw, 0..15: the level, burbling with the Line */
{
    uint32_t idle = 1u + dr_wave8(fm1_ms / 10u) * 3u / 255u, a = drm.amp * 15u / 255u;
    int32_t w = dr_wave[(fm1_ms / 16u) % 240u];          /* (the wave where a slow eye runs along it: 0 .. DR_WAVE_PX) */
    a = a * (12u + 5u * (uint32_t)(w < 0 ? -w : w) / 10u) / 16u;
    a = a > 15u ? 15u : a;
    return a > idle ? a : idle;
}
static uint16_t dr_glow_px(uint16_t c, uint32_t g)   /* c brightened towards a warm white by g (0..15) */
{
    uint32_t r = c >> 11, gr = (c >> 5) & 63u, b = c & 31u, k = g * 15u;   /* (up to about 88 %) */
    r += (31u - r) * k / 256u;
    gr += (63u - gr) * k / 256u;
    b += (28u - (b < 28u ? b : 28u)) * k / 256u;
    return (uint16_t)(r << 11 | gr << 5 | b);
}

/* the next run of a sprite (its Huffman code, DR_HUFF: canonical, MSB first, read a bit at a time; no table in RAM) */
static uint32_t dr_run_next(const uint8_t **d, uint32_t *acc, uint32_t *nb)
{
    uint32_t code = 0, first = 0, idx = 0, len;
    for (len = 0; len < 15u; len++) {
        if (!*nb) {
            *acc = *(*d)++;
            *nb = 8;
        }
        code |= (*acc >> --*nb) & 1u;
        if (code - first < DR_HUFF[len])
            break;
        idx += DR_HUFF[len];
        first = (first + DR_HUFF[len]) << 1;
        code <<= 1;
    }
    return DR_HUFF[15u + idx + code - first];
}

/* a window on the Line (a sprite's scope colours, tools/art/gen_dr_art.py SCOPE: Hush's locket): dark glass with the
 * horizon's own wave across it, lit as loud as the sound; when nothing sounds, the Line lies flat in it too */
static int32_t dr_scope_y(const dr_sprite_t *s, int32_t c)    /* the Line's row at the window's column c */
{
    int32_t w = s->sc[2] - s->sc[0] + 1, half = (s->sc[3] - s->sc[1]) / 2 - 1;
    return (s->sc[1] + s->sc[3] + 1) / 2 + dr_wave[c * 120 / w] * half / DR_WAVE_PX;   /* (the wave's first half) */
}
static uint16_t dr_scope_px(const dr_sprite_t *s, int32_t col, int32_t row)
{
    int32_t c = col - s->sc[0], y = dr_scope_y(s, c), p = c ? dr_scope_y(s, c - 1) : y;
    uint32_t g = drm.amp * 15u / 255u;
    if (row >= (y < p ? y : p) && row <= (y > p ? y : p))  /* (joined to the column before: no gaps) */
        return dr_glow_px(DR_RGB(40, 176, 150), g < 3u ? 3u : g > 9u ? 9u : g);   /* (teal still, loud)*/
    return DR_RGB(20, 34, 40);
}

/* the scene's rows y0 .. y0 + h - 1 (h <= 80): background, then the character's runs over it */
static void dr_scene_rows(int32_t y0, int32_t h)
{
    const dr_sprite_t *s = &DR_SPRITES[dr.ch];
    int32_t sx, sy, x, y, pos = 0, sweep = dr_sweep_pos(), sq = drm.squash;
    uint32_t i;
    uint16_t pal[15];
    for (i = 0; i < 15u; i++)                            /* (the glowing colours, as bright as drm.glow says) */
        pal[i] = (s->glow >> i) & 1u ? dr_glow_px(s->pal[i], drm.glow) : s->pal[i];
    cv_begin(240, (uint32_t)h, DR_BG);
    for (y = 0; y < h; y++)
        for (x = 0; x < 240; x++)
            cv_px[y * 240 + x] = swap16(dr_scene_px(x, y0 + y));
    dr_sprite_at(dr.ch, &sx, &sy);
    if (sy + s->h > y0 && sy < y0 + h) {
        const uint8_t *d = s->run;
        uint32_t acc = 0, nb = 0;
        for (i = 0; i < s->n; i++) {                    /* the runs, row-major from the sprite's top left */
            uint32_t r = dr_run_next(&d, &acc, &nb), idx = r >> 4, len = (r & 15u) + 1u, j;
            if (idx)
                for (j = 0; j < len; j++) {
                    int32_t p = pos + (int32_t)j, row = p / s->w, col = p % s->w, px = sx + col, py;
                    uint32_t ix = idx;
                    py = (sq ? sy + sq + row * (s->h - sq) / s->h : sy + row) - y0;   /* (squashed: rows close up) */
                    if (drm.shut) {                      /* a blink: the shut eye's pixels over the open ones */
                        uint32_t e, off = 0;
                        for (e = 0; e < s->ne; e++) {
                            const uint8_t *b = s->eye[e];
                            uint32_t bw = b[2] - b[0] + 1u;
                            if (col >= b[0] && col <= b[2] && row >= b[1] && row <= b[3]) {
                                uint32_t k = off + (uint32_t)(row - b[1]) * bw + (uint32_t)(col - b[0]);
                                uint32_t v = (s->shut[k >> 1] >> ((k & 1u) ? 0 : 4)) & 15u;
                                ix = v ? v : ix;
                            }
                            off += bw * (b[3] - b[1] + 1u);
                        }
                    }
                    if (py >= 0 && py < h)
                        cv_px[py * 240 + px] = swap16(ix == 1u ? s->pal[0] :      /* (1: the outline) */
                                                      (s->scope >> (ix - 1u)) & 1u ? dr_scope_px(s, col, row) :
                                                      dr_sweep_px(sweep, col, row, pal[ix - 1u]));
                }
            pos += (int32_t)len;
            if (sy + pos / s->w >= y0 + h)
                break;
        }
    }
}

/* the spellbook modes on ALGORITHM (seq.c dr_kmode: how the keys play; SCRY and TRACE, below) */
static const char *const DR_KMODE_NAME[5] = {"SOLO", "WEAVE", "CAST", "SCRY", "TRACE"};
static const char *const DR_KMODE_HELP[5] = {"SOLO: every key plays its note", "WEAVE: black keys pick, white strum",
                                             "CAST: black keys hold, white sing", "SCRY: listen, then find it",
                                             "TRACE: follow the lit keys"};
/* SELECT: the key, round the circle of fifths; flat keys spelled with flats (the big font has no lower-case b: the
 * root's letter is drawn large, its accidental small, before the chord's quality) */
static const uint8_t DR_FIFTHS[12] = {0, 7, 2, 9, 4, 11, 6, 1, 8, 3, 10, 5};
static const char *const DR_SHARP[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char *const DR_FLAT[12] = {"C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};
static uint8_t dr_fifth;                     /* DR_FIFTHS index: 0 C .. 11 F */
static const char *dr_pc_name(uint32_t pc)
{
    return dr_fifth >= 7u ? DR_FLAT[pc % 12u] : DR_SHARP[pc % 12u];   /* Db Ab Eb Bb F: flats; C .. F#: sharps */
}
/* seq.c's chords (dr_chord_tones ids): their names and their place in the key */
static const char *const DR_CHORD_Q[11] = {"", "", "m", "", "m", "maj7", "7", "m7", "maj7", "m7", "m"};
static const char *const DR_CHORD_RN[11] = {"IV", "V", "vi", "I", "ii", "IVmaj7", "V7", "vi7", "Imaj7", "ii7", "iv"};

/* ------------------------------------------------- SCRY and TRACE --- */
static void dr_say(const char *s);
static void dr_beat_play(uint32_t on);
/* The player: SCRY's questions and TRACE's demonstrations, as notes into Melodee's MIDI input queue (usb.c
 * midi_enqueue: channel 1 is track 1, the character), from the main loop at their times. A few notes at once. */
#include "dr_songs.h"                        /* DR_SONGS (tools/gen_dr_songs.py) */
#define DR_PN 16u
static struct { uint8_t note, state, vel; uint32_t on, off; } drp[DR_PN] DR_POOL;   /* state 0 free, 1 waiting, 2 sounding */
static void dr_midi(uint32_t note, uint32_t on, uint32_t vel)
{
    if (on)
        drm.sweep_t0 = fm1_ms | 1u;                      /* (Shard's light, for the player's notes too) */
    (void)midi_enqueue(on ? 0x09u | 0x90u << 8 | (note & 127u) << 16 | (vel & 127u) << 24 : 0x08u | 0x80u << 8 | (note & 127u) << 16, 1);
}
static void dr_play_v(uint32_t note, uint32_t after_ms, uint32_t ms, uint32_t vel)
{
    uint32_t i;
    for (i = 0; i < DR_PN; i++)
        if (!drp[i].state) {
            drp[i].note = (uint8_t)note;
            drp[i].vel = (uint8_t)vel;
            drp[i].on = fm1_ms + after_ms;
            drp[i].off = fm1_ms + after_ms + ms;
            drp[i].state = 1;
            return;
        }
}
static void dr_play(uint32_t note, uint32_t after_ms, uint32_t ms) { dr_play_v(note, after_ms, ms, 100); }
static void dr_play_stop(void)                /* everything waiting forgotten, everything sounding ended */
{
    uint32_t i;
    for (i = 0; i < DR_PN; i++) {
        if (drp[i].state == 2u)
            dr_midi(drp[i].note, 0, 0);
        drp[i].state = 0;
    }
}
static int dr_play_poll(void)                 /* due notes on and off; 1 while anything is left */
{
    uint32_t i, busy = 0;
    for (i = 0; i < DR_PN; i++) {
        if (drp[i].state == 1u && (int32_t)(fm1_ms - drp[i].on) >= 0) {
            dr_midi(drp[i].note, 1, drp[i].vel);
            drp[i].state = 2;
        }
        if (drp[i].state == 2u && (int32_t)(fm1_ms - drp[i].off) >= 0) {
            dr_midi(drp[i].note, 0, 0);
            drp[i].state = 0;
        }
        busy |= drp[i].state;
    }
    return busy != 0u;
}
static uint32_t dr_rand(void)
{
    static uint32_t x = 0x2545F491u;
    x ^= fm1_ms * 2654435761u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return x;
}

/* SCRY, the ear game: three drills on OCT- / OCT+, each growing its pool after three right in a row.
 *   NOTES      the key's home note, then a mystery note: find it (any octave).
 *   INTERVALS  two notes, the first lit: play the second (any octave); the answer names the interval.
 *   CHORDS     a chord of the key: answer with the black key that holds it in CAST (the black keys play their chords).
 * PLAY asks again; after two misses the right key glows. */
enum { DRS_NOTES, DRS_INTERVALS, DRS_CHORDS };
static const char *const DR_DRILL[3] = {"NOTES", "INTERVALS", "CHORDS"};
static const char *const DR_SCRY_LINE[3] = {"NOTES: the home note, then find the other", "INTERVALS: play the second note",
                                            "CHORDS: find the chord's black key"};
static const uint8_t DR_DEG[8] = {0, 7, 4, 2, 9, 5, 11, 12};          /* NOTES: the scale's notes, easiest first */
static const uint8_t DR_IVL[12] = {7, 12, 4, 5, 3, 2, 9, 10, 11, 8, 1, 6};   /* INTERVALS: in semitones */
static const char *const DR_IVL_NAME[13] = {"UNISON", "MINOR SECOND", "MAJOR SECOND", "MINOR THIRD", "MAJOR THIRD",
                                            "PERFECT FOURTH", "TRITONE", "PERFECT FIFTH", "MINOR SIXTH", "MAJOR SIXTH",
                                            "MINOR SEVENTH", "MAJOR SEVENTH", "OCTAVE"};
static const uint8_t DR_QCH[11] = {3, 0, 1, 2, 4, 6, 10, 8, 7, 5, 9};   /* CHORDS: I IV V vi ii V7 iv Imaj7 vi7 .. */
static const uint8_t DR_POOL0[3] = {2, 2, 4}, DR_POOLN[3] = {8, 12, 11};
static struct {
    uint8_t drill, pool[3], streak, best, run, misses, hint, asked, reveal;
    uint8_t a, b;                            /* NOTES: tonic, target notes; INTERVALS: the two notes; CHORDS: b = chord */
    uint32_t next_ms;                        /* a new question (or the same again) at this time; 0 = none due */
} drs DR_POOL;
static void dr_scry_ask(int again)
{
    uint32_t d = drs.drill, i, root;
    int8_t iv[4];
    dr_play_stop();
    if (!again) {
        uint32_t pick = dr_rand() % drs.pool[d];
        drs.misses = 0;
        drs.hint = 0xFF;
        if (d == DRS_NOTES) {
            uint32_t t = 60u + dr_key;
            if (t > 66u)
                t -= 12u;
            drs.a = (uint8_t)t;
            drs.b = (uint8_t)(t + DR_DEG[pick]);
        } else if (d == DRS_INTERVALS) {
            uint32_t ivl = DR_IVL[pick];
            drs.a = (uint8_t)(53u + dr_rand() % (27u - ivl));
            drs.b = (uint8_t)(drs.a + ivl);
        } else
            drs.b = DR_QCH[pick];
    }
    if (d == DRS_CHORDS) {
        uint32_t n = dr_chord_tones(drs.b, &root, iv);
        for (i = 0; i < n; i++)
            dr_play(53u + (root + 7u) % 12u + (uint32_t)iv[i], 0, 1100);
    } else {
        dr_play(drs.a, 0, 520);
        dr_play(drs.b, 640, 760);
    }
    drs.asked = 1;
    drs.reveal = 0;
    drs.next_ms = 0;
    drm.dirty |= DR_D_NOTE;
}
static void dr_scry_answer(uint32_t k)        /* key k pressed during a question */
{
    uint32_t right, d = drs.drill;
    char m[40];
    if (!drs.asked)
        return;
    if (d == DRS_CHORDS) {
        int32_t id = dr_chord_of_key(k);
        if (id < 0)
            return;                                      /* (white keys: free to play along) */
        right = (uint32_t)id == drs.b;
    } else
        right = (53u + k) % 12u == drs.b % 12u;
    if (right) {
        drs.asked = 0;
        drs.reveal = 1;
        drs.hint = 0xFF;
        drs.streak++;
        if (drs.streak > drs.best)
            drs.best = drs.streak;
        str_cpy(m, "YES: ", 6);
        if (d == DRS_NOTES)
            str_cpy(m + 5, dr_pc_name(drs.b % 12u), 3);
        else if (d == DRS_INTERVALS)
            str_cpy(m + 5, DR_IVL_NAME[drs.b - drs.a], 20);
        else {
            uint32_t root;
            int8_t iv[4];
            dr_chord_tones(drs.b, &root, iv);
            str_cpy(m + 5, dr_pc_name(root), 3);
            str_cpy(m + str_len(m), DR_CHORD_Q[drs.b % 11u], 6);
            str_cpy(m + str_len(m), "  ", 3);
            str_cpy(m + str_len(m), DR_CHORD_RN[drs.b % 11u], 8);
        }
        if (++drs.run >= 3u && drs.pool[d] < DR_POOLN[d]) {   /* three in a row: one more to tell apart */
            drs.run = 0;
            drs.pool[d]++;
            str_cpy(m + str_len(m), "  +1 NEW", 9);
        }
        dr_say(m);
        drs.next_ms = fm1_ms + 1400u;
    } else {
        drs.streak = 0;
        drs.run = 0;
        if (++drs.misses >= 2u)                          /* the right key glows */
            drs.hint = (uint8_t)(d == DRS_CHORDS ? 0xFE : (drs.b - 53u));
        dr_say(drs.misses >= 2u ? "THE GLOWING KEY. LISTEN AGAIN." : "NOT THAT ONE. LISTEN AGAIN.");
        drs.next_ms = fm1_ms + 700u;
        drs.asked = 0;
        drs.reveal = 2;                                  /* (2: ask the same again) */
    }
    drm.dirty |= DR_D_NOTE;
}

/* TRACE: a song to learn at your own pace; the next key lights, a wrong key changes nothing. OCT- / OCT+ the song,
 * PLAY hears it (any key stops it). At the end, a moment, then from the top. */
static struct {
    uint8_t song, pos, done, demo, dpos;
    uint32_t done_ms, dnext;
} drt DR_POOL;
static uint32_t dr_trace_skip(uint32_t pos)   /* the next note from pos, past rests (n: the end) */
{
    const dr_song_t *sg = &DR_SONGS[drt.song % DR_NSONGS];
    while (pos < sg->n && !sg->nd[2u * pos])
        pos++;
    return pos;
}
static int32_t dr_trace_key(void)             /* the key of the next note, -1 none */
{
    const dr_song_t *sg = &DR_SONGS[drt.song % DR_NSONGS];
    if (drt.demo)
        return drt.dpos && sg->nd[2u * (drt.dpos - 1u)] ? (int32_t)sg->nd[2u * (drt.dpos - 1u)] - 53 : -1;
    return drt.pos < sg->n ? (int32_t)sg->nd[2u * drt.pos] - 53 : -1;
}
static void dr_trace_start(uint32_t song)
{
    dr_play_stop();
    drt.song = (uint8_t)(song % DR_NSONGS);
    drt.pos = (uint8_t)dr_trace_skip(0);
    drt.done = drt.demo = 0;
    drm.dirty |= DR_D_NOTE | DR_D_LINE;
}
static void dr_trace_press(uint32_t k)
{
    const dr_song_t *sg = &DR_SONGS[drt.song % DR_NSONGS];
    if (drt.demo) {                                      /* a key stops the demonstration */
        drt.demo = 0;
        dr_play_stop();
        drm.dirty |= DR_D_NOTE;
        return;
    }
    if (drt.done || drt.pos >= sg->n || (int32_t)k != (int32_t)sg->nd[2u * drt.pos] - 53)
        return;
    drt.pos = (uint8_t)dr_trace_skip(drt.pos + 1u);
    if (drt.pos >= sg->n) {
        drt.done = 1;
        drt.done_ms = fm1_ms;
        dr_say("THE END. AGAIN FROM THE TOP");
    }
    drm.dirty |= DR_D_NOTE;
}
static void dr_trace_poll(void)
{
    const dr_song_t *sg = &DR_SONGS[drt.song % DR_NSONGS];
    if (drt.done && fm1_ms - drt.done_ms > 2600u)
        dr_trace_start(drt.song);
    if (drt.demo && (int32_t)(fm1_ms - drt.dnext) >= 0) {   /* the demonstration: a note at a time */
        uint32_t eighth = 30000u / sg->bpm, len;
        if (drt.dpos >= sg->n) {
            drt.demo = 0;
            drm.dirty |= DR_D_NOTE;
            return;
        }
        len = sg->nd[2u * drt.dpos + 1u] * eighth;
        if (sg->nd[2u * drt.dpos])
            dr_play(sg->nd[2u * drt.dpos], 0, len * 9u / 10u);
        drt.dpos++;
        drt.dnext = fm1_ms + len;
        drm.dirty |= DR_D_NOTE;
    }
}

/* how the keys play: entering and leaving SCRY and TRACE set them up and clean them away */
static void dr_kmode_set(uint32_t m)
{
    dr_play_stop();
    dr_castkeys = 0;
    drt.demo = 0;
    dr_kmode = (uint8_t)m;
    if (m == DRK_SCRY || m == DRK_TRACE) {
        dra_set(0);                                      /* (the arp too: these modes play their own notes) */
        drm.agrp = 0;
        drm.dirty |= DR_D_CARDS | DR_D_LINE;
        song.octave = 0;                                 /* (the keys at their own notes: OCT picks the drill or the song) */
        dr_beat_play(0);                                 /* (and quiet, for the ear) */
    }
    if (m == DRK_SCRY) {
        if (!drs.pool[0]) {
            drs.pool[0] = DR_POOL0[0];
            drs.pool[1] = DR_POOL0[1];
            drs.pool[2] = DR_POOL0[2];
        }
        dr_castkeys = drs.drill == DRS_CHORDS;
        drs.asked = 0;
        drs.next_ms = fm1_ms + 900u;
        drs.reveal = 0;
    } else if (m == DRK_TRACE)
        dr_trace_start(drt.song);
    drm.dirty |= DR_D_NOTE | DR_D_LINE;
}


/* what was just played, as Melodee's HOME names it (ui_graph.c chord_of): a chord, else the notes; 0 = none.
 * WEAVE and CAST: the chord the black keys picked, and its numeral (rn) */
static uint32_t dr_note_label(char *big, char *small, const char **rn)
{
    uint32_t bits[4], i, n = 0, pcs = 0, root = 0, bass = 0;
    const char *q;
    fm1_irq_off();
    for (i = 0; i < 4u; i++)
        bits[i] = live_last[i];
    fm1_irq_on();
    for (i = 0; i < 128u; i++)
        if ((bits[i >> 5] >> (i & 31u)) & 1u) {
            if (!n)
                bass = i;
            pcs |= 1u << (i % 12u);
            n++;
        }
    big[0] = small[0] = 0;
    *rn = 0;
    if (drum_track(&trk[0])) {                           /* a drum: the one last struck, by name */
        if (drm.drum)
            str_cpy(big, drum_lane_name(&trk[0], drm.drum - 1u), 8);
        return drm.drum;
    }
    if (dr_kmode == DRK_WEAVE || dr_kmode == DRK_CAST) {
        uint32_t r;
        int8_t iv[4];
        dr_chord_tones(dr_chord, &r, iv);
        big[0] = dr_pc_name(r)[0];
        big[1] = 0;
        str_cpy(small, dr_pc_name(r) + 1, 3);           /* (its accidental, if any) */
        str_cpy(small + str_len(small), DR_CHORD_Q[dr_chord % 11u], 8);
        *rn = DR_CHORD_RN[dr_chord % 11u];
        return 1;
    }
    if (!n)
        return 0;
    q = n > 1u ? chord_of(pcs, bass % 12u, &root) : 0;
    if (q) {
        str_cpy(big, N_NOTE[root], 4);
        str_cpy(small, q, 12);
    } else
        note_name(big, bass);
    return n;
}

/* SCRY and TRACE's chip: what to do or what it was (a), the score or the place in the song (b) */
static void dr_quiz_lines(char *a, char *b)
{
    if (dr_kmode == DRK_SCRY) {
        static const char *const Q[3] = {"WHICH NOTE?", "AND THE SECOND?", "WHICH CHORD?"};
        if (drs.reveal == 1u) {                          /* right: the answer, named */
            if (drs.drill == DRS_NOTES)
                str_cpy(a, dr_pc_name(drs.b % 12u), 24);
            else if (drs.drill == DRS_INTERVALS)
                str_cpy(a, DR_IVL_NAME[(drs.b - drs.a) % 13u], 24);
            else {
                uint32_t root;
                int8_t iv[4];
                dr_chord_tones(drs.b, &root, iv);
                str_cpy(a, dr_pc_name(root), 24);
                str_cpy(a + str_len(a), DR_CHORD_Q[drs.b % 11u], 8);
            }
        } else
            str_cpy(a, drs.asked ? Q[drs.drill % 3u] : "LISTEN", 24);
        str_cpy(b, "STREAK ", 24);
        fmt_int(b + str_len(b), drs.streak);
        str_cpy(b + str_len(b), "   BEST ", 9);
        fmt_int(b + str_len(b), drs.best);
    } else {
        const dr_song_t *sg = &DR_SONGS[drt.song % DR_NSONGS];
        int32_t k = dr_trace_key();
        uint32_t i, at = 0, all = 0;
        if (drt.demo)
            str_cpy(a, "LISTEN", 24);
        else if (drt.done || k < 0)
            str_cpy(a, "THE END", 24);
        else {
            str_cpy(a, "NEXT  ", 24);
            str_cpy(a + str_len(a), (sg->flats ? DR_FLAT : DR_SHARP)[(53u + (uint32_t)k) % 12u], 3);
        }
        for (i = 0; i < sg->n; i++)                      /* (rests not counted) */
            if (sg->nd[2u * i]) {
                all++;
                at += i < (drt.demo ? drt.dpos : drt.pos);
            }
        str_cpy(b, "NOTE ", 24);
        fmt_int(b + str_len(b), (int32_t)(at + (at < all && !drt.demo)));
        str_cpy(b + str_len(b), " OF ", 5);
        fmt_int(b + str_len(b), (int32_t)all);
    }
}

/* the note label: a chip at the scene's top left (redrawn alone when it changes); the mode's at the top right */
static void dr_draw_note(void)
{
    char big[8], small[12];
    const char *rn;
    dr_scene_rows(DR_Y_SCENE, 40);
    if (dr_kmode == DRK_SCRY || dr_kmode == DRK_TRACE) {
        char a[24], b[24];
        int32_t w, wb;
        dr_quiz_lines(a, b);
        w = text_w(&AF_M, a);
        wb = text_w(&AF_S, b);
        w = (w > wb ? w : wb) + 14;
        cv_rrect(6, 3, w, 34, 6, DR_SURF, DR_BG);
        cv_text_on(13, 4, &AF_M, a, DR_GOLD, DR_SURF);
        cv_text_on(13, 21, &AF_S, b, DR_TEAL, DR_SURF);
    } else if (dr_note_label(big, small, &rn)) {
        int32_t w = text_w(&AF_L, big) + (small[0] ? text_w(&AF_M, small) + 2 : 0) + (rn ? text_w(&AF_M, rn) + 8 : 0) + 14;
        cv_rrect(6, 4, w, 32, 6, DR_SURF, DR_BG);
        w = cv_text_on(13, 2, &AF_L, big, DR_TEXT, DR_SURF);
        if (small[0])
            w = cv_text_on(w + 2, 13, &AF_M, small, DR_GOLD, DR_SURF);
        if (rn)
            cv_text_on(w + 8, 13, &AF_M, rn, DR_TEAL, DR_SURF);
    }
    if (dr_kmode != DRK_SOLO) {                           /* the mode and its key: "WEAVE  G" */
        char m[20];
        int32_t w;
        str_cpy(m, DR_KMODE_NAME[dr_kmode % 5u], 8);
        if (dr_kmode == DRK_SCRY)                        /* "SCRY" (its drill on the line), "TRACE  3/14", "WEAVE  G" */
            ;
        else if (dr_kmode == DRK_TRACE) {
            str_cpy(m + str_len(m), "  ", 3);
            fmt_int(m + str_len(m), drt.song + 1);
            str_cpy(m + str_len(m), "/", 2);
            fmt_int(m + str_len(m), (int32_t)DR_NSONGS);
        } else {
            str_cpy(m + str_len(m), "  ", 3);
            str_cpy(m + str_len(m), dr_pc_name(dr_key), 3);
        }
        w = text_w(&AF_S, m) + 12;
        cv_rrect(234 - w, 4, w, 18, 5, DR_SURF, DR_BG);
        cv_text_on(240 - w, 5, &AF_S, m, DR_TEAL, DR_SURF);
    }
    cv_blit(0, DR_Y_SCENE);
}

/* The battery, as one of the Keeper's jars at the header's right (an idea from u/SillyMe2079 on r/MVaveFM1, who asked
 * how much charge was left). The glow inside is the charge, read as the full Melodee reads it (ui_draw.c batt_shown):
 * three bars gold and smiling, two teal and awake, one pink and sleepy, none an empty jar that blinks. On USB power
 * the glow bubbles up and up, and a sparkle twinkles over the cork. Before the first reading: the jar, empty and still.
 * dr_jar_state: the level (0..4, 5 not read yet) and the animation's phase, as one byte */
#define DR_JAR_X 186                         /* its left: 11 x 19, rows 2..20 */
#define DR_JAR_Y 2
static uint32_t dr_jar_state(void)
{
    int32_t l = batt_shown();
    if (l < 4 && !song.batt_raw)
        return 5u << 4;
    if (l == 4)
        return 4u << 4 | (fm1_ms / 350u) % 4u;
    return (uint32_t)l << 4 | (l == 0 ? (fm1_ms / 500u) & 1u : 0u);
}

static void dr_draw_jar(void)
{
    static const uint8_t FILL[4] = {0, 4, 8, 12};       /* the glow's height, rows of the 12 inside */
    uint32_t st = dr_jar_state(), l = st >> 4, ph = st & 15u, h;
    int32_t x = DR_JAR_X, y = DR_JAR_Y, fy;
    uint16_t glass = l == 0 && ph ? DR_RGB(255, 120, 150) : DR_MID, glow, eye = DR_BG;
    drm.jar = (uint8_t)st;
    cv_rect(x + 3, y, 5, 1, DR_RGB(196, 142, 92));       /* the cork, lit on top */
    cv_rect(x + 3, y + 1, 5, 2, DR_RGB(150, 100, 60));
    cv_rect(x + 2, y + 3, 7, 1, glass);                  /* the rim, then the glass and the dark inside */
    cv_rrect(x, y + 4, 11, 15, 4, glass, DR_BG);
    cv_rrect(x + 1, y + 5, 9, 13, 3, DR_RGB(24, 16, 46), glass);
    {                                                    /* a bolt beside it, so it reads as the battery */
        static const char *BOLT[8] = {"...##", "..##.", ".##..", "#####", "..##.", ".##..", ".#...", "#...."};
        uint16_t bc = l == 4u || l == 3u ? DR_GOLD : l == 2u ? DR_TEAL : l == 1u ? DR_RGB(255, 120, 150) : glass;
        uint32_t r, k;
        for (r = 0; r < 8u; r++)                         /* (in the glow's colour) */
            for (k = 0; k < 5u; k++)
                if (BOLT[r][k] == '#')
                    cv_pset(x - 7 + (int32_t)k, y + 7 + (int32_t)r, bc);
    }
    if (l >= 5u)
        return;
    h = l == 4u ? 4u + ph * 3u : FILL[l];                /* (USB: rising 4, 7, 10, 13, and again) */
    if (h > 12u)
        h = 12u;
    glow = l == 4u || l == 3u ? DR_GOLD : l == 2u ? DR_TEAL : DR_RGB(255, 120, 150);
    fy = y + 17 - (int32_t)h;
    if (h)
        cv_rrect(x + 1, fy, 9, (int32_t)h + 1, h >= 6u ? 3 : 2, glow, glass);
    if (h >= 8u) {                                       /* a face on the glow: eyes, and a smile when full */
        cv_rect(x + 3, fy + 3, 1, 2, eye);
        cv_rect(x + 7, fy + 3, 1, 2, eye);
        if (l >= 3u) {
            cv_pset(x + 3, fy + 6, eye); cv_pset(x + 7, fy + 6, eye);
            cv_rect(x + 4, fy + 7, 3, 1, eye);
        }
    } else if (h >= 4u) {                                /* sleepy: the eyes shut */
        cv_rect(x + 2, fy + 2, 2, 1, eye);
        cv_rect(x + 7, fy + 2, 2, 1, eye);
    }
    if (l == 4u) {                                       /* a bubble on its way up, and the sparkle */
        cv_pset(x + 5, fy - 2, DR_GOLD);
        if (ph & 1u) {
            cv_pset(x + 10, y, DR_TEXT);
            cv_pset(x + 9, y + 1, DR_TEXT); cv_pset(x + 10, y + 1, DR_GOLD); cv_pset(x + 11, y + 1, DR_TEXT);
            cv_pset(x + 10, y + 2, DR_TEXT);
        }
    }
}

static void dr_draw_head(void)
{
    const dr_char_t *c = &DR_CAST[dr.ch];
    char n[8];
    int32_t w = text_w(&AF_S, c->tag);
    fmt_int(n, dr.ch + 1);
    str_cpy(n + str_len(n), "/", 2);
    fmt_int(n + str_len(n), (int32_t)DR_NCHAR);
    cv_begin(240, DR_H_HEAD, DR_BG);
    cv_text_on(8, 2, &AF_M, c->name, DR_GOLD, DR_BG);
    cv_rrect(175 - w - 10, 3, w + 10, 16, 4, DR_SURF, DR_BG);  /* (the tag ends before the battery jar) */
    cv_text_on(175 - w - 5, 4, &AF_S, c->tag, DR_TEAL, DR_SURF);
    dr_draw_jar();
    if (drb.on) {                                        /* a beat playing: its tempo, a dot that ticks on the beat */
        fmt_int(n, song.g[G_BPM]);
        cv_rrect(205, 9, 6, 6, 3, drb.q == 1u ? DR_GOLD : (drb.q & 1u) ? DR_PLUM : DR_DIM, DR_BG);
        cv_text_on(214, 4, &AF_S, n, DR_GOLD, DR_BG);
    } else
        cv_text_on(205, 4, &AF_S, n, DR_DIM, DR_BG);
    cv_rect(0, DR_H_HEAD - 1, 240, 1, DR_PLUM);
    cv_blit(0, 0);
}

/* the line under the header: the character's, or a message for a moment (OCT, the HOME + SAVE countdown) */
static void dr_draw_line(void)
{
    const char *t = 0;
    uint32_t c = DR_MID;
    cv_begin(240, 16, DR_BG);
    if (drm.msg[0])
        t = drm.msg, c = DR_TEAL;
    else if (drm.codex)
        t = "CODEX", c = DR_TEAL;
    else if (drm.agrp) {                                 /* the arp's group, and its steps: hits filled, now gold */
        uint32_t k, n = dra.p[DRA_STEPS], h = dra.p[DRA_HITS], x0 = 232u - n * 7u;
        cv_text_on(8, 1, &AF_S, DRA_GROUP[drm.agrp - 1u], DR_TEAL, DR_BG);
        for (k = 0; k < n; k++)
            cv_rrect((int32_t)(x0 + k * 7u), 5, 5, 5, 2,
                     dra.on && drm.astep == k + 1u ? DR_GOLD : (k * (h < n ? h : n)) % n < h ? DR_TEXT : DR_PLUM, DR_BG);
    }
    else if (dr_kmode == DRK_SCRY)
        t = DR_SCRY_LINE[drs.drill % 3u];
    else if (dr_kmode == DRK_TRACE)
        t = DR_SONGS[drt.song % DR_NSONGS].title;
    else
        t = DR_CAST[dr.ch].line;
    if (t)
        cv_text_on(8, 1, &AF_S, t, c, DR_BG);
    cv_blit(0, DR_Y_LINE);
}

/* "RESO|ENV AMT" -> "RESO", "ENV AMT" (16 bytes each) */
static void dr_under_lines(const char *u, char *a, char *b)
{
    uint32_t j = 0;
    while (u[j] && u[j] != '|')
        j++;
    str_cpy(a, u, j + 1 < 16u ? j + 1 : 16u);
    str_cpy(b, u[j] ? u + j + 1 : "", 16);
}

/* every text Double Rainbow draws, measured in its font against its room: how many do not fit (0 = all do;
 * web/emu/dr_test.mjs checks it) */
static uint32_t dr_text_check(void)
{
    uint32_t k, i, bad = 0;
    char a[16], b[16];
    for (k = 0; k < DR_NCHAR; k++) {
        const dr_char_t *c = &DR_CAST[k];
        bad += text_w(&AF_M, c->name) > 150;
        bad += k < 5u && text_w(&AF_S, DR_KMODE_HELP[k]) > 224;
        bad += text_w(&AF_S, c->line) > 224;
        bad += k < 3u && text_w(&AF_S, DR_SCRY_LINE[k]) > 224;
        bad += text_w(&AF_L, dr_tx(k, DRX_TITLE)) > 224;
        bad += text_w(&AF_M, dr_tx(k, DRX_ENTRY)) > 224;
        bad += text_w(&AF_S, dr_tx(k, DRX_WHEN)) > 224;
        for (i = 0; i < 6u; i++)
            bad += text_w(&AF_S, dr_tx(k, DRX_LORE + i)) > 224;
        bad += text_w(&AF_S, dr_tx(k, DRX_SUB)) > 224;
        for (i = 0; i < 6u; i++)
            bad += text_w(&AF_S, dr_tx(k, DRX_BODY + i)) > 224;
        for (i = 0; i < 4u; i++)
            bad += text_w(&AF_S, dr_tx(k, DRX_TIP + i)) > 216;
        for (i = 0; i < 4u; i++) {
            bad += text_w(&AF_S, c->m[i].name) > 51;
            dr_under_lines(c->m[i].under, a, b);
            bad += text_w(&AF_S, a) > 51;
            bad += text_w(&AF_S, b) > 51;
        }
    }
    for (k = 0; k < DRA_N; k++) {                        /* the arp's cards: their names, every value */
        bad += text_w(&AF_S, DRA_K[k].name) > 51;
        for (i = DRA_K[k].lo; i <= DRA_K[k].hi; i++) {
            dra_text(k, i, a);
            bad += text_w(text_w(&AF_M, a) > 47 ? &AF_S : &AF_M, a) > 47;
        }
    }
    for (k = 0; k < DRA_NGRP; k++)
        bad += text_w(&AF_S, DRA_GROUP[k]) > 100;
    for (k = 0; k < DR_NSONGS; k++)                      /* TRACE: the titles on the line, who wrote them */
        bad += text_w(&AF_S, DR_SONGS[k].title) > 224 || text_w(&AF_S, DR_SONGS[k].who) > 224;
    for (k = 0; k < 13u; k++)                            /* SCRY: its answers in the chip (left of "SCRY"), on the line */
        bad += text_w(&AF_M, DR_IVL_NAME[k]) > 160 || text_w(&AF_S, DR_IVL_NAME[k]) > 150;
    return bad;
}

static void dr_draw_cards(void)
{
    const dr_char_t *c = &DR_CAST[dr.ch];
    uint32_t i;
    cv_begin(240, 240 - DR_Y_CARDS, DR_BG);
    for (i = 0; drm.agrp && i < 4u; i++) {               /* the arp's settings: four of its twelve, teal */
        uint32_t k = (drm.agrp - 1u) * 4u + i, v = dra.p[k], lo = DRA_K[k].lo, hi = DRA_K[k].hi;
        int32_t x = 3 + (int32_t)i * 59;
        char s[12];
        dra_text(k, v, s);
        cv_rrect(x, 2, 55, 37, 5, DR_SURF, DR_BG);
        cv_text_on(x + 5, 3, &AF_S, DRA_K[k].name, DR_TEAL, DR_SURF);
        cv_text_on(x + 5, 15, text_w(&AF_M, s) > 47 ? &AF_S : &AF_M, s, DR_TEXT, DR_SURF);
        cv_rect(x + 5, 33, 45, 2, DR_PLUM);
        if (v > lo)
            cv_rect(x + 5, 33, (int32_t)(45u * (v - lo) / (hi - lo)), 2, DR_TEAL);
    }
    for (i = 0; !drm.agrp && i < 4u; i++) {
        int32_t x = 3 + (int32_t)i * 59, v = dr.mv[dr.ch][i];
        cv_rrect(x, 2, 55, 37, 5, DR_SURF, DR_BG);
        cv_text_on(x + 5, 3, &AF_S, c->m[i].name, drm.under ? DR_MID : DR_GOLD, DR_SURF);
        if (drm.under) {                                 /* EDIT held: "RESO|ENV AMT" as two lines */
            char a[16], b[16];
            dr_under_lines(c->m[i].under, a, b);
            cv_text_fit(x + 3, 15, &AF_S, a, DR_TEXT, DR_SURF, 51);
            if (b[0])
                cv_text_fit(x + 3, 26, &AF_S, b, DR_TEXT, DR_SURF, 51);
        } else {
            char s[8];
            const dr_route_t *pr = &c->m[i].r[0];
            if (pr->kind == DR_PRESET) {                 /* the tone: A-1 .. B-8, as the CZ-1 numbers tones */
                s[0] = (char)('A' + (v - 1) / 8);
                s[1] = '-';
                s[2] = (char)('1' + (v - 1) % 8);
                s[3] = 0;
                v = (v - pr->lo) * 100 / (pr->hi - pr->lo);
            } else {
                fmt_int(s, v);
                str_cpy(s + str_len(s), "%", 2);
            }
            cv_text_on(x + 5, 15, &AF_M, s, DR_TEXT, DR_SURF);
            cv_rect(x + 5, 33, 45, 2, DR_PLUM);
            if (v)
                cv_rect(x + 5, 33, 45 * v / 100, 2, DR_GOLD);
        }
    }
    cv_blit(0, DR_Y_CARDS);
}

/* the codex: page 0 the ledger, 1 the engine's story, 2 something to try; the whole area under the line */
static void dr_draw_codex(void)
{
    uint32_t k = dr.ch;
    uint32_t i;
    char pg[24] = "PRESETS: page 1/3";
    cv_begin(240, 100, DR_BG);
    if (drm.page == 0) {
        cv_text_on(8, 0, &AF_S, "THE KEEPER'S LEDGER", DR_TEAL, DR_BG);
        cv_text_on(8, 17, &AF_M, dr_tx(k, DRX_ENTRY), DR_GOLD, DR_BG);
        cv_text_on(8, 37, &AF_S, dr_tx(k, DRX_WHEN), DR_MID, DR_BG);
        for (i = 0; i < 3u; i++)
            cv_text_on(8, 55 + (int32_t)i * 15, &AF_S, dr_tx(k, DRX_LORE + i), DR_TEXT, DR_BG);   /* (the third ends at row 100) */
    } else if (drm.page == 1) {
        cv_text_on(8, 0, &AF_L, dr_tx(k, DRX_TITLE), DR_GOLD, DR_BG);
        cv_text_on(8, 33, &AF_S, dr_tx(k, DRX_SUB), DR_MID, DR_BG);
        for (i = 0; i < 3u; i++)
            cv_text_on(8, 54 + (int32_t)i * 15, &AF_S, dr_tx(k, DRX_BODY + i), DR_TEXT, DR_BG);
    } else {
        cv_rrect(4, 2, 232, 96, 6, DR_SURF, DR_BG);
        cv_text_on(12, 6, &AF_S, "TRY THIS", DR_TEAL, DR_SURF);
        for (i = 0; i < 4u; i++)
            cv_text_on(12, 26 + (int32_t)i * 16, &AF_S, dr_tx(k, DRX_TIP + i), DR_TEXT, DR_SURF);
    }
    cv_blit(0, DR_Y_SCENE);
    cv_begin(240, 102, DR_BG);
    for (i = 3; drm.page < 2u && i < 6u; i++)
        cv_text_on(8, (int32_t)(i - 3u) * 15, &AF_S, dr_tx(k, (drm.page ? DRX_BODY : DRX_LORE) + i), DR_TEXT,
                   DR_BG);
    pg[14] = (char)('1' + drm.page);
    cv_text_on(8, 84, &AF_S, pg, DR_DIM, DR_BG);
    cv_text_r(232, 84, &AF_S, "SCL: close", DR_DIM, DR_BG);
    cv_blit(0, DR_Y_SCENE + 100);
}

static void dr_say(const char *s)
{
    str_cpy(drm.msg, s, sizeof drm.msg);
    drm.msg_t0 = fm1_ms;
    drm.dirty |= DR_D_LINE;
}

/* the LEDs: every key glows, a held key is lit; the buttons Double Rainbow uses glow, SCL lit in the codex,
 * EDIT while held, OCT- / OCT+ while the keys are shifted */
static void dr_leds(void)
{
    static const uint8_t USED[] = {B_SCL, B_EDIT, B_GLO, B_HOME, B_SAVE, B_OCTDN, B_OCTUP, B_PLAY, B_SEQ, B_REC, B_ARP};
    uint8_t nl[FM1_NCOL] = {0}, nd[FM1_NCOL] = {0}, nb[FM1_NCOL] = {0};
    uint32_t k, c, guide = 0, blink = (fm1_ms / 160u) & 1u;
    if (dr_kmode == DRK_SCRY) {                           /* SCRY: the home note or the first note lit, the hint blinking */
        if (drs.asked && drs.drill != DRS_CHORDS)
            guide |= 1u << (drs.a - 53u);
        if (drs.hint != 0xFF && blink) {
            if (drs.hint != 0xFE)
                guide |= 1u << drs.hint;
            else
                for (k = 0; k < 27u; k++)
                    guide |= (uint32_t)(dr_chord_of_key(k) == (int32_t)drs.b) << k;
        }
    } else if (dr_kmode == DRK_TRACE && dr_trace_key() >= 0)   /* TRACE: the next key (the demo: the note it plays) */
        guide = 1u << dr_trace_key();
    for (k = 0; k < 27u; k++) {
        led_put(nl, 14u + k, (int)(((fm1_in.notes | guide) >> k) & 1u));
        led_put(nd, 14u + k, 1);
    }
    for (k = 0; k < NELEM(USED); k++)
        led_put(nb, panel.btn[USED[k]], 1);
    led_put(nl, panel.btn[B_PLAY], (dr_kmode == DRK_TRACE && drt.demo) || drb.on);   /* (the beat, or TRACE's demo) */
    led_put(nl, panel.btn[B_REC], drb.on ? beat_pos < seq_beat_samples() / 6u     /* REC: the beat, or the tap */
                                         : drb.tap_t && fm1_ms - drb.tap_t < 120u);
    led_put(nl, panel.btn[B_ARP], dra.on);
    led_put(nl, panel.btn[B_SCL], drm.codex);
    led_put(nl, panel.btn[B_EDIT], drm.under);
    led_put(nl, panel.btn[B_OCTDN], song.octave < 0);
    led_put(nl, panel.btn[B_OCTUP], song.octave > 0);
    fm1_led_dim_mask[0] = LIGHTS_MASK[settings_lights % LIGHTS_N];
    fm1_led_dim_mask[1] = BTN_DIM_MASK;
    for (c = 0; c < FM1_NCOL; c++) {
        fm1_led_dim[0][c] = (uint8_t)(nd[c] | nl[c]);
        fm1_led_dim[1][c] = nb[c];
        fm1_led[c] = nl[c];
    }
}

/* ---- the beats (after Rainbow mode's): each character's own, Melodee's sequencer playing the drums on track 4 (the
 * 808 kit) and a bass line on track 2 (ANALOG SQR BASS), 16 steps of 1/16; track 3 rests. PLAY starts and stops it
 * (SOLO, WEAVE, CAST; SCRY and TRACE want quiet), SEQ the next beat, SEQ held with SELECT the tempo. The bass is
 * written on C, on roots, fifths and octaves, and moved to the key (SOLO) or to the chord a black key picked (WEAVE,
 * CAST), so it follows the hand. The character bobs on each beat. Drum lanes: kick, snare, clap, closed hat, open
 * hat, tom, rim, cowbell, 'x' a hit; bass: MIDI notes on C, 0 a rest, 1 the note before held on. */
typedef struct {
    const char *name;
    uint8_t bpm, dlvl, blvl;                 /* the tempo, the kit's and the bass's P_LEVEL */
    const char *lane[NLANE];
    uint8_t bass[16];
} dr_beat_t;
static const dr_beat_t DR_BEATS[DR_NCHAR] = {   /* the cast's order */
    {"VELVET", 84, 90, 100,                      /* Vesper: a slow, dramatic half time */
     {"x.........x.....", "........x.......", 0, "x.x.x.x.x.x.x.x.", "..............x.", 0, 0, 0},
     {36, 1, 1, 1, 1, 1, 1, 1, 43, 1, 1, 1, 31, 1, 1, 1}},
    {"GLASS", 122, 89, 99,                       /* Shard: crisp and clean */
     {"x...x...x...x...", 0, "....x.......x...", "..x...x...x...x.", 0, 0, "x..x..x...x..x..", 0},
     {36, 0, 0, 36, 0, 0, 48, 0, 36, 0, 0, 36, 0, 43, 0, 0}},
    {"STORM", 128, 86, 94,                       /* Squall: rolling toms, open hats */
     {"x..x..x...x..x..", "....x.......x...", 0, 0, "x...x...x...x...", "............xxxx", 0, 0},
     {36, 0, 0, 36, 0, 0, 36, 0, 36, 0, 0, 36, 0, 0, 43, 0}},
    {"JITTERS", 138, 91, 101,                    /* Wick: nervous hats, never still */
     {"x.......x.x.....", "....x.......x...", 0, "xxxxxxxxxxxxxxxx", 0, 0, 0, 0},
     {36, 0, 36, 0, 0, 0, 36, 0, 43, 0, 43, 0, 0, 0, 48, 0}},
    {"CLOCKWORK", 108, 98, 108,                  /* Tock: tick, tock */
     {"x.......x.......", "....x.......x...", 0, 0, 0, 0, "x.x.x.x.x.x.x.x.", "....x.......x..."},
     {36, 0, 0, 0, 43, 0, 0, 0, 36, 0, 0, 0, 43, 0, 0, 0}},
    {"ARCADE", 150, 84, 92,                      /* Mote: a chip tune's bounce */
     {"x...x...x...x...", "....x.......x...", 0, "x.x.x.x.x.x.x.x.", 0, 0, 0, 0},
     {36, 48, 36, 48, 36, 48, 36, 48, 43, 55, 43, 55, 41, 53, 43, 55}},
    {"UNDERTOW", 76, 96, 108,                    /* Murk: a deep, slow dub */
     {"x.......x.......", 0, 0, "..x...x...x...x.", "......x.......x.", 0, "....x.......x...", 0},
     {36, 1, 1, 0, 0, 0, 36, 0, 31, 1, 1, 0, 0, 0, 0, 0}},
    {"SQUELCH", 124, 90, 96,                     /* Bog: four on the floor, for the acid */
     {"x...x...x...x...", 0, "....x.......x...", 0, "..x...x...x...x.", 0, 0, 0},
     {36, 0, 0, 36, 0, 0, 36, 0, 36, 0, 0, 36, 0, 0, 43, 0}},
    {"MOONLIT", 82, 96, 106,                     /* Hush: a quiet, nodding night beat */
     {"x......x..x.....", "....x.......x...", 0, "x.x.x.x.x.x.x.x.", 0, 0, "...........x....", 0},
     {36, 1, 1, 0, 0, 0, 0, 36, 1, 0, 31, 1, 0, 0, 0, 0}},
    {"LOCKPICK", 104, 90, 100,                   /* Tumbler: funk, full of corners */
     {"x..x......x..x..", "....x..x.x..x...", 0, "x.x.x.x.x.x.x.x.", "......x.......x.", 0, 0, 0},
     {36, 0, 0, 36, 0, 0, 48, 0, 0, 36, 0, 43, 0, 46, 48, 0}},
    {"SHINY", 118, 90, 100,                      /* Glint: disco */
     {"x...x...x...x...", 0, "....x.......x...", "x.x.x.x.x.x.x.x.", "..x...x...x...x.", 0, 0, 0},
     {36, 0, 48, 0, 36, 0, 48, 0, 36, 0, 48, 0, 43, 0, 48, 0}},
    {"PARADE", 100, 89, 99,                      /* Hermit: a brass band's street beat */
     {"x..x....x..x....", "..x..x.x..x..x.x", 0, "xxxxxxxxxxxxxxxx", 0, 0, 0, "x...x...x...x..."},
     {36, 0, 0, 43, 36, 0, 0, 43, 36, 0, 0, 43, 36, 0, 0, 43}},
    {"DEEP DOWN", 86, 92, 96,                    /* Burrow: a slow, heavy nod (the bass is his) */
     {"x.....x...x.....", "........x.......", 0, "x.x.x.x.x.x.x.x.", 0, 0, 0, 0},
     {36, 0, 0, 0, 0, 0, 0, 0, 31, 0, 0, 0, 0, 0, 0, 0}},
    {"WOODBLOCK", 112, 90, 98,                   /* Pip: a clave, tapped */
     {"x.......x.......", 0, 0, "x.x.x.x.x.x.x.x.", 0, 0, "x..x..x...x.x...", "....x.......x..."},
     {36, 0, 0, 43, 0, 0, 36, 0, 0, 0, 43, 0, 48, 0, 0, 0}},
    {"AFTERGLOW", 92, 92, 102,                   /* Echo: half time, with room for her repeats */
     {"x.........x.....", "........x.......", 0, "..x...x...x...x.", "......x.......x.", 0, 0, 0},
     {36, 1, 1, 1, 1, 1, 1, 1, 41, 1, 1, 1, 43, 1, 1, 1}},
    {"A=440", 100, 90, 100,                      /* Fork: a metronome's tick, with a long bass note */
     {"x...............", 0, 0, 0, 0, 0, "x...x...x...x...", "x.......x......."},
     {45, 1, 1, 1, 1, 1, 1, 1, 52, 1, 1, 1, 1, 1, 1, 1}},
    {"PROCESSION", 108, 90, 98,                  /* Ants: a steady march of tiny feet */
     {"x.......x.......", "....x.......x...", 0, "xxxxxxxxxxxxxxxx", 0, 0, "x.x.x.x.x.x.x.x.", 0},
     {36, 0, 43, 0, 36, 0, 43, 0, 41, 0, 48, 0, 36, 0, 43, 0}},
    {"MOONRISE", 76, 94, 100,                    /* Rabbit: slow, warm, wide */
     {"x.........x.....", "........x.......", 0, "x.x.x.x.x.x.x.x.", 0, 0, 0, 0},
     {36, 1, 1, 1, 1, 1, 1, 1, 41, 1, 1, 1, 43, 1, 1, 1}},
    {"SPINNING", 132, 88, 98,                    /* Top: a round, rolling ride */
     {"x.x.x.x.x.x.x.x.", 0, 0, "xxxxxxxxxxxxxxxx", 0, "......x.......x.", 0, 0},
     {36, 0, 43, 0, 48, 0, 43, 0, 36, 0, 43, 0, 48, 0, 43, 0}},
    {"STONEFALL", 94, 90, 98,                    /* Cairn: clacks and knocks */
     {"x.....x...x.....", 0, 0, 0, 0, "....x.......x...", "x.x...x.x...x.x.", "..x.......x....."},
     {36, 0, 0, 0, 43, 0, 0, 0, 36, 0, 0, 0, 41, 0, 0, 0}},
    {"SEARCHING", 104, 90, 98,                   /* Stray: steady steps, calling out */
     {"x...x...x...x...", 0, "........x.......", "x.x.x.x.x.x.x.x.", 0, 0, "..x...x...x...x.", 0},
     {36, 0, 0, 0, 43, 0, 0, 0, 41, 0, 0, 0, 43, 0, 48, 0}},
    {"NIBBLE", 84, 90, 100,                      /* Tuppence: small, soft, a little hurried */
     {"x.......x.......", "........x.......", 0, "x.x.x.x.x.x.x.x.", 0, 0, "..x...x...x...x.", 0},
     {36, 1, 1, 0, 43, 1, 1, 0, 41, 1, 1, 0, 43, 1, 0, 0}},
    {"SKETCH", 90, 92, 100,                      /* Gloam: low and creaking, a drawn-out beat */
     {"x.........x.....", 0, 0, 0, "......x.......x.", "........x.......", "x...x...x...x...", 0},
     {33, 1, 1, 1, 1, 1, 1, 1, 31, 1, 1, 1, 36, 1, 1, 1}},
    {"FOLD OUT", 116, 90, 98,                    /* Tinker: snaps, clicks, a tool at a time */
     {"x..x..x...x..x..", 0, "....x.......x...", "x.xxx.xxx.xxx.x.", 0, 0, "..x...x...x...x.", "x...x...x...x..."},
     {36, 0, 0, 36, 0, 0, 43, 0, 0, 36, 0, 48, 0, 0, 43, 0}},
    {"SUNDAY", 72, 88, 100,                      /* Doze: lazy, a long way between steps */
     {"x.......x..x....", "....x.......x...", 0, "x.x.x.x.x.x.x.x.", 0, 0, 0, 0},
     {36, 1, 1, 1, 0, 0, 0, 0, 43, 1, 1, 0, 31, 1, 0, 0}},
    {"UPDRAFT", 112, 90, 98,                     /* Kite: light, lifting */
     {"x.....x...x.....", "....x.......x...", 0, "..x...x...x...x.", "x.......x.......", 0, 0, 0},
     {36, 0, 0, 48, 0, 0, 36, 0, 43, 0, 0, 43, 0, 0, 48, 0}},
    {"BOTTLECAP", 94, 96, 100,                   /* Bramble: boom bap on bottle caps */
     {"x.....x.x.......", "....x.......x...", 0, "x.xxx.x.x.xxx.x.", 0, 0, "...x......x....x", 0},
     {36, 0, 0, 0, 0, 0, 36, 0, 36, 0, 0, 0, 0, 0, 43, 0}},
    {"ECHOING", 80, 86, 98,                      /* Hollow: sparse, room to ring */
     {"x...........x...", "........x.......", 0, 0, "....x.......x...", 0, "..x.......x.....", 0},
     {36, 1, 1, 1, 1, 1, 0, 0, 43, 1, 1, 1, 0, 0, 0, 0}},
    {"OOM-PAH", 120, 92, 102,                    /* Flitter: a polka for the rafters */
     {"x...x...x...x...", "..x...x...x...x.", 0, 0, 0, 0, 0, 0},
     {36, 0, 0, 0, 43, 0, 0, 0, 36, 0, 0, 0, 31, 0, 0, 0}},
    {"SLOWPOKE", 70, 88, 104,                    /* Mossback: slow and heavy, in no hurry */
     {"x.........x.....", "........x.......", 0, "x...x...x...x...", 0, ".............x..", 0, 0},
     {36, 1, 1, 1, 1, 1, 1, 1, 31, 1, 1, 1, 1, 1, 1, 1}},
    {"COBWEB", 96, 90, 98,                       /* Spindle: light steps, a web's bounce */
     {"x.......x.x.....", "....x.......x...", 0, "x.x.x.x.x.x.x.x.", 0, 0, "......x.......x.", 0},
     {36, 0, 0, 43, 0, 0, 48, 0, 41, 0, 0, 48, 0, 0, 43, 0}},
    {"NIGHTLIGHT", 84, 90, 100,                  /* Ember: slow and warm, a summer night */
     {"x.........x.....", "........x.......", 0, "..x...x...x...x.", 0, 0, 0, 0},
     {36, 1, 1, 1, 1, 1, 0, 0, 41, 1, 1, 1, 43, 1, 0, 0}},
    {"WIND-UP", 100, 88, 96,                     /* Latch: a toy's tick and turn */
     {"x.......x.......", 0, 0, 0, 0, 0, "x...x...x...x...", "....x.......x..."},
     {36, 0, 0, 0, 43, 0, 0, 0, 48, 0, 0, 0, 43, 0, 0, 0}},
    {"DRIFTING", 110, 88, 98,                    /* Thistle: light and lifting */
     {"x.....x.........", "....x.......x...", 0, "x.xxx.x.x.xxx.x.", 0, 0, 0, 0},
     {36, 0, 0, 48, 0, 0, 36, 0, 41, 0, 0, 48, 0, 0, 43, 0}},
    {"MIDNIGHT", 88, 92, 100,                    /* Lumen: a cool, late swing */
     {"x.........x.....", "....x.......x...", 0, "x..x.xx..x.xx..x", 0, 0, "..x.......x.....", 0},
     {36, 0, 0, 43, 0, 0, 41, 0, 36, 0, 0, 43, 0, 46, 48, 0}},
    {"CIRCUIT", 124, 92, 98,                     /* Copper: clipped and electric */
     {"x...x...x...x...", 0, "....x.......x...", "xx.xxx.xxx.xxx.x", 0, 0, "..x..x....x..x..", 0},
     {36, 36, 0, 48, 36, 36, 0, 48, 36, 36, 0, 48, 43, 0, 46, 0}},
    {"SHUFFLE", 96, 90, 100,                     /* Bellows: a slow blues shuffle */
     {"x.....x...x.....", "....x.......x...", 0, "x..x.xx..x.xx..x", 0, 0, 0, 0},
     {36, 0, 0, 40, 43, 0, 0, 45, 46, 0, 0, 45, 43, 0, 0, 40}},
};

static int32_t dr_beat_shift(void)           /* the bass's move from C: the chord's root (WEAVE, CAST) or the key */
{
    uint32_t root = dr_key;
    int8_t iv[4];
    if (dr_kmode == DRK_WEAVE || dr_kmode == DRK_CAST)
        dr_chord_tones(dr_chord, &root, iv);
    return (int32_t)((root + 5u) % 12u) - 5;   /* (-5 .. +6: the nearest way) */
}

/* the beat n onto tracks 2 (its bass) and 4 (its drums), and its tempo */
static void dr_beat_load(uint32_t n)
{
    const dr_beat_t *b = &DR_BEATS[n % DR_NCHAR];
    track_t *t = &trk[3], *bt = &trk[1];
    uint8_t note[16], flags[16];
    uint32_t i, l;
    int32_t sh = dr_beat_shift();
    drb.beat = (uint8_t)(n % DR_NCHAR);
    if (!drb.ready) {                                    /* the band's sounds, once */
        const engine_t *e = ENGINES[ENGI_ANALOG];
        uint32_t p = 0;
        for (i = 0; i < e->npresets; i++)
            if (str_eq(e->presets[preset_orig(e, i)].name, "SQR BASS"))
                p = i;
        drb.bpm0 = song.g[G_BPM];
        undo_depth++;
        set_engine_of(bt, ENGI_ANALOG);
        apply_preset_to(bt, p);
        if (t->eng_req != ENGI_DRUM)
            set_engine_of(t, ENGI_DRUM);
        undo_depth--;
        drb.ready = 1;
    }
    track_defaults_steps(t);
    for (l = 0; l < NLANE; l++)
        for (i = 0; b->lane[l] && i < 16u && b->lane[l][i]; i++)
            if (b->lane[l][i] == 'x')
                grid_hit(t, i, l, 1);
    t->p[P_SLEN] = 16;
    t->p[P_LEVEL] = b->dlvl;
    for (i = 0; i < 16u; i++) {
        note[i] = b->bass[i] > 1u ? (uint8_t)(b->bass[i] + sh) : 0u;
        flags[i] = b->bass[i] == 1u ? 4u : 0u;           /* (1: a TIE, the note before held on) */
    }
    load_pat16(bt, note, flags);
    drb.shift = (uint8_t)(sh + 5);
    bt->p[P_LEVEL] = b->blvl;
    t->p[P_MUTE] = bt->p[P_MUTE] = 0;
    trk[2].p[P_MUTE] = !dr_core;                         /* (track 3 rests, but for a core) */
    song.g[G_BPM] = b->bpm;
}

static void dr_beat_play(uint32_t on)
{
    if (on && !drb.on) {
        dr_beat_load(drb.beat);
        transport_req = 1;
        drb.q = 0;
    } else if (!on && drb.on)
        transport_req = 2;
    if (drb.on != on)
        drm.dirty |= DR_D_HEAD;                          /* (the header: the tempo, or which character) */
    drb.on = (uint8_t)on;
}

/* each pass while it plays: the bass after the chord or the key (its notes moved in place), the bob on each beat */
static void dr_beat_poll(void)
{
    const dr_beat_t *b = &DR_BEATS[drb.beat];
    int32_t sh;
    uint32_t i, q;
    if (!drb.on)
        return;
    if ((sh = dr_beat_shift()) + 5 != (int32_t)drb.shift) {
        for (i = 0; i < 16u; i++)
            if (b->bass[i] > 1u)
                trk[1].step[i].note[0] = (uint8_t)(b->bass[i] + sh);   /* (one byte a step: safe under the ISR) */
        drb.shift = (uint8_t)(sh + 5);
    }
    q = beat_n + 1u;                                     /* (the sequencer's own beat: the bob lands on the drums) */
    if (q != drb.q) {
        drb.q = q;
        drm.dirty |= DR_D_HEAD;                          /* (the tempo's dot ticks) */
        if (!drm.squash_t0)
            drm.squash_t0 = fm1_ms | 1u;
    }
}

/* the tempo, 60 .. 180 BPM, said on the line ("112 BPM") and shown in the header while a beat plays */
static void dr_set_bpm(int32_t bpm)
{
    char m[12];
    uint32_t v = (uint32_t)clamp(bpm, 60, 180);
    song.g[G_BPM] = (int16_t)v;
    fmt_int(m, (int32_t)v);
    str_cpy(m + str_len(m), " BPM", 5);
    dr_say(m);
    drm.dirty |= DR_D_HEAD;
}

/* REC: the tap tempo. Tap along: from the second tap on, the tempo is the average of the last three gaps.
 * A pause of two seconds starts over; a gap under 0.3 s is a bounce, not a tap. */
static void dr_tap(void)
{
    uint32_t d = fm1_ms - drb.tap_t, i, n, sum = 0;
    if (drb.tap_t && d < 300u)
        return;
    drb.tap_t = fm1_ms | 1u;
    if (!drb.tap_n || d > 2000u) {
        drb.tap_n = 1;
        dr_say("TAP, TAP, TAP");
        return;
    }
    drb.tap_iv[2] = drb.tap_iv[1];
    drb.tap_iv[1] = drb.tap_iv[0];
    drb.tap_iv[0] = (uint16_t)d;
    if (drb.tap_n < 4u)
        drb.tap_n++;
    n = drb.tap_n - 1u;
    for (i = 0; i < n; i++)
        sum += drb.tap_iv[i];
    dr_set_bpm((int32_t)((60000u * n + sum / 2u) / sum));
}

/* to Melodee: the band's tracks and the tempo as they were */
static void dr_beat_leave(void)
{
    uint32_t i;
    dr_beat_play(0);
    if (!drb.ready)
        return;
    undo_depth++;
    for (i = 1; i < NPART; i++) {
        set_engine_of(&trk[i], TRK_DEF[i][0]);
        apply_preset_to(&trk[i], TRK_DEF[i][1]);
        track_defaults_steps(&trk[i]);
        trk[i].p[P_MUTE] = 0;
    }
    undo_depth--;
    song.g[G_BPM] = drb.bpm0;
    drb.ready = 0;
}

/* YOUR NAME (HOME held, then ALGORITHM): the name the startup screen greets. PRESETS a letter (a space first, then
 * A to Z), ALGORITHM the next place, SAVE keeps it, HOME leaves it as it was. Rainbow mode's grown-ups' NAME, the same
 * controls. The whole screen is its own while it is open; the keys still play, the beat stops. */
static void dr_name_open(void)
{
    char cur[DR_NAME_MAX + 1];
    uint32_t i, n = dr_name_load(cur);
    for (i = 0; i < DR_NAME_MAX; i++)
        drm.name_ed[i] = i < n ? cur[i] : ' ';
    drm.name_ed[DR_NAME_MAX] = 0;
    drm.name_cur = (uint8_t)(n < DR_NAME_MAX ? n : 0u);
    drm.name_on = 1;
    drm.name_lit = 0xFF;
    drm.combo_t0 = 0;
    dr_beat_play(0);                                     /* (quiet; and Melodee writes settings only while stopped) */
}

static void dr_name_close(void)
{
    drm.name_on = 0;
    drm.dirty = DR_D_ALL;
}

static void dr_name_draw(void)
{
    static const char *const HELP[4] = {"PRESETS: a letter", "ALGORITHM: the next place", "SAVE: keep it",
                                        "HOME: leave it as it was"};
    uint32_t lit = ((fm1_ms / 400u) & 1u) == 0u, i;
    if (lit == drm.name_lit)
        return;
    drm.name_lit = (uint8_t)lit;
    cv_begin(240, 120, DR_BG);
    cv_text_c(120, 10, &AF_L, "YOUR NAME", DR_GOLD, DR_BG);
    cv_text_c(120, 46, &AF_S, "the startup screen says hello", DR_MID, DR_BG);
    for (i = 0; i < DR_NAME_MAX; i++) {                  /* the ten places, 22 px apart */
        char c[2] = {drm.name_ed[i], 0};
        int32_t x = 10 + (int32_t)i * 22;
        uint16_t box = i == drm.name_cur && lit ? DR_TEAL : DR_SURF;
        cv_rrect(x, 72, 20, 30, 4, box, DR_BG);
        if (c[0] != ' ')
            cv_text_c(x + 10, 79, &AF_M, c, i == drm.name_cur && lit ? DR_BG : DR_TEXT, box);
        else if (i != drm.name_cur || !lit)
            cv_rect(x + 5, 96, 10, 2, DR_DIM);           /* (an empty place: a line) */
    }
    cv_blit(0, 0);
    cv_begin(240, 120, DR_BG);
    for (i = 0; i < 4u; i++)
        cv_text_c(120, 14 + (int32_t)i * 20, &AF_S, HELP[i], i < 2u ? DR_TEXT : DR_MID, DR_BG);
    cv_blit(0, 120);
}

static void dr_name_input(uint32_t pressed)
{
    static const char ABC[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    int32_t s, i;
    uint32_t e;
    if ((s = fm1_enc_take(panel.enc[EN_PRESET]) * panel.dir[EN_PRESET]) != 0) {   /* PRESETS: the letter */
        for (i = 0; i < 27 && ABC[i] != drm.name_ed[drm.name_cur]; i++)
            ;
        drm.name_ed[drm.name_cur] = ABC[(i % 27 + (s > 0 ? 1 : 26)) % 27];
        drm.name_lit = 0xFF;
    }
    if ((s = fm1_enc_take(panel.enc[EN_ALGO]) * panel.dir[EN_ALGO]) != 0) {        /* ALGORITHM: the place */
        drm.name_cur = (uint8_t)clamp((int32_t)drm.name_cur + (s > 0 ? 1 : -1), 0, (int32_t)DR_NAME_MAX - 1);
        drm.name_lit = 0xFF;
    }
    for (e = 0; e < NELEM(panel.enc); e++)               /* (the rest turn nothing here) */
        (void)fm1_enc_take(panel.enc[e]);
    if (pressed & (1u << panel.btn[B_SAVE])) {           /* SAVE: kept, and said hello to */
        char m[24] = "HELLO, ", n[DR_NAME_MAX + 1];
        dr_name_store((const uint8_t *)drm.name_ed);
        dr_name_close();
        if (dr_name_load(n)) {
            str_cpy(m + 7, n, DR_NAME_MAX + 1u);
            str_cpy(m + str_len(m), "!", 2);
            dr_say(m);
        } else
            dr_say("NO NAME: THE TITLE ALONE");
    } else if (pressed & (1u << panel.btn[B_HOME]))      /* HOME: as it was */
        dr_name_close();
}

/* power-on (main.c, after project_boot): the first character, the screen to draw */
static void dr_boot(void)
{
    led_pos_init();                                      /* (ui_leds sets it up on its first call; Double Rainbow's come first) */
    dr_load(0);
    drm.on = 1;
    drm.dirty = DR_D_ALL;
    {                                                    /* a kept name: hello on the line too */
        char m[24] = "HELLO, ", n[DR_NAME_MAX + 1];
        if (dr_name_load(n)) {
            str_cpy(m + 7, n, DR_NAME_MAX + 1u);
            str_cpy(m + str_len(m), "!", 2);
            dr_say(m);
        }
    }
}

/* to Melodee: track 1 back to Melodee's own start (its default sound, then the BOOT project or the template, as
 * project_boot loads them at power-on); nothing is saved. Double Rainbow comes back at the next power-on. */
static void dr_leave(void)
{
    track_t *t = &trk[0];
    drm.on = 0;
    dra_set(0);
    drm.agrp = 0;
    dr_core_load(DR_NCHAR);                              /* (no core: track 3 Melodee's own again) */
    dr_beat_leave();                                     /* (the beat stopped, tracks 2 to 4 and the tempo back) */
    dr_kmode_set(DRK_SOLO);                              /* (Melodee's keys as always; SCRY's and TRACE's notes ended) */
    song.octave = 0;
    dr_key = 0;
    undo_depth++;
    set_engine_of(t, TRK_DEF[0][0]);
    apply_preset_to(t, TRK_DEF[0][1]);
    undo_depth--;
    project_boot();
    lcd_fill(0, 0, 240, 240, T_BG);
    ui.home = 1;
    ui.force = 1;
}

/* one main-loop pass while Double Rainbow is on: input, the LEDs, what changed on the screen. 0: Melodee's UI */
static int dr_frame(void)
{
    uint32_t released, pressed, notes, both, sig, i;
    int32_t s;
    char b[8];
    if (!drm.on)
        return 0;
    kb_mask = perf_mask = 0;                             /* every key plays, whatever is held */
    song.grid = 0;
    pressed = fm1_input_edges(&released);
    notes = fm1_input_note_edges();
    if (drm.name_on) {                                   /* YOUR NAME: its own controls and screen */
        dr_name_input(pressed);
        if (drm.name_on) {
            dr_name_draw();
            dr_leds();
            return 1;
        }
    }
    both = (1u << panel.btn[B_HOME]) | (1u << panel.btn[B_SAVE]);
    if ((fm1_in.buttons & both) == both) {               /* HOME + SAVE held: the countdown, then Melodee */
        int32_t held = (int32_t)(fm1_ms - drm.combo_t0); /* (signed: t0 is fm1_ms | 1, maybe a millisecond ahead) */
        if (!drm.combo_t0)
            drm.combo_t0 = fm1_ms | 1u;
        else if (held >= (int32_t)DR_HOLD_MS) {
            drm.combo_t0 = 0;
            dr_leave();
            return 1;
        } else {
            char m[24] = "MELODEE IN ";
            m[11] = (char)('0' + (DR_HOLD_MS - (uint32_t)(held > 0 ? held : 0) + 999u) / 1000u);
            m[12] = 0;
            if (!drm.msg[0] || drm.msg[11] != m[11])
                dr_say(m);
        }
    } else if (drm.combo_t0) {
        drm.combo_t0 = 0;
        dr_say("");
    }
    if (drm.msg[0] && !drm.combo_t0 && fm1_ms - drm.msg_t0 > 1500u) {
        drm.msg[0] = 0;
        drm.dirty |= DR_D_LINE;
    }
    if (pressed & (1u << panel.btn[B_SCL])) {            /* the codex, open and close */
        drm.codex ^= 1u;
        drm.page = 0;
        drm.dirty = DR_D_ALL;
    }
    if (((fm1_in.buttons >> panel.btn[B_EDIT]) & 1u) != drm.under) {   /* EDIT held: what the knobs move */
        drm.under ^= 1u;
        drm.dirty |= DR_D_CARDS;
    }
    for (i = 0; i < 2u; i++) {                           /* OCT- / OCT+: the keys an octave down or up */
        uint32_t bt = i ? B_OCTUP : B_OCTDN;
        if ((pressed & (1u << panel.btn[bt])) && dr_kmode == DRK_SCRY) {   /* SCRY: the drill */
            drs.drill = (uint8_t)((drs.drill + (i ? 1u : 2u)) % 3u);
            dr_kmode_set(DRK_SCRY);
            dr_say(DR_DRILL[drs.drill]);
        } else if ((pressed & (1u << panel.btn[bt])) && dr_kmode == DRK_TRACE) {   /* TRACE: the song */
            dr_trace_start(drt.song + (i ? 1u : DR_NSONGS - 1u));
            dr_say(DR_SONGS[drt.song].who);
        } else if (pressed & (1u << panel.btn[bt])) {
            song.octave += i ? (song.octave < 2 ? 1 : 0) : (song.octave > -2 ? -1 : 0);
            str_cpy(b, "OCT ", 5);
            b[4] = song.octave < 0 ? '-' : '+';
            b[5] = (char)('0' + (song.octave < 0 ? -song.octave : song.octave));
            b[6] = 0;
            dr_say(song.octave ? b : "OCT 0");
        }
    }
    if ((s = fm1_enc_take(panel.enc[EN_PRESET]) * panel.dir[EN_PRESET]) != 0) {
        if (drm.codex) {                                 /* the codex: its pages */
            drm.page = (uint8_t)clamp((int32_t)drm.page + (s > 0 ? 1 : -1), 0, 2);
            drm.dirty = DR_D_ALL;
        } else {                                         /* the next or the previous character (GLO held: five) */
            uint32_t by = ((fm1_in.buttons >> panel.btn[B_GLO]) & 1u) ? 5u : 1u;
            dr_load((dr.ch + (s > 0 ? by : DR_NCHAR - by)) % DR_NCHAR);
            drb.beat = dr.ch;                            /* (their own beat; playing on if it was) */
            if (drb.on)
                dr_beat_load(dr.ch);
            drm.drum = 0;
            drm.dirty = DR_D_ALL;
        }
    }
    for (i = 0; i < 4u; i++)                             /* the four knobs, 2 % a detent */
        if ((s = fm1_enc_take(panel.enc[EN_K1 + i]) * panel.dir[EN_K1 + i]) != 0) {
            const dr_route_t *pr = &DR_CAST[dr.ch].m[i].r[0];
            if (drm.agrp) {                              /* the arp's setting, a step a detent */
                uint32_t k = (drm.agrp - 1u) * 4u + i;
                int32_t hi = k == DRA_HITS ? dra.p[DRA_STEPS] : DRA_K[k].hi;
                dra.p[k] = dr.av[dr.ch][k] = (uint8_t)clamp((int32_t)dra.p[k] + s * DRA_K[k].step, DRA_K[k].lo, hi);
                if (k == DRA_STEPS && dra.p[DRA_HITS] > dra.p[DRA_STEPS])
                    dra.p[DRA_HITS] = dr.av[dr.ch][DRA_HITS] = dra.p[DRA_STEPS];
                drm.dirty |= DR_D_CARDS | DR_D_LINE;
                continue;
            }
            if (pr->kind == DR_PRESET) {                 /* a tone a detent: the character again with it */
                uint8_t v = (uint8_t)clamp(dr.mv[dr.ch][i] + s, pr->lo, pr->hi);
                if (v != dr.mv[dr.ch][i]) {
                    dr.mv[dr.ch][i] = v;
                    dr_load(dr.ch);
                    dr_say(ENGINES[DR_CAST[dr.ch].engine]->presets[v].name);
                }
            } else {
                dr.mv[dr.ch][i] = (uint8_t)clamp(dr.mv[dr.ch][i] + s * 2, 0, 100);
                dr_macro_apply(&trk[0], dr.ch, i);
            }
            drm.dirty |= DR_D_CARDS;
        }
    if ((s = fm1_enc_take(panel.enc[EN_ALGO]) * panel.dir[EN_ALGO]) != 0 && ((fm1_in.buttons >> panel.btn[B_HOME]) & 1u)) {
        dr_name_open();                                  /* HOME held, ALGORITHM: YOUR NAME */
        return 1;
    } else if (s) {                                      /* ALGORITHM: how the keys play */
        uint32_t m = (uint32_t)clamp((int32_t)dr_kmode + (s > 0 ? 1 : -1), DRK_SOLO, DRK_TRACE);
        if (m != dr_kmode)
            dr_kmode_set(m);
        dr_say(DR_KMODE_HELP[dr_kmode]);
    }
    if (pressed & (1u << panel.btn[B_ARP]))
        drm.arp_t0 = fm1_ms | 1u;
    if (drm.arp_t0 && ((fm1_in.buttons >> panel.btn[B_ARP]) & 1u) && (int32_t)(fm1_ms - drm.arp_t0) >= 700) {
        drm.arp_t0 = 0;                                  /* ARP held: the arp off */
        dra_set(0);
        drm.agrp = 0;
        dr_say("ARP OFF");
        drm.dirty |= DR_D_CARDS;
    } else if ((released & (1u << panel.btn[B_ARP])) && drm.arp_t0) {
        drm.arp_t0 = 0;                                  /* ARP: on, then its settings four at a time, then the knobs */
        if (dr_kmode >= DRK_SCRY)
            dr_say("THE ARP: IN SOLO, WEAVE OR CAST");
        else {
            if (!dra.on) {
                dra_set(1);
                drm.agrp = 1;
            } else
                drm.agrp = (uint8_t)((drm.agrp + 1u) % (DRA_NGRP + 1u));
            dr_say(drm.agrp ? "" : "ARP ON. HOLD ARP: OFF");
            drm.dirty |= DR_D_CARDS | DR_D_LINE;
        }
    }
    if (drm.agrp && dra.step != drm.astep) {             /* (the step just played lights on the line) */
        drm.astep = dra.step;
        if (!drm.msg[0])
            drm.dirty |= DR_D_LINE;
    }
    if (pressed & (1u << panel.btn[B_PLAY])) {           /* PLAY: SCRY asks again, TRACE plays the song (or stops) */
        if (dr_kmode == DRK_SCRY && !drm.codex)
            dr_scry_ask(drs.asked || drs.reveal == 2u);
        else if (dr_kmode == DRK_TRACE) {
            dr_play_stop();
            drt.demo ^= 1u;
            drt.dpos = 0;
            drt.dnext = fm1_ms;
            drm.dirty |= DR_D_NOTE;
        } else if (dr_kmode != DRK_SCRY) {               /* SOLO, WEAVE, CAST: the beat */
            dr_beat_play(!drb.on);
            dr_say(drb.on ? DR_BEATS[drb.beat].name : "");
        }
    }
    if (pressed & (1u << panel.btn[B_REC]))             /* REC: tap the tempo */
        dr_tap();
    if (pressed & (1u << panel.btn[B_SEQ]))
        drb.seq_turned = 0;
    if ((released & (1u << panel.btn[B_SEQ])) && !drb.seq_turned && dr_kmode != DRK_SCRY && dr_kmode != DRK_TRACE) {
        dr_beat_load((drb.beat + 1u) % DR_NCHAR);        /* SEQ: the next beat (heard at once if playing) */
        if (!drb.on)
            dr_beat_play(1);
        dr_say(DR_BEATS[drb.beat].name);
    }
    if (((fm1_in.buttons >> panel.btn[B_SEQ]) & 1u) && (s = fm1_enc_take(panel.enc[EN_SELECT]) * panel.dir[EN_SELECT]) != 0) {
        dr_set_bpm(song.g[G_BPM] + (s > 0 ? 4 : -4));   /* SEQ held, SELECT: the tempo, 4 BPM a detent */
        drb.seq_turned = 1;
        s = 0;
    } else if ((s = fm1_enc_take(panel.enc[EN_SELECT]) * panel.dir[EN_SELECT]) != 0 && dr_kmode == DRK_TRACE) {
        dr_trace_start(drt.song + (s > 0 ? 1u : DR_NSONGS - 1u));   /* SELECT in TRACE: the song */
        dr_say(DR_SONGS[drt.song].who);
    } else if (s) {                                      /* SELECT: the key, by fifths */
        char m[24] = "KEY: ";
        dr_fifth = (uint8_t)((dr_fifth + (s > 0 ? 1u : 11u)) % 12u);
        dr_key = DR_FIFTHS[dr_fifth];
        str_cpy(m + 5, dr_pc_name(dr_key), 3);
        str_cpy(m + str_len(m), " MAJOR", 7);
        dr_say(m);
        drm.dirty |= DR_D_NOTE;
        if (dr_kmode == DRK_SCRY) {                      /* (a new question in the new key) */
            dr_play_stop();
            drs.asked = drs.reveal = 0;
            drs.next_ms = fm1_ms + 700u;
        }
    }
    if (notes) {                                         /* (Shard: each note sends his light across; all squash) */
        drm.sweep_t0 = fm1_ms | 1u;
        if (!drm.squash_t0)
            drm.squash_t0 = fm1_ms | 1u;
    }
    if (notes && dr.ch == DR_ECHO && dr_kmode <= DRK_CAST && dr.mv[DR_ECHO][2] && !dra.on) {
        uint32_t v = dr.mv[DR_ECHO][2], reps = v <= 33u ? 1u : v <= 66u ? 2u : 3u, r, j;   /* ECHO: each new note */
        uint32_t gap = 30000u / (uint32_t)(song.g[G_BPM] >= 40 ? song.g[G_BPM] : 120);   /* comes back an eighth */
        for (i = 0; i < 27u; i++)                                                         /* later, softer, 1..3 times */
            if ((notes >> i) & 1u) {
                uint32_t vel = 100;
                for (r = 1; r <= reps; r++) {
                    vel = vel * 3u / 5u;
                    if (kb_chn[i])
                        for (j = 0; j < kb_chn[i]; j++)
                            dr_play_v(kb_chord[i][j], r * gap, gap * 7u / 10u, vel);
                    else
                        dr_play_v(kb_note[i], r * gap, gap * 7u / 10u, vel);
                }
            }
    }
    if (notes && drum_track(&trk[0])) {                  /* (Tock: the drum the lowest new key strikes) */
        for (i = 0; !((notes >> i) & 1u); i++)
            ;
        drm.drum = (uint8_t)(drum_lane((uint32_t)drum_keys(&trk[0], i)) + 1u);
        drm.dirty |= DR_D_NOTE;
    }
    for (i = 0; notes && i < 27u; i++)                   /* the keys' presses: SCRY's answers, TRACE's next notes */
        if ((notes >> i) & 1u) {
            if (dr_kmode == DRK_SCRY && !drm.codex)
                dr_scry_answer(i);
            else if (dr_kmode == DRK_TRACE)
                dr_trace_press(i);
        }
    (void)dr_play_poll();
    dr_beat_poll();
    if (dr_kmode == DRK_SCRY && drs.next_ms && !drm.codex && (int32_t)(fm1_ms - drs.next_ms) >= 0)
        dr_scry_ask(drs.reveal == 2u);
    if (dr_kmode == DRK_TRACE)
        dr_trace_poll();
    if (!drm.codex && fm1_ms - drm.wave_ms >= 30u) {      /* the horizon: ~30 redraws a second while it moves */
        drm.wave_ms = fm1_ms;
        {
            const dr_sprite_t *sp = &DR_SPRITES[dr.ch];
            uint32_t g = dr_glow_level(), bob = (dr.ch == 2u || dr.ch == 6u) ? dr_wave8(fm1_ms / 12u) * 4u / 255u : 0u;
            uint32_t shut = 0, sq = 0;
            if (!drm.blink_ms)
                drm.blink_ms = fm1_ms + 2000u;
            if ((int32_t)(fm1_ms - drm.blink_ms) >= 0) {   /* a blink: shut 130 ms; one in four a double */
                uint32_t t = fm1_ms - drm.blink_ms;
                shut = t < 130u || ((drm.blink_ms & 3u) == 0u && t >= 260u && t < 390u);
                if (t >= 400u)
                    drm.blink_ms = fm1_ms + 2500u + dr_rand() % 4000u;
            }
            if (drm.squash_t0) {                         /* the squash: 4 px at the note, springing back */
                int32_t t = (int32_t)(fm1_ms - drm.squash_t0);   /* (signed: t0 is fm1_ms | 1) */
                sq = t < 50 ? 4u : t < 110 ? 2u : t < 180 ? 1u : 0u;
                if (!sq)
                    drm.squash_t0 = 0;
            }
            if (bob != drm.bob || (sq != drm.squash && dr.ch != 4u)) {   /* (moved: the whole scene, the chip with it) */
                drm.bob = (uint8_t)bob;
                drm.squash = (uint8_t)(dr.ch != 4u ? sq : 0u);         /* (Tock is a machine: he does not squash) */
                drm.dirty |= DR_D_SCENE;
            }
            if (shut != drm.shut && sp->ne && !(drm.dirty & DR_D_SCENE)) {   /* the eyes' rows only */
                int32_t sx, sy, y0 = 999, y1 = 0;
                uint32_t e;
                drm.shut = (uint8_t)shut;
                dr_sprite_at(dr.ch, &sx, &sy);
                for (e = 0; e < sp->ne; e++) {
                    y0 = sy + sp->eye[e][1] < y0 ? sy + sp->eye[e][1] : y0;
                    y1 = sy + sp->eye[e][3] + 1 > y1 ? sy + sp->eye[e][3] + 1 : y1;
                }
                y0 += drm.squash;                        /* (close enough while squashed: it is brief) */
                y1 += drm.squash;
                y0 = y0 < DR_Y_SCENE + 40 ? DR_Y_SCENE + 40 : y0;
                if (y1 > y0) {
                    dr_scene_rows(y0, y1 - y0);
                    cv_blit(0, y0);
                }
            } else if (shut != drm.shut)
                drm.shut = (uint8_t)shut;
            if (g != drm.glow && sp->glow && !(drm.dirty & DR_D_SCENE) && (fm1_ms / 30u) & 1u) {
                int32_t sx, sy, y0, y1;                  /* (at most every other pass: about 15 a second) */
                drm.glow = (uint8_t)g;
                dr_sprite_at(dr.ch, &sx, &sy);
                y0 = sy + sp->g0;
                y1 = sy + sp->g1 + 1;
                y0 = y0 < DR_Y_SCENE + 40 ? DR_Y_SCENE + 40 : y0;   /* (not under the note's chip) */
                y1 = y1 > DR_Y_CARDS ? DR_Y_CARDS : y1;
                while (y0 < y1) {
                    int32_t h = y1 - y0 > 80 ? 80 : y1 - y0;
                    dr_scene_rows(y0, h);
                    cv_blit(0, y0);
                    y0 += h;
                }
            }
        }
        if (drm.sweep_t0 && !(drm.dirty & DR_D_SCENE)) {    /* Shard's light crossing his chest (then one clean pass) */
            if (dr_sweep_pos() == -1000)
                drm.sweep_t0 = 0;
            if (dr.ch == 1u) {
                dr_scene_rows(DR_SWEEP_Y0, DR_SWEEP_H);
                cv_blit(0, DR_SWEEP_Y0);
            }
        }
        if (dr_wave_update() || (drm.sounding && !(drm.dirty & DR_D_SCENE))) {
            uint32_t any = 0;
            for (i = 0; i < 240u; i++)
                any |= dr_wave[i] != 0;
            drm.sounding = (uint8_t)(any != 0);          /* (silent again: this redraw lays it flat, then rests) */
            if (!(drm.dirty & DR_D_SCENE)) {
                dr_scene_rows(DR_Y_WAVE, DR_Y_CARDS - DR_Y_WAVE);
                cv_blit(0, DR_Y_WAVE);
                if (DR_SPRITES[dr.ch].scope) {           /* (a window on the Line: Hush's locket, its rows) */
                    const dr_sprite_t *s = &DR_SPRITES[dr.ch];
                    int32_t sx, sy, y0, y1, sq = drm.squash;
                    dr_sprite_at(dr.ch, &sx, &sy);
                    y0 = sy + sq + s->sc[1] * (s->h - sq) / s->h;   /* (as dr_scene_rows maps them, squashed or not) */
                    y1 = sy + sq + (s->sc[3] + 1) * (s->h - sq) / s->h;
                    if (y0 >= DR_Y_SCENE + 40 && y1 <= DR_Y_WAVE && y1 > y0) {
                        dr_scene_rows(y0, y1 - y0);
                        cv_blit(0, y0);
                    }
                }
            }
        }
    }
    sig = (dr_chord_gen * 31u + dr_kmode) * 13u + dr_key;
    for (i = 0; i < 4u; i++)
        sig = sig * 2654435761u + live_last[i];
    if (sig != drm.note_sig) {
        drm.note_sig = sig;
        drm.dirty |= DR_D_NOTE;
    }
    dr_leds();
    if (dr_jar_state() != drm.jar)                       /* (the battery jar: a new level, or its next frame) */
        drm.dirty |= DR_D_HEAD;
    if (drm.dirty & DR_D_HEAD)
        dr_draw_head();
    if (drm.dirty & DR_D_LINE)
        dr_draw_line();
    if (drm.codex) {
        if (drm.dirty & DR_D_SCENE)
            dr_draw_codex();
    } else {
        if (drm.dirty & DR_D_SCENE) {
            dr_draw_note();
            dr_scene_rows(DR_Y_SCENE + 40, 80);            /* the scene's 160 rows: 40 (with the note), 80, 40 */
            cv_blit(0, DR_Y_SCENE + 40);
            dr_scene_rows(DR_Y_SCENE + 120, 40);
            cv_blit(0, DR_Y_SCENE + 120);
        } else if (drm.dirty & DR_D_NOTE)
            dr_draw_note();
    }
    if ((drm.dirty & DR_D_CARDS) && !drm.codex)          /* (the codex covers the cards' rows) */
        dr_draw_cards();
    drm.dirty = 0;
    return 1;
}
