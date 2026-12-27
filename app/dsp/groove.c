/* SPDX-License-Identifier: MPL-2.0 */
/* Expectation Reality: the groove (groove.h): REC's dealing, and the patterns it writes. */
#include "groove.h"

const char *const PART_NAME[NPARTS] = { "KICK", "SNARE", "PERC", "HATS" };
const char *const GEN_NAME[NUM_GENS] = { "MAP", "EUCLID", "TURING", "BROKEN" };
int groove_sends;
const char *const GENRE_NAME[NUM_GENRES] = { "BRAINDANCE", "FLOORS", "CLOUDS", "IMPLODE", "FUTURA", "NEURO", "SPLICE" };   /* (IDM, techno, ambient,
                                                  * lofi hip hop; v1.7: nu skool breaks, neurofunk drum and bass) */
const char *const RATE_NAME[NUM_RATES] = { "1/16", "1/8", "1/32", "1/16T", "1/8T" };
const uint8_t RATE_TICKS[NUM_RATES] = { 24, 48, 12, 16, 32 };
const char *const RT_NAME[NUM_RT] = { "ROOM", "GATED", "REVERSE", "FREEZE" };
const char *const CT_NAME[NUM_CT] = { "CLEAN", "TAPE SMASH", "DRIVE", "FOLD", "MANGLE" };
const char *const DT_NAME[NUM_DT] = { "CLEAN", "GRANULAR" };
const char *const PT_NAME[NUM_PT] = { "SWEEP", "SPIN", "SCATTER" };
const char *const DTIME_NAME[NUM_DTIMES] = { "1/4", "3/16", "1/8", "1/8T", "1/16", "1/32", "1/64", "1/128" };
const uint8_t DTIME_TICKS[NUM_DTIMES] = { 96, 72, 48, 32, 24, 12, 6, 3 };

const Scale SCALES[NUM_SCALES] = {
    { "MINOR", 7, { 0, 2, 3, 5, 7, 8, 10 } },     { "DORIAN", 7, { 0, 2, 3, 5, 7, 9, 10 } },
    { "PHRYGIAN", 7, { 0, 1, 3, 5, 7, 8, 10 } },  { "MAJOR", 7, { 0, 2, 4, 5, 7, 9, 11 } },
    { "LYDIAN", 7, { 0, 2, 4, 6, 7, 9, 11 } },    { "MIN PENTA", 5, { 0, 3, 5, 7, 10, 0, 0 } },
    { "MAJ PENTA", 5, { 0, 2, 4, 7, 9, 0, 0 } },  { "WHOLE TONE", 6, { 0, 2, 4, 6, 8, 10, 0 } },
};

/* the groove map: four corners for kick, snare and hats, blended by the map's place (Grids' idea, grooves of our own):
 * HALF-TIME, 2-STEP, ELECTRO, BROKEN */
static const uint8_t MAP[4][3][16] = {
    { { 255,0,0,0, 0,0,40,0, 0,0,200,0, 0,0,60,0 },   { 0,0,0,0, 0,0,0,0, 255,0,0,30, 0,0,0,50 },  { 200,40,120,40, 200,40,120,60, 200,40,120,40, 200,60,140,90 } },
    { { 255,0,0,0, 0,0,0,90, 0,0,220,0, 0,0,0,0 },    { 0,0,0,30, 255,0,0,0, 0,0,0,40, 255,0,30,0 }, { 60,150,60,200, 60,150,60,200, 60,150,60,200, 60,170,80,230 } },
    { { 255,0,0,0, 0,0,180,0, 0,0,160,0, 0,90,0,0 },  { 0,0,0,0, 255,0,0,0, 0,0,0,0, 255,0,0,60 },  { 180,90,180,90, 180,90,180,120, 180,90,180,90, 180,120,200,140 } },
    { { 255,0,0,120, 0,0,0,0, 0,200,0,0, 0,0,140,0 }, { 0,0,0,0, 0,0,220,0, 0,0,0,0, 0,180,0,0 },  { 120,200,60,160, 220,40,180,90, 120,200,60,160, 100,230,40,200 } },
};

/* FUTURA (v1.11): about two grooves in five (from the groove's seed) a half-time, dubstep groove, the owner's ask (the feel
 * of his 140 BPM library loops); his artist tracks (the gospel) are breakbeats, so they stay the rest */
static int futura_half(const Groove *g) { return ((g->seed * 2246822519u) >> 24) % 5u < 2u; }

/* BRAINDANCE (v1.11): which of its three fused families a groove's kick and snare are written in, from the seed: 0 half-time
 * (IMPLODE's boom-bap at half speed, the snare on the third beat), 1 two-step (NEURO's), 2 breakbeat (FUTURA's) */
static int idm_family(const Groove *g) { if (groove_ae(g)) return 3; uint32_t u = ((g->seed * 3266489917u) >> 24) % 10u; return u < 4u ? 0 : u < 7u ? 1 : 2; }
/* (v1.16, the owner's: BRAINDANCE with Autechre's vibe, his Untilted tracks: two grooves in five (four in five in the first
 * demos: too many), from the seed; the other three one of the three families above, exactly as they were) */
int groove_ae(const Groove *g) { return g->genre == GENRE_IDM && ((g->seed * 0x9E3779B1u) >> 27) % 5u < 2u; }
/* (v1.17, the owner's LP5) half the Autechre family LP5's: its bars locked tight, flams and doubles (a fifth of its
 * gaps under 20 ms against Untilted's tenth), rolls speeding up more than slowing, cycles of 7 and 14, 9 and 12; a third of
 * these two bars of 7/8 (777's 14), from the seed */
int ae_lp5(const Groove *g) { return groove_ae(g) && ((g->seed * 0x2545F491u) >> 28) & 1u; }
static int ae_seven(const Groove *g) { return ae_lp5(g) && ((g->seed * 0x9E3779B9u) >> 26) % 3u == 0u; }
/* (v1.17) SPLICE's: two bars of 7/8 in one groove of five; its cuts, the whole kit silent for a sixteenth or an eighth, once or
 * twice in its 32 sixteenths (never on a bar's downbeat), from the seed: so the loop still loops exactly */
static int splice_seven(const Groove *g) { return g->genre == GENRE_SPLICE && ((g->seed * 0x85EBCA77u) >> 27) % 5u == 0u; }
/* (v1.17, the owner's Richard Devine tracks: half of them elastic, their hits spread evenly between the grid's lines; the rest
 * locked to the 16ths) SPLICE's elastic grooves, one in two, from the seed */
int splice_elastic(const Groove *g) { return g->genre == GENRE_SPLICE && ((g->seed * 0x165667B1u) >> 29) & 1u; }
int groove_cut(const Groove *g, int part, uint32_t pos)
{
    if (part_genre(g, part) != GENRE_SPLICE) return 0;
    uint32_t h = part_seed(g, part) * 0xC2B2AE3Du, n = 1u + (h >> 30 & 1u);
    pos %= 32u;
    for (uint32_t k = 0; k < n; k++) {
        uint32_t u = (h >> (k * 9u + 3u)) & 511u, at = 1u + u % 31u, l = 1u + (u >> 5 & 1u);
        if (at == 16u) at = 17u;
        if (pos >= at && pos < at + l && pos % 16u != 0u) return 1;
    }
    return 0;
}

/* a roll written into a step (v1.16, Untilted's: 25-50 a minute, 5 or 6 hits at about 25 a second, half of them speeding up
 * or slowing like a bouncing ball): n hits over span sixteenths, shaped (C_RATCHET's ca: n in its low four bits, the shape
 * above (1 even, 2 speeding up, 3 slowing), the span less one in the top two; a shape of 0 is the old ratchet, n inside
 * the step) */
static void ae_roll(Step *s, Rng *r, int part)
{
    int n = 4 + rng_int(r, part == P_HATS ? 4 : 3), span = 2 + (rng_int(r, 3) == 0), shape = rng_chance(r, 0.45f) ? 3 : rng_chance(r, 0.55f) ? 2 : 1;
    s->ct = C_RATCHET; s->cu = 0; s->ca = (uint8_t)(n | shape << 4 | (span - 1) << 6);
}

static float map_level(int row, int step, float x, float y)
{
    step &= 15;
    float a = MAP[0][row][step], b = MAP[1][row][step], c = MAP[2][row][step], d = MAP[3][row][step];
    float blend = lerpf(lerpf(a, b, x), lerpf(c, d, x), y);
    float near = MAP[(x >= 0.5f) + 2 * (y >= 0.5f)][row][step] * 0.9f;   /* (the nearest corner's own hits kept strong: a blend
                                                                           * alone smears every groove's backbeat away) */
    return fm_maxf(blend, near);
}

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
#define NCOL 20                                   /* (the engines' columns a part, v1.17: 16 before, then 18, then 19; v2.0: 20) */
static int pick(Rng *r, const uint8_t *w, int n)   /* a weighted choice */
{
    int t = 0; for (int i = 0; i < n; i++) t += w[i];
    int x = rng_int(r, t);
    for (int i = 0; i < n; i++) { if (x < w[i]) return i; x -= w[i]; }
    return 0;
}

/* ------------------------------------------------------------------ dealing */
static void deal_part(Groove *g, int p, Rng *r, int keep_seq)
{
    PartP *q = &g->p[p];
    q->salt = (uint16_t)rng_u32(r); q->muts = 0;
    {   /* its engine: the part's own, weighted (Burial and IDM first: the 808 and the clap often) */
        /* each part's ten (the first five as before, then the five added in v0.13), weighted by personality */
        /* (v1.7: two more columns, PUNCH (v1.10: and BOOM); BREAK and NEURO; none for the perc; RIDE. The older personalities' weights there
         * 0: what they deal is as it was) */
        /* (v1.11: a thirteenth column, MICRO, GATE, BLIP and PIXEL; v1.13 three more for the kick, DEEP, DUB and SQUASH (the
         * other parts' three spare: weight 0); 0 where a personality didn't ask for them: what it deals is as it was) */
        static const uint8_t EL[NPARTS][NCOL] = {
            { D_808, D_MEMBRANE, D_BOX, D_FMKICK, D_FMKICK, D_PING, D_FOLD, D_TAPE, D_THUD, D_RUMBLE, D_PUNCH, D_BOOM, D_MICRO, D_DEEP, D_DUB, D_SQUASH, D_DISTORT, D_KNOCK, D_RUBBER, D_TORN },
            { D_CLAP, D_CRACK, D_WIRES, D_GRAIN, D_BENT, D_RIM, D_SNAP, D_BRUSH, D_SYNTH, D_SPRING, D_BREAK, D_NEURO, D_GATE, D_CRUNCH, D_AMEN, D_TIGHT, D_FRAG, D_MODEM, D_GATE, D_GATE },
            { D_MATERIAL, D_FMPERC, D_STRING, D_FOLEY, D_BENT, D_BLOCK, D_TABLA, D_HAND, D_TINE, D_BOTTLE, D_HAND, D_HAND, D_BLIP, D_CLONK, D_SHARD, D_LOG, D_COIL, D_THROAT, D_DRIP, D_MARBLE },
            { D_METAL, D_DUST, D_DIGITAL, D_VOX, D_CLICK, D_SHAKER, D_FMHAT, D_AIR, D_CHIP, D_FOIL, D_RIDE, D_RIDE, D_PIXEL, D_TICK, D_STATIC, D_SIZZLE, D_TIN, D_KEYS, D_PIXEL, D_PIXEL } };   /* (v2.0: TORN the
                                                  * kick's twentieth, MODEM, THROAT and KEYS the others' eighteenth, DRIP
                                                  * and MARBLE the perc's nineteenth and twentieth) (v1.17:
                                                  * nineteen columns: RUBBER the kick's nineteenth, FRAG, COIL and TIN the
                                                  * others' seventeenth (LP5's, the owner's Autechre); DISTORT and KNOCK the kick's seventeenth and
                                                  * eighteenth, AMEN, TIGHT, SHARD, LOG, STATIC and SIZZLE the others'
                                                  * fifteenth and sixteenth) */   /* (v1.16:
                                                  * CRUNCH, CLONK and TICK in the snare's, perc's and hats' fourteenth, spare
                                                  * till now: weight 0 everywhere but the Autechre family's) */
        static const uint8_t AEW[NPARTS][NCOL] = {   /* (v1.16) BRAINDANCE's Autechre family: its own machines first, Untilted's
                                                  * crunch and clonk: PUNCH, MICRO, SQUASH, THUD, PING; CRUNCH, GATE, rims and
                                                  * bent snares; CLONK, FM blips, BLIP; TICK, digital, FM hats, PIXEL */
            { 2, 2, 0, 2, 0, 3, 2, 2, 3, 2, 4, 0, 4, 1, 0, 4, 0, 1, 4, 2 }, { 1, 2, 1, 2, 2, 3, 1, 0, 2, 1, 0, 1, 3, 10, 0, 1, 5, 3, 0, 0 },
            { 2, 4, 1, 0, 2, 2, 0, 0, 2, 1, 0, 0, 3, 10, 0, 1, 5, 2, 3, 3 }, { 1, 1, 3, 1, 2, 0, 3, 0, 2, 1, 0, 0, 3, 10, 0, 0, 6, 2, 0, 0 } };
        static const uint8_t GW[NUM_GENRES][NPARTS][NCOL] = {   /* (v1.17: KNOCK, TIGHT, LOG and SIZZLE dealt
                                                  * everywhere but CLOUDS' snare and hats; SPLICE's four its own, BRAINDANCE
                                                  * now and then) */
            { { 2, 0, 0, 1, 0, 2, 0, 0, 2, 0, 5, 1, 6, 0, 0, 0, 0, 2, 1, 1 }, { 2, 3, 0, 2, 2, 2, 2, 0, 2, 0, 2, 4, 7, 0, 1, 2, 2, 2, 0, 0 }, { 2, 4, 1, 1, 3, 2, 1, 0, 1, 0, 0, 0, 8, 0, 1, 2, 2, 2, 2, 2 }, { 2, 1, 3, 1, 2, 0, 2, 0, 3, 2, 0, 0, 8, 0, 1, 1, 2, 2, 0, 0 } },   /* BRAINDANCE
                                                  * (v1.11, the owner's: surgical, punchy, microsound glitches): MICRO and
                                                  * PUNCH, now and then the 808, PING, THUD or a BOOM; GATE and NEURO, cracks,
                                                  * rims and snaps; BLIP, FM blips and bent perc; PIXEL, clicks, digital and
                                                  * chip hats */
            { { 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 14, 4, 3, 0, 1, 0, 0 }, { 7, 2, 1, 1, 1, 3, 1, 0, 4, 1, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0 }, { 3, 3, 1, 1, 1, 3, 1, 1, 1, 1, 0, 0, 0, 0, 0, 2, 0, 1, 0, 0 }, { 4, 1, 2, 0, 1, 3, 4, 1, 1, 1, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0 } },   /* FLOORS: the deep
                                                  * kicks (v1.13, the owner's Wave Alchemy kicks: DEEP in about half the
                                                  * grooves, DUB, SQUASH; now and then PUNCH, RUMBLE or the 808), the clap and SYNTH, metal, FM HAT and the
                                                  * shaker (CLICK seldom: thinned and up front it spat) */
            { { 6, 3, 1, 0, 0, 1, 0, 3, 4, 1, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0 }, { 0, 1, 3, 4, 1, 1, 1, 5, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, { 3, 2, 1, 4, 0, 3, 3, 4, 1, 1, 0, 0, 0, 0, 0, 1, 0, 1, 5, 4 }, { 0, 5, 0, 3, 2, 4, 0, 5, 0, 1, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0 } },   /* CLOUDS: soft kicks,
                                                  * THUD and TAPE, brushes and grain, wood, foley and hand drums, dust,
                                                  * air and the shaker (v1.6: less piercing; rarely tines, bottles,
                                                  * clicks or foil, never metal, digital, FM hats or chips) */
            { { 3, 0, 1, 0, 0, 1, 0, 3, 3, 0, 0, 20, 0, 0, 0, 0, 0, 1, 0, 2 }, { 2, 5, 3, 1, 0, 5, 4, 3, 2, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0 }, { 3, 1, 1, 4, 0, 3, 3, 4, 2, 1, 0, 0, 0, 0, 0, 2, 0, 3, 2, 1 }, { 3, 5, 0, 1, 1, 4, 1, 1, 2, 2, 0, 0, 0, 0, 0, 1, 0, 5, 0, 0 } },   /* IMPLODE: BOOM, the long 808
                                                  * sub (v1.10, the owner's cloud rap references), now and then TAPE, THUD
                                                  * or the 808; rims, snaps and brushes, hand drums, the shaker */
            { { 3, 2, 0, 1, 0, 2, 0, 2, 1, 1, 8, 0, 0, 0, 0, 0, 0, 2, 0, 2 }, { 3, 1, 2, 0, 0, 1, 1, 0, 2, 0, 9, 1, 0, 0, 0, 3, 0, 0, 0, 0 }, { 1, 1, 0, 1, 1, 3, 2, 5, 0, 1, 0, 0, 0, 0, 0, 3, 0, 3, 0, 0 }, { 5, 1, 1, 0, 1, 4, 2, 0, 1, 0, 2, 0, 0, 0, 0, 2, 0, 1, 0, 0 } },   /* FUTURA:
                                                  * PUNCH and the 808, BREAK and the clap, bongos and blocks, metal
                                                  * hats and the shaker */
            { { 0, 1, 0, 2, 0, 2, 2, 0, 0, 2, 10, 0, 0, 0, 0, 0, 0, 0, 0, 3 }, { 1, 2, 0, 1, 1, 0, 0, 0, 2, 0, 2, 10, 0, 0, 0, 2, 0, 2, 0, 0 }, { 3, 5, 0, 1, 3, 2, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 3, 0, 1 }, { 4, 0, 2, 0, 2, 3, 3, 0, 1, 0, 5, 0, 0, 0, 0, 1, 0, 0, 0, 0 } },   /* NEURO:
                                                  * PUNCH, NEURO, FM zaps, metal and bent perc, the ride and metal */
            { { 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 3, 0, 2, 0, 0, 2, 10, 2, 1, 3 }, { 0, 2, 0, 1, 2, 1, 1, 0, 0, 0, 3, 1, 2, 2, 12, 1, 3, 6, 0, 0 },
              { 1, 2, 0, 0, 2, 1, 0, 0, 1, 0, 0, 0, 3, 1, 10, 1, 1, 3, 1, 4 }, { 0, 2, 2, 0, 4, 0, 1, 0, 2, 1, 0, 0, 2, 1, 10, 1, 3, 1, 0, 0 } },   /* SPLICE
                                                  * (v1.17): DISTORT first, PUNCH, MICRO, SQUASH, KNOCK; AMEN, BREAK,
                                                  * cracks, GATE, CRUNCH; SHARD, BLIP, FM and bent perc; STATIC, CLICK,
                                                  * digital, chips, PIXEL */
        };
        int k = pick(r, groove_ae(g) ? AEW[p] : GW[g->genre < NUM_GENRES ? g->genre : 0][p], NCOL);
        q->engine = EL[p][k];
    }
    groove_part_engine(g, p);
    if (!keep_seq) {
        static const uint8_t PLEN[] = { 5, 7, 9, 10, 11, 13 }, HLEN[] = { 6, 7, 9, 11, 12, 15, 16 };
        switch (p) {
        case P_KICK:  { static const uint8_t w[NUM_GENS] = { 6, 1, 0, 3 }; q->gen = (uint8_t)pick(r, w, NUM_GENS); q->len = rng_chance(r, 0.3f) ? 32 : 16; q->rate = R_16; break; }
        case P_SNARE: { static const uint8_t w[NUM_GENS] = { 7, 0, 0, 2 }; q->gen = (uint8_t)pick(r, w, NUM_GENS); q->len = rng_chance(r, 0.4f) ? 32 : 16; q->rate = R_16; break; }
        case P_PERC:  { static const uint8_t w[NUM_GENS] = { 1, 5, 2, 4 }; q->gen = (uint8_t)pick(r, w, NUM_GENS); q->len = PLEN[rng_int(r, 6)];
                        static const uint8_t rw[NUM_RATES] = { 7, 1, 1, 2, 1 }; q->rate = (uint8_t)pick(r, rw, NUM_RATES); break; }
        default:      { static const uint8_t w[NUM_GENS] = { 1, 1, 6, 1 }; q->gen = (uint8_t)pick(r, w, NUM_GENS); q->len = HLEN[rng_int(r, 7)];
                        static const uint8_t rw[NUM_RATES] = { 8, 0, 1, 2, 0 }; q->rate = (uint8_t)pick(r, rw, NUM_RATES); break; }   /* (sixteenths, a shuffle's triplets, now and then 1/32) */
        }
        static const uint8_t DEN[NPARTS][2] = { { 34, 52 }, { 30, 48 }, { 22, 40 }, { 34, 52 } };   /* (the perc sparse, the hats a little) */
        q->density = (uint8_t)(DEN[p][0] + rng_int(r, DEN[p][1] - DEN[p][0] + 1));
        if (g->genre == GENRE_TECHNO) {           /* TECHNO: the kick and snare a bar (or two) of sixteenths, written
                                                  * straight (see pattern_make); the perc Euclid's on odd lengths and the
                                                  * hats a Turing machine, often on a length that isn't 16: polymeters,
                                                  * hypnotic, against the floor */
            static const uint8_t TPL[] = { 16, 16, 16, 8, 12, 16, 32, 16 }, THL[] = { 16, 16, 16, 32, 16, 8, 16, 16 };   /* (v1.12, the
                                                  * owner's: pounding techno, not off-beat: the perc and hats on the bar
                                                  * (16, now and then 8, 12 or 32), sixteenths, no triplets) */
            if (p <= P_SNARE) { q->gen = G_MAP; q->len = rng_chance(r, 0.35f) ? 32 : 16; q->rate = R_16; }
            else if (p == P_PERC) { q->gen = rng_chance(r, 0.8f) ? G_EUCLID : G_TURING; q->len = TPL[rng_int(r, 8)]; q->rate = rng_chance(r, 0.85f) ? R_16 : R_8; }
            else { q->gen = G_TURING; q->len = THL[rng_int(r, 8)]; (void)rng_chance(r, 0.88f); q->rate = R_16; }   /* (the hats alone:
                                                  * v1.12 fixes v1.10's slip, where the kick, snare and perc fell in here
                                                  * too, dealt as the hats' Turing machine on odd lengths and triplets: the
                                                  * owner's glitchy FLOORS, its kick at the wrong speed) */
            /* (v1.12, the owner's: the clap or snare on two and four in every groove again; v1.10's quiet off-beat snare,
             * a Euclid's on an odd length in three grooves of five, made it too off-beat) */
        } else if (g->genre == GENRE_AMBIENT) {   /* AMBIENT (v1.6, the owner's: it was too random): a straightforward,
                                                  * sparse groove. The kick once a bar or so on the beat (written), the
                                                  * snare a rare backbeat (written), the perc and hats evenly spread
                                                  * (Euclid's) on a bar or two, now and then a gentle polymeter (12, 24),
                                                  * in sixteenths or eighths, a few 1/32s */
            static const uint8_t AL[] = { 16, 16, 16, 32, 12, 24 };
            static const uint8_t ARW[NUM_RATES] = { 6, 3, 1, 0, 0 };
            if (p == P_KICK) { q->gen = G_MAP; q->len = 32; q->rate = R_16; }
            else if (p == P_SNARE) { q->gen = G_MAP; q->len = 32; q->rate = R_16; }
            else { q->gen = rng_chance(r, p == P_HATS ? 0.2f : 0.1f) ? G_TURING : G_EUCLID; q->len = AL[rng_int(r, 6)]; q->rate = (uint8_t)pick(r, ARW, NUM_RATES); }
            q->density = (uint8_t)(10 + rng_int(r, 14));
        } else if (g->genre == GENRE_LOFI) {      /* LOFI: the kick, snare and hats written (boom-bap), the perc a sparse
                                                  * rim or shaker */
            if (p != P_PERC) { q->gen = G_MAP; q->len = rng_chance(r, 0.5f) ? 32 : 16; q->rate = R_16; }
            else { q->gen = rng_chance(r, 0.7f) ? G_EUCLID : G_TURING; q->len = rng_chance(r, 0.6f) ? 16 : 12; q->rate = R_16; q->density = (uint8_t)(20 + rng_int(r, 16)); }
        } else if (g->genre == GENRE_BREAKS) {    /* FUTURA (v1.7): the kick, snare and hats written, a breakbeat (a bar, or
                                                  * two with the second its own); the perc bongos or blocks on a length of
                                                  * their own: a polymeter rolling across the break */
            static const uint8_t BPL[] = { 6, 10, 12, 7, 14, 16, 5 };
            if (p != P_PERC) { q->gen = G_MAP; q->len = rng_chance(r, 0.55f) ? 32 : 16; q->rate = R_16; }
            else { float u = rng_f(r); q->gen = u < 0.55f ? G_EUCLID : u < 0.85f ? G_TURING : G_BROKEN; q->len = BPL[rng_int(r, 7)]; q->rate = rng_chance(r, 0.85f) ? R_16 : R_8;
                   q->density = (uint8_t)(20 + rng_int(r, 16)); }
        } else if (g->genre == GENRE_DNB) {       /* NEURO (v1.7): the kick and snare written, a two-step (or half-time); the
                                                  * hats a Turing machine round the off-beat, often on a length that isn't
                                                  * 16; the perc Euclid's on odd lengths: machine-like, polymetric */
            static const uint8_t NPL[] = { 5, 7, 9, 11, 13, 6, 10 }, NHL[] = { 16, 16, 32, 12, 24, 14 };
            if (p <= P_SNARE) { q->gen = G_MAP; q->len = rng_chance(r, 0.6f) ? 32 : 16; q->rate = R_16; }
            else if (p == P_PERC) { q->gen = rng_chance(r, 0.75f) ? G_EUCLID : G_TURING; q->len = NPL[rng_int(r, 7)]; q->rate = rng_chance(r, 0.85f) ? R_16 : R_8;
                                    q->density = (uint8_t)(18 + rng_int(r, 17)); }
            else { q->gen = G_TURING; q->len = NHL[rng_int(r, 6)]; q->rate = R_16; }
        } else if (g->genre == GENRE_SPLICE) {    /* SPLICE (v1.17): the kick and snare written, a chopped break over two bars
                                                  * (now and then two bars of 7/8); the perc a grain cloud's Euclid's on odd
                                                  * lengths; the hats clicks and crackle, a Turing machine, often in 32nds */
            static const uint8_t SPL[] = { 9, 15, 6, 12, 11, 13, 9 }, SHL[] = { 15, 9, 12, 24, 16, 32 };   /* (the owner's Richard
                                                  * Devine tracks: cycles of 3, 6, 9, 12 and 15 sixteenths over the bar, the
                                                  * odd ones and the straight; hits in flurries with space between, so fewer
                                                  * hits held in 32nds (their flurries are the rolls below) and the loops
                                                  * thinner; the same draws) */
            if (p <= P_SNARE) { q->gen = G_MAP; q->len = splice_seven(g) ? 28 : 32; q->rate = R_16; }
            else if (p == P_PERC) { q->gen = rng_chance(r, 0.6f) ? G_EUCLID : G_TURING; q->len = SPL[rng_int(r, 7)]; q->rate = rng_f(r) < 0.85f ? R_16 : R_32;
                                    q->density = (uint8_t)(12 + rng_int(r, 13)); }
            else { q->gen = G_TURING; q->len = SHL[rng_int(r, 6)]; q->rate = rng_f(r) < 0.25f ? R_32 : R_16; q->density = (uint8_t)(22 + rng_int(r, 15)); }
        } else if (g->genre == GENRE_IDM) {       /* BRAINDANCE (v1.11, the owner's: NEURO, IMPLODE and FUTURA fused at 150,
                                                  * surgical and glitching): the kick and snare written, two bars (see
                                                  * pattern_make); the perc on odd lengths, now and then in 32nds; the hats a
                                                  * Turing machine, now and then in 32nds: microsound, polymetric */
            static const uint8_t IPL[] = { 5, 7, 9, 11, 13, 6, 10 }, IHL[] = { 16, 12, 24, 14, 32, 10 },
                                 APL[] = { 11, 13, 15, 9, 15, 11, 13 }, AHL[] = { 15, 13, 11, 14, 16, 24 };   /* (v1.16, the Autechre
                                                  * family: Untilted's long odd cycles, 9 to 15 sixteenths over the bar (the
                                                  * owner, on the first demos: a perc loop of 5 rubbish); the same draws) */
            static const uint8_t CPL[] = { 9, 7, 14, 12, 9, 15, 7 }, CHL[] = { 14, 7, 12, 24, 9, 16 };   /* (v1.17, LP5's
                                                  * cycles: 7 and 14, 9, 12 and 24; no perc loop of 5) */
            const uint8_t *PL = ae_lp5(g) ? CPL : groove_ae(g) ? APL : IPL, *HL = ae_lp5(g) ? CHL : groove_ae(g) ? AHL : IHL;
            if (p <= P_SNARE) { q->gen = G_MAP; q->len = ae_seven(g) ? 28 : 32; q->rate = R_16; }
            else if (p == P_PERC) { float u = rng_f(r); q->gen = u < 0.5f ? G_EUCLID : u < 0.8f ? G_TURING : G_BROKEN; q->len = PL[rng_int(r, 7)];
                                    float v = rng_f(r); q->rate = v < 0.7f ? R_16 : v < 0.9f ? R_32 : R_16T; q->density = (uint8_t)(20 + rng_int(r, 17));
                                    if (groove_ae(g) && q->rate == R_32) q->rate = R_16; }   /* (the Autechre family: no perc in 32nds,
                                                  * the owner's rubbish first demo; the same draws) */
            else { q->gen = G_TURING; q->len = HL[rng_int(r, 6)]; q->rate = rng_chance(r, 0.82f) ? R_16 : R_32; }
        }
    }
    static const uint8_t LV[NPARTS] = { 85, 72, 62, 58 };
    q->level = (uint8_t)(p == P_KICK && g->genre != GENRE_AMBIENT ? 100 : LV[p]); q->decay = 50; q->pitch = 0;
    if (g->genre == GENRE_TECHNO) { static const uint8_t FLV[NPARTS] = { 100, 60, 50, 64 }; q->level = FLV[p]; }
    if (g->genre == GENRE_DNB && p == P_HATS) q->level = q->engine == D_RIDE ? 34 : 52;   /* (v1.11: NEURO's hats, on every
                                                  * eighth now, a little lower; a ride lower still: it stood out) */
    if (g->genre == GENRE_LOFI && p == P_SNARE) q->pitch = -4;   /* (v1.10: IMPLODE's snare four semitones down, its body near
                                                  * 215 Hz as in the owner's reference tracks; MIX's PITCH, so it can be moved) */   /* (v1.10, the
                                                  * owner's loops: the kick and hats up front, little in the mids: the
                                                  * snare and perc quieter, the hats louder) */   /* (v1.9: the kick
                                                  * louder but in CLOUDS, where it already sat right) */
    if (g->genre != GENRE_AMBIENT)                /* (every personality but CLOUDS short, the owner's ask (v1.8): nothing too
                                                  * long, FUTURA and NEURO shortest; FLOORS' perc and hats as v1.6's clean,
                                                  * surgical techno; CLOUDS long and slow. From the groove's own seed, not
                                                  * REC's draws: the rest of the groove dealt exactly as before) */
    {   uint32_t h = (g->seed ^ q->salt * 2654435761u) >> 9;
        static const uint8_t DC[NUM_GENRES][NPARTS] = { { 44, 30, 26, 22 }, { 32, 36, 30, 27 }, { 50, 50, 50, 50 }, { 48, 38, 36, 34 },
                                                        { 44, 30, 25, 22 }, { 42, 27, 24, 20 }, { 36, 20, 16, 12 } };   /* (SPLICE: very
                                                  * short (the owner's), the hats shortest) */   /* (v1.11: BRAINDANCE short and
                                                  * surgical, as FUTURA) */   /* (v1.9: the kicks
                                                  * longer again, the owner finding them soft) */
        q->decay = (uint8_t)(DC[g->genre][p] + (g->genre == GENRE_TECHNO && p == P_PERC ? h % 7u : h % 8u));
    }
    static const uint8_t PAN[NPARTS] = { 50, 52, 38, 64 };
    q->pan = (uint8_t)clampi(PAN[p] + (p >= P_PERC ? rng_int(r, 17) - 8 : 0), 0, 100);
    /* the sends. DRY (PERSONALITY's SENDS): every part dealt dry, REVERB, DELAY, PAN and COMP yours to add. DEALT: each
     * personality's own amounts for the snare, perc and hats (the kick always dry, yours to send). Four draws a part
     * either way, so the rest of the groove deals the same */
    if (p == P_KICK) {                            /* (the kick never to the reverb, delay or pan; DEALT, some COMP: glue, a
                                                  * pump, dirt. From its own salt, no draw, so the rest deals the same) */
        static const uint8_t KC[NUM_GENRES][2] = { { 0, 20 }, { 20, 45 }, { 0, 10 }, { 20, 45 }, { 20, 45 }, { 28, 48 }, { 25, 48 } };
        int gn = g->genre < NUM_GENRES ? g->genre : 0;
        q->s_room = q->s_delay = q->s_pan = 0;
        q->s_comp = groove_sends ? (uint8_t)(KC[gn][0] + ((uint32_t)q->salt * 2654435761u >> 16) % (uint32_t)(KC[gn][1] - KC[gn][0] + 1)) : 0;
    }
    else {
        uint32_t u[4]; for (int k = 0; k < 4; k++) u[k] = rng_u32(r);
        /* [personality][REVERB, DELAY, PAN, COMP][snare, perc, hats]: low, high (all under 50, for now; v1.13, the owner's:
         * BRAINDANCE's, FUTURA's and NEURO's reverb about a third of what it was, too much on everything) */
        static const uint8_t SND[NUM_GENRES][4][3][2] = {
            { { { 6, 16 }, { 3, 12 }, { 0, 6 } }, { { 0, 10 }, { 15, 40 }, { 8, 24 } }, { { 0, 24 }, { 20, 45 }, { 15, 40 } }, { { 0, 18 }, { 0, 20 }, { 0, 24 } } },   /* BRAINDANCE */
            { { { 12, 28 }, { 4, 16 }, { 0, 8 } }, { { 0, 8 }, { 15, 36 }, { 12, 28 } }, { { 0, 12 }, { 20, 45 }, { 15, 40 } }, { { 24, 45 }, { 16, 40 }, { 30, 48 } } },  /* FLOORS: dub delay, pumping */
            { { { 35, 48 }, { 28, 46 }, { 20, 40 } }, { { 8, 24 }, { 20, 42 }, { 16, 38 } }, { { 8, 24 }, { 28, 48 }, { 28, 48 } }, { { 0, 8 }, { 0, 8 }, { 0, 8 } } },     /* CLOUDS: rooms and trails */
            { { { 16, 32 }, { 8, 24 }, { 0, 12 } }, { { 0, 12 }, { 8, 24 }, { 0, 12 } }, { { 0, 12 }, { 15, 32 }, { 8, 24 } }, { { 24, 45 }, { 24, 45 }, { 24, 45 } } },  /* IMPLODE: a small room, tape glue */
            { { { 5, 14 }, { 3, 10 }, { 0, 4 } }, { { 0, 10 }, { 12, 32 }, { 4, 18 } }, { { 0, 12 }, { 15, 40 }, { 12, 35 } }, { { 25, 45 }, { 15, 35 }, { 20, 40 } } },  /* FUTURA: the snare's room,
                                                  * the perc's echoes, the break glued and pumping */
            { { { 4, 12 }, { 2, 9 }, { 0, 4 } }, { { 0, 8 }, { 15, 38 }, { 0, 12 } }, { { 0, 8 }, { 20, 45 }, { 10, 30 } }, { { 30, 48 }, { 20, 40 }, { 25, 45 } } },  /* NEURO: tight rooms,
                                                  * the perc's echoes, everything crushed together */
            { { { 3, 10 }, { 2, 8 }, { 0, 4 } }, { { 0, 10 }, { 12, 32 }, { 8, 26 } }, { { 0, 10 }, { 20, 45 }, { 15, 40 } }, { { 25, 45 }, { 15, 35 }, { 20, 40 } } },  /* SPLICE: next to
                                                  * dry, the grains and clicks echoing short, glued */
        };
        uint8_t *dst[4] = { &q->s_room, &q->s_delay, &q->s_pan, &q->s_comp };
        int gn = g->genre < NUM_GENRES ? g->genre : 0;
        for (int k = 0; k < 4; k++) {
            const uint8_t *lh = SND[gn][k][p - 1];
            *dst[k] = groove_sends ? (uint8_t)(lh[0] + u[k] % (uint32_t)(lh[1] - lh[0] + 1)) : 0;
        }
    }
}

/* an engine's colours as REC deals them: machine-like first (IDM), now and then further out */
void groove_part_engine(Groove *g, int p)
{
    PartP *q = &g->p[p];
    Rng r; rng_seed(&r, g->seed ^ q->salt * 2654435761u ^ q->engine * 40503u);
    q->weight = (uint8_t)(18 + rng_int(&r, 40));   /* (18-57: short, staccato, mostly) */
    q->entropy = (uint8_t)(rng_chance(&r, 0.25f) ? 55 + rng_int(&r, 36) : 10 + rng_int(&r, 46));
    q->tone = 50;
    if (p == P_HATS && rng_chance(&r, 0.4f)) q->tone = (uint8_t)(54 + rng_int(&r, 10));   /* (a hat thinned a little) */
    if (p == P_PERC && rng_chance(&r, 0.3f)) q->tone = (uint8_t)(36 + rng_int(&r, 12));   /* (perc darkened) */
    if (g->genre == GENRE_AMBIENT) {          /* AMBIENT: soft starts, darker, the perc and hats tiny (micro-sounds), the
                                               * kick soft and long */
        static const uint8_t WL[NPARTS][2] = { { 45, 26 }, { 20, 26 }, { 8, 23 }, { 8, 21 } }, TL[NPARTS][2] = { { 50, 1 }, { 32, 11 }, { 32, 11 }, { 30, 10 } };   /* (v1.6:
                                                  * the snare, perc and hats a little darker: nothing piercing) */
        q->entropy = (uint8_t)(4 + rng_int(&r, 25));
        q->weight = (uint8_t)(WL[p][0] + rng_int(&r, WL[p][1]));
        q->tone = (uint8_t)(TL[p][0] + rng_int(&r, TL[p][1]));
    } else if (g->genre == GENRE_TECHNO && p >= P_PERC) {   /* FLOORS' perc and hats (v1.6): short and tight */
        q->weight = (uint8_t)(p == P_PERC ? 12 + rng_int(&r, 24) : 9 + rng_int(&r, 21));
        if (p == P_HATS) q->tone = (uint8_t)(54 + (q->weight * 7u) % 9u);   /* (v1.10, the owner's loops: the hats bright and
                                                  * thin, TONE 54-62; no new draw) */
    } else if (g->genre == GENRE_LOFI) {      /* LOFI: dusty and dark, the kick boomy, the hats and snare filtered */
        static const uint8_t WL[NPARTS][2] = { { 40, 21 }, { 20, 21 }, { 15, 21 }, { 15, 21 } }, TL[NPARTS][2] = { { 46, 5 }, { 38, 10 }, { 40, 9 }, { 30, 13 } };
        q->entropy = (uint8_t)(8 + rng_int(&r, 33));
        q->weight = (uint8_t)(WL[p][0] + rng_int(&r, WL[p][1]));
        q->tone = (uint8_t)(TL[p][0] + rng_int(&r, TL[p][1]));
    } else if (g->genre == GENRE_IDM) {       /* BRAINDANCE (v1.11): surgical: short and tight, the kick clean; the snare,
                                                  * perc and hats into ENTROPY (the glitches: grain clouds, stutters,
                                                  * crushed edges) */
        static const uint8_t WL[NPARTS][2] = { { 20, 26 }, { 14, 26 }, { 10, 30 }, { 6, 26 } }, EL[NPARTS][2] = { { 5, 21 }, { 20, 45 }, { 20, 55 }, { 15, 50 } },
                             TL[NPARTS][2] = { { 50, 1 }, { 48, 10 }, { 44, 14 }, { 50, 12 } };
        q->weight = (uint8_t)(WL[p][0] + rng_int(&r, WL[p][1]));
        q->entropy = (uint8_t)(EL[p][0] + rng_int(&r, EL[p][1]));
        q->tone = (uint8_t)(TL[p][0] + rng_int(&r, TL[p][1]));
    } else if (g->genre == GENRE_SPLICE) {    /* SPLICE (v1.17): the kick punchy, the snare bright and torn, the grains and
                                                  * clicks tiny and into ENTROPY */
        static const uint8_t WL[NPARTS][2] = { { 20, 26 }, { 10, 19 }, { 5, 16 }, { 3, 13 } }, EL3[NPARTS][2] = { { 5, 21 }, { 25, 46 }, { 25, 51 }, { 20, 51 } },
                             TL[NPARTS][2] = { { 50, 1 }, { 48, 10 }, { 44, 14 }, { 48, 13 } };
        q->weight = (uint8_t)(WL[p][0] + rng_int(&r, WL[p][1]));
        q->entropy = (uint8_t)(EL3[p][0] + rng_int(&r, EL3[p][1]));
        q->tone = (uint8_t)(TL[p][0] + rng_int(&r, TL[p][1]));
    } else if (g->genre == GENRE_BREAKS || g->genre == GENRE_DNB) {   /* FUTURA: punchy, mostly clean, the snare's crunch
                                                  * now and then; NEURO: tight and short, the snare and perc taking more of
                                                  * ENTROPY (the noise torn, the zaps) */
        static const uint8_t WL[2][NPARTS][2] = { { { 22, 30 }, { 25, 30 }, { 15, 30 }, { 10, 26 } }, { { 18, 24 }, { 20, 26 }, { 10, 22 }, { 6, 20 } } },
                             EL2[2][NPARTS][2] = { { { 5, 26 }, { 15, 50 }, { 8, 45 }, { 8, 40 } }, { { 5, 30 }, { 20, 60 }, { 20, 50 }, { 10, 45 } } },   /* (the kick's
                                                  * ENTROPY low: a clean click, not a rasp) */
                             TL[2][NPARTS][2] = { { { 50, 1 }, { 46, 10 }, { 40, 13 }, { 50, 11 } }, { { 50, 1 }, { 50, 9 }, { 46, 11 }, { 52, 13 } } };
        int k = g->genre == GENRE_DNB;
        q->weight = (uint8_t)(WL[k][p][0] + rng_int(&r, WL[k][p][1]));
        q->entropy = (uint8_t)(EL2[k][p][0] + rng_int(&r, EL2[k][p][1]));
        q->tone = (uint8_t)(TL[k][p][0] + rng_int(&r, TL[k][p][1]));
    }
    if (p == P_KICK) {                            /* (v1.8, the owner's, in every personality: the kick dealt ENTROPY 25 at
                                                  * most (past it the attack's noise rides the whole kick: white noise) and
                                                  * WEIGHT 40 at most (v1.9: 30-60); folded into 10-25 and 30-60, not flattened onto the
                                                  * cap. Turned by hand, both still go to 100) */
        if (q->entropy > 25) q->entropy = (uint8_t)(10 + q->entropy % 16);
        if (q->weight > 60) q->weight = (uint8_t)(30 + q->weight % 31);   /* (v1.9: WEIGHT 30-60, full: the owner found the
                                                  * kicks soft at 40) */
        else if (q->weight < 30) q->weight = (uint8_t)(30 + q->weight % 11);
    }
}

static void deal_fx(Groove *g, Rng *r)
{
    static const uint8_t RTW[NUM_RT] = { 10, 5, 1, 1 }, PTW[NUM_PT] = { 4, 3, 3 }, TW[NUM_DTIMES] = { 1, 4, 3, 2, 3, 1, 0, 0 };
    g->room = (uint8_t)(30 + rng_int(r, 26)); g->comp = (uint8_t)(25 + rng_int(r, 31));
    if (g->genre == GENRE_IDM || g->genre == GENRE_TECHNO || g->genre == GENRE_BREAKS || g->genre == GENRE_DNB || g->genre == GENRE_SPLICE)
        g->room = (uint8_t)(12 + g->room % 7);    /* (v1.9, the owner's: BRAINDANCE, FLOORS, FUTURA and NEURO a small room,
                                                  * REVERB SIZE 12-18; CLOUDS and IMPLODE as they were. No new draw: the
                                                  * rest dealt as before) */
    (void)rng_int(r, 26); g->pan = (uint8_t)(30 + rng_int(r, 31));   /* (an old delay level, drawn and dropped) */
    g->room_t = (uint8_t)pick(r, RTW, NUM_RT); g->comp_t = (uint8_t)(rng_chance(r, 0.3f) ? CT_SMASH : CT_CLEAN);
    g->delay_t = (uint8_t)(rng_chance(r, 0.35f) ? DT_GRAIN : DT_CLEAN); g->pan_t = (uint8_t)pick(r, PTW, NUM_PT);
    g->dtime = (uint8_t)pick(r, TW, NUM_DTIMES); g->dfb = (uint8_t)(25 + rng_int(r, 31)); g->glitch = (uint8_t)(rng_chance(r, 0.4f) ? rng_int(r, 35) : 0);
}

void groove_default(Groove *g)
{
    memset(g, 0, sizeof *g);
    g->mood = 50; g->activity = 50; g->evolve = 20; g->drift = 0;
    g->link = 40; g->warp = 20; g->flow = 25; g->chaos = 10;
    g->key = 9; g->scale = 0; g->follow = 1; g->tempo = 112 - 40;
    groove_roll(g, 0x1D3A5u, 0);
}

int groove_ok(const Groove *g)
{
    if (g->mood > 100 || g->activity > 100 || g->evolve > 100 || g->drift > 100 || g->link > 100 || g->warp > 100 || g->flow > 100 || g->chaos > 100) return 0;
    if (g->key > 11 || g->scale >= NUM_SCALES || g->follow > 1 || g->tempo > 160) return 0;
    if (g->room > 100 || g->comp > 100 || g->genre >= NUM_GENRES || g->pan > 100) return 0;
    if (g->room_t >= NUM_RT || g->comp_t >= NUM_CT || g->delay_t >= NUM_DT || g->pan_t >= NUM_PT) return 0;
    if (g->dtime >= NUM_DTIMES || g->dfb > 100 || g->glitch > 100 || g->mapx > 100 || g->mapy > 100 || g->swing > 100 || g->accent > 9 || g->breathe > 100) return 0;
    for (int p = 0; p < NPARTS; p++) {
        const PartP *q = &g->p[p];
        if (q->engine >= NUM_ENGINES || q->tone > 100 || q->weight > 100 || q->entropy > 100) return 0;
        if (q->gen >= NUM_GENS || q->len < MINLEN || q->len > MAXLEN || q->density > 100 || q->rate >= NUM_RATES) return 0;
        if (q->ogen > NUM_GENRES || q->omapx > 100 || q->omapy > 100 || q->riff > 7) return 0;
        if (q->level > 100 || q->decay > 100 || q->pitch < -24 || q->pitch > 24 || q->pan > 100) return 0;
        if (q->s_room > 100 || q->s_delay > 100 || q->s_pan > 100 || q->s_comp > 100) return 0;
    }
    return 1;
}

static void deal_riff(Groove *g);
static const Groove *part_view(const Groove *g, int part, Groove *v);
void groove_roll(Groove *g, uint32_t seed, int all)
{
    Rng r; rng_seed(&r, seed);
    g->seed = seed;
    for (int p = 0; p < NPARTS; p++) { PartP *q = &g->p[p]; q->oseed = 0; q->ogen = q->omapx = q->omapy = q->riff = 0; }   /* (all the groove's own) */
    for (int p = 0; p < NPARTS; p++) deal_part(g, p, &r, 0);
    deal_riff(g);
    deal_fx(g, &r);
    /* Burial's 2-step under IDM's detail first: the map mostly near its 2-STEP corner, the swing a shuffle */
    if (rng_chance(&r, 0.6f)) { g->mapx = (uint8_t)(65 + rng_int(&r, 36)); g->mapy = (uint8_t)rng_int(&r, 36); }
    else { g->mapx = (uint8_t)rng_int(&r, 101); g->mapy = (uint8_t)rng_int(&r, 101); }
    g->swing = (uint8_t)(rng_chance(&r, 0.6f) ? 30 + rng_int(&r, 41) : rng_int(&r, 13));   /* SWING: a 2-step shuffle, or IDM's straight */
    if (g->genre == GENRE_TECHNO) g->swing = (uint8_t)(g->swing / 4);   /* (TECHNO: straight, a touch of swing at most) */
    if (g->genre == GENRE_IDM) g->swing = (uint8_t)(g->swing % 13);   /* (BRAINDANCE, v1.11: machine-straight, a touch at most,
                                                  * as the owner's IDM references and the three it fuses) */
    if (g->genre == GENRE_AMBIENT) g->swing = (uint8_t)(22 + g->swing % 19);   /* (AMBIENT, v1.6: a light, funky swing, 22-40) */
    if (g->genre == GENRE_LOFI) g->swing = (uint8_t)(g->swing % 19);   /* (LOFI: v1.10, the owner's reference tracks (cloud
                                                  * rap) play straight: 0-18; it was a heavy, lazy swing, 48-74) */
    if (g->genre == GENRE_BREAKS) g->swing = (uint8_t)(g->swing % 13);   /* (FUTURA: v1.10, the owner's reference tracks play
                                                  * straight: 0-12, a touch at most; it was a garage shuffle, 22-51) */
    if (g->genre == GENRE_DNB) g->swing = (uint8_t)(g->swing % 9);            /* (NEURO: straight, a touch at most) */
    if (g->genre == GENRE_SPLICE) g->swing = (uint8_t)(g->swing % 7);         /* (SPLICE: machine-straight) */
    if (g->genre == GENRE_BREAKS || g->genre == GENRE_DNB || g->genre == GENRE_SPLICE) {   /* (their effects' types: NEURO's
                                                  * and SPLICE's room gated and their compressor smashing more often, their
                                                  * compressor smashing more often, its delay short; FUTURA's a dub
                                                  * delay on the dotted eighth or the eighth) */
        int dnb = g->genre == GENRE_DNB || g->genre == GENRE_SPLICE;
        static const uint8_t DTB[2][NUM_DTIMES] = { { 1, 5, 4, 1, 2, 0, 0, 0 }, { 0, 2, 3, 3, 4, 2, 1, 0 } };
        g->dtime = (uint8_t)pick(&r, DTB[dnb], NUM_DTIMES);
        if (dnb) { g->room_t = rng_chance(&r, 0.45f) ? RT_GATED : RT_ROOM; if (rng_chance(&r, 0.3f)) g->comp_t = CT_SMASH; }
        else if (g->room_t >= RT_REVERSE && rng_chance(&r, 0.6f)) g->room_t = RT_ROOM;
    }
    { static const uint8_t AC[6] = { 0, 3, 5, 7, 5, 3 }; g->accent = AC[rng_int(&r, 6)]; }   /* the accents' cycle (Autechre's drifting groups) */
    g->breathe = (uint8_t)(30 + rng_int(&r, 61));                                          /* the bar's weight and the slow wave (BoC's breathing) */
    if (groove_ae(g)) { g->swing = 0; g->breathe = (uint8_t)(ae_lp5(g) ? 4 + g->breathe % 9 : 10 + g->breathe % 16); }   /* (LP5's
                                                  * lighter still: locked) */   /* (v1.16, the Autechre family: mechanised,
                                                  * the owner's: dead straight, the bar's swell and slow wave light; no new draw) */
    if (all) {
        g->key = (uint8_t)rng_int(&r, 12);
        static const uint8_t SW[NUM_SCALES] = { 6, 5, 3, 1, 1, 3, 1, 1 };
        g->scale = (uint8_t)pick(&r, SW, NUM_SCALES);
        g->tempo = (uint8_t)((rng_chance(&r, 0.7f) ? 122 + rng_int(&r, 19) : 84 + rng_int(&r, 15)) - 40);   /* 122 .. 140 BPM, or half-time 84 .. 98 */
    }
}

/* ENV held + REC: a new MIX for the four parts, around REC's own (the kick centred and on top, the perc and hats spread
 * wide; the hits a little shorter or longer; the snare, perc and hats retuned a few semitones, the kick a little) */
void groove_roll_mix(Groove *g, uint32_t seed)
{
    Rng r; rng_seed(&r, seed ^ 0x51E7A11Du);
    static const uint8_t LV[NPARTS][2] = { { 94, 100 }, { 62, 80 }, { 52, 72 }, { 48, 68 } }, PN[NPARTS][2] = { { 50, 50 }, { 44, 58 }, { 22, 78 }, { 22, 78 } };
    static const int8_t PT[NPARTS] = { 2, 4, 5, 5 };
    int lo = g->genre == GENRE_AMBIENT ? 45 : g->genre == GENRE_SPLICE ? 10 : g->genre >= GENRE_BREAKS ? 20 : 28,
        hi = g->genre == GENRE_AMBIENT ? 85 : g->genre == GENRE_SPLICE ? 24 : g->genre >= GENRE_BREAKS ? 40 : 50;   /* (SPLICE
                                                  * shortest of all, the owner's) */   /* (v1.8: nothing too long but in
                                                  * CLOUDS; FUTURA and NEURO shortest) */
    for (int p = 0; p < NPARTS; p++) {
        PartP *q = &g->p[p];
        q->level = (uint8_t)(LV[p][0] + rng_int(&r, LV[p][1] - LV[p][0] + 1));
        if (p == P_KICK && g->genre == GENRE_AMBIENT) q->level = (uint8_t)(80 + (q->level - 94) * 2);   /* (CLOUDS' kick as it was, 80-92;
                                                  * the others' a little louder, v1.9) */
        q->decay = (uint8_t)(lo + rng_int(&r, hi - lo + 1));
        q->pitch = (int8_t)(rng_chance(&r, p == P_KICK ? 0.35f : 0.6f) ? rng_int(&r, 2 * PT[p] + 1) - PT[p] : 0);
        if (g->genre == GENRE_LOFI && p == P_SNARE) q->pitch = (int8_t)(q->pitch - 4);   /* (round IMPLODE's lower snare) */
        q->pan = (uint8_t)(PN[p][0] + rng_int(&r, PN[p][1] - PN[p][0] + 1));
    }
}

/* LFO held + REC: a new MOTION, in the personality's own way: FLOORS tight and machine-like, CLOUDS drifting,
 * IMPLODE loose and human, FUTURA a little loose, NEURO tight with its edits, BRAINDANCE anywhere (CHAOS kept
 * moderate: turn it up by hand) */
void groove_roll_motion(Groove *g, uint32_t seed)
{
    Rng r; rng_seed(&r, seed ^ 0x0F1A2B3Cu);
    static const uint8_t M[NUM_GENRES][4][2] = {
        { { 20, 70 }, { 10, 40 }, { 15, 55 }, { 5, 40 } },   /* BRAINDANCE: LINK, WARP, FLOW, CHAOS */
        { { 30, 70 }, { 0, 20 }, { 10, 40 }, { 0, 20 } },    /* FLOORS */
        { { 20, 60 }, { 15, 45 }, { 30, 70 }, { 0, 25 } },   /* CLOUDS */
        { { 20, 60 }, { 20, 50 }, { 10, 40 }, { 0, 20 } },   /* IMPLODE */
        { { 30, 70 }, { 15, 40 }, { 10, 40 }, { 0, 20 } },   /* FUTURA */
        { { 30, 70 }, { 0, 15 }, { 10, 40 }, { 5, 25 } },    /* NEURO */
        { { 30, 70 }, { 0, 12 }, { 10, 40 }, { 10, 35 } },   /* SPLICE: tight, CHAOS a little more */
    };
    const uint8_t (*m)[2] = M[g->genre < NUM_GENRES ? g->genre : 0];
    uint8_t *v[4] = { &g->link, &g->warp, &g->flow, &g->chaos };
    for (int k = 0; k < 4; k++) *v[k] = (uint8_t)(m[k][0] + rng_int(&r, m[k][1] - m[k][0] + 1));
}

const char *const RIFF_NAME[NUM_RIFFS] = { "OFF", "TIGHT", "WALK", "LEAP" };

/* (v2.0) where part p of g comes from: its own seed, personality and map, or the groove's */
static void origin_of(const Groove *g, int p, uint32_t *seed, int *gen, int *mx, int *my)
{
    const PartP *q = &g->p[p];
    *seed = part_seed(g, p); *gen = part_genre(g, p); *mx = q->ogen ? q->omapx : g->mapx; *my = q->ogen ? q->omapy : g->mapy;
}
static void origin_set(Groove *g, int p, uint32_t seed, int gen, int mx, int my)   /* (nothing kept when it's the groove's own) */
{
    PartP *q = &g->p[p];
    if (seed == g->seed && gen == g->genre && mx == g->mapx && my == g->mapy) { q->oseed = 0; q->ogen = q->omapx = q->omapy = 0; return; }
    q->oseed = seed; q->ogen = (uint8_t)(gen + 1); q->omapx = (uint8_t)mx; q->omapy = (uint8_t)my;
}
void groove_keep_part(Groove *g, const Groove *from, int p)
{
    uint32_t sd; int gn, mx, my; origin_of(from, p, &sd, &gn, &mx, &my);
    g->p[p] = from->p[p]; origin_set(g, p, sd, gn, mx, my);
}
void groove_stamp(Groove *g, int was)
{
    int now = g->genre;
    for (int p = 0; p < NPARTS; p++) {
        uint32_t sd; int gn, mx, my; g->genre = (uint8_t)was; origin_of(g, p, &sd, &gn, &mx, &my);
        g->genre = (uint8_t)now; origin_set(g, p, sd, gn, mx, my);
    }
}

/* (v2.0) RIFF, dealt by REC from the groove's seed (no draw of its own, so everything else a seed deals is as it was):
 * how often, and which, by personality; only on a perc whose engine has a note */
int groove_riff_dealt(const Groove *g)           /* (the RF_ kind REC dealt g's perc: from where the part comes from) */
{
    static const uint8_t P[NUM_GENRES] = { 50, 35, 55, 35, 30, 30, 40 };   /* (in a hundred) */
    static const uint8_t K[NUM_GENRES][3] = { { 4, 3, 3 }, { 10, 0, 0 }, { 1, 5, 4 }, { 4, 3, 3 }, { 6, 1, 3 }, { 7, 0, 3 }, { 3, 2, 5 } };   /* (TIGHT, WALK, LEAP) */
    Groove own; g = part_view(g, P_PERC, &own);
    uint32_t h = (g->seed ^ 0x51F15E5Du) * 0x9E3779B1u; h ^= h >> 15; h *= 0x85EBCA77u; h ^= h >> 13;
    int gn = g->genre < NUM_GENRES ? g->genre : 0, odds = groove_ae(g) ? 70 : P[gn], k = (int)((h >> 8) % 10u);
    if ((int)(h % 100u) >= odds || ENGINE_TUNE[g->p[P_PERC].engine % NUM_ENGINES][0] < 0.5f) return RF_OFF;
    return k < K[gn][0] ? RF_TIGHT : k < K[gn][0] + K[gn][1] ? RF_WALK : RF_LEAP;
}
static void deal_riff(Groove *g)
{
    for (int p = 0; p < NPARTS; p++) g->p[p].riff = RF_OFF | RF_TRUE;   /* (every part truly in tune) */
    g->p[P_PERC].riff |= (uint8_t)groove_riff_dealt(g);
}

void groove_roll_part(Groove *g, int part, uint32_t seed)
{
    g->p[part].oseed = 0; g->p[part].ogen = g->p[part].omapx = g->p[part].omapy = g->p[part].riff = 0;
    Rng r; rng_seed(&r, seed ^ (uint32_t)part * 0x9E3779B9u);
    deal_part(g, part, &r, 0);
}

void groove_name(uint32_t seed, char *out)
{
    static const char *const A[24] = { "STATIC", "COPPER", "HOLLOW", "BROKEN", "SILVER", "SODIUM", "PHANTOM", "RUSTED",
        "PARALLEL", "CHROME", "QUIET", "INVERTED", "MAGNETIC", "FOLDED", "LOW", "BRITTLE", "HEAVY", "VACANT", "SECOND",
        "DISTANT", "SPLIT", "TUNGSTEN", "AMBER", "COLD" };
    static const char *const B[24] = { "LATTICE", "SIGNAL", "ENGINE", "RELAY", "CIRCUIT", "MACHINE", "PULSE", "ORBIT",
        "SWITCH", "FURNACE", "DIODE", "GRID", "TRANSIT", "STATION", "PISTON", "FIELD", "VALVE", "CLOCK", "MIRROR",
        "PATTERN", "HINGE", "SPOOL", "RADIO", "HOUR" };
    Rng r; rng_seed(&r, seed ^ 0x5EED1E55u);
    const char *a = A[rng_int(&r, 24)], *b = B[rng_int(&r, 24)];
    int n = 0;
    while (*a) out[n++] = *a++;
    out[n++] = ' ';
    while (*b) out[n++] = *b++;
    out[n] = 0;
}

/* ------------------------------------------------------------------ the patterns */
static void deal_component(Step *s, int part, Rng *r, int step0)
{
    /* what, by part (its weights), unlocking where (cheap, steady ones early; chance late) */
    static const uint8_t W[NPARTS][NUM_COMP] = {
        /* none ratch nudge cond prob ghost alt pitch accent */
        { 0, 1, 5, 5, 3, 4, 0, 2, 3 },
        { 0, 3, 3, 2, 3, 2, 2, 1, 1 },
        { 0, 2, 2, 4, 4, 1, 3, 3, 1 },
        { 0, 5, 2, 2, 3, 2, 4, 1, 2 },
    };
    static const uint8_t UL[NUM_COMP][2] = { { 0, 0 }, { 15, 70 }, { 5, 45 }, { 10, 55 }, { 35, 95 }, { 20, 75 }, { 10, 60 }, { 15, 65 }, { 5, 40 } };
    int t = pick(r, W[part], NUM_COMP);
    if (t == C_NONE) return;
    if (step0 && part == P_KICK && (t == C_COND || t == C_PROB || t == C_NUDGE)) return;   /* (the one stays the one) */
    if (part <= P_SNARE && s->lvl >= 170 && (t == C_RATCHET || t == C_PROB || t == C_COND || t == C_GHOST))
        t = rng_chance(r, 0.5f) ? C_NUDGE : C_ACCENT;   /* (the kick's and snare's main hits: only the gentle ones; a
                                                          * backbeat rolled or dropped isn't a backbeat) */
    s->ct = (uint8_t)t;
    s->cu = (uint8_t)(UL[t][0] + rng_int(r, UL[t][1] - UL[t][0] + 1));
    switch (t) {
    case C_RATCHET: s->ca = (uint8_t)(2 + rng_int(r, 3)); break;
    case C_NUDGE: { int v = 1 + rng_int(r, 6); s->ca = (uint8_t)(128 + (rng_chance(r, 0.5f) ? v : -v)); break; }
    case C_COND: s->ca = (uint8_t)rng_int(r, NUM_CD); break;
    case C_PROB: s->ca = (uint8_t)(25 + rng_int(r, 51)); break;
    case C_GHOST: s->ca = (uint8_t)(14 + rng_int(r, 21)); break;
    case C_ALT: s->ca = 1; break;
    case C_PITCH: {
        static const int8_t PP[NPARTS][5] = { { -2, -3, -5, -7, 2 }, { -2, 1, 2, 3, -1 }, { 4, 7, 4, 7, 2 }, { 2, 3, 5, -2, 4 } };
        s->ca = (uint8_t)(128 + PP[part][rng_int(r, 5)]); break; }
    default: s->ca = (uint8_t)(20 + rng_int(r, 21)); break;   /* (accent) */
    }
}

static void turing_levels(Pattern *pt, int part)
{
    for (int i = 0; i < pt->len; i++) {
        int k = i & 15;
        uint32_t rot = ((uint32_t)pt->reg >> k | (uint32_t)pt->reg << (16 - k)) & 0xFFFFu;
        int v = (int)(rot & 0xFFu);
        Step *s = &pt->s[i];
        if (part == P_HATS) v = v * 3 / 4 + (i % 2 == 0 ? 70 : 0) + (i % 4 == 0 ? 30 : 0);   /* (a pulse under the hats' machine) */
        if (part == P_PERC) {                     /* (the perc sparse: on only where two of the register's bits agree, ~1 step in 4) */
            int on = (pt->reg >> k & 1u) && (pt->reg >> ((k + 5) & 15) & 1u);
            v = on ? 150 + v * 2 / 5 : v / 4;
        }
        s->lvl = (uint8_t)clampi(v, 0, 255);
        s->vel = (uint8_t)clampi(40 + (int)((rot >> 8) & 0x7Fu) * 87 / 127, 1, 127);
        s->alt = part == P_HATS && (rot & 0x1Cu) == 0x1Cu;     /* (an open hat, now and then) */
    }
}

/* FLOORS (v1.12, the owner's: its rolls threw up weirdness): clean techno, no rolls dealt; a step that would have rolled
 * is accented instead (no draw: the rest of the groove as it was) */
static void floors_no_rolls(Pattern *pt)
{
    for (int i = 0; i < pt->len; i++) if (pt->s[i].ct == C_RATCHET) { pt->s[i].ct = C_ACCENT; pt->s[i].ca = 30; }
}

/* (v2.0) the groove as a part with an origin of its own sees it (a LOCKed one): its seed, personality and map in place */
static const Groove *part_view(const Groove *g, int part, Groove *v)
{
    const PartP *q = &g->p[part];
    if (!q->ogen) return g;
    *v = *g; v->seed = q->oseed; v->genre = (uint8_t)part_genre(g, part); v->mapx = q->omapx; v->mapy = q->omapy; v->p[part].ogen = 0;
    return v;
}

/* (v2.0) the perc's RIFF: a short tune in the scale, three to five notes, played over its hits in order and round again,
 * starting on the root, every other time round ending somewhere else (a call and its answer). TIGHT: the root, the note
 * next to it and the fifth; WALK: up and down by a note or two; LEAP: fifths, sevenths and the octave. The notes count
 * along the scale's five steady ones (riff_degree: never a semitone off the root under the kick), so a new SCALE keeps
 * the tune. Fixed in the loop, from the seed; a step in reserve takes the note before it. Low: an octave at most */
int riff_degree(int scale, int i)                 /* (the i-th steady note of a scale, as a degree of it) */
{
    static const uint8_t PEN[NUM_SCALES][5] = { { 0, 2, 3, 4, 6 }, { 0, 2, 3, 4, 6 }, { 0, 2, 3, 4, 6 }, { 0, 1, 2, 4, 5 }, { 0, 1, 2, 4, 5 },
                                                { 0, 1, 2, 3, 4 }, { 0, 1, 2, 3, 4 }, { 0, 1, 2, 4, 5 } };
    int s = scale >= 0 && scale < NUM_SCALES ? scale : 0; i = clampi(i, 0, 6);
    return PEN[s][i % 5] + (i / 5) * SCALES[s].n;
}
static void riff_write(Pattern *pt, const Groove *g, int part)
{
    const PartP *q = &g->p[part]; int kind = RIFF_KIND(q), len = pt->len;
    if (part != P_PERC || kind == RF_OFF || kind >= NUM_RIFFS) return;
    Rng r; rng_seed(&r, g->seed ^ (uint32_t)q->salt * 0x27D4EB2Fu ^ (uint32_t)kind * 0x165667B1u);
    int hits = 0; for (int i = 0; i < len; i++) hits += pt->s[i].lvl >= 90;
    int m = 3 + rng_int(&r, 3); if (hits > 2 && m > hits) m = hits;
    int deg[5] = { 0 }, end2, a = 1 + rng_int(&r, 2);
    for (int i = 1; i < m; i++) {
        if (kind == RF_TIGHT) { float u = rng_f(&r); deg[i] = i == 1 ? a : u < 0.25f ? 0 : u < 0.6f ? a : 3; }
        else if (kind == RF_WALK) { static const int8_t ST[6] = { 1, 1, 2, -1, -1, -2 }; int d = deg[i - 1] + ST[rng_int(&r, 6)]; if (d < 0) d = -d; if (d > 5) d = 10 - d; deg[i] = d; }
        else { static const int8_t LP[5] = { 3, 2, 5, 0, 4 }; do deg[i] = LP[rng_int(&r, 5)]; while (deg[i] == deg[i - 1]); }
    }
    do end2 = kind == RF_TIGHT ? (rng_chance(&r, 0.5f) ? 3 : a) : kind == RF_WALK ? rng_int(&r, 5) : 1 + rng_int(&r, 5); while (kind != RF_TIGHT && end2 == deg[m - 1]);
    int n = 0, last = 0;
    for (int i = 0; i < len; i++) {
        if (pt->s[i].lvl >= 90) { int k = n % m; last = k == m - 1 && (n / m & 1) ? end2 : deg[k]; n++; }
        pt->s[i].pitch = (int8_t)last;
    }
}

void pattern_make(Pattern *pt, const Groove *g, int part)
{
    Groove own; g = part_view(g, part, &own);
    const PartP *q = &g->p[part];
    Rng r; rng_seed(&r, g->seed ^ (uint32_t)q->salt * 0x85EBCA6Bu ^ (uint32_t)q->gen * 0xC2B2AE35u ^ (uint32_t)q->len * 0x27D4EB2Fu);
    memset(pt, 0, sizeof *pt);
    int len = clampi(q->len, MINLEN, MAXLEN);
    pt->len = (uint8_t)len; pt->rate = q->rate;
    float mx = (float)g->mapx * 0.01f, my = (float)g->mapy * 0.01f;
    int row = part == P_KICK ? 0 : part == P_SNARE ? 1 : 2;
    if (g->genre == GENRE_LOFI && part != P_PERC) {   /* LOFI's kick, snare and hats: written, boom-bap */
        static const uint8_t KS[7][3] = { { 0, 10, 99 }, { 0, 8, 99 }, { 0, 6, 99 }, { 0, 9, 99 }, { 0, 7, 99 }, { 0, 7, 10 }, { 0, 6, 10 } },
                             KE[7][2] = { { 7, 14 }, { 3, 11 }, { 10, 13 }, { 2, 14 }, { 10, 13 }, { 3, 14 }, { 3, 14 } };   /* (v1.11, the owner's
                                                  * hip hop and downbeat loops: the kick on the one, then the second beat's
                                                  * "a", the third's "and", or both) */
        int t1 = rng_int(&r, 7), t2 = rng_chance(&r, 0.6f) ? rng_int(&r, 7) : t1;
        for (int i = 0; i < len; i++) {
            Step *s = &pt->s[i]; int b = i & 15, t = i < 16 ? t1 : t2;
            s->lvl = (uint8_t)rng_int(&r, 30); s->vel = (uint8_t)(40 + rng_int(&r, 20));
            if (part == P_KICK) {
                if (b == KS[t][0] || b == KS[t][1] || b == KS[t][2]) { s->lvl = 255; s->vel = (uint8_t)(108 + rng_int(&r, 17)); }
                else if (b == KE[t][0] || b == KE[t][1]) { s->lvl = (uint8_t)(120 + rng_int(&r, 50)); s->vel = (uint8_t)(80 + rng_int(&r, 21)); }
            } else if (part == P_SNARE) {
                if (b == 4 || b == 12) { s->lvl = 255; s->vel = (uint8_t)(104 + rng_int(&r, 17)); }
            } else {                              /* the hats: quarters, then the eighths, then sixteenth pickups */
                if (b % 4 == 0) { s->lvl = (uint8_t)(245 + rng_int(&r, 11)); s->vel = (uint8_t)(92 + rng_int(&r, 18)); }
                else if (b % 2 == 0) { s->lvl = (uint8_t)(212 + rng_int(&r, 24)); s->vel = (uint8_t)(66 + rng_int(&r, 18)); }
                else { s->lvl = (uint8_t)(60 + rng_int(&r, 90)); s->vel = (uint8_t)(38 + rng_int(&r, 22)); }
                s->alt = b == 14 && rng_chance(&r, 0.25f);   /* (an open hat into the bar, now and then) */
            }
        }
        if (part == P_SNARE) {                    /* (ghosts, quiet, in reserve for ACTIVITY) */
            static const uint8_t GH[6] = { 5, 6, 13, 14, 7, 15 };   /* (v1.11: mostly just after the backbeat, as the loops') */
            for (int bar = 0; bar < len; bar += 16) for (int k = 0; k < 2; k++) {
                int i = bar + GH[rng_int(&r, 6)];
                if (i < len && pt->s[i].lvl < 200) { pt->s[i].lvl = (uint8_t)(110 + rng_int(&r, 60)); pt->s[i].vel = (uint8_t)(28 + rng_int(&r, 24)); }
            }
        }
    } else if (g->genre == GENRE_SPLICE && part <= P_SNARE) {   /* SPLICE (v1.17): a break chopped. One of four breakbeat
                                                  * bars-pairs (K kick, S snare, s a ghost), cut into eighths and put back
                                                  * in a new order (each eighth its own, or another from anywhere in the two
                                                  * bars, now and then the one before twice: the edit), the downbeat kept;
                                                  * the kick and snare from the same edit. In three grooves of five a snare
                                                  * rush ends it: a roll speeding up over its last beat into the top.
                                                  * Two bars of 7/8 now and then (splice_seven): the same, 28 sixteenths */
        static const char *const BRK[4] = {
            "K.K.S..s.sKKS..sK.K.S..s.s..S.s.",   /* (a break in the Amen's way) */
            "K..sS.K..sK.S..sK..sS.K..K..S.ss",   /* (in the Think's way) */
            "K...S..K..K.S...K.K.S....K..S.s.",   /* (in the Apache's way) */
            "K.s.S.sKs.K.S.s.K.s.S.sK..K.S.ss" }; /* (a two-step's, ghosted) */
        uint32_t h = (g->seed * 0x27D4EB2Fu) >> 5;   /* (the kick's and snare's the same edit: from the seed) */
        const char *br = BRK[h & 3u];
        int src[16];
        for (int j = 0; j < 16; j++) {
            uint32_t u = (h * (uint32_t)(j + 7) * 0x9E3779B1u) >> 20;
            src[j] = j == 0 || j == 8 ? j : (u % 100u < 45u ? j : (u % 100u < 58u && j > 0) ? src[j - 1] : (int)((u >> 8) % 16u));
        }
        int rush = (h >> 4) % 5u < 3u;
        for (int i = 0; i < len; i++) {
            Step *s = &pt->s[i];
            int j = (i * 32 / len) / 2, o = i % 2, from = src[j] * 2 + o; char c = br[from % 32];
            s->lvl = (uint8_t)rng_int(&r, 30); s->vel = (uint8_t)(40 + rng_int(&r, 20));
            if (part == P_KICK && c == 'K') { s->lvl = 255; s->vel = (uint8_t)(i % 16 == 0 ? 124 : 104 + rng_int(&r, 18)); }
            else if (part == P_SNARE && c == 'S') { s->lvl = 255; s->vel = (uint8_t)(106 + rng_int(&r, 20)); }
            else if (part == P_SNARE && c == 's') { s->lvl = (uint8_t)(150 + rng_int(&r, 60)); s->vel = (uint8_t)(34 + rng_int(&r, 24)); }
            else if (part == P_SNARE && rng_chance(&r, 0.12f)) { s->lvl = (uint8_t)(110 + rng_int(&r, 40)); s->vel = (uint8_t)(26 + rng_int(&r, 20));
                                                    if (rng_chance(&r, 0.5f)) s->lvl = (uint8_t)rng_int(&r, 30); }   /* (half of them in
                                                  * reserve: the Devine tracks' space) */
        }
        pt->s[0].lvl = 255;                       /* (the downbeat: the kick's, or the snare's ghost lifted) */
        if (part == P_SNARE) {
            pt->s[0].lvl = (uint8_t)(br[0] == 'S' ? 255 : 0);
            if (rush && len >= 8) {               /* (the rush: the last beat's first sixteenth, a roll of 6-8 speeding over the
                                                  * beat, louder as it goes) */
                Step *s = &pt->s[len - 4];
                s->lvl = 255; s->vel = (uint8_t)(84 + rng_int(&r, 20));
                s->ct = C_RATCHET; s->cu = 0; s->ca = (uint8_t)((6 + rng_int(&r, 3)) | 2 << 4 | 3 << 6);
                for (int i = len - 3; i < len; i++) if (pt->s[i].lvl >= 100) pt->s[i].lvl = (uint8_t)rng_int(&r, 30);   /* (out of its way) */
            }
            for (int k = 0, tries = 0; k < 2 && tries < 64; tries++) {   /* (micro-stutters: two ghosts a skipping 3 or 4) */
                Step *s = &pt->s[rng_int(&r, len)];
                if (s->lvl < 140 || s->lvl == 255 || s->ct == C_RATCHET) continue;
                s->ct = C_RATCHET; s->cu = 0; s->ca = (uint8_t)(3 + rng_int(&r, 2)); k++;
            }
        }
    } else if (g->genre == GENRE_IDM && part <= P_SNARE) {   /* BRAINDANCE (v1.11, the owner's: NEURO, IMPLODE and FUTURA
                                                  * fused at 150): two bars written in one of three families (idm_family):
                                                  * half-time, IMPLODE's boom-bap at half speed (the snare on the third
                                                  * beat, the kick's second hits moving); NEURO's two-step (the snare on two
                                                  * and four, the second bar's kick now and then on the third sixteenth); or
                                                  * FUTURA's breakbeat. Ghosts and extra kicks in reserve for ACTIVITY */
        static const uint8_t HK[6][3] = { { 0, 10, 99 }, { 0, 7, 10 }, { 0, 3, 10 }, { 0, 6, 11 }, { 0, 10, 13 }, { 0, 2, 10 } },
                             TK[5][3] = { { 0, 10, 99 }, { 0, 7, 99 }, { 0, 10, 11 }, { 0, 11, 99 }, { 0, 6, 10 } },
                             BK[5][3] = { { 0, 10, 99 }, { 0, 6, 10 }, { 0, 3, 10 }, { 0, 10, 14 }, { 0, 7, 10 } }, K2[3] = { 2, 10, 99 };
        int fam = idm_family(g);
        if (fam == 3) {                           /* (v1.16, the owner's: Autechre's Untilted, its machines; after the first demos
                                                  * "more of a kick snare groove, more mechanised". The snare locked on two and
                                                  * four (the second bar's second one now and then a sixteenth off); the kick
                                                  * on every group's start (threes, twos and fives: 3-3-2, 5-3, 3-3-3-3-4 ...),
                                                  * the same groups both bars (now and then turned), never on the snare: kick
                                                  * and snare trading like a machine; now and then a double in reserve after
                                                  * the one. Velocities fixed, machine-even; ghosts few; the rolls below */
            static const uint8_t GS[8][7] = { { 3, 3, 2, 3, 3, 2, 0 }, { 3, 3, 3, 3, 4, 0, 0 }, { 3, 3, 3, 2, 3, 2, 0 }, { 5, 3, 5, 3, 0, 0, 0 },
                                              { 2, 3, 3, 3, 3, 2, 0 }, { 5, 5, 3, 3, 0, 0, 0 }, { 4, 3, 3, 3, 3, 0, 0 }, { 3, 3, 4, 3, 3, 0, 0 } };
            uint32_t h = (g->seed * 0x2C1B3C6Du) >> 7;   /* (the kick's and snare's the same: from the seed) */
            int ga = (int)(h & 7u), rot = (int)((h >> 9) % 3u), push = (int)((h >> 12) % 5u), dbl = (h >> 15) & 1u;
            int sn2 = push == 0 ? 13 : push == 1 ? 11 : 12;   /* (the second bar's second snare: late, early, or on four) */
            uint8_t kst[32] = { 0 }, sst[32] = { 0 };
            int BL = ae_seven(g) ? 14 : 16, NL = 2 * BL;   /* (v1.17: LP5's 777, two bars of 7/8: groups of 14) */
            static const uint8_t GS7[5][5] = { { 3, 4, 3, 4, 0 }, { 4, 3, 4, 3, 0 }, { 3, 3, 4, 4, 0 }, { 5, 5, 4, 0, 0 }, { 3, 3, 3, 5, 0 } };
            if (BL == 16) { sst[4] = sst[12] = sst[20] = 1; sst[16 + sn2] = 1; }
            else { sst[4] = sst[10] = sst[18] = 1; sst[14 + (push == 1 ? 9 : 10)] = 1; }   /* (7/8: the snare on the second beat
                                                  * and the second group's second: 4 and 10 of 14) */
            for (int bar = 0; bar < 2; bar++) {
                const uint8_t *G = BL == 16 ? GS[ga] : GS7[ga % 5]; int ng = 0; while (ng < 7 && G[ng]) ng++;
                int at = 0, k0 = bar ? rot % ng : 0;
                for (int j = 0; j < ng; j++) { int gi = (j + k0) % ng; if (at < BL) kst[bar * BL + at] = 2; at += G[gi]; }
            }
            kst[0] = 2;
            for (int i = 0; i < NL; i++) if (sst[i]) { kst[i] = 0; if (i + 1 < NL && !kst[i + 1] && !sst[i + 1]) kst[i + 1] = 1; }   /* (a kick
                                                  * the snare took: in reserve just after it) */
            if (dbl && !sst[1]) kst[1] = 1;
            for (int i = 0; i < len; i++) {
                Step *s = &pt->s[i]; int b = i % BL, ii = i % NL;
                s->lvl = (uint8_t)rng_int(&r, 30); s->vel = (uint8_t)(40 + rng_int(&r, 20));
                if (part == P_KICK) {
                    if (kst[ii] == 2) { s->lvl = 255; s->vel = (uint8_t)(b == 0 ? 122 : 110 + rng_int(&r, 3)); }
                    else if (kst[ii] == 1) { s->lvl = (uint8_t)(140 + rng_int(&r, 40)); s->vel = (uint8_t)(86 + rng_int(&r, 3)); }
                } else {
                    if (sst[ii]) { s->lvl = 255; s->vel = (uint8_t)(116 + rng_int(&r, 3)); }
                    else if (rng_chance(&r, 0.1f) && kst[ii] != 2) { s->lvl = (uint8_t)(110 + rng_int(&r, 60)); s->vel = 36; }
                }
            }
            goto written;
        }
        int nt = fam == 0 ? 6 : 5, t1 = rng_int(&r, nt), t2 = rng_chance(&r, 0.6f) ? rng_int(&r, nt) : t1;
        int b2 = fam == 1 && ((g->seed >> 5) & 1u), late = fam == 0 && rng_chance(&r, 0.5f);
        for (int i = 0; i < len; i++) {
            Step *s = &pt->s[i]; int b = i & 15, t = i < 16 ? t1 : t2;
            const uint8_t *K = fam == 0 ? HK[t] : fam == 1 ? TK[t] : BK[t];
            if (b2 && i >= 16) K = K2;
            s->lvl = (uint8_t)rng_int(&r, 30); s->vel = (uint8_t)(40 + rng_int(&r, 20));
            if (part == P_KICK) {
                if (b == K[0] || b == K[1] || b == K[2]) { s->lvl = 255; s->vel = (uint8_t)(b == 0 ? 118 + rng_int(&r, 9) : 104 + rng_int(&r, 18)); }
                else if (b == 14 || b == 5 || (fam == 0 && b == 13)) { s->lvl = (uint8_t)(120 + rng_int(&r, 50)); s->vel = (uint8_t)(80 + rng_int(&r, 20)); }
            } else {
                int main_ = fam == 0 ? b == 8 : (b == 4 || b == 12);
                int ghost = fam == 0 ? (b == 11 || b == 13 || b == 15 || b == 6) : (b == 7 || b == 9 || b == 14 || b == 15 || b == 2);
                if (main_) { s->lvl = 255; s->vel = (uint8_t)(110 + rng_int(&r, 15)); }
                else if (late && i >= 16 && b == 14) { s->lvl = 200; s->vel = (uint8_t)(70 + rng_int(&r, 24)); }
                else if (ghost) { s->lvl = (uint8_t)(110 + rng_int(&r, 60)); s->vel = (uint8_t)(26 + rng_int(&r, 22)); }
            }
        }
    } else if (g->genre == GENRE_BREAKS && part != P_PERC && futura_half(g)) {   /* FUTURA's half-time (v1.11, the owner's
                                                  * dubstep loops): the kick on the one with pushes (the sixth, tenth,
                                                  * twelfth or fourteenth sixteenth), the second bar its own; the snare on
                                                  * the third beat, now and then a second hit late in the second bar, ghosts
                                                  * in reserve; the hats sparse, in eighths or in busy sixteenths */
        static const uint8_t KA[5][4] = { { 0, 6, 99, 99 }, { 0, 6, 14, 99 }, { 0, 99, 99, 99 }, { 0, 10, 99, 99 }, { 0, 6, 12, 99 } },
                             KB[5][4] = { { 0, 99, 99, 99 }, { 0, 12, 99, 99 }, { 0, 6, 99, 99 }, { 0, 6, 12, 14 }, { 0, 10, 99, 99 } };
        int ta = rng_int(&r, 5), tb = rng_int(&r, 5), late = rng_chance(&r, 0.5f) ? 10 + 2 * rng_int(&r, 3) : 99;
        int hs = (int)((g->seed >> 3) % 3u);      /* (the hats: 0 sparse, 1 eighths, 2 busy sixteenths) */
        for (int i = 0; i < len; i++) {
            Step *s = &pt->s[i]; int b = i & 15, bar2 = (i >> 4) & 1;
            const uint8_t *K = bar2 ? KB[tb] : KA[ta];
            s->lvl = (uint8_t)rng_int(&r, 30); s->vel = (uint8_t)(40 + rng_int(&r, 20));
            if (part == P_KICK) {
                if (b == K[0] || b == K[1] || b == K[2] || b == K[3]) { s->lvl = 255; s->vel = (uint8_t)(b == 0 ? 116 + rng_int(&r, 10) : 100 + rng_int(&r, 20)); }
                else if (b == 3 || b == 11) { s->lvl = (uint8_t)(120 + rng_int(&r, 50)); s->vel = (uint8_t)(76 + rng_int(&r, 22)); }
            } else if (part == P_SNARE) {
                if (b == 8) { s->lvl = 255; s->vel = (uint8_t)(108 + rng_int(&r, 17)); }
                else if (bar2 && b == late) { s->lvl = 200; s->vel = (uint8_t)(72 + rng_int(&r, 24)); }
                else if (b == 6 || b == 11 || b == 13 || b == 15) { s->lvl = (uint8_t)(110 + rng_int(&r, 60)); s->vel = (uint8_t)(24 + rng_int(&r, 20)); }
            } else if (hs == 0) {
                if (b == 8) { s->lvl = 250; s->vel = (uint8_t)(92 + rng_int(&r, 18)); }
                else if (b == 0 || b == 6) { s->lvl = (uint8_t)(225 + rng_int(&r, 20)); s->vel = (uint8_t)(62 + rng_int(&r, 18)); }
                else if (!(b & 1)) { s->lvl = (uint8_t)(150 + rng_int(&r, 50)); s->vel = (uint8_t)(44 + rng_int(&r, 20)); }
                else { s->lvl = (uint8_t)(60 + rng_int(&r, 80)); s->vel = (uint8_t)(30 + rng_int(&r, 18)); }
            } else if (hs == 1) {
                if (!(b & 1)) { s->lvl = (uint8_t)(236 + rng_int(&r, 20)); s->vel = (uint8_t)((b & 3) ? 78 + rng_int(&r, 20) : 90 + rng_int(&r, 20)); }
                else { s->lvl = (uint8_t)(60 + rng_int(&r, 90)); s->vel = (uint8_t)(32 + rng_int(&r, 20)); }
            } else {
                if (b == 8) { s->lvl = 255; s->vel = (uint8_t)(96 + rng_int(&r, 16)); }
                else if (!(b & 1)) { s->lvl = (uint8_t)(225 + rng_int(&r, 28)); s->vel = (uint8_t)(66 + rng_int(&r, 22)); }
                else { s->lvl = (uint8_t)(170 + rng_int(&r, 50)); s->vel = (uint8_t)(42 + rng_int(&r, 22)); }
            }
        }
    } else if (g->genre == GENRE_BREAKS && part != P_PERC) {   /* FUTURA's kick, snare and hats (v1.7): written, a
                                                  * breakbeat. The kick on the one and the three's "and" (now and then a
                                                  * push before it), the snare on two and four with ghosts in reserve (its
                                                  * rolls), the hats' off-beats strongest, often open: the second bar its own */
        static const uint8_t BK[5][3] = { { 0, 10, 99 }, { 0, 10, 99 }, { 0, 3, 10 }, { 0, 7, 10 }, { 0, 2, 10 } }, BX[5][2] = { { 6, 14 }, { 14, 7 }, { 13, 6 }, { 14, 3 }, { 6, 13 } };   /* (no reserve on
                                                  * the last sixteenth: it would lean on the next one) */
        int t1 = rng_int(&r, 5), t2 = rng_chance(&r, 0.6f) ? rng_int(&r, 5) : t1, open = rng_int(&r, 3);   /* (open: none, every
                                                  * off-beat, or the bar's last) */
        for (int i = 0; i < len; i++) {
            Step *s = &pt->s[i]; int b = i & 15, t = i < 16 ? t1 : t2;
            s->lvl = (uint8_t)rng_int(&r, 30); s->vel = (uint8_t)(40 + rng_int(&r, 20));
            if (part == P_KICK) {
                if (b == BK[t][0] || b == BK[t][1] || b == BK[t][2]) { s->lvl = 255; s->vel = (uint8_t)(b == 0 ? 116 + rng_int(&r, 10) : 104 + rng_int(&r, 18)); }
                else if (b == BX[t][0] || b == BX[t][1]) { s->lvl = (uint8_t)(120 + rng_int(&r, 50)); s->vel = (uint8_t)(78 + rng_int(&r, 22)); }
            } else if (part == P_SNARE) {
                if (b == 4 || b == 12) { s->lvl = 255; s->vel = (uint8_t)(106 + rng_int(&r, 18)); }
            } else {
                if ((b & 3) == 2) { s->lvl = (uint8_t)(245 + rng_int(&r, 11)); s->vel = (uint8_t)(94 + rng_int(&r, 22)); s->alt = open == 1 || (open == 2 && b == 14); }
                else if ((b & 3) == 0) { s->lvl = (uint8_t)(212 + rng_int(&r, 24)); s->vel = (uint8_t)(62 + rng_int(&r, 18)); }
                else { s->lvl = (uint8_t)(60 + rng_int(&r, 90)); s->vel = (uint8_t)(34 + rng_int(&r, 22)); }
            }
        }
        if (part == P_SNARE) {                    /* (ghosts, quiet, in reserve; a pickup into the loop now and then) */
            static const uint8_t GH[7] = { 7, 9, 15, 2, 11, 14, 6 };
            for (int bar = 0; bar < len; bar += 16) for (int k = 0; k < 3; k++) {
                int i = bar + GH[rng_int(&r, 7)];
                if (i < len && pt->s[i].lvl < 200) { pt->s[i].lvl = (uint8_t)(110 + rng_int(&r, 60)); pt->s[i].vel = (uint8_t)(26 + rng_int(&r, 24)); }
            }
            if (len > 16 && rng_chance(&r, 0.35f)) { int i = len - 1 - rng_int(&r, 2); pt->s[i].lvl = 200; pt->s[i].vel = (uint8_t)(70 + rng_int(&r, 20)); }
        }
    } else if (g->genre == GENRE_DNB && part <= P_SNARE) {   /* NEURO's kick and snare (v1.7): written. A two-step (the
                                                  * second kick on the three's "and", or the last sixteenth before the
                                                  * three), the snare on two and four, the second bar's second snare now
                                                  * and then an eighth late; or (a quarter of grooves) half-time, the snare
                                                  * on the three. Ghosts in reserve */
        int half = ((g->seed * 2654435761u) >> 28) < 4u;   /* (the kick's and snare's the same: from the groove's seed) */
        static const uint8_t NK[5][3] = { { 0, 10, 99 }, { 0, 10, 99 }, { 0, 7, 99 }, { 0, 10, 11 }, { 0, 11, 99 } }, NX[5][2] = { { 3, 14 }, { 6, 13 }, { 14, 2 }, { 13, 3 }, { 6, 14 } };
        static const uint8_t HK[4][3] = { { 0, 10, 99 }, { 0, 11, 99 }, { 0, 3, 11 }, { 0, 6, 14 } }, HX[4][2] = { { 14, 3 }, { 6, 13 }, { 14, 7 }, { 3, 10 } };
        int nt = half ? 4 : 5, t1 = rng_int(&r, nt), t2 = rng_chance(&r, 0.6f) ? rng_int(&r, nt) : t1, late = !half && len > 16 && rng_chance(&r, 0.3f);
        int b2 = !half && len > 16 && ((g->seed >> 5) & 1u);   /* (v1.11, the owner's neurofunk loops: the second bar's kick
                                                  * now and then on the third sixteenth, not the one: the two-step's answer.
                                                  * From the seed: no new draw) */
        for (int i = 0; i < len; i++) {
            Step *s = &pt->s[i]; int b = i & 15, t = i < 16 ? t1 : t2;
            const uint8_t *K = half ? HK[t] : NK[t], *X = half ? HX[t] : NX[t];
            static const uint8_t K2[3] = { 2, 10, 99 };
            if (b2 && i >= 16) K = K2;
            s->lvl = (uint8_t)rng_int(&r, 30); s->vel = (uint8_t)(40 + rng_int(&r, 20));
            if (part == P_KICK) {
                if (b == K[0] || b == K[1] || b == K[2]) { s->lvl = 255; s->vel = (uint8_t)(b == 0 ? 118 + rng_int(&r, 9) : 108 + rng_int(&r, 16)); }
                else if (b == X[0] || b == X[1]) { s->lvl = (uint8_t)(120 + rng_int(&r, 50)); s->vel = (uint8_t)(82 + rng_int(&r, 22)); }
            } else if (half) {
                if (b == 8) { s->lvl = 255; s->vel = (uint8_t)(110 + rng_int(&r, 15)); }
            } else {
                int two = late && i >= 16 ? 14 : 12;
                if (b == 4 || b == two) { s->lvl = 255; s->vel = (uint8_t)(108 + rng_int(&r, 16)); }
            }
        }
        if (part == P_SNARE) {
            static const uint8_t GT2[6] = { 7, 9, 15, 2, 11, 13 }, GH2[5] = { 3, 6, 11, 13, 15 };
            for (int bar = 0; bar < len; bar += 16) {
                if (half) { int i = bar + 14 + rng_int(&r, 2); pt->s[i].lvl = 200; pt->s[i].vel = (uint8_t)(36 + rng_int(&r, 16)); }   /* (a flick
                                                  * before the next bar: half-time's second core hit) */
                for (int k = 0; k < 3; k++) {
                    int i = bar + (half ? GH2[rng_int(&r, 5)] : GT2[rng_int(&r, 6)]);
                    if (i < len && pt->s[i].lvl < 200) { pt->s[i].lvl = (uint8_t)(110 + rng_int(&r, 60)); pt->s[i].vel = (uint8_t)(24 + rng_int(&r, 22)); }
                }
            }
        }
    } else if (g->genre == GENRE_AMBIENT && part <= P_SNARE) {   /* AMBIENT's kick and snare (written, v1.6): the kick soft,
                                                  * on the one of each bar or the second bar's third beat; the snare a
                                                  * backbeat, the second bar's third beat (now and then the first's too);
                                                  * in reserve for ACTIVITY, a beat or two more, on the beats */
        for (int i = 0; i < len; i++) { pt->s[i].lvl = (uint8_t)rng_int(&r, 25); pt->s[i].vel = (uint8_t)(50 + rng_int(&r, 20)); }
        if (part == P_KICK) {
            static const uint8_t K2[3] = { 16, 16, 24 };
            int second = K2[rng_int(&r, 3)];
            pt->s[0].lvl = 255; pt->s[0].vel = (uint8_t)(86 + rng_int(&r, 14));
            if (second < len) { pt->s[second].lvl = 252; pt->s[second].vel = (uint8_t)(72 + rng_int(&r, 18)); }
        } else {
            if (len > 24) { pt->s[24].lvl = 252; pt->s[24].vel = (uint8_t)(70 + rng_int(&r, 20)); }
            if (rng_chance(&r, 0.35f)) { pt->s[8].lvl = 240; pt->s[8].vel = (uint8_t)(55 + rng_int(&r, 15)); }
        }
        for (int k = 0; k < 2; k++) {             /* (ACTIVITY's: on a beat) */
            int i = 4 * (1 + rng_int(&r, len / 4 - 1));
            if (pt->s[i].lvl < 200) { pt->s[i].lvl = (uint8_t)(110 + rng_int(&r, 50)); pt->s[i].vel = (uint8_t)(50 + rng_int(&r, 20)); }
        }
    } else if (g->genre == GENRE_TECHNO && (part == P_KICK || (part == P_SNARE && q->gen == G_MAP))) {   /* TECHNO's kick and snare:
                                                  * written, straight (the snare, v1.10, only when it's a backbeat) */
        for (int i = 0; i < len; i++) {
            Step *s = &pt->s[i]; int b = i & 15;
            if (part == P_KICK) {                 /* four on the floor, always; in reserve for ACTIVITY, a pounding extra or
                                                  * two (a pickup into the one, a rolling double), different each bar */
                if (b % 4 == 0) { s->lvl = 255; s->vel = (uint8_t)(b == 0 ? 124 : 112 + rng_int(&r, 8)); }
                else s->lvl = (uint8_t)rng_int(&r, 40);
            } else {                              /* the snare (or clap) on two and four; ghosts in reserve */
                if (b == 4 || b == 12) { s->lvl = 255; s->vel = (uint8_t)(110 + rng_int(&r, 14)); }
                else s->lvl = (uint8_t)rng_int(&r, 30);
            }
        }
        {   static const uint8_t KX[6] = { 15, 14, 10, 11, 7, 3 }, SX[6] = { 7, 15, 14, 9, 2, 13 };
            for (int bar = 0; bar < len; bar += 16) for (int k = 0; k < 2; k++) {
                int i = bar + (part == P_KICK ? KX : SX)[rng_int(&r, 6)];
                if (i < len && pt->s[i].lvl < 200) { pt->s[i].lvl = (uint8_t)(110 + rng_int(&r, 60)); pt->s[i].vel = (uint8_t)(part == P_KICK ? 85 + rng_int(&r, 20) : 45 + rng_int(&r, 25)); }
            }
        }
    } else switch (q->gen) {
    case G_MAP:
        for (int i = 0; i < len; i++) {
            float v = i < 16 || part == P_SNARE ? map_level(row, i + (part == P_PERC ? 3 : 0), mx, my)   /* (the snare's second bar: its backbeat kept) */
                             : map_level(row, i + (part == P_PERC ? 3 : 0), clamp01(mx + 0.25f * rng_bi(&r)), clamp01(my + 0.25f * rng_bi(&r)));   /* (the second bar: a neighbour) */
            if (part == P_PERC) v *= 0.8f;
            pt->s[i].lvl = (uint8_t)clampf(v + rng_bi(&r) * 12.0f, 0.0f, 255.0f);
            pt->s[i].vel = (uint8_t)clampi(70 + (int)(v * 57.0f / 255.0f), 1, 127);
        }
        if (part == P_KICK) pt->s[0].lvl = 255;
        break;
    case G_EUCLID: {
        float kf = part <= P_PERC ? 0.13f + 0.18f * rng_f(&r) : 0.25f + 0.35f * rng_f(&r);   /* (the kick, snare and perc: few hits a loop) */
        if (g->genre == GENRE_AMBIENT) kf = part <= P_PERC ? 0.08f + 0.1f * rng_f(&r) : 0.16f + 0.16f * rng_f(&r);   /* (AMBIENT,
                                                  * v1.6: sparse, a hit or two a beat at most) */
        int k = clampi((int)((float)len * kf + 0.5f), 2, len - 1), rot = rng_int(&r, len);
        int k2 = clampi(k + 1 + rng_int(&r, len / 3 + 1), k + 1, len);
        for (int i = 0; i < len; i++) {
            int j = (i + rot) % len, on = (j * k) % len < k, on2 = (j * k2) % len < k2;
            Step *s = &pt->s[i];
            s->lvl = (uint8_t)(on ? 190 + rng_int(&r, 66) : on2 ? (part <= P_SNARE ? 60 + rng_int(&r, 61) : 90 + rng_int(&r, 81)) : rng_int(&r, 61));
            s->vel = (uint8_t)(on && (i == 0 || !((((i - 1 + rot) % len) * k) % len < k)) ? 110 : 75 + rng_int(&r, 25));
        }
        if (part == P_KICK) pt->s[0].lvl = 255;
        break; }
    case G_TURING:
        pt->reg = (uint16_t)(rng_u32(&r) | 1u);
        turing_levels(pt, part);
        if ((g->genre == GENRE_TECHNO || g->genre == GENRE_DNB) && part == P_HATS)   /* (TECHNO's hats, and NEURO's: the
                                                  * off-beat their backbone, the machine ticking round it) */
            for (int i = 0; i < len; i++) if ((i & 3) == 2) { pt->s[i].lvl = (uint8_t)(235 + rng_int(&r, 21)); if (pt->s[i].vel < 100) pt->s[i].vel = 100; }
        if (g->genre == GENRE_DNB && part == P_HATS)   /* (v1.11, the owner's neurofunk loops: NEURO's hats on every eighth,
                                                  * the off-beats strongest) */
            for (int i = 0; i < len; i++) if ((i & 3) == 0) { pt->s[i].lvl = (uint8_t)(222 + (pt->s[i].lvl & 7)); if (pt->s[i].vel < 78) pt->s[i].vel = (uint8_t)(78 + (pt->s[i].vel & 15)); }
        if (part == P_KICK) pt->s[0].lvl = 255;
        break;
    default: {                                    /* BROKEN: groups of twos and threes (now and then a four, or a one) */
        int i = 0;
        static const uint8_t GW[4] = { 1, 9, 9, 3 };      /* sizes 1 .. 4 */
        int grp = 0;
        while (i < len) {
            int sz = 1 + pick(&r, GW, 4); if (i + sz > len) sz = len - i;
            int strong = part >= P_PERC || (grp & 1) == (part == P_SNARE);   /* (the kick and snare: every other group's start
                                                                               * strong, the rest in reserve for ACTIVITY) */
            grp++;
            for (int j = 0; j < sz; j++) {
                Step *s = &pt->s[i + j];
                if (j == 0 && strong) { s->lvl = (uint8_t)(205 + rng_int(&r, 51)); s->vel = (uint8_t)(90 + rng_int(&r, 38)); }
                else if (j == 0) { s->lvl = (uint8_t)(80 + rng_int(&r, 50)); s->vel = (uint8_t)(70 + rng_int(&r, 30)); }
                else if ((sz == 3 && j == 2) || (sz == 4 && j == 2)) { s->lvl = (uint8_t)(part <= P_SNARE ? 60 + rng_int(&r, 50) : 110 + rng_int(&r, 41)); s->vel = (uint8_t)(60 + rng_int(&r, 30)); }
                else { s->lvl = (uint8_t)rng_int(&r, 71); s->vel = (uint8_t)(50 + rng_int(&r, 30)); }
            }
            i += sz;
        }
        if (part == P_SNARE)                      /* (a snare's groups: its hits off the bar's one) */
            for (i = 0; i < len; i++) if (i % 8 == 0) pt->s[i].lvl = (uint8_t)(pt->s[i].lvl / 3);
        if (part == P_KICK) pt->s[0].lvl = 255;
        break; }
    }
written:
    if (g->genre == GENRE_AMBIENT) {              /* (AMBIENT: every hit gentler; the hats leaning on the off-sixteenths, the
                                                  * beats' quieter: a little funk in the micro groove, v1.6) */
        for (int i = 0; i < len; i++) pt->s[i].vel = (uint8_t)clampi(pt->s[i].vel * 3 / 4, 1, 127);
        if (part == P_HATS && q->rate != R_8) for (int i = 0; i < len; i++) if (!(i & 1)) pt->s[i].vel = (uint8_t)clampi(pt->s[i].vel * 3 / 4, 1, 127);
    }
    /* every pattern its core: at least so many strong steps (the strongest it has, raised), whatever wrote it */
    {
        int want = part == P_KICK ? (len + 7) / 8 : part == P_SNARE ? (len + 7) / 8 : part == P_PERC ? (len + 5) / 6 : (len + 2) / 3, have = 0;
        if (want < 2) want = 2;
        if (g->genre == GENRE_AMBIENT)            /* (AMBIENT: sparser cores, the kick and snare about one a bar) */
            want = part <= P_SNARE ? (len + 15) / 16 : part == P_PERC ? (len + 15) / 16 : (len + 7) / 8;   /* (v1.6: the
                                                  * perc once a bar, the hats twice) */
        if (g->genre == GENRE_IDM && part == P_SNARE && idm_family(g) == 0) want = (len + 15) / 16;   /* (BRAINDANCE's half-time:
                                                  * its snare once a bar, not a ghost raised to a backbeat) */
        for (int i = 0; i < len; i++) have += pt->s[i].lvl >= 170;
        for (int k = have; k < want; k++) {
            int best = -1;
            for (int i = 0; i < len; i++) if (pt->s[i].lvl < 170 && pt->s[i].lvl > 0 && (best < 0 || pt->s[i].lvl > pt->s[best].lvl)) best = i;
            if (best < 0) for (int i = 0; i < len; i++) if (pt->s[i].lvl < 170) { best = (i * 5 + 3) % len; if (pt->s[best].lvl < 170) break; }
            if (best < 0) break;
            pt->s[best].lvl = (uint8_t)(175 + rng_int(&r, 60)); if (pt->s[best].vel < 80) pt->s[best].vel = 85;
        }
    }
    /* PERC's melody: a walk over the scale, the register or the walk deciding */
    /* PERC's notes: mostly one, now and then its fifth or its octave (a melody wandering the scale on a pitched
     * percussion reads as a steel band) */
    if (part == P_PERC) { static const int8_t PD[8] = { 0, 0, 0, 0, 0, 4, 7, 2 }; for (int i = 0; i < len; i++) pt->s[i].pitch = PD[rng_int(&r, 8)]; }
    if (part == P_HATS && q->gen != G_TURING) for (int i = 0; i < len; i++) pt->s[i].alt = rng_chance(&r, 0.08f) && pt->s[i].lvl > 100;
    for (int i = 0; i < len; i++) if (rng_chance(&r, g->genre == GENRE_AMBIENT ? 0.2f : 0.45f)) deal_component(&pt->s[i], part, &r, i == 0);   /* (AMBIENT
                                                  * fewer conditions and probabilities: steadier) */
    if (part != P_KICK && groove_ae(g)) {   /* (v1.16, BRAINDANCE's Autechre family: its rolls written into the loop, there
                                                  * from EVOLVE 0, so the loop still loops exactly: about one a bar across the
                                                  * kit, as Untilted's. The snare two every two bars on ghosts (lifted to the
                                                  * backbeat's rank: every ACTIVITY plays them), the perc one a loop of 9 or more (three in
                                                  * four), the hats one a loop of 12 or more (none on 32nds or triplets);
                                                  * a stutter (3 or 4 in a step) on a perc or hat hit besides. Never the
                                                  * kick, never the backbeat) */
        int fast = q->rate == R_32 || q->rate == R_16T;   /* (a loop in 32nds or triplets rolls enough by itself) */
        int nroll = part == P_SNARE ? 2 * ((len + 31) / 32) : fast ? 0 : part == P_PERC ? (len >= 9 && rng_chance(&r, 0.75f)) : (len >= 12 ? 1 : 0);
        if (ae_lp5(g)) nroll = part == P_SNARE ? 1 : fast ? 0 : part == P_PERC ? (len >= 9 && rng_chance(&r, 0.35f)) : (len >= 16 ? 1 : 0);   /* (LP5
                                                  * rolls less than Untilted: measured alike, ~8 a minute in the mids, ~12 in
                                                  * the highs) */
        for (int k = 0, tries = 0; k < nroll && tries < 4 * len; tries++) {
            int i = rng_int(&r, len); Step *s = &pt->s[i];
            if (part == P_SNARE ? (s->lvl < 100 || s->lvl >= 200 || i == 0) : s->lvl < 140) continue;
            ae_roll(s, &r, part);
            if (part == P_SNARE) { s->lvl = 255; s->vel = (uint8_t)(70 + rng_int(&r, 24)); }   /* (a member of the loop, as the
                                                  * backbeat: every ACTIVITY plays it) */
            k++;
        }
        if (part != P_SNARE) for (int tries = 0; tries < 4 * len; tries++) {
            int i = rng_int(&r, len); Step *s = &pt->s[i];
            if (s->lvl < 150 || s->ct == C_RATCHET) continue;
            s->ct = C_RATCHET; s->ca = (uint8_t)(3 + rng_int(&r, 2)); s->cu = (uint8_t)rng_int(&r, 8);
            break;
        }
        if (ae_lp5(g)) {                     /* (v1.17, the owner's LP5: its rolls speeding up half the time, slowing a
                                                  * fifth, even the rest; and flams and doubles written in, one or two a loop on
                                                  * the snare's ghosts, the perc's and the hats' hits (C_RATCHET, shape 0 and a
                                                  * span: 2 a grace note before, 3 a double after, 4 a drag of two graces).
                                                  * Never the kick, never the backbeat) */
            for (int i = 0; i < len; i++) {
                Step *s = &pt->s[i];
                if (s->ct == C_RATCHET && (s->ca >> 4 & 3u)) { float u = rng_f(&r); int sh = u < 0.5f ? 2 : u < 0.7f ? 3 : 1; s->ca = (uint8_t)((s->ca & 0xCFu) | (unsigned)sh << 4); }
            }
            int nfl = 1 + rng_int(&r, 2);
            for (int k = 0, tries = 0; k < nfl && tries < 4 * len; tries++) {
                int i = rng_int(&r, len); Step *s = &pt->s[i];
                if (s->ct || s->lvl < (part == P_SNARE ? 100 : 140) || (part == P_SNARE && s->lvl >= 250)) continue;
                s->ct = C_RATCHET; s->cu = 0; s->ca = (uint8_t)((2 + rng_int(&r, 3)) | 1 << 6);
                k++;
            }
        }
    } else if (g->genre == GENRE_IDM && part != P_KICK) {   /* (BRAINDANCE, v1.11: microsound glitches written into the loop: a few
                                                  * of the perc's and hats' hits stuttered (3 or 4 in the step), a snare ghost
                                                  * now and then flammed; on from EVOLVE's first few, so the loop still
                                                  * loops exactly. Never the kick, never the backbeat) */
        int nst = part == P_SNARE ? (len + 31) / 32 : 1 + (len + 15) / 16;
        for (int k = 0, tries = 0; k < nst && tries < 4 * len; tries++) {
            int i = rng_int(&r, len); Step *s = &pt->s[i];
            if (part == P_SNARE ? (s->lvl < 110 || s->lvl >= 170) : s->lvl < 150) continue;
            s->ct = C_RATCHET; s->ca = (uint8_t)(part == P_SNARE ? 2 + rng_int(&r, 2) : 3 + rng_int(&r, 2)); s->cu = (uint8_t)(1 + rng_int(&r, 12));
            k++;
        }
    }
    if (g->genre == GENRE_SPLICE && part != P_KICK) {   /* (v1.17, from the owner's Richard Devine tracks: flurries,
                                                  * mostly in the highs, about six
                                                  * hits at ~30 a second, a third speeding up, a fifth slowing; written into the
                                                  * loop as BRAINDANCE's Autechre rolls (none in a loop of 32nds), so the loop
                                                  * still loops exactly. In an
                                                  * elastic groove (one in two) a third of the perc's and hats' hits and a
                                                  * quarter of the snare's ghosts pushed off the grid: a third or two thirds of
                                                  * a sixteenth late, or a third early. Never the kick, never the backbeat) */
        int nroll = part == P_SNARE ? rng_chance(&r, 0.5f) : part == P_PERC || q->rate == R_32 ? 0 : len >= 24 ? 1 : len >= 12 && rng_chance(&r, 0.3f);   /* (measured
                                                  * on the tracks the same way as on renders: the mids ~6 rolls a minute, the
                                                  * highs ~18; a roll in a short loop comes round every cycle, so the snare one
                                                  * in half the grooves, the perc none, the hats one in a long loop, in a third of
                                                  * the short ones) */
        for (int k = 0, tries = 0; k < nroll && tries < 4 * len; tries++) {
            int i = rng_int(&r, len); Step *s = &pt->s[i];
            if (s->ct == C_RATCHET || (part == P_SNARE ? (s->lvl < 100 || s->lvl >= 200 || i == 0) : s->lvl < 140)) continue;
            ae_roll(s, &r, part);
            if (part == P_SNARE) { s->lvl = 255; s->vel = (uint8_t)(70 + rng_int(&r, 24)); }
            k++;
        }
        if (part != P_SNARE) {                    /* (and space: the tracks' gaps of 200-400 ms, a fifth of them; a rest of
                                                  * three to six sixteenths, one a loop, two in a loop of 12 or more, each part
                                                  * its own (the kit isn't cut): the hits there kept in reserve for ACTIVITY's
                                                  * top, a roll there left: a flurry out of the silence) */
            int per = q->rate == R_32 ? 2 : 1, nsp = 1 + (len >= 12 * per);
            for (int k = 0; k < nsp; k++) {
                int at = rng_int(&r, len), l = (3 + rng_int(&r, 4)) * per;
                for (int j = 0; j < l && j < len - 1; j++) { Step *s = &pt->s[(at + j) % len]; if (s->ct != C_RATCHET) s->lvl = (uint8_t)rng_int(&r, 30); }
            }
        }
        if (splice_elastic(g)) for (int i = 0; i < len; i++) {
            Step *s = &pt->s[i];
            if (s->lvl < 100 || (s->ct && s->ct != C_PROB && s->ct != C_COND) || (part == P_SNARE && s->lvl >= 250)) continue;
            if (!rng_chance(&r, part == P_SNARE ? 0.25f : 0.33f)) continue;
            static const int8_t NV[4] = { 8, 16, -8, 8 };
            s->ct = C_NUDGE; s->cu = 0; s->ca = (uint8_t)(128 + NV[rng_int(&r, 4)]);
        }
    }
    if (g->genre == GENRE_TECHNO) floors_no_rolls(pt);
    riff_write(pt, g, part);
    uint32_t n = q->muts > 999u ? 999u : q->muts;
    for (uint32_t i = 0; i < n; i++) pattern_mutate(pt, g, part, i);
}

/* EVOLVE past 70: a rewrite, the same i-th every time (so SAVE need keep only how many) */
void pattern_mutate(Pattern *pt, const Groove *g, int part, uint32_t i)
{
    Groove own; g = part_view(g, part, &own);
    const PartP *q = &g->p[part];
    Rng r; rng_seed(&r, (uint32_t)q->salt * 0x9E3779B1u ^ i * 0x85EBCA77u ^ g->seed);
    int len = pt->len;
    if (q->gen == G_TURING) {                    /* the Turing machine: a bit flipped, the loop rewritten (its components kept) */
        pt->reg ^= (uint16_t)(1u << rng_int(&r, 16));
        if (!pt->reg) pt->reg = 1;
        turing_levels(pt, part);
        if (part == P_KICK) pt->s[0].lvl = 255;
        return;
    }
    int op = rng_int(&r, 3);
    if (op == 0) {                                /* a hit moves next door */
        for (int t = 0; t < 8; t++) {
            int a = rng_int(&r, len), b = (a + (rng_chance(&r, 0.5f) ? 1 : len - 1)) % len;
            if (part == P_KICK && (a == 0 || b == 0)) continue;
            if (pt->s[a].lvl >= 150 && pt->s[b].lvl < 100) { uint8_t l = pt->s[a].lvl, v = pt->s[a].vel; pt->s[a].lvl = pt->s[b].lvl; pt->s[a].vel = pt->s[b].vel; pt->s[b].lvl = l; pt->s[b].vel = v; break; }
        }
    } else if (op == 1) {                         /* a component dealt anew */
        int a = rng_int(&r, len); Step *s = &pt->s[a];
        s->ct = C_NONE; s->cu = 0; s->ca = 0;
        deal_component(s, part, &r, a == 0);
        if (g->genre == GENRE_TECHNO) floors_no_rolls(pt);
    } else {                                      /* two steps trade places */
        int a = rng_int(&r, len), b = rng_int(&r, len);
        if (part == P_KICK && (a == 0 || b == 0)) return;
        Step t = pt->s[a]; pt->s[a] = pt->s[b]; pt->s[b] = t;
    }
}
