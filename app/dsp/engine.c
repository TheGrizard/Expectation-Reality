/* SPDX-License-Identifier: MPL-2.0 */
/* Expectation Reality: the engine (engine.h). Click-free throughout: every gain glides a sample at a time, a voice
 * taken for another fades out over 3 ms, an effect's type changes through a short dip, the punch-ins cross over in
 * 4 ms, filters' settings move in small steps every few samples. */
#include "engine.h"

const char *const PU_NAME[NUM_PU] = { "", "LOW-PASS", "FILL", "REPEAT 1/8", "REPEAT 1/16", "REPEAT 1/32", "GLITCH",
    "PITCH DOWN", "PITCH UP", "SWAP", "REVERSE", "SKIP", "SCRAMBLE", "CRUSH", "KILL KICK", "REPEAT 1/12", "HIGH-PASS" };
const char *const CRT_NAME[NUM_CRT] = { "BITS", "STEP", "ERROR", "FOLD", "RING" };

/* the pool: the engine and the screen's canvas (29 KB) must fit the FM-1's 336 KB, with room for fm1-base's own */
typedef char engine_fits_the_pool[sizeof(Engine) <= 285u * 1024u ? 1 : -1];

#include "balance.h"
int engine_balance_raw;                  /* (the simulator's measuring: 1 no balance, 2 the parts' gains alone) */
#define LOOK 12                          /* ticks dealt ahead: room for a hit nudged early */

static inline int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline float from16(int16_t v) { return (float)v * (1.0f / 16384.0f); }
static inline int16_t to16(float x) { x = clampf(x, -1.99f, 1.99f); return (int16_t)(x * 16384.0f); }
static inline float glide_k(float sec) { return 1.0f - fm_expf(-1.0f / (sec * SR)); }

static uint32_t sig_of(const Groove *g, int p)
{
    const PartP *q = &g->p[p];
    uint32_t h = part_seed(g, p) * 2654435761u;
    h ^= (uint32_t)q->salt * 0x85EBCA6Bu; h ^= (uint32_t)q->gen << 3 ^ (uint32_t)q->len << 7 ^ (uint32_t)q->rate << 13;
    h ^= (uint32_t)q->muts * 0xC2B2AE35u;
    if (q->gen == G_MAP) h ^= (uint32_t)(q->ogen ? q->omapx : g->mapx) << 17 ^ (uint32_t)(q->ogen ? q->omapy : g->mapy) << 24;
    h ^= (uint32_t)q->riff * 0x9E3779B1u ^ (uint32_t)part_genre(g, p) * 0x51F15E5Du;   /* (v2.0) */
    return h | 1u;
}

/* the DJ filter (TONE): 12 o'clock open, left a low-pass coming down, right a high-pass going up */
static void tone_set(Part *P, float v)
{
    float lp = v < 0.5f ? 20000.0f * fm_exp2f(-(0.5f - v) * 2.0f * 7.2f) : 20000.0f;
    float hp = v > 0.5f ? 20.0f * fm_exp2f((v - 0.5f) * 2.0f * 8.6f) : 20.0f;
    for (int c = 0; c < 2; c++) { svf_set_res(&P->lp[c], lp, 0.8f); svf_set(&P->hp[c], hp, 0.75f); }
}

void engine_init(Engine *e, Groove *g)
{
    memset(e, 0, sizeof *e);
    e->g = g;
    e->crush_t = CRT_STEP; e->crush_q = 24.0f; e->crush_hz = 6000.0f; e->rev_part = e->rev_now = -1;   /* (the PUNCH-INS page's
                                                  * defaults, until the app's settings come in) */
    rng_seed(&e->rng, g->seed ^ 0xA5A5u);
    reverb_init(&e->rv, 1.0f); reverb_set(&e->rv, 1.2f, 6000.0f);
    for (int p = 0; p < NPARTS; p++) {
        Part *P = &e->P[p];
        pattern_make(&P->pat, g, p); P->sig = sig_of(g, p);
        P->present = P->present_t = 1.0f; P->gain = 0;
        P->tone_now = (float)g->p[p].tone * 0.01f; tone_set(P, P->tone_now);
        {   /* each part's floor: the low end left to the kick (the snare from 100 Hz, the perc from 50, the hats from 300) */
            static const float FLOOR[NPARTS] = { 0, 100.0f, 50.0f, 300.0f };
            for (int c = 0; c < 2; c++) svf_set(&P->floor[c], FLOOR[p] > 0 ? FLOOR[p] : 20.0f, 0.707f);
        }
        P->fw.len = 23.0f + 7.0f * (float)p; P->fe.len = 31.0f + 5.0f * (float)p; P->fb.len = 19.0f + 11.0f * (float)p;
        P->fr.len = 9.0f + 3.0f * (float)p; P->fd.len = 7.0f + 4.0f * (float)p;   /* (the sends: a move every several seconds) */
        rng_seed(&P->srng, 0x5E4Du + 977u * (uint32_t)p);
    }
    e->bpm = (float)(g->tempo + 40);
    e->rate = e->bpm * ((float)TPB / 60.0f) / SR;
    e->dt_a = e->dt_b = 2000.0f; e->dxf = 1.0f; e->dly_dip = 1.0f; e->room_dip = 1.0f;
    e->room_t_now = g->room_t; e->dly_t_now = g->delay_t;
    e->cmp_g = 1.0f; e->kill_g = 1.0f; e->gov = 1.0f;
    e->ai_ground = e->ai_light = -1;
    for (int p = 0; p < NPARTS; p++) e->arr_rate[p] = 255;   /* (v1.16: no regrouping: each part at its own rate) */
    e->midi_ch = 9;
    for (int c = 0; c < 2; c++) { svf_set(&e->plp[c], 18000.0f, 0.7f); svf_set(&e->php[c], 20.0f, 0.7f); op_set(&e->dlp[c], 6500.0f * (float)DL_DIV);   /* (run at DL_DIV's rate) */ op_set(&e->plp1[c], 18000.0f); op_set(&e->frz_hp[c], 350.0f); op_set(&e->frz_lo[c][0], 450.0f); op_set(&e->frz_lo[c][1], 450.0f); }
    e->lp_c = e->hp_c = 0;
    e->dg_rate = e->dg_rate_t = 1.0f;
    e->smash = g->comp_t == CT_SMASH ? 1.0f : 0.0f; e->cd_t = g->comp_t; e->cd_g = 0;
}

float engine_part_tps(const Engine *e, int part) { return (float)RATE_TICKS[e->P[part].pat.rate % NUM_RATES]; }

void engine_all_off(Engine *e)
{
    for (int p = 0; p < NPARTS; p++) { for (int v = 0; v < NV; v++) hit_choke(&e->P[p].v[v]); e->P[p].nq = 0; e->P[p].nat = 0; }
    if (e->midi) for (int p = 0; p < NPARTS; p++) if (e->off_left[p]) { e->midi(0x08u | (0x80u | e->midi_ch) << 8 | (uint32_t)e->off_note[p] << 16); e->off_left[p] = 0; }
}

void engine_overload(Engine *e) { e->shed++; }

void engine_hear(Engine *e, int ch, int note, int vel)
{
    if (vel <= 0) return;
    e->ai_act += 1.0f; e->ai_notes++;
    if (ch == 0) { e->ai_ground = note; e->ai_ground_new = 1; }   /* GROUND */
    if (ch == 2) { e->ai_light = note; e->ai_light_new = 1; }     /* LIGHT */
}

void engine_play(Engine *e, int part, float vel, int alt)
{
    uint32_t w = e->kq_w;
    if (w - e->kq_r >= 16u) return;
    e->kq[w & 15u] = (uint32_t)(part & 3) | (uint32_t)clampi((int)(vel * 127.0f), 1, 127) << 8 | (uint32_t)(alt ? 1 : 0) << 16;
    e->kq_w = w + 1u;
}

/* ------------------------------------------------------------------ dealing a step */
static void push_ev(Part *P, uint32_t t0, float off, const HitP *hp, float pan, int alt)
{
    if (P->nq >= EVQ) return;
    float o = fm_floorf(off);
    Ev *v = &P->q[P->nq++];
    v->tick = (int32_t)(t0 + (uint32_t)(int32_t)o); v->sub = off - o; v->hp = *hp; v->pan = pan; v->alt = (uint8_t)alt;
}

static int cond_ok(int cd, uint32_t cyc, int fill)
{
    switch (cd) {
    case CD_1_2: return cyc % 2u == 0;
    case CD_2_2: return cyc % 2u == 1;
    case CD_1_4: return cyc % 4u == 0;
    case CD_3_4: return cyc % 4u == 2;
    case CD_FILL: return fill;
    case CD_NOTFILL: return !fill;
    default: return cyc % 8u == 0;
    }
}

static float part_note(const Engine *e, int p, float pitch)
{
    const Groove *g = e->g;
    if (p != P_PERC) return 60.0f + (float)g->p[p].pitch + pitch;
    const Scale *sc = &SCALES[g->scale % NUM_SCALES];
    int deg = RIFF_KIND(&g->p[p]) ? riff_degree(g->scale % NUM_SCALES, (int)pitch) : (int)pitch, n = sc->n, o = deg >= 0 ? deg / n : -((-deg + n - 1) / n), k = deg - o * n;
    int root = g->follow && e->ai_ground >= 0 ? e->ai_ground % 12 : g->key;   /* (in After Images' key, as its GROUND has it) */
    return 36.0f + (float)root + (float)(sc->st[k] + 12 * o) + (float)g->p[p].pitch;   /* (low: C2 to B2, just above the kick) */
}

/* ------------------------------------------------------------------ the kit in key (v1.15, the owner's)
 * KEY and SCALE (GLO four times; with FOLLOW, After Images' key) put the whole kit in key: the kick on the root, in its
 * own low register; the snare's body and the tonal hats on the nearest note of the scale; the perc on its scale notes,
 * each engine's own drift with WEIGHT taken out. Each part's PITCH tweaks it from there, in semitones, landing on a note
 * of the scale. The noise sounds (no note) left as they are */
static float wrap12(float x) { return x - 12.0f * fm_floorf(x / 12.0f + 0.5f); }
static float snap_scale(const Groove *g, int root, float n)   /* (the nearest note of the scale: a tie, the lower) */
{
    const Scale *sc = &SCALES[g->scale % NUM_SCALES];
    int k0 = (int)fm_floorf(n + 0.5f), best = k0; float bd = 99.0f;
    for (int d = -7; d <= 7; d++) {
        int k = k0 + d, pc = ((k - root) % 12 + 12) % 12, in = 0;
        for (int i = 0; i < sc->n; i++) if (((sc->st[i] % 12) + 12) % 12 == pc) { in = 1; break; }
        float dist = fm_fabsf((float)k - n) + (d < 0 ? 0.0f : 1e-3f);
        if (in && dist < bd) { bd = dist; best = k; }
    }
    return (float)best;
}
static int tune_root(const Engine *e) { const Groove *g = e->g; return g->follow && e->ai_ground >= 0 ? e->ai_ground % 12 : g->key % 12; }
/* the note an engine on part p sounds, given the note it's played at (60 its own pitch) and the part's note before any
 * register shift (pre: 60 + PITCH, the perc its scale note + PITCH), then in key: what it lands on. The note is chosen
 * from the part's WEIGHT as set (so a hit's velocity or FLOW never flips it to the next note or octave), each hit's own
 * drift corrected onto it */
/* (v2.0) each engine's own note exactly, for the parts truly in tune (RF_TRUE: dealt since v2.0): (a + b x brightness) x
 * (c - d x WEIGHT) Hz at note 60, drums.c's own figures (ENGINE_TUNE's straight line through that curve is up to most of
 * a semitone off it). ofs: what's left as heard, from its fall onto the note. 0: not one of them */
static int true_note(int eng, float w, float b, float *st)
{
#define HZ 261.6256f, 0.0f
    static const struct { uint8_t eng; float a, b, c, d, ofs; } T[] = {
        { D_MATERIAL, HZ, 1.0f, 0.0f, 0.0f }, { D_FMPERC, HZ, 1.0f, 0.0f, 0.02f }, { D_STRING, HZ, 2.0f, 0.0f, -0.2f }, { D_BLOCK, HZ, 1.45f, 0.45f, 0.0f },
        { D_TABLA, HZ, 1.25f, 0.55f, 0.07f }, { D_CLONK, HZ, 1.35f, 0.35f, 0.0f }, { D_HAND, HZ, 1.45f, 0.6f, 0.0f }, { D_TINE, HZ, 1.6f, 0.6f, 0.0f },
        { D_BOTTLE, HZ, 2.2f, 0.9f, 0.0f }, { D_BLIP, HZ, 1.6f, 0.6f, 0.0f }, { D_LOG, HZ, 1.2f, 0.25f, 0.0f }, { D_COIL, HZ, 1.15f, 0.25f, 0.0f },
        { D_THROAT, HZ, 1.59f, 0.18f, 0.0f }, { D_DRIP, HZ, 5.25f, 0.6f, 0.0f }, { D_MARBLE, HZ, 8.0f, 2.0f, 0.0f },
        { D_MEMBRANE, 38.0f, 22.0f, 1.25f, 0.45f, 0.0f }, { D_BOX, 45.0f, 30.0f, 1.2f, 0.4f, 0.0f }, { D_FMKICK, 40.0f, 20.0f, 1.2f, 0.35f, 0.0f },
        { D_808, 42.0f, 16.0f, 1.15f, 0.3f, 0.0f }, { D_PING, 40.0f, 22.0f, 1.2f, 0.4f, 0.0f }, { D_FOLD, 42.0f, 18.0f, 1.15f, 0.35f, 0.0f },
        { D_TAPE, 44.0f, 18.0f, 1.15f, 0.3f, 0.0f }, { D_THUD, 48.0f, 20.0f, 1.15f, 0.35f, 0.0f }, { D_RUMBLE, 40.0f, 16.0f, 1.15f, 0.3f, 0.0f },
        { D_PUNCH, 47.0f, 13.0f, 1.1f, 0.22f, 0.0f }, { D_BOOM, 44.0f, 8.0f, 1.05f, 0.12f, 0.0f }, { D_MICRO, 46.0f, 12.0f, 1.08f, 0.2f, 0.0f },
        { D_DEEP, 44.0f, 12.0f, 1.08f, 0.18f, 0.0f }, { D_DUB, 62.0f, 14.0f, 1.08f, 0.18f, 0.0f }, { D_SQUASH, 44.0f, 12.0f, 1.08f, 0.18f, 0.0f },
        { D_DISTORT, 44.0f, 18.0f, 1.12f, 0.25f, 0.0f }, { D_KNOCK, 58.0f, 30.0f, 1.15f, 0.3f, 0.0f }, { D_RUBBER, 52.0f, 26.0f, 1.12f, 0.25f, 0.0f },
        { D_TORN, 47.0f, 20.0f, 1.1f, 0.22f, 0.0f },
        { D_WIRES, 165.0f, 90.0f, 1.0f, 0.0f, 0.0f }, { D_SYNTH, 175.0f, 70.0f, 1.12f, 0.25f, 0.0f }, { D_BREAK, 148.0f, 42.0f, 1.1f, 0.2f, 0.0f },
        { D_NEURO, 152.0f, 40.0f, 1.08f, 0.18f, 0.0f }, { D_GATE, 172.0f, 38.0f, 1.08f, 0.16f, 0.0f }, { D_CRUNCH, 178.0f, 50.0f, 1.06f, 0.14f, 0.0f },
        { D_AMEN, 182.0f, 40.0f, 1.05f, 0.12f, 0.0f }, { D_TIGHT, 205.0f, 50.0f, 1.1f, 0.2f, 0.0f }, { D_MODEM, 188.0f, 34.0f, 1.08f, 0.16f, 0.0f } };
#undef HZ
    for (unsigned i = 0; i < sizeof T / sizeof T[0]; i++)
        if (T[i].eng == eng) { *st = 12.0f * fm_log2f((T[i].a + T[i].b * b) * (T[i].c - T[i].d * w) * (1.0f / 261.6256f)) + T[i].ofs; return 1; }
    return 0;
}
static float tuned(const Engine *e, int p, int eng, float note, float pw, float pb, float pre, float *act_out)
{
    const float *t = ENGINE_TUNE[eng % NUM_ENGINES];
    float act = note + t[1] + t[2] * pw + t[3] * (pb - 0.53f), ps;
    int exact = (e->g->p[p].riff & RF_TRUE) && true_note(eng, pw, pb, &ps);
    if (exact) act = note + ps;
    if (act_out) *act_out = act;
    if (t[0] < 0.5f) return act;
    float as = note + t[1] + t[2] * clamp01((float)e->g->p[p].weight * 0.01f);   /* (as set) */
    if (exact && true_note(eng, clamp01((float)e->g->p[p].weight * 0.01f), 0.53f, &ps)) as = note + ps;
    int root = tune_root(e);
    if (p == P_KICK) {                            /* the root or the fifth (the owner's: so it's always deep; the fifth
                                                  * only when the scale has it), whichever is nearest 6 below the kick's
                                                  * own note (the kicks sounded high, like low toms; better 5-7 down;
                                                  * powerful but in CLOUDS, whose soft kicks keep their own register),
                                                  * B0 (31 Hz) at the lowest; then its PITCH, on the scale */
        float ofs = pre - 60.0f, b0 = as - ofs - (part_genre(e->g, P_KICK) == GENRE_AMBIENT ? 0.0f : 6.0f), best = 0, bd = 1e9f;
        int fifth = snap_scale(e->g, root, (float)(root + 7)) == (float)(root + 7);
        for (int k = 0; k <= fifth; k++) {
            float r = b0 + wrap12((float)(root + 7 * k) - b0);
            for (int o = -1; o <= 1; o++) {
                float n = r + 12.0f * (float)o, d = fm_fabsf(n - b0);
                if (n >= 23.0f && d < bd) { bd = d; best = n; }
            }
        }
        return snap_scale(e->g, root, best + ofs);
    }
    if (p == P_PERC && (e->g->p[p].riff & RF_TRUE)) {   /* (v2.0: one octave for the whole tune, so a note never jumps out of
                                                  * it; a riff's root G2 at the lowest: under it, notes this short aren't
                                                  * heard as notes. PITCH takes it lower from there) */
        float o = 12.0f * fm_floorf((as - pre) / 12.0f + 0.5f);
        if (RIFF_KIND(&e->g->p[p])) while (36.0f + (float)root + o < 43.0f) o += 12.0f;
        return snap_scale(e->g, root, pre) + o;
    }
    if (p == P_PERC) { float s = snap_scale(e->g, root, pre); return s + 12.0f * fm_floorf((as - s) / 12.0f + 0.5f); }   /* (its
                                                  * scale note, at the octave nearest the engine's own) */
    return snap_scale(e->g, root, as);
}
/* for the screen: the note part p's sound lands on at PITCH ptch (-1: no note, or the perc, whose notes move) */
int engine_part_note(const Engine *e, int p, int ptch)
{
    const PartP *q = &e->g->p[p];
    if (p == P_PERC || ENGINE_TUNE[q->engine % NUM_ENGINES][0] < 0.5f) return -1;
    static const float CEN[NPARTS] = { 29.0f, 54.0f, 42.0f, 90.0f };
    int home = engine_part(q->engine); float note = 60.0f + (float)ptch;
    if (home != p) note += clampf(home == P_PERC ? CEN[p] - 60.0f : CEN[p] - CEN[home], -36.0f, 36.0f);
    return (int)fm_floorf(tuned(e, p, q->engine, note, 0.0f, 0.53f, 60.0f + (float)ptch, 0) + 0.5f);
}

/* (v1.17) the punch-ins on the sequencer, SCRAMBLE and SWAP: whether one is on for a hit at tick t */
static inline int sq_on(const Engine *e, int pu, uint32_t t) { return e->sq_pu == pu && (int32_t)(t - e->sq_from) >= 0 && (int32_t)(t - e->sq_to) < 0; }

static void make_hit(Engine *e, int p, float vel, float pitch, int alt, HitP *hp, uint32_t at)
{
    const Groove *g = e->g; const PartP *q = &g->p[p]; Part *P = &e->P[p];
    /* MOOD: heavy, long, full, soft and darker at 0; bright, short, hard and staccato at 100. Between, a variety: each
     * part dealt its own place (most spread at the middle, none at the ends), each hit a little either side. (c: 0 the
     * short side, 1 the long) */
    float mood = p == P_KICK ? 0.5f : 1.0f - (float)g->mood * 0.01f, spread = 1.0f - fm_fabsf(2.0f * mood - 1.0f);   /* (the kick
                                                  * out of MOOD's reach (v1.4, the owner's ask: it went weak turned up):
                                                  * always as at 50, its own place in the middle, the anchor) */
    uint32_t hsh = (part_seed(g, p) ^ (uint32_t)q->salt * 2654435761u) * 2246822519u;
    float own = (float)(hsh >> 8) * (1.0f / 16777216.0f) - 0.5f;   /* (the part's place, -0.5..0.5: fixed for the groove) */
    float c = clamp01(mood + own * spread * 1.1f + rng_bi(&e->rng) * 0.08f * spread);
    float craw = c;
    if (p == P_KICK) c = 0.5f + (c - 0.5f) * 0.35f;   /* (the kick: its place a third as far from the middle) */
    int swap = sq_on(e, PU_SWAP, at), eng = swap ? e->swap_eng[p] : q->engine;   /* (v1.17, SWAP held: this part's engine
                                                  * of the four it dealt, its ENTROPY thrown anew each hit, below) */
    hp->engine = eng;
    hp->vel = clamp01(vel);
    hp->weight = clamp01((float)q->weight * 0.01f + (c - 0.45f) * 0.3f + P->fw_v);
    hp->entropy = clamp01((float)q->entropy * 0.01f + P->fe_v + e->arr_ent[p]);   /* (DRIFT: a section's ENTROPY) */
    hp->bright = clamp01(0.88f - 0.7f * c + P->fb_v);
    int surgical = part_genre(g, p) != GENRE_AMBIENT && p >= P_SNARE;
                                                 /* (FLOORS' perc and hats, v1.6: clean and surgical, MOOD's heavy end
                                                  * lengthening them only a little, x1.15 at most; v1.7, FUTURA's and
                                                  * NEURO's snare, perc and hats too; v1.8, the owner's: every
                                                  * personality's but CLOUDS', which may be long and slow) */
    hp->decay = fm_exp2f(((float)q->decay - 50.0f) * 0.04f) * (p == P_KICK ? fm_exp2f(lerpf(-0.15f, 0.5f, craw)) : fm_exp2f(lerpf(-1.2f, surgical ? 0.2f : 1.3f, c)));   /* (x0.44 .. x2.5;
                                                    * the kick only x0.9 .. x1.4: never cut short at MOOD's bright end) */
    if (part_genre(g, p) == GENRE_SPLICE) hp->decay *= p == P_KICK ? 0.75f : 0.5f;   /* (v1.17, the owner's: SPLICE's sounds very short,
                                                  * staccato: with its shorter DECAY and WEIGHT, the snare, perc and hats
                                                  * about a third as long, the kick about 60%, still powerful) */
    hp->soft = clamp01((c - 0.55f) / 0.45f);
    hp->bright = clamp01(hp->bright + (hp->vel - 0.7f) * 0.25f);   /* (harder: brighter, and a little heavier) */
    hp->weight = clamp01(hp->weight + (hp->vel - 0.7f) * 0.12f);
    hp->note = part_note(e, p, pitch); float pre = hp->note;
    {   /* an engine on another part's lane plays in that part's register: a snare's or a hat's engine on the kick dropped to
         * a kick's depth, a kick's on the hats lifted. CEN: where each part's engines sit, and each part's lane (MIDI);
         * the perc's engines take their note as it is, the others theirs as an offset from 60 */
        static const float CEN[NPARTS] = { 29.0f, 54.0f, 42.0f, 90.0f };
        int home = engine_part(eng); hp->shift = 0;
        if (home != p) {
            float x = home == P_PERC ? CEN[p] - 60.0f : CEN[p] - CEN[home];
            if (p == P_PERC) hp->note += 60.0f - CEN[P_PERC];     /* (the perc's tune kept, around the engine's own pitch) */
            x = clampf(x, -36.0f, 36.0f); hp->note += x; hp->shift = x;
        }
    }
    if (alt) {
        if (p == P_HATS) { hp->decay *= surgical ? 2.0f : 4.0f; hp->weight = clamp01(hp->weight + 0.1f); }   /* the open hat (but in
                                                  * CLOUDS half as open) */
        else if (p == P_SNARE) { hp->decay *= 0.35f; hp->entropy = clamp01(hp->entropy + 0.2f); }
        else if (p == P_PERC) { hp->note += 12.0f; }
        else hp->decay *= 0.6f;
    }
    uint8_t rb = e->rnd_bits[p];
    if (rb) {                                    /* a black key held: this hit's colours thrown, held till the next */
        float d = e->rnd_depth[p];
        if (rb & 1u) P->tone_rnd = rng_bi(&e->rng) * 0.45f * d;
        if (rb & 2u) hp->weight = clamp01(hp->weight + rng_bi(&e->rng) * 0.6f * d);
        if (rb & 4u) hp->entropy = clamp01(hp->entropy + rng_bi(&e->rng) * 0.7f * d);
    } else P->tone_rnd = 0;
    if (swap) hp->entropy = rng_f(&e->rng);      /* (SWAP: each hit's ENTROPY thrown, the owner's; the kick's held below) */
    if (p == P_KICK) {                            /* (v1.8, the owner's: the kick's FLOW, its black keys and how hard it's
                                                  * hit take it no further than WEIGHT 60 (v1.9; 40 in v1.8), ENTROPY 25, unless set past them
                                                  * by hand: past 25 the attack's noise rides the whole kick) */
        hp->weight = fm_minf(hp->weight, fm_maxf(0.6f, (float)q->weight * 0.01f));   /* (v1.9: 60) */
        hp->entropy = fm_minf(hp->entropy, fm_maxf(0.25f, (float)q->entropy * 0.01f));
    }
    hp->pw = clamp01(hp->weight - (c - 0.5f) * 0.3f); hp->pb = clamp01(hp->bright + (c - 0.5f) * 0.7f); hp->pref = 1;   /* (v1.8:
                                                  * MOOD's share taken out, for the pitches: MOOD moves the fullness, the
                                                  * length and the tone, never a note) */
    hp->tune = (q->riff & RF_TRUE) != 0;
    {   float act, want = tuned(e, p, eng, hp->note, hp->pw, hp->pb, pre, &act);   /* (v1.15: the kit in key) */
        hp->note += want - act;
    }
    hp->seed = rng_u32(&e->rng); hp->gseed = part_seed(g, p) ^ (uint32_t)q->salt;
}

static float hit_pan(Engine *e, int p)
{
    const Groove *g = e->g;
    float pan = p == P_KICK ? 0.5f : (float)g->p[p].pan * 0.01f;   /* (the kick in the middle; scattered only if sent to PAN) */
    if (g->pan_t == PT_SCATTER) pan += rng_bi(&e->rng) * 0.5f * (float)g->pan * 0.01f * (float)g->p[p].s_pan * 0.01f;   /* (each hit thrown somewhere) */
    return clamp01(pan);
}

/* a fill: a simple change of the groove, not a roll. Every part plays a slight variation of its own pattern (a hit
 * moved next door, two steps traded: the snare most, the perc and hats a little, the kick barely), from t0 to t1.
 * Each fill its own, the variation dealt from the pattern as it is now */
static void fill_start(Engine *e, uint32_t t0, uint32_t t1)
{
    static const int MUT[NPARTS] = { 1, 3, 2, 2 };
    e->fill_n++;
    /* a fill is a contrast: ACTIVITY low, it adds (the perc and hats busier); high, it takes away (back to their core
     * hits, a breakdown); in between, either, at random */
    e->fill_add = rng_chance(&e->rng, clamp01(0.5f + (0.5f - (float)e->g->activity * 0.01f) * 1.6f));
    for (int p = 0; p < NPARTS; p++) {
        e->fpat[p] = e->P[p].pat;
        for (int k = 0; k < MUT[p]; k++) pattern_mutate(&e->fpat[p], e->g, p, 262144u + e->fill_n * 8u + (uint32_t)k);
    }
    if (e->g->genre == GENRE_DNB) {               /* (v1.11, the owner's ask, NEURO only: drum and bass fills through the
                                                  * bar's second half (a fill of the last beat, its end). v1.13, the owner's:
                                                  * one roll every time grew boring, so eight shapes, never the same one
                                                  * twice running, their velocities moved a little each time. Its own dice
                                                  * (the groove's seed and the fill's count), so nothing else shifts) */
        static const uint8_t SV[8][8] = {        /* the snare's velocity, steps 8-15 (0 none, 255 the pattern's own) */
            { 52, 61, 70, 79, 100, 97, 106, 115 },      /* the roll, rising */
            { 110, 40, 0, 105, 45, 0, 108, 118 },       /* a break's stutter, the kick between */
            { 255, 255, 255, 255, 96, 0, 104, 118 },    /* the last beat, stuttered */
            { 112, 0, 0, 110, 0, 0, 114, 0 },           /* three, three, two */
            { 0, 0, 0, 0, 70, 85, 100, 118 },           /* a drop, then the roll */
            { 108, 50, 104, 52, 110, 56, 114, 60 },     /* loud and ghost, alternating */
            { 255, 255, 0, 0, 96, 104, 112, 120 },      /* the kick calls, the snare answers */
            { 120, 0, 0, 0, 0, 0, 118, 0 } };           /* sparse and heavy */
        static const uint8_t KK[8][8] = {        /* the kick: 0 out, 1 the pattern's own, 2 a hit */
            { 1, 1, 0, 0, 0, 0, 0, 0 }, { 1, 0, 2, 0, 0, 2, 0, 0 }, { 1, 1, 1, 1, 0, 0, 0, 0 }, { 0, 0, 2, 0, 0, 2, 0, 0 },
            { 0, 0, 0, 0, 0, 0, 0, 0 }, { 1, 0, 0, 0, 0, 0, 0, 0 }, { 2, 0, 2, 2, 0, 0, 0, 0 }, { 2, 0, 0, 2, 0, 0, 0, 0 } };
        static const uint8_t RT[8][8] = {        /* hits in the step (2 or 3: a stutter) */
            { 1, 1, 1, 1, 1, 1, 1, 1 }, { 1, 1, 1, 1, 1, 1, 1, 2 }, { 1, 1, 1, 1, 2, 1, 3, 2 }, { 1, 1, 1, 2, 1, 1, 3, 1 },
            { 1, 1, 1, 1, 1, 2, 2, 3 }, { 1, 1, 1, 1, 1, 1, 1, 1 }, { 1, 1, 1, 1, 1, 1, 1, 2 }, { 1, 1, 1, 1, 1, 1, 2, 1 } };
        uint32_t h = (e->g->seed ^ (e->fill_n * 2654435761u)) * 2246822519u;
        int k = (int)((h >> 24) & 7u);
        if (k == e->fill_shape) k = (k + 1 + (int)((h >> 8) % 7u)) & 7;
        e->fill_shape = (uint8_t)k;
        Pattern *sp = &e->fpat[P_SNARE], *kp = &e->fpat[P_KICK];
        for (int i = 0; i < sp->len; i++) {
            int b = i & 15; if (b < 8) continue;
            uint8_t v = SV[k][b - 8]; if (v == 255) continue;
            Step *s = &sp->s[i]; memset(s, 0, sizeof *s);
            if (!v) continue;
            h = h * 1664525u + 1013904223u;
            s->lvl = 255; s->vel = (uint8_t)clampi((int)v - 6 + (int)((h >> 20) % 13u), 30, 127);
            if (RT[k][b - 8] > 1) { s->ct = C_RATCHET; s->ca = RT[k][b - 8]; s->cu = 0; }
        }
        for (int i = 0; i < kp->len; i++) {
            int b = i & 15; if (b < 8) continue;
            uint8_t m = KK[k][b - 8]; Step *s = &kp->s[i];
            if (m == 0) s->lvl = 0;
            else if (m == 2) { s->lvl = 255; s->vel = (uint8_t)(100 + (i & 7)); s->ct = C_NONE; }
        }
    }
    e->fill_from = t0; e->fill_to = t1;
}

/* EVOLVE: 0 the loop exactly as dealt; up to 50 weirder and weirder, but every decision the same every time round
 * (each part's variations a loop of four passes of its own pattern, the fills one of sixteen bars, dealt from the
 * groove's seed), so it repeats exactly; past 50 free-flowing, a quarter of them left to chance just past it, gently,
 * all of them at 100, the patterns rewriting themselves as it goes */
/* the kick's and snare's EVOLVE: untouched from 0 to 25 and from 50 to 75; 25 to 50 their fixed variations coming in,
 * 75 to 100 their free flow (the perc and hats evolving all the way) */
static float evo_ks(float E) { return E < 0.25f ? 0.0f : E < 0.5f ? (E - 0.25f) * 2.0f : E < 0.75f ? 0.5f : 0.5f + (E - 0.75f) * 2.0f; }
static float evo_free(float E) { return E > 0.505f ? 0.25f + 0.75f * clamp01((E - 0.5f) * 2.0f) : 0.0f; }
static uint32_t mix32(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
static uint32_t evo_key(int p, int ls, uint32_t cyc, uint32_t salt)
{
    return (uint32_t)p * 0x01000193u ^ (uint32_t)ls * 0x2545F491u ^ (cyc & 3u) * 0x85EBCA77u ^ salt * 0xC2B2AE3Du;
}
static int evo_chance(Engine *e, uint32_t key, float prob, float fr)
{
    if (fr > 0 && rng_f(&e->rng) < fr) return rng_f(&e->rng) < prob;
    return (float)(mix32(key ^ e->g->seed * 0x9E3779B1u) >> 8) * (1.0f / 16777216.0f) < prob;
}

/* ------------------------------------------------------------------ DRIFT: the arrangement (v1.14)
 * The owner's: as DRIFT turns up, the kit plays itself like a track, in blocks of 8 and 16 bars counted from where the
 * groove began: FULL, VARY (the groove a little changed), LIGHT (stripped back), BUILD (busier, the filters opening
 * upwards, the sends rising, a fill to end it and, the kick in reach, a bar without it), DROP (everything back, a few
 * extra notes, dry) and BREAK (a breakdown: the kick out, the snare out or thinned, the hats and perc darker, the
 * sends up). Its reach: the first quarter the hats alone, then the perc, the snare, the kick; its strength rising with
 * it, gentle at first, at 100 a full track. Which section follows which: track rules (a build always into a drop, a
 * breakdown into a build or straight back), each personality its own appetite for breakdowns (measured on the owner's
 * tracks: the kick out in 3% of the braindance and electro bars, 8-10% of IMPLODE's and FUTURA's, 17% of NEURO's,
 * its breakdowns the longest). Its own dice (the groove's seed and the section's count): nothing else shifts */
enum { AR_FULL, AR_VARY, AR_LIGHT, AR_BUILD, AR_BREAK, AR_DROP };
static float arr_strength(const Groove *g, int p)
{
    static const float START[NPARTS] = { 0.75f, 0.5f, 0.25f, 0.0f };   /* (the hats first, the kick last) */
    float D = (float)g->drift * 0.01f;
    return clamp01((D - START[p]) * 4.0f) * (0.3f + 0.7f * D);
}
static uint32_t arr_hash(const Engine *e, uint32_t k)
{
    uint32_t h = e->g->seed ^ (e->arr_n * 2654435761u) ^ (k * 0x9e3779b9u) ^ ((uint32_t)e->g->genre << 24);   /* (well mixed: every bit of
                                                  * it usable; each personality its own) */
    h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16; return h;
}
/* the section to follow s, and its length: track rules, each personality's weights */
static void arr_choose(Engine *e, int s, uint8_t *sec, uint8_t *len)
{
    int gn = e->g->genre < NUM_GENRES ? e->g->genre : 0, n;
    uint32_t h = arr_hash(e, 1); e->arr_n++;
    static const uint8_t W[NUM_GENRES][5] = { { 3, 4, 1, 3, 1 }, { 3, 3, 2, 3, 2 }, { 3, 2, 3, 2, 1 }, { 3, 3, 2, 2, 2 }, { 2, 3, 1, 3, 2 }, { 2, 2, 1, 3, 3 },
                                              { 2, 3, 1, 3, 2 } },   /* (v1.17, SPLICE: breakcore's fast switches, short
                                                  * sections, builds and false drops) */
                         WAE[5] = { 4, 6, 2, 1, 1 };   /* (v1.16, the Autechre family, Untilted's way: long stretches that morph
                                                  * (VARY most), seldom a build, a breakdown a dissolve) */
    int ae = groove_ae(e->g);
    if (s == AR_BUILD) n = AR_DROP;
    else if (s == AR_BREAK) n = h % 4u ? AR_BUILD : AR_DROP;
    else if (s == AR_LIGHT) n = h % 2u ? AR_BUILD : AR_FULL;
    else {
        uint8_t w[5]; for (int k = 0; k < 5; k++) w[k] = ae ? WAE[k] : W[gn][k];
        if (s == AR_DROP) { w[AR_FULL] += 2; w[AR_BUILD] = (uint8_t)(w[AR_BUILD] / 2); }   /* (after a drop: the groove rides a
                                                  * while before another build) */
        int t = 0; for (int k = 0; k < 5; k++) t += w[k];
        int u = (int)(h % (uint32_t)t); n = 0; while (u >= w[n]) u -= w[n++];
    }
    int l;
    switch (n) {
    case AR_FULL: l = (h >> 8) % 3u == (ae ? 1u : 0u) || (ae && (h >> 8) % 3u == 2u) ? 32 : 16; break;   /* (the Autechre family: 32
                                                  * bars in two of three) */
    case AR_VARY: l = ae && (h >> 10) & 1u ? 32 : 16; break;
    case AR_LIGHT: l = (h >> 8) & 1u ? 16 : 8; break;
    case AR_BUILD: l = gn == GENRE_TECHNO && (h >> 8) % 3u == 0u ? 16 : gn == GENRE_SPLICE && (h >> 8) & 1u ? 4 : 8; break;
    case AR_BREAK: l = gn == GENRE_DNB ? ((h >> 8) & 1u ? 16 : 8) : gn == GENRE_IDM || gn == GENRE_SPLICE ? ((h >> 8) & 1u ? 8 : 4) : ((h >> 8) % 3u == 0u ? 4 : 8); break;
    default: l = 16; break;
    }
    if (gn == GENRE_SPLICE && (n == AR_FULL || n == AR_VARY) && (h >> 12) % 3u != 0u) l = 8;   /* (SPLICE: its stretches short,
                                                  * 8 bars in two of three: fast switches) */
    *sec = (uint8_t)n; *len = (uint8_t)l;
}
static void arr_next(Engine *e)
{
    e->arr_sec = e->arr_nxt; e->arr_len = e->arr_nlen; e->arr_pos = 0;
    arr_choose(e, e->arr_sec, &e->arr_nxt, &e->arr_nlen);
    /* the variation this section plays (VARY, now and then a DROP): each part's pattern a little changed, the same way
     * every time round for the section's length (deal_step: an extra ghost, a weak hit left out, an accent). Never the
     * kick: it holds the groove */
    uint32_t h = arr_hash(e, 3);
    int ae = groove_ae(e->g);
    for (int p = 0; p < NPARTS; p++) e->arr_var[p] = p != P_KICK && (e->arr_sec == AR_VARY || (e->arr_sec == AR_DROP && (h >> 12) & 1u)
                                                                      || (ae && e->arr_sec == AR_FULL)) && arr_strength(e->g, p) >= 0.3f;   /* (the
                                                  * Autechre family: every stretch its own variation, the groove morphing) */
    /* (v1.16) the Autechre family: a section's regrouping, Untilted's 3:2 and 3:4 shifts: the perc or the hats (each its own
     * dice) for the section in sixteenth triplets (half as fast again) or eighth triplets (three quarters), against the
     * kick's and snare's sixteenths. In a VARY about one in three, a FULL or LIGHT one in seven; only a part on sixteenths */
    for (int p = 0; p < NPARTS; p++) {
        uint32_t u = arr_hash(e, 41u + (uint32_t)p);
        int sec = e->arr_sec, chance = sec == AR_VARY ? 33 : (sec == AR_FULL || sec == AR_LIGHT) ? 14 : 0;
        e->arr_rate[p] = 255;
        if (ae && p >= P_PERC && e->g->p[p].rate == R_16 && arr_strength(e->g, p) >= 0.4f && (int)(u % 100u) < chance)
            e->arr_rate[p] = (u >> 8) % 100u < 65u ? R_16T : R_8T;
    }
}
/* each bar, as it begins: what the section does to each part. The owner's (v1.14): the kick left alone but at the turn
 * into a break (its last bar before a breakdown or a drop, and the breakdown itself): out, or at one fixed high-pass;
 * the build-ups made with the effects, big: before a breakdown the reverb (its sends and its size), the delay (its sends
 * and feedback), ENTROPY and a rising high-pass turning slowly up to full (over the last 8 bars of a long section, the
 * whole of a short one), a riser of extra notes in its last 4; something every 4 bars: a delay throw, a reverb wash, an
 * ENTROPY flare, a filter dip, a part out for a bar; the long sections moving in 4-bar phrases */
static void arr_bar(Engine *e, uint32_t bar)
{
    Groove *g = e->g;
    for (int p = 0; p < NPARTS; p++) { e->arr_tone_t[p] = e->arr_room_t[p] = e->arr_dly_t[p] = e->arr_ent[p] = e->arr_act[p] = 0; e->arr_out[p] = 0; }
    e->arr_size_t = e->arr_fb_t = 0; e->arr_roll = 0;
    if (g->drift == 0) { e->arr_on = 0; e->dpu[0] = e->dpu[1] = 0; for (int p = 0; p < NPARTS; p++) { e->arr_var[p] = 0; e->arr_rate[p] = 255; } return; }
    uint32_t rb = bar - e->loop0 / BAR;           /* (bars since the groove began) */
    if (!e->arr_on) {                             /* (DRIFT turned up, or a new groove: a FULL section to the next 8-bar line
                                                  * and one more block, so the sections fall on the track's blocks) */
        e->arr_on = 1; e->arr_sec = AR_FULL; e->arr_len = (uint8_t)(16u - rb % 8u); e->arr_pos = 0;
        for (int p = 0; p < NPARTS; p++) { e->arr_var[p] = 0; e->arr_rate[p] = 255; }
        arr_choose(e, AR_FULL, &e->arr_nxt, &e->arr_nlen);
    } else if (++e->arr_pos >= e->arr_len) arr_next(e);
    float D = (float)g->drift * 0.01f, r = (float)(e->arr_pos + 1) / (float)e->arr_len;
    int left = e->arr_len - e->arr_pos, last = left == 1, sec = e->arr_sec, nxt = e->arr_nxt, pos = e->arr_pos;
    int to_break = nxt == AR_BREAK, into = last && (nxt == AR_BREAK || nxt == AR_DROP);
    int lead = e->arr_len >= 16 ? 8 : e->arr_len;  /* (the build-up into a breakdown: its last 8 bars, or the whole of a short section) */
    float ru = to_break && left <= lead ? (float)(lead - left + 1) / (float)lead : 0.0f;
    float sg = arr_strength(g, P_HATS);           /* (the room's and delay's share: from DRIFT's first turn) */
    /* every 4 bars, on the phrase's last bar (not building up to a breakdown, nor in a build or a breakdown): a delay
     * throw, a reverb wash, an ENTROPY flare, a filter dip, the hats or the perc out for the bar, or nothing (1 in 6) */
    int ae = groove_ae(g);                        /* (v1.16: the Autechre family arranged Untilted's way) */
    int mark = !to_break && sec != AR_BUILD && sec != AR_BREAK && (pos + 1) % (ae ? 8 : 4) == 0 ? (int)((arr_hash(e, 11 + (uint32_t)pos) >> 20) % 6u) : -1;
    if (ae && mark == 1) mark = 5;                /* (the Autechre family: every 8 bars, and no reverb wash: Untilted's dry) */
    e->arr_rush = g->genre == GENRE_SPLICE && arr_strength(g, P_SNARE) > 0 && (mark == 5 || (sec == AR_BUILD && last));   /* (v1.17,
                                                  * SPLICE: its phrase's last beat a snare rush, speeding into the next; a
                                                  * build's last bar too) */
    /* a long FULL, VARY or DROP moving in 4-bar phrases: the hats and perc a little busier or lighter, phrase by phrase */
    uint32_t ph = arr_hash(e, 31 + (uint32_t)(pos / 4));
    float phrase = (sec == AR_FULL || sec == AR_VARY || sec == AR_DROP) && pos >= 4 ? ((int)(ph % 3u) - 1) * 0.3f : 0.0f;
    if (ae) phrase = (sec == AR_FULL || sec == AR_VARY) && e->arr_len >= 16 ? (r - 0.4f) * 0.55f : 0.0f;   /* (the Autechre family:
                                                  * no phrases, the density creeping up through a long stretch, as Untilted's) */
    uint32_t kh = arr_hash(e, 17);                /* (the kick at the turn: out, or high-passed) */
    for (int p = 0; p < NPARTS; p++) {
        float s = arr_strength(g, p);
        if (s <= 0) continue;
        if (p == P_KICK) {                        /* (the kick: out or high-passed at the turn into a breakdown or a drop, and
                                                  * through a breakdown; otherwise as set) */
            if (sec == AR_BREAK || into) { if (s > 0.5f && (sec == AR_BREAK || (kh >> 8) % 10u < 6u)) e->arr_out[p] = 1; else e->arr_tone_t[p] = 0.25f; }
            continue;
        }
        if (p >= P_PERC) e->arr_act[p] = phrase * s * (p == P_HATS ? 1.0f : 0.7f);
        switch (sec) {
        case AR_VARY: e->arr_act[p] += 0.1f * s; e->arr_ent[p] = 0.1f * s; break;
        case AR_LIGHT:
            e->arr_act[p] = -0.6f * s;
            if (p >= P_PERC) e->arr_tone_t[p] = 0.25f * s;
            if (p == P_SNARE) { if (s > 0.6f) e->arr_out[p] = 1; else e->arr_tone_t[p] = -0.2f * s; }
            break;
        case AR_BUILD: {                          /* (busier and brighter, the room growing, to a fill: into the drop) */
            static const float ACT[NPARTS] = { 0, 0.8f, 0.6f, 0.8f }, TONE[NPARTS] = { 0, 0.42f, 0.42f, 0.4f };
            e->arr_act[p] = ACT[p] * r * s; e->arr_tone_t[p] = TONE[p] * r * s;
            e->arr_room_t[p] = (ae ? 0.2f : 0.45f) * r * s; e->arr_dly_t[p] = 0.5f * r * s; e->arr_ent[p] = 0.4f * r * s;
            if (ae && p == P_HATS) e->arr_roll = 0.4f * r * s;   /* (the Autechre family: the rolls rising) */
            break; }
        case AR_BREAK:                            /* (the kick out, the snare out or thinned, the hats darker, a big room and
                                                  * long echoes) */
            if (ae) {                             /* (v1.16, the Autechre family: a dissolve, as Untilted's endings: the kick
                                                  * out, the snare thinned, the perc and hats rolling and crumbling, a little
                                                  * room) */
                e->arr_act[p] = p == P_SNARE ? -0.4f * s : 0.3f * s; e->arr_ent[p] = 0.4f * s;
                e->arr_room_t[p] = 0.2f * s; e->arr_dly_t[p] = 0.35f * s;
                if (p == P_HATS) e->arr_roll = 0.5f * s;
                break;
            }
            if (p == P_SNARE) { if (s > 0.6f) e->arr_out[p] = 1; else e->arr_act[p] = -0.5f * s; }
            else { e->arr_act[p] = p == P_PERC ? -0.15f * s : 0.0f; e->arr_tone_t[p] = (p == P_PERC ? -0.15f : -0.22f) * s; }
            e->arr_room_t[p] = 0.5f * s; e->arr_dly_t[p] = 0.5f * s; e->arr_ent[p] = 0.25f * s;
            break;
        case AR_DROP:
            if (pos < 8) e->arr_act[p] += 0.2f * s;   /* (a few extra notes, the first half) */
            e->arr_room_t[p] = -0.5f * s; e->arr_dly_t[p] = -0.4f * s; e->arr_ent[p] = 0.05f * s;
            break;
        default: break;
        }
        if (ru > 0) {                             /* (before a breakdown: the reverb, delay, ENTROPY and a high-pass slowly up
                                                  * to full; the last 4 bars a riser of extra notes) */
            e->arr_room_t[p] = fm_maxf(e->arr_room_t[p], (ae ? 0.3f : 0.75f) * ru * s);
            e->arr_dly_t[p] = fm_maxf(e->arr_dly_t[p], (p == P_HATS ? 0.45f : 0.7f) * ru * s);
            e->arr_ent[p] = fm_maxf(e->arr_ent[p], 0.6f * ru * s);
            e->arr_tone_t[p] = fm_maxf(e->arr_tone_t[p], 0.3f * ru * s);
            if (left <= 4) e->arr_act[p] = fm_maxf(e->arr_act[p], (p == P_PERC ? 0.5f : 0.7f) * (float)(5 - left) / 4.0f * s);
        }
        switch (mark) {                           /* (the phrase's changeover marked) */
        case 0: if (p != P_HATS) e->arr_dly_t[p] = fm_maxf(e->arr_dly_t[p], 0.8f * s); break;   /* a delay throw */
        case 1: if (p != P_PERC) e->arr_room_t[p] = fm_maxf(e->arr_room_t[p], 0.6f * s); break;   /* a reverb wash */
        case 2: e->arr_ent[p] = fm_maxf(e->arr_ent[p], 0.5f * s); break;   /* an ENTROPY flare */
        case 3: if (p >= P_PERC) e->arr_tone_t[p] = -0.3f * s; break;   /* a filter dip */
        case 4: if (p == (int)(P_PERC + (ph >> 4) % 2u) && s > 0.4f) e->arr_out[p] = 1; break;   /* the hats or perc out for a bar */
        default: break;
        }
    }
    /* the room's size and the delay's feedback (the whole kit's): bigger, longer echoes into and through a breakdown and a
     * build, on a wash or a throw; back for the drop */
    {
        float sz = 0, fb = 0;
        if (sec == AR_BREAK) { sz = 0.45f; fb = 0.35f; }
        else if (sec == AR_BUILD) { sz = 0.3f * r; fb = 0.25f * r; }
        else if (sec == AR_LIGHT) fb = 0.1f;
        if (ru > 0) { sz = fm_maxf(sz, 0.45f * ru); fb = fm_maxf(fb, 0.45f * ru); }
        if (mark == 1) sz = fm_maxf(sz, 0.35f);
        if (mark == 0) fb = fm_maxf(fb, 0.4f);
        float rv = g->genre == GENRE_DNB ? 0.5f : ae ? 0.5f : 1.0f;   /* (NEURO: half the reverb, the owner's: tight; the Autechre
                                                  * family too: Untilted's dry) */
        e->arr_size_t = sz * sg * rv; e->arr_fb_t = fb * sg;
        for (int p = 0; p < NPARTS; p++) if (e->arr_room_t[p] > 0) e->arr_room_t[p] *= rv;
        /* the reverb moving, not held (the owner: too much, not modulated enough): a breakdown breathing in and out over
         * two bars; a build, and the build-up to a breakdown, swelling through each bar and falling back at the next;
         * a wash, one bar, as it is */
        e->arr_lfo = (uint8_t)(sec == AR_BREAK ? 2 : (sec == AR_BUILD || ru > 0) ? 1 : 0);
    }
    /* (v1.17, the owner's) SWELL, FREEZE and CRUSH, off the keys, DRIFT's: its rises and turns. SWELL into the next
     * section's downbeat as it turns into a drop (always), or out of a breakdown or a build (2 in 3), from DRIFT's second
     * quarter; CRUSH grinding harder through a build's last two bars (a riser), FREEZE catching the moment a breakdown
     * begins and holding it as a wash its first two bars (not the Autechre family's: Untilted's dry), from its half way.
     * Never over the owner's own punch-ins: a key held plays instead */
    {
        float sp = arr_strength(g, P_PERC), sn = arr_strength(g, P_SNARE);
        uint32_t dh = arr_hash(e, 51u + bar), nb = (bar + 1u) * BAR;
        int k = (int32_t)(e->dpu_to[0] - bar * BAR) <= 0 ? 0 : 1;   /* (a free slot: the first, if its time is past) */
        if (sec == AR_BUILD && left == 2 && sn > 0 && (dh >> 4) % 100u < 75u) {
            e->dpu[k] = PU_CRUSH; e->dpu_from[k] = bar * BAR; e->dpu_to[k] = nb + BAR - TPB;   /* (to the last beat: SWELL's) */
            e->dcr_from = bar * BAR; e->dcr_len = 2u * BAR - TPB;
            k ^= 1;
        }
        if (last && sp > 0 && (nxt == AR_DROP || ((nxt == AR_FULL || nxt == AR_VARY) && (sec == AR_BREAK || sec == AR_BUILD) && (dh >> 12) % 3u != 0u))) {
            e->dpu[k] = PU_SWELL; e->dpu_from[k] = nb - TPB; e->dpu_to[k] = nb + 2u;   /* (let go as it lands: else it swells
                                                  * into the next beat too) */
        } else if (sec == AR_BREAK && pos == 0 && sn > 0 && !ae && (dh >> 20) % 100u < 65u) {
            e->dpu[k] = PU_FREEZE; e->dpu_from[k] = bar * BAR; e->dpu_to[k] = bar * BAR + (e->arr_len >= 4 ? 2u : 1u) * BAR - TPB / 2u;
        }
    }
    /* the section's last bar: a fill (always into a drop; at a FULL's or VARY's end, now and then), the whole bar at DRIFT's
     * top half, its last beat below; the end of each 8 bars in a long section, now and then a last beat's fill */
    if (!(e->fill_to > bar * BAR)) {
        if (last && (sec == AR_BUILD || ((sec == AR_FULL || sec == AR_VARY) && nxt != AR_BREAK && (arr_hash(e, 7 + bar) >> 20) % 100u < (uint32_t)(60.0f * D))))
            fill_start(e, D > 0.5f && sec == AR_BUILD ? bar * BAR : bar * BAR + 3u * TPB, (bar + 1u) * BAR);
        else if (!last && (pos + 1) % 8 == 0 && !to_break && sec != AR_BREAK && (arr_hash(e, 9 + bar) >> 20) % 100u < (uint32_t)(40.0f * D))
            fill_start(e, bar * BAR + 3u * TPB, (bar + 1u) * BAR);
    }
}

static void deal_step(Engine *e, int p, uint32_t s)
{
    Part *P = &e->P[p]; Groove *g = e->g; Pattern *pt = &P->pat;
    int len = pt->len; uint32_t tps = RATE_TICKS[pt->rate % NUM_RATES], t0 = s * tps;
    uint32_t bar = t0 / BAR; int on16 = t0 % 24u == 0, infill = 0;
    {   /* the fills by themselves: the last beat of every 8 bars (every 4, EVOLVE well up), now and then, decided as the bar
         * begins; then, in a fill, the groove's variation in place of the pattern */
        float Ef = (float)g->evolve * 0.01f;
        if (bar != e->arr_bar) { e->arr_bar = bar; arr_bar(e, bar); }   /* (DRIFT's arrangement: as each bar begins) */
        if (bar != e->afill_bar) {
            e->afill_bar = bar;
            if (g->evolve >= 30 && (bar % 8u == 7u || (Ef > 0.6f && bar % 4u == 3u))
                && evo_chance(e, evo_key(15, (int)(bar & 15u), 0, 3), 0.3f + 0.5f * Ef, evo_free(Ef))
                && !(e->fill_to > bar * BAR)) fill_start(e, bar * BAR + 3u * TPB, (bar + 1u) * BAR);
        }
        infill = t0 >= e->fill_from && t0 < e->fill_to;
        if (infill && e->fpat[p].len == len) pt = &e->fpat[p];
    }
    float E = (float)g->evolve * 0.01f; if (p <= P_SNARE) E = evo_ks(E);
    float A = (float)g->activity * 0.01f, L = (float)g->link * 0.01f, W = (float)g->warp * 0.01f, C = (float)g->chaos * 0.01f;
    int fill = bar % 4u == 3u;
    /* EVOLVE past 50: now and then a beat played from another beat of the pattern (reality), more as it rises */
    uint32_t spb = TPB / tps; if (!spb) spb = 1;
    if (t0 % TPB < tps) {
        int beat = (int)(t0 / TPB);
        if (beat != P->remap_beat) { P->remap_beat = beat; P->remap = p != P_KICK && E > 0.505f && rng_chance(&e->rng, (E - 0.5f) * 0.9f) ? (int)spb * (1 + rng_int(&e->rng, 3)) : 0; }
    }
    uint32_t sc = s;                              /* (the step it plays: SCRAMBLE held, another sixteenth's of the bar) */
    if (sq_on(e, PU_SCRAMBLE, t0)) {             /* (v1.17) SCRAMBLE: the bar's sixteenths played in a new order, each beat
                                                  * its own: two eighths from anywhere in the bar (now and then one sixteenth
                                                  * twice), the whole kit as one, as a break chopped. The sounds made anew:
                                                  * the groove's own steps, not a recording */
        uint32_t b0 = t0 / BAR, pos = t0 % BAR;
        if (e->scr_bar != b0) {
            e->scr_bar = b0;
            for (int j = 0; j < 8; j++) {
                int ei = j == 0 && rng_chance(&e->rng, 0.5f) ? 0 : rng_int(&e->rng, 8);
                int st = rng_chance(&e->rng, 0.2f);
                e->scr[2 * j] = (uint8_t)(2 * ei); e->scr[2 * j + 1] = (uint8_t)(st ? 2 * ei : 2 * ei + 1);
            }
        }
        int32_t d = (int32_t)(e->scr[(pos / 24u) & 15u] * 24u + pos % 24u) - (int32_t)pos;   /* (ticks to its source) */
        sc = (uint32_t)((int32_t)s + d / (int32_t)tps);
    }
    uint32_t sr = sc - P->s0;                     /* (its steps since its pattern began) */
    int ls = (int)((sr + (uint32_t)P->remap) % (uint32_t)len);
    uint32_t cyc = sr / (uint32_t)len;
    float fr = evo_free(E);                       /* (EVOLVE past 50: how much is left to chance) */
    {   /* EVOLVE: neighbouring sixteenths trading places now and then (a hit moved), more as it rises: from 10, a loop of
         * four passes at 50, free past it. Never the kick's: it holds the groove */
        float vp = p == P_KICK ? 0.0f : 0.3f * clamp01((E - 0.1f) / 0.4f) + 0.15f * clamp01((E - 0.5f) * 2.0f);
        int ls2 = ls ^ 1;
        if (vp > 0 && ls2 < len && evo_chance(e, evo_key(p, ls >> 1, cyc, 1), vp, fr)) ls = ls2;
    }
    const Step *st = &pt->s[ls];
    Step vst;
    if (e->arr_var[p] && !infill) {               /* (DRIFT: the section's variation, the same at this step every time round) */
        uint32_t vh = arr_hash(e, 1000u + (uint32_t)p * 64u + (uint32_t)ls), u = (vh >> 8) % 100u;
        vst = *st;
        if (vst.lvl < 60 && u < 10) { vst.lvl = 150; vst.vel = (uint8_t)(40 + (vh >> 16) % 25u); vst.ct = C_NONE; }   /* (an extra note) */
        else if (vst.lvl >= 60 && vst.lvl < 170 && u < 18) vst.lvl = 0;   /* (a weak hit left out) */
        else if (vst.lvl >= 170 && u < 15 && !vst.ct) { vst.ct = C_ACCENT; vst.ca = 18; }   /* (an accent) */
        st = &vst;
    }
    /* ACTIVITY: at 0 stripped back (each part's very strongest hits: the kick's, the snare's backbeat, a perc or hat or
     * two), more coming in as it rises, to a full but never frantic groove at 100 (what 40 was in v0.2); After Images
     * busier: busier */
    float act = 0.14f + A * 0.315f + ((float)g->p[p].density - 50.0f) * 0.006f + L * 0.3f * clamp01((e->ai_act - 4.0f) / 16.0f);
    float thr = 255.0f * (1.0f - clampf(act, 0.12f, 1.0f));
    /* what plays: by rank within the part's own pattern, so every generator thins alike. Its core always (its strongest
     * hits, about two a bar, the perc one), then the next strongest coming in as ACTIVITY rises: at 100 about a third
     * of the rest of the pattern's hits (DENSITY a little more or less, After Images busier more) */
    if (groove_cut(g, p, (t0 - e->loop0) / 24u)) return;   /* (v1.17, SPLICE's cuts: the whole kit silent for a sixteenth or
                                                  * an eighth, the same place each loop) */
    int plays = 0;
    if (st->lvl > 0) {
        /* each genre its cores (hits a bar) and how much more ACTIVITY brings in, at 100: IDM (what 40 was in v0.2,
         * measured); TECHNO (the kick's core its four on the floor, its pounding extras and the snare's ghosts in
         * reach); AMBIENT (sparser); LOFI (the hats' quarters their core, the eighths and pickups in reach) */
        static const float CORE[NUM_GENRES][NPARTS] = { { 2.0f, 2.0f, 1.0f, 2.0f }, { 4.0f, 2.0f, 1.0f, 2.0f }, { 1.0f, 1.0f, 1.0f, 2.0f }, { 2.0f, 2.0f, 1.0f, 4.0f },
                                                        { 2.0f, 2.0f, 1.0f, 4.0f }, { 2.0f, 2.0f, 1.0f, 4.0f }, { 2.5f, 2.5f, 1.0f, 4.0f } };   /* (SPLICE:
                                                  * the break's kicks and snares) */   /* (v1.7: FUTURA, NEURO: the
                                                  * kick's two, the backbeat, the hats' off-beats) */
        static const float FRAC[NUM_GENRES][NPARTS] = { { 0.25f, 0.12f, 0.6f, 0.68f }, { 0.6f, 0.45f, 0.6f, 0.68f }, { 0.2f, 0.15f, 0.5f, 0.55f }, { 0.35f, 0.35f, 0.5f, 0.6f },
                                                        { 0.6f, 0.4f, 0.5f, 0.6f }, { 0.6f, 0.35f, 0.55f, 0.65f }, { 0.55f, 0.6f, 0.6f, 0.7f } };   /* (the kick's
                                                  * extras in reach; SPLICE's ghosts and clicks the busiest) */
        int gn = part_genre(g, p);
        float spb16 = (float)BAR / (float)tps;   /* (its steps a bar) */
        int core_n = (int)((float)len * CORE[gn][p] / spb16 + 0.5f); if (core_n < 1) core_n = 1;
        int above = 0, hits = 0;
        for (int k = 0; k < len; k++) { if (pt->s[k].lvl > st->lvl) above++; if (pt->s[k].lvl >= 60) hits++; }
        float frac = clampf(A * FRAC[gn][p] + ((float)g->p[p].density - 50.0f) * 0.006f + L * 0.2f * clamp01((e->ai_act - 4.0f) / 16.0f) + e->arr_act[p], 0.0f, 1.0f);   /* (DRIFT:
                                                  * a section's extra notes, or fewer) */
        int allowed = core_n + (int)((float)(hits > core_n ? hits - core_n : 0) * frac + 0.5f);
        if (infill && (p == P_PERC || p == P_HATS)) {   /* (a fill: the perc and hats busier, more of their own pattern's
                                                         * steps, on the sixteenths, never rolled; or, ACTIVITY up, back
                                                         * to their core hits) */
            static const float MORE[NPARTS] = { 0, 0, 4.0f, 5.0f };   /* (a bar's worth more) */
            if (e->fill_add) allowed += (int)((float)len * MORE[p] / spb16 + 0.5f) + (hits > allowed ? (hits - allowed) / 2 : 0);
            else allowed = core_n < allowed ? core_n : allowed;
        }
        plays = above < allowed;
    }
    if (!on16 && A < 0.35f && rng_f(&e->rng) > A / 0.35f) plays = 0;   /* (low ACTIVITY: the 32nds and off-grid steps thinned) */
    int fill_new = 0;
    if (infill && e->fill_add && (p == P_PERC || p == P_HATS)) {   /* a fill that adds (ACTIVITY low): the perc and hats
                                                  * busier however sparse the groove. Every hit of their pattern plays,
                                                  * ghosts and 32nds too; and on the sixteenths it hasn't, some of their
                                                  * own: the hats a light run of sixteenths, the perc a 3-3-2 across each
                                                  * half bar. Never a roll, nothing speeding up */
        if (st->lvl > 0) plays = plays || rng_chance(&e->rng, on16 ? 0.55f : 0.2f);   /* (the 32nds and triplets now and then:
                                                  * busier, not frantic) */
        else if (on16 && tps <= 24u) {
            uint32_t k16 = (t0 / 24u) % 8u;
            if (p == P_HATS ? (k16 != 0 && rng_chance(&e->rng, 0.35f - 0.2f * A)) : (k16 == 3 || k16 == 6) && rng_chance(&e->rng, 0.6f - 0.3f * A)) {
                plays = 1; fill_new = 1;
            }
        }
    }
    if (p == P_KICK && ls == 0 && E < 0.9f && st->lvl >= 250) plays = 1;   /* (the one: always, till EVOLVE is right up) */
    int floor_k = p == P_KICK && part_genre(g, p) == GENRE_TECHNO && st->lvl >= 250 && !infill;   /* (TECHNO: the four on the floor) */
    if (floor_k) plays = 1;
    float vel = (float)st->vel / 127.0f, pitch = (float)st->pitch, off = 0;
    if (fill_new) vel = p == P_HATS ? 0.32f + 0.2f * rng_f(&e->rng) : 0.45f + 0.15f * rng_f(&e->rng);   /* (a fill's own: lighter
                                                  * than the pattern's, the hats ghostly) */
    int alt = st->alt, ratch = 1, rshape = 0, rspan = 1;
    int comp = st->ct && (int)(E * 100.0f + 0.5f) >= st->cu ? st->ct : C_NONE;
    if (p == P_KICK && (comp == C_NUDGE || comp == C_RATCHET || comp == C_PROB)) comp = C_NONE;   /* (the kick: the anchor. From EVOLVE
                                                    * only accents, ghosts and conditions: never pushed, rolled or dropped) */
    switch (comp) {
    case C_COND: { int ok = cond_ok(st->ca, cyc, fill); if (plays) plays = ok; else if (ok && st->lvl > 20) { plays = 1; vel = fm_maxf(vel * 0.8f, 0.35f); } break; }
    case C_PROB: if (plays) plays = evo_chance(e, evo_key(p, ls, cyc, 4), (float)st->ca * 0.01f, fr); break;
    case C_GHOST: if (!plays) { plays = 1; vel = (float)st->ca / 127.0f; } break;
    case C_RATCHET: ratch = st->ca & 15; rshape = st->ca >> 4 & 3; rspan = 1 + (st->ca >> 6); break;   /* (v1.16: a shape and a
                                                  * span, BRAINDANCE's Autechre rolls; the older ratchets' 2-4 read as before) */
    case C_NUDGE: off += (float)((int)st->ca - 128); break;
    case C_ALT: alt = !alt; break;
    case C_PITCH: pitch += (float)((int)st->ca - 128); break;
    case C_ACCENT: vel += (float)st->ca / 127.0f; break;
    default: break;
    }
    if (floor_k) plays = 1;                       /* (no condition takes a floor kick away) */
    /* LINK: the parts, and After Images, answering each other */
    if (p == P_KICK && e->ai_ground_new && L > 0) {
        e->ai_ground_new = 0;
        if (!plays && (float)st->lvl > thr * 0.35f && on16 && rng_chance(&e->rng, L)) { plays = 1; vel = 0.7f; }
        else if (plays) vel += 0.25f * L;
    }
    if (p == P_HATS && L > 0 && plays)
        for (int k = 0; k < 8; k++) if (e->kick_ticks[k] == t0 && t0) { if (L > 0.7f && rng_chance(&e->rng, L * 0.6f)) plays = 0; else vel *= 1.0f - 0.5f * L; break; }
    if (p == P_PERC && e->ai_light_new && L > 0 && on16) {
        e->ai_light_new = 0;
        if (rng_chance(&e->rng, L * 0.7f) && e->ai_light >= 0) {   /* LIGHT's melody answered, an eighth later, an octave up */
            if (e->arr_out[p]) return;
            HitP hp; make_hit(e, P_PERC, 0.35f, 0, 0, &hp, t0);
            hp.note = (float)(e->ai_light % 12 + 48) + (float)g->p[P_PERC].pitch;
            push_ev(P, t0, 48.0f, &hp, hit_pan(e, p), 0);
        }
    }
    if (p == P_KICK && infill && g->genre != GENRE_DNB) {   /* a fill: the kick on the bar's downbeat alone (whatever its pattern
                                                  * has there), the rest of it left to the perc and hats (NEURO's fills,
                                                  * v1.13, their own kick: each shape's) */
        plays = t0 % BAR == 0;
        if (plays && st->lvl == 0) vel = fm_maxf((float)pt->s[0].vel / 127.0f, 0.75f);
    }
    /* CHAOS: rolls, gaps and hits pushed off the grid, at random */
    if (plays && p != P_KICK && rng_chance(&e->rng, C * 0.25f)) { if (ratch <= 1) { int rr = 2 + rng_int(&e->rng, 3); ratch = part_genre(g, p) == GENRE_TECHNO ? 2 : rr; } }   /* (FLOORS,
                                                  * v1.12: CHAOS's rolls a quick flam of two at most, clean techno; the
                                                  * draw kept, so the rest plays as it did) */
    if (plays && (p == P_PERC || p == P_HATS) && e->arr_roll > 0 && ratch <= 1 && rng_chance(&e->rng, e->arr_roll * (p == P_HATS ? 0.3f : 0.15f))) {
        ratch = 4 + rng_int(&e->rng, 4); rshape = 1 + rng_int(&e->rng, 3); rspan = 2;   /* (v1.16, DRIFT in the Autechre family: a
                                                  * dissolve's rolls, and a build's) */
    }
    if (p == P_SNARE && e->arr_rush && t0 % BAR == 3u * TPB) {   /* (DRIFT's rush in SPLICE: the bar's last beat a roll of 8
                                                  * over it, speeding, louder as it goes) */
        plays = 1; vel = fm_maxf(vel, 0.62f); ratch = 8; rshape = 2; rspan = (int)(TPB / tps); if (rspan < 1) rspan = 1;
    }
    if (plays && p != P_KICK && rng_chance(&e->rng, C * 0.12f)) plays = 0;   /* (the kick: none of it; it holds the groove) */
    if (plays && p != P_KICK && rng_chance(&e->rng, C * 0.2f)) off += rng_chance(&e->rng, 0.5f) ? 12.0f : -12.0f;
    /* SWING (the groove's): the off sixteenths late. WARP, the humaniser: every hit's timing loosened and its
     * velocity varied, a player's lean (the snare a touch late, the hats a touch early); the kick held tighter */
    float sw = (float)g->swing * 0.0018f;
    if (t0 % 48u == 24u) off += sw * 48.0f; else if (t0 % 24u == 12u) off += sw * 24.0f;
    float hum = (rng_bi(&e->rng) + rng_bi(&e->rng)) * 0.5f;      /* (two dice: near the beat more often than far) */
    off += hum * W * (p == P_KICK ? 1.0f : 6.0f);
    if (p == P_SNARE) off += W * 2.5f;
    if (p == P_HATS) off -= W * 1.5f;
    vel *= 1.0f + rng_bi(&e->rng) * W * (p == P_KICK ? 0.15f : 0.35f);
    /* the velocity's shape: the bar's weight (the one strongest, then three, then two and four, the eighths, the
     * sixteenths softest; the kick leaning on it most), an accent every few sixteenths drifting across the bar, and a
     * slow wave over a few bars. All dealt by REC */
    {
        float B = (float)g->breathe * 0.01f;
        int pos = (int)((t0 % BAR) / 24u);
        float mw = t0 % 24u ? 0.45f : pos == 0 ? 1.0f : pos == 8 ? 0.9f : pos % 4 == 0 ? 0.8f : pos % 2 == 0 ? 0.66f : 0.55f;
        vel *= lerpf(1.0f, mw, B * (p == P_KICK ? 0.7f : 0.45f)) * (1.0f + 0.25f * B);
        if (g->accent) vel *= (t0 / 24u) % g->accent == 0 ? 1.0f + 0.2f * B : 1.0f - 0.08f * B;
        vel *= 1.0f + 0.14f * B * sine_c((float)(t0 % (BAR * 3u)) / (float)(BAR * 3u));   /* (three bars: against the fours) */
    }
    if (off < -(float)LOOK) off = -(float)LOOK;
    if (!plays) return;
    if (p == P_KICK) {
        /* the kick held firm, whatever ACTIVITY, LINK or a ghost adds: a few more hits a bar as ACTIVITY rises (2 to 4
         * in 16 sixteenths, beside the ones written strong), and no two on neighbouring sixteenths unless the pattern wrote both strong */
        if (bar != e->kick_bar) { e->kick_bar = bar; e->kick_in_bar = 0; }
        int cap = (part_genre(g, p) == GENRE_TECHNO ? 4 : part_genre(g, p) == GENRE_AMBIENT ? 1 : 2) + (int)(A * 2.0f + 0.5f), strong = st->lvl >= 200;
        if (!strong && (e->kick_in_bar >= cap || (e->kick_n && t0 - e->kick_last <= 24u && t0 != e->kick_last))) return;
        e->kick_in_bar++; e->kick_last = t0;
        e->kick_ticks[e->kick_n++ & 7] = t0;
    }
    if (e->arr_out[p]) return;                    /* (DRIFT: the part out for the section: a breakdown) */
    HitP hp; make_hit(e, p, vel, pitch, alt, &hp, t0);
    if (infill && e->fill_add && (p == P_PERC || p == P_HATS)) hp.decay *= 0.4f;   /* (a fill that adds: the perc and hats
                                                  * short, a staccato burst, not long hits piling up: at MOOD 0 they rang
                                                  * on into each other, three voices each, too much for the FM-1) */
    float pan = hit_pan(e, p);
    if (rshape) {                                 /* (v1.16) a written roll, Untilted's: its hits over rspan steps, even, speeding up
                                                  * (the gaps closing, louder as it goes) or slowing like a bouncing ball (the
                                                  * gaps opening, each hit softer); each hit short */
        if (ratch > 8) ratch = 8;
        float T = (float)tps * (float)rspan;
        for (int k = 0; k < ratch; k++) {
            float u = (float)k / (float)ratch, q = ratch > 1 ? (float)k / (float)(ratch - 1) : 0.0f;
            float at = rshape == 2 ? 1.0f - fm_powf(1.0f - u, 1.7f) : rshape == 3 ? fm_powf(u, 1.7f) : u;
            float vv = rshape == 2 ? 0.55f + 0.45f * q : rshape == 3 ? fm_powf(0.8f, (float)k) : 1.0f - 0.35f * q;
            HitP h2 = hp; h2.vel = clamp01(hp.vel * vv); h2.decay *= 0.7f;
            if (k) h2.seed = rng_u32(&e->rng);
            push_ev(P, t0, off + T * at, &h2, pan, alt);
        }
        return;
    }
    if (comp == C_RATCHET && !rshape && rspan > 1) {   /* (v1.17, LP5's) a flam: 2 a grace note just before, 3 a double just
                                                  * after, 4 a drag (two graces); three ticks apart (about 12 ms at 150) */
        static const float FT[3][3] = { { -3.0f, 0.0f, 0.0f }, { 0.0f, 3.0f, 0.0f }, { -6.0f, -3.0f, 0.0f } }, FV[3][3] = { { 0.5f, 1.0f, 0.0f }, { 1.0f, 0.7f, 0.0f }, { 0.38f, 0.5f, 1.0f } };
        int fk = ratch <= 2 ? 0 : ratch == 3 ? 1 : 2, fn = fk == 2 ? 3 : 2;
        for (int k = 0; k < fn; k++) {
            HitP h2 = hp; h2.vel = clamp01(hp.vel * FV[fk][k]);
            if (FV[fk][k] < 1.0f) { h2.decay *= 0.7f; h2.seed = rng_u32(&e->rng); }
            push_ev(P, t0, fm_maxf(off + FT[fk][k], -(float)LOOK), &h2, pan, alt);
        }
        return;
    }
    if (ratch > 4) ratch = 4;
    for (int k = 0; k < ratch; k++) {
        HitP h2 = hp; h2.vel = clamp01(hp.vel * fm_powf(0.82f, (float)k));
        if (k) h2.seed = rng_u32(&e->rng);
        push_ev(P, t0, off + (float)tps * (float)k / (float)ratch, &h2, pan, alt);
    }
}

/* ------------------------------------------------------------------ a block: control */
static void bar_turned(Engine *e, uint32_t bar)
{
    Groove *g = e->g;
    float E = (float)g->evolve * 0.01f;
    /* EVOLVE past 50: the patterns rewrite themselves, a step at a time (SAVE keeps how far): free-flowing, never
     * coming back; just past 50 one every eight bars or so, at full every bar */
    if (E > 0.505f && rng_chance(&e->rng, 0.12f + 0.88f * clamp01((E - 0.5f) * 2.0f))) {
        int p = rng_chance(&e->rng, 0.3f) && evo_ks(E) > 0.505f ? P_SNARE : P_PERC + rng_int(&e->rng, 2);   /* (never the kick: it holds
                                                  * the groove; the snare only past 75) */
        PartP *q = &g->p[p];
        if (q->muts < 999u) { pattern_mutate(&e->P[p].pat, g, p, q->muts); q->muts++; e->P[p].sig = sig_of(g, p); e->mutated++; }
    }
    (void)bar;
}

static void midi_hit(Engine *e, int p, const Ev *v)
{
    if (!e->midi || !e->midi_on) return;
    static const uint8_t NOTE[NPARTS][2] = { { 36, 35 }, { 38, 40 }, { 0, 0 }, { 42, 46 } };
    int note = p == P_PERC ? clampi((int)(v->hp.note + 0.5f), 0, 127) : NOTE[p][v->alt ? 1 : 0];
    if (e->off_left[p]) e->midi(0x08u | (0x80u | e->midi_ch) << 8 | (uint32_t)e->off_note[p] << 16);
    e->midi(0x09u | (0x90u | e->midi_ch) << 8 | (uint32_t)note << 16 | (uint32_t)clampi((int)(v->hp.vel * 127.0f), 1, 127) << 24);
    e->off_note[p] = (uint8_t)note; e->off_left[p] = 12;   /* (its note-off ~70 ms on) */
}

/* the waiting groove in, at tick at (a bar line): REC's carrying the macros and MOTION as they are now; each part's
 * pattern written anew and begun at its first step on or after it; the fills begun afresh */
static void groove_switch(Engine *e, uint32_t at)
{
    Groove *g = e->g;
    if (e->pend_carry) {
        e->pend.mood = g->mood; e->pend.activity = g->activity; e->pend.evolve = g->evolve; e->pend.drift = g->drift;
        e->pend.link = g->link; e->pend.warp = g->warp; e->pend.flow = g->flow; e->pend.chaos = g->chaos;
    }
    *g = e->pend;
    for (int p = 0; p < NPARTS; p++) {
        Part *P = &e->P[p];
        pattern_make(&P->pat, g, p); P->sig = sig_of(g, p);
        uint32_t tps = RATE_TICKS[P->pat.rate % NUM_RATES];
        P->step = P->s0 = (at + tps - 1u) / tps; P->remap = 0;
    }
    e->loop0 = at; e->fill_from = e->fill_to = 0;
    e->arr_on = 0; e->dpu[0] = e->dpu[1] = 0; for (int p = 0; p < NPARTS; p++) { e->arr_var[p] = 0; e->arr_rate[p] = 255; }   /* (DRIFT: a new groove, its arrangement anew) */
    e->pend_on = 0; e->swaps++;
}

void engine_block_begin(Engine *e, int nsub)
{
    Groove *g = e->g;
    int n = nsub * BLK; if (n > BLKN) n = BLKN;
    e->nblk = n;
    float bpm = e->ext_bpm > 20.0f ? e->ext_bpm : (float)(g->tempo + 40);
    e->bpm = bpm;
    float r = bpm * ((float)TPB / 60.0f) / SR;
    if (e->beat_adj != 0.0f) {                   /* following a clock: our beat walked onto the leader's, a little a block */
        float take = clampf(e->beat_adj * 0.08f, -0.05f, 0.05f);
        e->beat_adj -= take; r += take * (float)TPB / (float)n;
        if (r < 0.0005f) r = 0.0005f;
    }
    e->rate = r;
    if (e->shed != e->shed_seen) { e->shed_seen = e->shed; e->gov = fm_maxf(0.3f, e->gov * 0.8f); }
    if (e->sync_req) {
        e->sync_req = 0; e->tick = 0; e->frac = 0; e->clk_tick = 0; e->last_bar = 0; e->fill_from = e->fill_to = 0; e->afill_bar = 0xFFFFFFFFu;
        e->arr_bar = 0xFFFFFFFFu; e->arr_on = 0;   /* (DRIFT: its arrangement from the top) */
        e->sq_pu = 0; e->dpu[0] = e->dpu[1] = 0;   /* (v1.17: SCRAMBLE's and SWAP's span, DRIFT's punch-ins, forgotten: the ticks
                                                  * start again) */
        for (int p = 0; p < NPARTS; p++) e->arr_rate[p] = 255;
        for (int p = 0; p < NPARTS; p++) { e->P[p].step = 0; e->P[p].s0 = 0; e->P[p].nq = 0; e->P[p].remap = 0; }
        e->loop0 = 0;
    }
    if (e->pend_on && !e->playing) groove_switch(e, e->tick);   /* (stopped: at once) */
    for (int p = 0; p < NPARTS; p++) {           /* a pattern's settings changed (a knob, REC, a saved groove): written anew */
        Part *P = &e->P[p];
        uint32_t sg = sig_of(g, p);
        if (sg != P->sig) {
            uint32_t old_tps = RATE_TICKS[P->pat.rate % NUM_RATES];
            pattern_make(&P->pat, g, p); P->sig = sg;
            uint32_t tps = RATE_TICKS[P->pat.rate % NUM_RATES];
            if (tps != old_tps) { P->step = (e->tick + LOOK + tps - 1u) / tps; P->s0 = (e->loop0 + tps - 1u) / tps; }   /* (a new rate:
                                                  * stepping on from here, counted from where the groove began) */
        }
        {   /* (v1.16) DRIFT's regrouping in the Autechre family: a part's rate for the section, then back as set; stepping on
             * from here, counted from where the groove began, as a knob turned */
            uint8_t want = e->arr_rate[p] != 255 ? e->arr_rate[p] : g->p[p].rate;
            if (P->pat.rate != want && want < NUM_RATES) {
                P->pat.rate = want; uint32_t tps = RATE_TICKS[want];
                P->step = (e->tick + LOOK + tps - 1u) / tps; P->s0 = (e->loop0 + tps - 1u) / tps;
            }
        }
        P->nat = 0;
    }
    /* the keys' hits: now */
    while (e->kq_r != e->kq_w) {
        uint32_t k = e->kq[e->kq_r & 15u]; e->kq_r++;
        int p = (int)(k & 3u); HitP hp; make_hit(e, p, (float)(k >> 8 & 127u) / 127.0f, 0, (int)(k >> 16 & 1u), &hp, e->tick);
        push_ev(&e->P[p], e->tick, e->frac, &hp, hit_pan(e, p), (int)(k >> 16 & 1u));
    }
    /* FLOW: the parts' colours wandering, slowly */
    float dt = (float)n / SR, F = (float)g->flow * 0.01f;
    for (int p = 0; p < NPARTS; p++) {
        Part *P = &e->P[p];
        P->fw_v = drift_step(&P->fw, &e->rng, dt) * F * 0.25f;
        P->fe_v = drift_step(&P->fe, &e->rng, dt) * F * 0.3f;
        P->fb_v = drift_step(&P->fb, &e->rng, dt) * F * 0.2f;
        P->fr_v = drift_step(&P->fr, &P->srng, dt) * F * 0.5f;   /* (v1.8: the sends, at FLOW 100 half again either way) */
        P->fd_v = drift_step(&P->fd, &P->srng, dt) * F * 0.5f;
    }
    {   /* DRIFT: the sections' filters and sends glided to their targets over about a beat (the tone itself glided per
         * sample further on, the sends per sample) */
        float ka = 1.0f - fm_expf(-dt * fm_maxf(e->bpm, 30.0f) / 60.0f);
        float rm = 1.0f;                          /* (the reverb's movement: arr_lfo) */
        float b4 = e->beat * 0.25f, b8 = e->beat * 0.125f;
        if (e->arr_on && e->arr_lfo == 1) rm = 0.1f + 0.9f * (b4 - fm_floorf(b4));
        else if (e->arr_on && e->arr_lfo == 2) rm = 0.15f + 0.85f * (0.5f - 0.5f * fm_cosf((b8 - fm_floorf(b8)) * 6.2831853f));
        for (int p = 0; p < NPARTS; p++) {
            e->arr_tone[p] += (e->arr_tone_t[p] - e->arr_tone[p]) * ka; if (fm_fabsf(e->arr_tone[p]) < 1e-4f && e->arr_tone_t[p] == 0) e->arr_tone[p] = 0;
            e->arr_room[p] += ((e->arr_room_t[p] > 0 ? e->arr_room_t[p] * rm : e->arr_room_t[p]) - e->arr_room[p]) * ka;
            e->arr_dly[p] += (e->arr_dly_t[p] - e->arr_dly[p]) * ka;
        }
        e->arr_size += (e->arr_size_t * rm - e->arr_size) * ka * 0.5f; e->arr_fb += (e->arr_fb_t - e->arr_fb) * ka;   /* (the room's size
                                                  * over about two beats) */
    }
    e->ai_act *= fm_expf(-dt / 1.5f);
    for (int p = 0; p < NPARTS; p++) if (e->off_left[p] && --e->off_left[p] == 0 && e->midi) e->midi(0x08u | (0x80u | e->midi_ch) << 8 | (uint32_t)e->off_note[p] << 16);
    float span = r * (float)n, endf = e->frac + span;
    uint32_t end = e->tick + (uint32_t)endf;      /* (the block's last tick, whole) */
    if (e->playing && e->fill_want) {           /* the FILL key: the groove's variation from the next beat, for a bar; held,
                                                  * for as long as it's held */
        uint32_t nb = (e->tick / TPB + 1u) * TPB;
        if (nb != e->mfill_last && nb <= end + (uint32_t)LOOK + 1u) {
            e->mfill_last = nb;
            if (e->fill_to > nb && e->fill_from <= nb) { if (e->fill_to < nb + TPB) e->fill_to = nb + TPB; }   /* (still held: on) */
            else fill_start(e, nb, nb + BAR);
        }
    }
    if (e->playing) {
        /* the bars turning */
        while (e->last_bar * BAR + BAR <= end) { e->last_bar++; bar_turned(e, e->last_bar); }
        /* a groove waiting for the loop's end, and the end in reach: the old one dealt up to it, then the new from its
         * first steps (no hit of the old one's after it, none of the new one's before) */
        if (e->pend_on && (int32_t)(e->pend_at - (uint32_t)LOOK - end) <= 0) {
            for (int p = 0; p < NPARTS; p++) {
                Part *P = &e->P[p]; uint32_t tps = RATE_TICKS[P->pat.rate % NUM_RATES];
                int guard = 0;
                while ((int32_t)(P->step * tps - e->pend_at) < 0 && guard++ < 16) deal_step(e, p, P->step++);
            }
            groove_switch(e, e->pend_at);
        }
        /* the steps: each part dealt one ahead of time */
        for (int p = 0; p < NPARTS; p++) {
            Part *P = &e->P[p]; uint32_t tps = RATE_TICKS[P->pat.rate % NUM_RATES];
            int guard = 0;
            while ((int32_t)(P->step * tps - (uint32_t)LOOK - end) <= 0 && guard++ < 16) deal_step(e, p, P->step++);
        }
        /* MIDI clock out: 24 a beat (every 4 ticks) */
        if (e->midi && e->midi_clock) {
            int guard = 0;
            while ((int32_t)(e->clk_tick - end) <= 0 && guard++ < 32) { e->midi(0x0Fu | 0xF8u << 8); e->clk_tick += 4u; }
        }
    }
    /* the hits due this block: each at its sample */
    for (int p = 0; p < NPARTS; p++) {
        Part *P = &e->P[p];
        for (int i = 1; i < P->nq; i++) {        /* in time order (a nudge or a roll can put one before another) */
            Ev v = P->q[i]; int j = i;
            while (j > 0 && ((int32_t)(P->q[j - 1].tick - v.tick) > 0 || (P->q[j - 1].tick == v.tick && P->q[j - 1].sub > v.sub))) { P->q[j] = P->q[j - 1]; j--; }
            P->q[j] = v;
        }
        int k = 0;
        for (; k < P->nq; k++) {
            float at = ((float)(int32_t)(P->q[k].tick - e->tick) + P->q[k].sub - e->frac) / r;
            if (at >= (float)n) break;
            P->at[k] = (int16_t)clampi((int)at, 0, n - 1);
            if (e->mute[p]) continue;            /* (muted: not played, start_voice passes it by) */
            midi_hit(e, p, &P->q[k]);
#ifdef ER_HITLOG
            { extern void er_hitlog(int p, uint32_t tick); er_hitlog(p, P->q[k].tick); }   /* (the renderer's switch test) */
#endif
            UiHit u; u.part = (uint8_t)p; u.vel = (uint8_t)clampi((int)(P->q[k].hp.vel * 127.0f), 1, 127); u.alt = P->q[k].alt;
            u.dur = (uint8_t)clampi((int)(P->q[k].hp.decay * (p == P_HATS ? 1.0f : p == P_PERC ? 4.0f : 2.5f)), 1, 30);
            e->uiq[e->uiq_head % UI_Q] = u; e->uiq_head++;
            e->events[p]++;
        }
        P->nat = (uint8_t)k;
    }
    e->tick += (uint32_t)endf; e->frac = endf - fm_floorf(endf);
    e->beat = (float)(e->tick % ((uint32_t)TPB * 4096u)) / (float)TPB + e->frac / (float)TPB;
}

/* ------------------------------------------------------------------ a block: a part's voices */
static void start_voice(Engine *e, Part *P, int p, const Ev *v)
{
    int sounding = 0, free_v = -1, quiet = -1; float ql = 1e9f;
    if (e->mute[p]) return;                      /* (muted: HOME held + its white key) */
    static const int CAP[NPARTS] = { 2, 3, 3, 3 };   /* (at most this many ringing at once: the oldest faintest let go) */
    int cap = e->gov < 0.45f ? 1 : e->gov < 0.6f ? 1 + (p != P_KICK) : e->gov < 0.85f ? 2 + (p == P_SNARE) : CAP[p];   /* (the load guard:
                                                  * fewer voices as it falls; at its deepest, one a part, a new hit
                                                  * ending the last, as most drum machines) */
    if ((p == P_PERC || p == P_HATS) && e->fill_add && e->tick >= e->fill_from && e->tick < e->fill_to && cap > 2) cap = 2;   /* (a fill
                                                  * that adds: its run of short hits two at a time, not piling up) */
    for (int i = 0; i < NV; i++) {
        Hit *h = &P->v[i];
        if (!h->on) { if (free_v < 0) free_v = i; continue; }
        if (p == P_KICK) hit_choke(h);                                /* a kick ends the last: no mud */
        if (p == P_HATS && !v->alt && P->valt[i]) hit_choke(h);       /* a closed hat chokes the open one */
        if (h->killk > 0) continue;
        sounding++;
        float l = hit_level(h); if (l < ql) { ql = l; quiet = i; }
    }
    if (sounding >= cap && quiet >= 0) hit_choke(&P->v[quiet]);
    if (free_v < 0) {                            /* all busy, some fading: the faintest of those (all but out) */
        float k = 2.0f;
        for (int i = 0; i < NV; i++) if (P->v[i].killk > 0 && P->v[i].kill < k) { k = P->v[i].kill; free_v = i; }
        if (free_v < 0) return;
    }
    hit_start(&P->v[free_v], &v->hp);
    P->vl[free_v] = fm_cosf(v->pan * PI_F * 0.5f) * 1.41f; P->vr[free_v] = fm_sinf(v->pan * PI_F * 0.5f) * 1.41f;
    P->valt[free_v] = v->alt;
    (void)e;
}

void engine_block_part(Engine *e, int p)
{
    Part *P = &e->P[p]; const PartP *q = &e->g->p[p];
    int n = e->nblk;
    uint32_t c0 = e->clock ? e->clock() : 0;
    static float tmp_s[NPARTS][BLKN];            /* (one a part: two cores may render two parts at once) */
    float *tmp = tmp_s[p];
    memset(P->bus, 0, sizeof P->bus);
    int ev = 0, at = 0;
    while (at < n) {
        int until = ev < P->nat ? P->at[ev] : n;
        if (until < at) until = at;
        if (until > at) {
            for (int i = 0; i < NV; i++) {
                Hit *h = &P->v[i]; if (!h->on) continue;
                memset(tmp + at, 0, sizeof(float) * (unsigned)(until - at));
                hit_render(h, tmp + at, until - at);
                float gl = P->vl[i], gr = P->vr[i];
                for (int j = at; j < until; j++) { P->bus[0][j] += tmp[j] * gl; P->bus[1][j] += tmp[j] * gr; }
            }
            at = until;
        }
        while (ev < P->nat && P->at[ev] <= at) start_voice(e, P, p, &P->q[ev++]);
        if (ev >= P->nat && at >= n) break;
    }
    while (ev < P->nat) start_voice(e, P, p, &P->q[ev++]);   /* (none left over; but never dropped) */
    if (P->nat) {                                /* (the ones played, out: no memmove on the FM-1's library) */
        for (int i = P->nat; i < P->nq; i++) P->q[i - P->nat] = P->q[i];
        P->nq -= P->nat; P->nat = 0;
    }
    /* TONE (the DJ filter), the level, DRIFT's presence: every sample glided */
    float tone_t = clamp01((float)q->tone * 0.01f + P->tone_rnd + e->arr_tone[p]), lv = (float)q->level * 0.01f, gain_t = e->mute[p] ? 0.0f : lv * fm_sqrtf(lv) * 1.15f;
    float kt = glide_k(P->tone_rnd != 0 ? 0.006f : 0.03f), kg = glide_k(0.02f), kp = glide_k(60.0f / fm_maxf(e->bpm, 30.0f));
    float pk = 0;
    {   /* a silent part (no voice, its filters died away): nothing to filter, its glides simply arrive */
        int any = 0; for (int i = 0; i < NV; i++) any |= P->v[i].on;
        float st = 0; for (int c = 0; c < 2; c++) st += fm_fabsf(P->lp[c].ic1) + fm_fabsf(P->lp[c].ic2) + fm_fabsf(P->hp[c].ic1) + fm_fabsf(P->hp[c].ic2) + fm_fabsf(P->floor[c].ic1) + fm_fabsf(P->floor[c].ic2);
        if (!any && st < 1e-6f) {
            for (int c = 0; c < 2; c++) { P->lp[c].ic1 = P->lp[c].ic2 = P->hp[c].ic1 = P->hp[c].ic2 = P->floor[c].ic1 = P->floor[c].ic2 = 0; }
            P->gain = gain_t; P->present += (P->present_t - P->present) * fm_minf(1.0f, kp * (float)n);
            if (fm_fabsf(tone_t - P->tone_now) > 0.0005f) { P->tone_now = tone_t; tone_set(P, P->tone_now); }
            P->meter *= 0.92f; e->meter[p] = P->meter;
            if (e->clock) e->cost[p] = (float)(e->clock() - c0);
            return;
        }
    }
    for (int i = 0; i < n; i++) {
        if ((P->tone_cnt++ & 7) == 0 && fm_fabsf(tone_t - P->tone_now) > 0.0005f) { P->tone_now += (tone_t - P->tone_now) * fm_minf(1.0f, kt * 8.0f); tone_set(P, P->tone_now); }
        P->gain += (gain_t - P->gain) * kg; P->present += (P->present_t - P->present) * kp;
        if (gain_t == 0.0f && P->gain < 1e-5f) P->gain = 0;   /* (muted: snapped to nothing, never left to creep denormal) */
        float g = P->gain * P->present;
        int use_lp = P->tone_now < 0.495f, use_hp = P->tone_now > 0.505f;   /* (one side at a time, none at 12 o'clock (open);
                                                    * the other held ready, its state the sound itself) */
        for (int c = 0; c < 2; c++) {
            float x = P->bus[c][i];
            if (use_lp) x = svf_lp(&P->lp[c], x); else { P->lp[c].ic1 = 0; P->lp[c].ic2 = x; }   /* (its state: the sound itself) */
            if (use_hp) x = svf_hp(&P->hp[c], x); else { P->hp[c].ic1 = 0; P->hp[c].ic2 = 0; }
            if (p != P_KICK) x = svf_hp(&P->floor[c], x);
            P->bus[c][i] = x * g;
        }
        float a = fm_fabsf(P->bus[0][i]) + fm_fabsf(P->bus[1][i]); if (a > pk) pk = a;
    }
    P->meter += (fm_minf(1.0f, pk) - P->meter) * (pk > P->meter ? 0.6f : 0.08f);
    e->meter[p] = P->meter;
    if (e->clock) e->cost[p] = (float)(e->clock() - c0);
}

/* ------------------------------------------------------------------ the reverb, beside the parts (the second core)
 * The last block's sends (a block late: 6 ms, part of the room's own pre-delay). Silent (nothing sent, its tail gone
 * below hearing) it rests: no work at all */
#define RV_AA_K 0.45f                    /* (a one-pole at ~4.4 kHz: in, before the room's quarter rate; out, after it) */
ER_RAM static void rv_core(Engine *e, int n);
static void (*volatile rv_core_far)(Engine *, int) = rv_core;   /* (through a pointer: RAM code is out of a direct call's
                                                  * reach from the flash) */
void engine_block_reverb(Engine *e)
{
    int n = e->nblk;
    uint32_t c0 = e->clock ? e->clock() : 0;
    if (!e->rv_fed && e->rv_quiet > 8) {
        if (e->rv_quiet == 9) { memset(e->rv_out, 0, sizeof e->rv_out); e->rv_last[0] = e->rv_last[1] = e->rv_aa[0] = e->rv_aa[1] = e->rv_sm[0] = e->rv_sm[1] = 0; e->rv_quiet++; }
        e->rv_cost = 0;
        return;
    }
    (*rv_core_far)(e, n);
    float mx = 0; for (int i = 0; i < n; i++) mx = fm_maxf(mx, fm_fabsf(e->rv_out[0][i]) + fm_fabsf(e->rv_out[1][i]));
    if (e->rv_fed || mx > 2e-5f) e->rv_quiet = 0; else if (e->rv_quiet < 9) e->rv_quiet++;
    if (e->clock) e->rv_cost = (float)(e->clock() - c0);
}

/* the room's work, from RAM on the FM-1 (fx.h ER_RAM): at half the rate, each pair of samples in averaged, each one out
 * followed by the halfway point to the next (half a sample late, unheard in a room) */
ER_RAM static void rv_core(Engine *e, int n)
{
    {
        int h = n / RV_DIV;
        for (int c = 0; c < 2; c++) {             /* in: dulled (so nothing above its top folds back down), each few averaged */
            const float *x = e->rv_in[c]; float z = e->rv_aa[c];
            for (int k = 0; k < h; k++) {
                float acc = 0;
                for (int j = 0; j < RV_DIV; j++) { z += RV_AA_K * (x[RV_DIV * k + j] - z); acc += z; }
                e->rv_h[c][k] = acc * (1.0f / RV_DIV);
            }
            e->rv_aa[c] = (z < 1e-20f && z > -1e-20f) ? 0.0f : z;   /* (written out: no calls from RAM, fx.c reverb_run) */
        }
        reverb_run(&e->rv, e->rv_h[0], e->rv_h[1], e->rv_h[2], e->rv_h[3], h);
        for (int c = 0; c < 2; c++) {             /* out: slid from each to the next, smoothed */
            float prev = e->rv_last[c], z = e->rv_sm[c]; const float *y = e->rv_h[2 + c]; float *o = e->rv_out[c];
            for (int k = 0; k < h; k++) {
                float d = (y[k] - prev) * (1.0f / RV_DIV);
                for (int j = 0; j < RV_DIV; j++) { prev += d; z += RV_AA_K * (prev - z); o[RV_DIV * k + j] = z; }
                prev = y[k];
            }
            e->rv_last[c] = prev; e->rv_sm[c] = (z < 1e-20f && z > -1e-20f) ? 0.0f : z;
        }
    }
}

/* ------------------------------------------------------------------ a block: the bus */
static float dly_samples(const Engine *e, int idx)
{
    float s = (float)DTIME_TICKS[idx % NUM_DTIMES] / e->rate;
    while (s > (float)(DLY_BUF - 64)) s *= 0.5f;   /* (longer than its line: half as long) */
    return s < 4.0f ? 4.0f : s;
}

static inline float dl_read(const int16_t *b, int w, float d)   /* (d in the sample rate's samples; the line at DL_DIV's) */
{
    float rp = (float)w - d * (1.0f / DL_DIV); while (rp < 0) rp += (float)DLY_H;
    int i0 = (int)rp; float fr = rp - (float)i0; if (i0 >= DLY_H) i0 -= DLY_H;
    int i1 = i0 + 1; if (i1 >= DLY_H) i1 = 0;
    return from16(b[i0]) + (from16(b[i1]) - from16(b[i0])) * fr;
}

static float grain_rate(Engine *e)            /* a grain's speed: mostly as it was, some an octave down or up */
{
    float x = rng_f(&e->rng);
    return x < 0.6f ? 1.0f : x < 0.75f ? 0.5f : x < 0.9f ? 2.0f : 1.03f;
}

/* the punch-ins' memory: the loudest point of a stretch of it (every fourth sample: enough to find a hit) */
static float pb_peak(const Engine *e, int start, int len)
{
    float m = 0;
    for (int k = 0; k < len; k += 4) {
        int i = (start + k) % PUNCH_BUF; if (i < 0) i += PUNCH_BUF;
        float v = fm_fabsf(from16(e->pb[0][i])) + fm_fabsf(from16(e->pb[1][i]));
        if (v > m) m = v;
    }
    return m;
}
/* a loop's slice with nothing in it (pressed between the hits: a sixteenth of a staccato kit can be silence): the
 * nearest one before it on the same grid with a hit, whole slices back so it stays in time. first: the slice's first
 * sample; returns the one to play */
static int slice_with_a_hit(const Engine *e, int first, int len)
{
    if (len < 64) return first;
    float here = pb_peak(e, first, len), best = here; int at = first;
    for (int j = 1; ; j++) {
        int st = first - j * len, back = e->pw - st; while (back < 0) back += PUNCH_BUF;
        if (back + 256 > PUNCH_BUF || back < len) break;   /* (older than the memory keeps) */
        float pk = pb_peak(e, st, len);
        if (pk > best * 1.5f) { best = pk; at = st; }
    }
    return here < 0.3f * best ? at : first;     /* (it had a hit of its own: kept) */
}
/* nothing in it: its loudest point under a quarter of the groove's recent loudest (a hit's faint tail is still nothing) */
static int slice_quiet(const Engine *e, int start, int len) { return pb_peak(e, start, len) < fm_maxf(0.25f * e->pk_run, 0.01f); }

/* the live chopper's sample: act 0 the groove as it plays, 1 the last len before the step repeated, 2 the last len
 * backwards; s0 the step's first sample in the memory, ph how far into the step. Each pass faded at its ends (1 ms) */
enum { CH_LIVE, CH_REP, CH_REV };
static inline float pr_sample(const Engine *e, int act, int s0, int len, float ph, int c, float live)   /* (REVERSE on one
                                                  * part: as ch_sample, from that part's own memory) */
{
    if (act == CH_LIVE || len < 64) return live;
    int k = (int)ph % len, i = s0 - 1 - k;
    while (i < 0) i += PUNCH_BUF;
    float w = fm_minf(1.0f, fm_minf((float)k, (float)(len - k)) / 44.0f);
    return from16(e->prb[c][i % PUNCH_BUF]) * w;
}

static inline float ch_sample(const Engine *e, int act, int s0, int len, float ph, int c, float live, float kf, float kl)
{   /* (kf, kl: GLITCH NO KICK, the kick's side of the memory taken out, the live kick added; 0, 0 otherwise) */
    if (act == CH_LIVE || len < 64) return live;
    int k = (int)ph % len, i = act == CH_REP ? s0 - len + k : s0 - 1 - k;
    while (i < 0) i += PUNCH_BUF;
    float w = fm_minf(1.0f, fm_minf((float)k, (float)(len - k)) / 44.0f);
    i %= PUNCH_BUF;
    return (from16(e->pb[c][i]) - (kf > 0 ? 2.0f * from16(e->kmb[i]) * kf : 0.0f)) * w + kl;
}

/* COMP's distortions (v1.19): a how hard (COMP AMOUNT), after the kick's pumping; x in, d out. DRIVE: warm and lopsided
 * (even harmonics), into fuzz. FOLD: a sine wavefolder, folding over again and again. MANGLE: broken hardware: half
 * rectified, decimated, clipped hard. Each one's top eased, its offset taken out */
static inline void dist_run(Engine *e, float a, float x0, float x1, float *d)
{
    float x[2] = { x0, x1 }, lk = 0.55f;
    if (e->cd_t == CT_MANGLE) { lk = 0.7f; if (++e->cd_n >= 1 + (int)(a * 7.0f)) e->cd_n = 0; }
    for (int c = 0; c < 2; c++) {
        float v;
        if (e->cd_t == CT_DRIVE) {
            float u = x[c] * (2.0f + 38.0f * a * a), b = 0.35f;   /* (b: lopsided) */
            v = (soft_clip(u + b) - b / (1.0f + b)) * (0.8f - 0.25f * a);
        } else if (e->cd_t == CT_FOLD) {
            float t = x[c] * (0.4f + 3.4f * a); t -= fm_floorf(t);
            v = sine_c(t) * 0.5f;
        } else {
            if (e->cd_n == 0) {
                float u = x[c] * (1.5f + 8.0f * a), r = u < 0 ? -u * 0.8f : u;
                e->cd_h[c] = clampf(u + (r - u) * clamp01(0.3f + a), -0.6f, 0.6f);
            }
            v = e->cd_h[c];
        }
        e->cd_lp[c] += (v - e->cd_lp[c]) * lk; v = e->cd_lp[c];
        e->cd_dc[c] += (v - e->cd_dc[c]) * 0.004f; d[c] = v - e->cd_dc[c];   /* (its offset out, below ~28 Hz) */
    }
}

static inline float *c_fold_lp(Engine *e) { return &e->cr_g; }   /* (FOLD's smoothing, in ERROR's gate's place: one plays at
                                                  * a time; cr_g, cr_gt side by side) */

static void swap_deal(Engine *e)                 /* (v1.17) SWAP: four engines, one a part, each from that part's own, new each
                                                  * press */
{
    for (int p = 0; p < NPARTS; p++) {
        int n = 0, k;
        for (k = 0; k < NUM_ENGINES; k++) n += engine_part(k) == p;
        int pick = rng_int(&e->rng, n > 0 ? n : 1);
        for (k = 0; k < NUM_ENGINES; k++) if (engine_part(k) == p && pick-- == 0) break;
        e->swap_eng[p] = (uint8_t)(k < NUM_ENGINES ? k : e->g->p[p].engine);
    }
}

static void punch_engage(Engine *e, int pu, int at)   /* (at: the sample of this block it starts on) */
{
    e->pu = pu; e->rpos = 0; e->ps0 = e->pw; e->rnext = 0;
    float beat = 60.0f / e->bpm * SR, cap = (float)(PUNCH_BUF - 256);
    /* div: of a bar (1/8 an eighth). REVERSE plays an eighth backwards */
    float div = pu == PU_REP8 || pu == PU_REVERSE || pu == PU_GLITCH ? 0.125f : pu == PU_REP16 ? 0.0625f
              : pu == PU_REP32 ? 0.03125f : pu == PU_REP12 ? 1.0f / 12.0f : 0.25f;
    e->rlen = fm_minf(beat * div * 4.0f, cap);
    /* (v1.17) SWELL and FREEZE: off the keys, DRIFT's alone */
    if (pu == PU_SWELL) {                        /* the next beat (or eighth) it lands on, within its memory */
        float to = ((float)TPB - (float)(e->tick % TPB) - e->frac) / e->rate;   /* (engaged just early enough for it: see
                                                  * the quantising below) */
        float half = (float)(PUNCH_BUF / 2 - 64);
        if (to < 64.0f) to += beat;
        if (to > half) to = half;
        e->swell_len = e->swell_left = (int)to;
        /* what it swells into: the strongest hit in the memory (the nearer the better), reached backwards just as the
         * beat lands, so there is always something there to swell, however staccato the kit */
        int len = (int)to, best = len; float bv = -1.0f;
        for (int d = len; d <= PUNCH_BUF - len - 64; d += 16) {
            int rd = e->pw - d; while (rd < 0) rd += PUNCH_BUF;
            float v = (fm_fabsf(from16(e->pb[0][rd])) + fm_fabsf(from16(e->pb[1][rd]))) * (1.0f - 0.35f * (float)d / (float)PUNCH_BUF);
            if (v > bv) { bv = v; best = d; }
        }
        e->sw_off = best - len;
    }
    if (pu == PU_FREEZE) {                       /* FREEZE catches the whole kit's last half beat from the memory, whatever
                                                  * is sent to the room and wherever it's pressed */
        e->frz_len = e->frz_left = (int)fm_minf(beat * 0.5f, (float)(PUNCH_BUF - 512));
        e->frz_got = 0; e->frz_live = 0; e->frz_hit = 0; e->frz_bar = e->tick / BAR; e->frz_ref = 0;
    }
    if (pu == PU_SCRAMBLE) e->scr_bar = 0xFFFFFFFFu;   /* (v1.17: its map dealt anew from the bar it starts in) */
    if (pu == PU_SKIP) { e->sk_e = e->sk_et = 0; e->sk_hn = 0; e->sk_div = 1; e->cr_g = e->cr_gt = 1.0f; e->cr_cnt = 0; e->crush_v[0] = e->crush_v[1] = 0; }
    if (pu == PU_CRUSH) { e->cr_g = e->cr_gt = 1.0f; e->cr_cnt = 0; e->cr_q2 = e->crush_q; e->cr_hz2 = e->crush_hz; e->cr_ph = 0; }
    /* the repeats, GLITCH and REVERSE are held to the grid: the slice starts on the last line of its own grid
     * (an eighth, a sixteenth...) before the key, so it loops in time with the groove however late it was pressed. The
     * memory already holds the slice up to now: it plays on as it is (nothing jumps) to the slice's end, then loops (one
     * unbroken stretch: no seam, no click). REVERSE plays the eighth before that line backwards, in step with the grid */
    int slice = pu == PU_REP8 || pu == PU_REP16 || pu == PU_REP32 || pu == PU_REP12;
    if (pu == PU_GLITCH || pu == PU_REVERSE || pu == PU_SKIP) {   /* the live ones: on everything as it plays, the beat going on through them */
        float st = pu == PU_GLITCH ? beat * 0.25f : pu == PU_SKIP ? beat * 0.125f : beat * 0.5f;   /* (SKIP: a 32nd at a time) */   /* (REVERSE: an eighth, or less where the memory is short) */
        while (st * 2.0f > (float)(PUNCH_BUF - 512)) st *= 0.5f;
        e->rev_now = pu == PU_REVERSE ? e->rev_part : -1;   /* (REVERSE's part held as it started: turned mid-way, the
                                                  * next REVERSE takes it) */
        e->ch_step = st; e->ch_ph = 0; e->ch_s0 = e->pw; e->ch_len = (int)st; e->ch_act = 0; e->ch_xf = 0;
        e->ch_pact = 0; e->ch_ps0 = e->pw; e->ch_plen = (int)st; e->ch_pph = 0;
        if (pu == PU_SKIP) e->ch_ph = st;         /* (skipping from its first moment) */
        e->pu_fwd = 0; e->pu_cap = 0; e->pu_frozen = 0; e->pu_quiet = 0; e->pu_tries = 0;
        return;
    }
    float ph = 0;                                /* samples since the slice's grid line */
    if (slice && e->playing && e->rlen < cap) {
        uint32_t gt = (uint32_t)((float)TPB * 4.0f * div + 0.5f);   /* (its grid in ticks: 48 an eighth) */
        float t = (float)(e->tick % gt) + e->frac - e->rate * (float)(e->nblk - at);   /* (where it starts) */
        while (t < 0) t += (float)gt;
        ph = t / e->rate;
        if (ph >= e->rlen - 64.0f) ph = 0;       /* (all but on the next line: start there) */
    }
    if (pu == PU_REVERSE) {
        int clean = (float)e->rec_since >= ph + e->rlen + 8.0f;
        e->pu_fwd = !clean; e->pu_cap = 0;
        if (clean) {
            e->ps0 = e->pw - (int)ph; if (e->ps0 < 0) e->ps0 += PUNCH_BUF; e->rpos = ph;
            int len = (int)e->rlen, st = slice_with_a_hit(e, e->ps0 - len, len);   /* (an eighth with a hit in it) */
            e->ps0 = (st + len) % PUNCH_BUF; if (e->ps0 < 0) e->ps0 += PUNCH_BUF;
            if (slice_quiet(e, st, len)) { e->pu_fwd = 1; e->pu_cap = 0; e->ps0 = e->pw; e->rpos = 0; }   /* (none
                                                  * in the memory: it catches the next one as it plays) */
        }
    } else {
        e->pu_fwd = slice; e->pu_cap = 0;
        if (slice && (float)e->rec_since >= ph + 8.0f) { e->ps0 = e->pw - (int)ph; if (e->ps0 < 0) e->ps0 += PUNCH_BUF; e->pu_cap = (int)ph; }
    }
    e->pu_frozen = slice && !e->pu_fwd;
    e->pu_quiet = 0; e->pu_tries = 0;
}

/* REVERSE on one part (FX's PUNCH-INS page): that part's own memory kept while it's chosen, and while REVERSE plays it
 * played back an eighth at a time, backwards, in step with the grid the whole kit's REVERSE keeps (ch_*: the punch-ins'
 * loop below runs it, passing the mix through), before it goes into the mix, so its sends follow it and the other parts
 * play on forwards. Faded in and out over 4 ms, each eighth crossfaded over 1 ms, as the whole kit's */
static void part_reverse(Engine *e, int p, float *x0, float *x1, int n)
{
    int tgt = e->pu == PU_REVERSE && !e->pu_rel && e->rev_now == p;
    float st = 1.0f / (0.004f * SR);
    for (int i = 0; i < n; i++) {
        e->prb[0][e->prw] = to16(x0[i]); e->prb[1][e->prw] = to16(x1[i]);
        if (tgt && !e->pr_on) {                   /* (started: from where the kit's grid stands) */
            e->pr_on = 1; e->pr_step = e->ch_step; e->pr_ph = e->ch_ph + (float)i; e->pr_act = CH_LIVE; e->pr_s0 = e->prw;
            e->pr_len = (int)e->ch_step; e->pr_xf = 0; e->pr_pact = CH_LIVE; e->pr_ps0 = e->prw; e->pr_plen = e->pr_len; e->pr_pph = 0;
        }
        if (e->pr_on) {
            if (e->pr_ph >= e->pr_step) {
                e->pr_pact = e->pr_act; e->pr_ps0 = e->pr_s0; e->pr_plen = e->pr_len; e->pr_pph = e->pr_ph;
                e->pr_ph -= e->pr_step; e->pr_s0 = e->prw; e->pr_act = CH_REV; e->pr_len = (int)e->pr_step; e->pr_xf = 44;
            }
            e->pr_mix += clampf((tgt ? 1.0f : 0.0f) - e->pr_mix, -st, st);
            float y[2] = { x0[i], x1[i] };
            for (int c = 0; c < 2; c++) {
                float v = pr_sample(e, e->pr_act, e->pr_s0, e->pr_len, e->pr_ph, c, y[c]);
                if (e->pr_xf > 0) { float k = (float)e->pr_xf / 44.0f; v += (pr_sample(e, e->pr_pact, e->pr_ps0, e->pr_plen, e->pr_pph, c, y[c]) - v) * k; }
                y[c] += (v - y[c]) * e->pr_mix;
            }
            x0[i] = y[0]; x1[i] = y[1];
            e->pr_ph += 1.0f;
            if (e->pr_xf > 0) { e->pr_xf--; e->pr_pph += 1.0f; }
            if (!tgt && e->pr_mix <= 0.0f) { e->pr_on = 0; e->pr_mix = 0; }
        }
        if (++e->prw >= PUNCH_BUF) e->prw = 0;
    }
}

void engine_block_mix(Engine *e, float *outL, float *outR)
{
    Groove *g = e->g; int n = e->nblk;
    float kb = glide_k(0.05f);
    float fxon = e->clean ? 0.0f : 1.0f;      /* (OUTPUT CLEAN: the four bus effects glide out, as their amounts do) */
    /* the reverb's and delay's returns at a set level (each part's sends say how much goes in); REVERB SIZE its length;
     * COMP AMOUNT and PAN AMOUNT as they were */
    float size = fm_minf(1.0f, (float)g->room * 0.01f + e->arr_size);   /* (DRIFT: a bigger room into and through a breakdown) */
    float t_room = fxon, t_dly = 0.8f * fxon, t_comp = (float)g->comp * 0.01f * fxon, t_pan = (float)g->pan * 0.01f * fxon;
    float sc_att = glide_k(0.002f), sc_rel = glide_k(0.12f), kk = glide_k(0.005f);
    float scmp[NPARTS], sroom[NPARTS], sdly[NPARTS], span[NPARTS], pgt[NPARTS];
    {   /* each part's gain from the balance table (MOOD 0, 25, 50, 75, 100; dB), glided per sample below */
        float m = (float)g->mood * 0.04f; int j = (int)m; if (j > 3) j = 3; m -= (float)j;
        for (int p = 0; p < NPARTS; p++) pgt[p] = engine_balance_raw == 1 ? 1.0f : fm_exp2f((BAL[p][j] + (BAL[p][j + 1] - BAL[p][j]) * m) * 0.16609f);
    }
    {   /* (v1.8, the owner's: a fill, the FILL key's or one of its own, opens the reverb and delay a little for its length:
         * a push into it, the echoes carrying over the bar line. Glided in over ~60 ms, out over ~0.4 s) */
        float want = e->fill_to > e->fill_from && e->tick >= e->fill_from && e->tick < e->fill_to ? 1.0f : 0.0f;
        e->fill_lift += (want - e->fill_lift) * (1.0f - fm_expf(-(float)n / ((want > e->fill_lift ? 0.06f : 0.4f) * SR)));
        if (e->fill_lift < 1e-4f) e->fill_lift = 0;
    }
    for (int p = 0; p < NPARTS; p++) {
        const PartP *q = &g->p[p];
        scmp[p] = (float)q->s_comp * 0.01f;
        sroom[p] = (float)q->s_room * 0.01f;      /* (the kick's too: dry unless you send it) */
        sdly[p] = (float)q->s_delay * 0.01f;
        if (p != P_KICK) {
            float ar = e->arr_room[p], ad = e->arr_dly[p];   /* (DRIFT: a section's sends: up, added, so a build-up is heard on
                                                  * DRY too; down (a drop's dryness), scaled) */
            sroom[p] = fm_minf(1.0f, sroom[p] * (1.0f + e->P[p].fr_v) * (1.0f + 0.6f * e->fill_lift) * (ar < 0 ? 1.0f + ar : 1.0f) + (ar > 0 ? ar : 0.0f));
            sdly[p] = fm_minf(1.0f, sdly[p] * (1.0f + e->P[p].fd_v) * (1.0f + 0.8f * e->fill_lift) * (ad < 0 ? 1.0f + ad : 1.0f) + (ad > 0 ? ad : 0.0f));
        }   /* (v1.8: FLOW breathing the
                                                  * snare's, perc's and hats' reverb and delay sends, gently, round what
                                                  * they're set to: a part not sent stays dry; the kick, the anchor, as set) */
        span[p] = (float)q->s_pan * 0.01f;
    }
    /* the room's type and size; its type changed: a dip, the switch, back */
    float fz = e->frz;
    if (g->room_t != e->room_t_now) { e->room_dip -= (float)n / (0.02f * SR); if (e->room_dip <= 0) { e->room_dip = 0; e->room_t_now = g->room_t; e->gate = 0; e->rchunk = 0; e->room_w = 0; } }
    else if (e->room_dip < 1.0f) e->room_dip = fm_minf(1.0f, e->room_dip + (float)n / (0.02f * SR));
    int rt = (int)e->room_t_now;
    float rt60 = rt == RT_GATED ? 0.8f + 1.6f * size : rt == RT_REVERSE ? 0.8f + 2.0f * size : rt == RT_FREEZE ? 25.0f : 0.3f + 3.2f * size;
    if (e->pu == PU_FREEZE && !e->pu_rel && e->frz_left == 0 && e->frz_live == 0 && e->tick / BAR != e->frz_bar) {
        e->frz_bar = e->tick / BAR;               /* FREEZE held: each new bar, its downbeat caught (the next hit, and a
                                                  * quarter beat after it), the old wash let go meanwhile */
        e->frz_live = (int)(120.0f / e->bpm * SR); e->frz_hit = 0; e->frz_ref = 1.0f;   /* (two beats at most) */
    }
    if (e->frz_ref > 0 && e->frz_live == 0 && e->frz_lv <= 0) e->frz_ref = fm_maxf(0.0f, e->frz_ref - (float)n / (0.15f * SR));
    if (e->frz_go > 0 && e->pu == PU_FREEZE && !e->pu_rel && !e->pu_relq) e->frz_go = 0;   /* (pressed again) */
    reverb_set(&e->rv, lerpf(lerpf(rt60, lerpf(40.0f, 0.6f, e->frz_ref), fz), 0.25f, e->frz_go),
               lerpf(rt == RT_FREEZE ? 9000.0f : 6500.0f, 12000.0f, fz));
    if (e->frz_go > 0) e->frz_go = fm_maxf(0.0f, e->frz_go - (float)n / (0.4f * SR));   /* (the room's own tail back over
                                                  * 0.4 s, by when the wash has gone) */
    float beat = 60.0f / e->bpm * SR;
    int pre = rt == RT_GATED ? clampi((int)(beat / 8.0f), 1, ROOM_BUF - 1) : 0;   /* (a 1/32's pre-delay) */
    float hold = beat * 0.25f;                    /* (the gate: open a sixteenth past the last hit... ) */
    int chunk = clampi((int)(beat * 0.25f), 256, ROOM_BUF / 2);   /* (the reversed room: a sixteenth's chunks) */
    if (g->delay_t != e->dly_t_now) { e->dly_dip -= (float)n / (0.02f * SR); if (e->dly_dip <= 0) { e->dly_dip = 0; e->dly_t_now = g->delay_t; } }
    else if (e->dly_dip < 1.0f) e->dly_dip = fm_minf(1.0f, e->dly_dip + (float)n / (0.02f * SR));
    float dfb = fm_minf(0.92f, (float)g->dfb * 0.0092f), want = dly_samples(e, g->dtime);
    dfb = fm_maxf(dfb, fm_minf(0.85f, dfb + e->arr_fb));   /* (DRIFT: longer echoes into and through a breakdown, 0.85 at most) */
    float sm_t = g->comp_t == CT_SMASH ? 1.0f : 0.0f;
    float bps = e->bpm / 60.0f;
    float c_att = glide_k(0.003f), c_rel = glide_k(0.15f), c_g = glide_k(0.004f);
    int fed = 0, comp_on = 0, dl_in = 0, dl_rest = e->dl_quiet > 8; float dl_mx = 0;
    for (int p = 0; p < NPARTS; p++) if (sdly[p] > 0 || e->P[p].s_d > 0) dl_rest = 0;   /* (sent to: awake at once) */
    for (int p = 0; p < NPARTS; p++) if (scmp[p] > 0) comp_on = 1;
    if (!comp_on && e->lev_comp < 0.0005f && t_comp * (1.0f - e->clean_g) < 0.0005f) e->lev_comp = 0;
    /* pass 1: the parts into the dry mix and the sends, part by part (a part not sent somewhere: nothing done for it there) */
    static float mL[BLKN], mR[BLKN], kX0[BLKN], kX1[BLKN], kO0[BLKN], kO1[BLKN], kLb[BLKN], kRb[BLKN], cLb[BLKN], cRb[BLKN], rLb[BLKN], rRb[BLKN], dSb[BLKN];
    static float px0[BLKN], px1[BLKN], lpan[BLKN / 16 + 1], pph[BLKN / 16 + 1], pspin[BLKN / 16 + 1];
    for (int i = 0; i < n; i++) {                 /* the kick, through KILL KICK */
        kLb[i] = e->P[P_KICK].bus[0][i] * e->kill_g; kRb[i] = e->P[P_KICK].bus[1][i] * e->kill_g;
        e->kill_g += ((e->pu == PU_KILL && e->pu_mix > 0.5f ? 0.0f : 1.0f) - e->kill_g) * kk;
        if (e->kill_g < 1e-5f) e->kill_g = 0;     /* (gone: snapped to nothing, not crept towards it: a value creeping
                                                  * to zero turns denormal, and every sample multiplied by it crawls) */
    }
    float lev_pan0 = e->lev_pan;
    {   /* PAN AMOUNT's glide, SWEEP's and SPIN's turning: where each stands every 16 samples */
        float lp = e->lev_pan, ph = e->pan_ph, sp = e->pan_spin;
        for (int i = 0; i < n; i++) {
            lp += (t_pan - lp) * kb;
            ph += bps / (8.0f * SR); if (ph >= 1.0f) ph -= 1.0f;          /* SWEEP: two bars across */
            sp += bps * 2.0f / SR; if (sp >= 1.0f) sp -= 1.0f;            /* SPIN: an eighth round */
            if ((i & 15) == 0) { lpan[i >> 4] = lp; pph[i >> 4] = ph; pspin[i >> 4] = sp; }
        }
        e->lev_pan = lp; e->pan_ph = ph; e->pan_spin = sp;
    }
    int any_c = 0, any_r = 0, any_d = 0;
    for (int p = 0; p < NPARTS; p++) { any_c |= scmp[p] > 0; any_r |= sroom[p] > 0 || e->P[p].s_r > 0; any_d |= sdly[p] > 0 || e->P[p].s_d > 0; }
    for (int i = 0; i < n; i++) mL[i] = mR[i] = 0;
    if (any_c) for (int i = 0; i < n; i++) cLb[i] = cRb[i] = 0;
    if (any_r) for (int i = 0; i < n; i++) rLb[i] = rRb[i] = 0;
    if (any_d) for (int i = 0; i < n; i++) dSb[i] = 0;
    for (int p = P_KICK; p < NPARTS; p++) {
        const float *b0 = p == P_KICK ? kLb : e->P[p].bus[0], *b1 = p == P_KICK ? kRb : e->P[p].bus[1];
        if (e->pg[p] <= 0) e->pg[p] = pgt[p];
        float pg = e->pg[p], tg = pgt[p];
        for (int i = 0; i < n; i++) { pg += (tg - pg) * kb; px0[i] = b0[i] * pg; px1[i] = b1[i] * pg; }   /* (its balance, glided) */
        e->pg[p] = pg;
        /* PAN: each part moved across the field (not sent, and settled: nothing to do). Worked out every 16 samples (its
         * glide over those 16 at once), the gains then slid sample by sample to the new ones: no steps */
        if ((span[p] > 0 && (t_pan > 0 || lev_pan0 > 0)) || e->pan_now[p] != 0 || e->pn_w[p] != 0 || e->pn_dw[p] != 0) {
            for (int i = 0; i < n; i++) {
                if ((i & 15) == 0) {
                    float pm = 0, a = lpan[i >> 4] * span[p];
                    if (a > 0 || e->pan_now[p] != 0) {
                        if (g->pan_t == PT_SWEEP) pm = sine_c(pph[i >> 4] + (float)p * 0.31f) * 0.9f;
                        else if (g->pan_t == PT_SPIN) pm = sine_c(pspin[i >> 4] + (float)p * 0.25f) * 0.9f;
                        e->pan_now[p] += (pm * a - e->pan_now[p]) * 0.0315f;   /* (0.002 a sample, 16 of them) */
                        if (a <= 0 && fm_fabsf(e->pan_now[p]) < 1e-4f) e->pan_now[p] = 0;
                    }
                    float w = fm_fabsf(e->pan_now[p]), c0 = 0, c1 = 0;
                    if (w > 0.0005f) { float th = (0.5f + 0.5f * clampf(e->pan_now[p], -1.0f, 1.0f)) * 0.25f; c0 = w * sine_c(th + 0.25f) * 1.41f; c1 = w * sine_c(th) * 1.41f; }   /* (th in turns) */
                    else w = 0;
                    e->pn_dw[p] = (w - e->pn_w[p]) * (1.0f / 16.0f); e->pn_d0[p] = (c0 - e->pn_c0[p]) * (1.0f / 16.0f); e->pn_d1[p] = (c1 - e->pn_c1[p]) * (1.0f / 16.0f);
                }
                e->pn_w[p] += e->pn_dw[p]; e->pn_c0[p] += e->pn_d0[p]; e->pn_c1[p] += e->pn_d1[p];
                if (e->pn_w[p] > 1e-6f) {
                    float m = (px0[i] + px1[i]) * 0.5f, w = e->pn_w[p];
                    px0[i] = px0[i] * (1.0f - w) + m * e->pn_c0[p]; px1[i] = px1[i] * (1.0f - w) + m * e->pn_c1[p];
                } else if (e->pn_dw[p] <= 0) { e->pn_w[p] = e->pn_c0[p] = e->pn_c1[p] = e->pn_dw[p] = e->pn_d0[p] = e->pn_d1[p] = 0; }
            }
        }
        if (p == ((e->pu == PU_REVERSE || e->pr_on) ? e->rev_now : e->rev_part)) part_reverse(e, p, px0, px1, n);   /* (REVERSE on this
                                                  * part alone: one part's memory only ever, the one reversing, or the one
                                                  * chosen for next time) */
        for (int i = 0; i < n; i++) { mL[i] += px0[i]; mR[i] += px1[i]; }
        if (p == P_KICK) for (int i = 0; i < n; i++) { kX0[i] = kO0[i] = px0[i]; kX1[i] = kO1[i] = px1[i]; }
        if (scmp[p] > 0) { float a = scmp[p]; for (int i = 0; i < n; i++) { cLb[i] += px0[i] * a; cRb[i] += px1[i] * a; } }
        {   Part *P = &e->P[p];                   /* (the reverb and delay sends glided sample by sample from the last block's:
                                                  * FLOW's breathing and a knob turned, never a step) */
            if (sroom[p] > 0 || P->s_r > 0) { float a = P->s_r, da = (sroom[p] - a) / (float)n; for (int i = 0; i < n; i++) { a += da; rLb[i] += px0[i] * a; rRb[i] += px1[i] * a; } }
            if (sdly[p] > 0 || P->s_d > 0) { float a = P->s_d * 0.5f, da = (sdly[p] - P->s_d) * 0.5f / (float)n; for (int i = 0; i < n; i++) { a += da; dSb[i] += (px0[i] + px1[i]) * a; } }
            P->s_r = sroom[p] < 1e-5f ? 0.0f : sroom[p]; P->s_d = sdly[p] < 1e-5f ? 0.0f : sdly[p];
        }
    }
    /* pass 2: the kick ducking the rest, the punch-ins, the effects */
    for (int i = 0; i < n; i++) {
        float kL = kLb[i], kR = kRb[i];
        float k = fm_fabsf(kL) + fm_fabsf(kR);
        e->sc += (k - e->sc) * (k > e->sc ? sc_att : sc_rel);
        /* the reverb's and delay's returns ducked lightly under the kick (at most ~4.5 dB, in at once, back over ~120 ms:
         * the tails breathe round it, never pump) */
        e->duck_s[i] = 1.0f - 0.4f * fm_minf(1.0f, e->sc * 1.1f);
        e->clean_g += ((float)e->clean - e->clean_g) * kb;   /* (DUCK out with them, glided) */
        float L = mL[i], R = mR[i], kx0 = kX0[i], kx1 = kX1[i];
        float cl = any_c ? cLb[i] : 0.0f, cr = any_c ? cRb[i] : 0.0f, rl = any_r ? rLb[i] : 0.0f, rr = any_r ? rRb[i] : 0.0f;
        {   /* SWELL: the last moments backwards, swelling into the room, landing on the beat; the kit dipped under it */
            float dip_t = 0;
            if (e->pu == PU_SWELL && e->swell_left > 0) {
                int ks = e->swell_len - e->swell_left;
                int rd = e->ps0 - 1 - e->sw_off - ks; while (rd < 0) rd += PUNCH_BUF;
                float t = e->swell_len ? (float)ks / (float)e->swell_len : 1.0f;
                float gsw = t * t * e->pu_mix * (e->swell_left < 132 ? (float)e->swell_left / 132.0f : 1.0f);   /* (its last 3 ms faded) */
                float r0 = from16(e->pb[0][rd % PUNCH_BUF]) * gsw, r1 = from16(e->pb[1][rd % PUNCH_BUF]) * gsw;
                L += r0 * 1.3f; R += r1 * 1.3f; rl += r0 * 1.5f; rr += r1 * 1.5f;
                dip_t = 0.5f * t * e->pu_mix;
                if (--e->swell_left <= 0) e->pu_rel = 1;
            }
            e->sw_dip += (dip_t - e->sw_dip) * sc_att * 0.7f;   /* (the dip glided, in and out: ~3 ms) */
            if (e->sw_dip > 0.0001f) { float k2 = 1.0f - e->sw_dip; L = kx0 + (L - kx0) * k2; R = kx1 + (R - kx1) * k2; }
        }
        if (comp_on || e->lev_comp > 0) {   /* COMP: what each part sends through it (COMP on SENDS), glued (CLEAN) or squashed
             * into tape (TAPE SMASH); the kick hard-wired to it: always heard by it, so whatever is sent pumps under the
             * kick. The rest passes by. (Nothing sent: nothing to do) */
            e->lev_comp += (t_comp * (1.0f - e->clean_g) - e->lev_comp) * kb;
            e->smash += (sm_t - e->smash) * kb;
            float a = e->lev_comp, sm = e->smash;
            float l = fm_fabsf(cl) + fm_fabsf(cr) + k;
            e->cmp_lvl += (l - e->cmp_lvl) * (l > e->cmp_lvl ? c_att : c_rel);
            if ((i & 3) == 0) {                       /* (its gain worked out every fourth sample, glided between) */
                float thr = lerpf(0.9f - 0.55f * a, 0.5f - 0.42f * a, sm), ratio_e = lerpf(0.25f + 0.45f * a, 0.5f + 0.4f * a, sm);
                float over = e->cmp_lvl > thr ? e->cmp_lvl / thr : 1.0f;
                e->cmp_gt = over > 1.0005f ? fm_powf(over, -ratio_e) : 1.0f;   /* (under the threshold: no curve to work out) */
            }
            e->cmp_g += (e->cmp_gt - e->cmp_g) * c_g;
            float drive = lerpf(1.0f + 0.6f * a, (1.0f + 5.0f * a * a) * (1.0f + 1.5f * a), sm) * e->cmp_g;
            float og = lerpf(1.15f / (1.0f + 0.25f * a), 0.85f, sm);   /* (TAPE SMASH: never past 0.85, however hard it's pushed) */
            float mx = clamp01(a * 4.0f);
            /* DRIVE, FOLD, MANGLE (v1.19, the owner's): a change fades the old one out over ~10 ms, then the new one in */
            float cd_w = g->comp_t == e->cd_t && e->cd_t >= CT_DRIVE ? 1.0f : 0.0f;
            e->cd_g += clampf(cd_w - e->cd_g, -1.0f / 441.0f, 1.0f / 441.0f);
            if (e->cd_g <= 0 && g->comp_t != e->cd_t) { e->cd_t = g->comp_t; e->cd_lp[0] = e->cd_lp[1] = e->cd_dc[0] = e->cd_dc[1] = e->cd_h[0] = e->cd_h[1] = 0; }
            if (comp_on) {
                float w0 = soft_clip(cl * drive) * og, w1 = soft_clip(cr * drive) * og;
                if (e->cd_g > 0) {
                    float d[2]; dist_run(e, a, cl * e->cmp_g, cr * e->cmp_g, d);
                    w0 += (d[0] - w0) * e->cd_g; w1 += (d[1] - w1) * e->cd_g;
                }
                L += (w0 - cl) * mx; R += (w1 - cr) * mx;
            }
            if (!comp_on && e->lev_comp < 0.0005f) e->lev_comp = 0;
        }
        outL[i] = L; outR[i] = R;
        /* the room's input: through the gated room's pre-delay, held a moment at FREEZE (a punch-in) */
        float feed = 1.0f - fz * (1.0f - e->frz_feed);
        float fcl = 0, fcr = 0;                   /* (what FREEZE catches, into the room below) */
        /* FREEZE's catch: the whole kit (the kick too), its last half beat played into the room from the memory, its
         * ends faded over 3 ms */
        if (e->frz_left > 0) {
            if (e->pu != PU_FREEZE) e->frz_left = 0;
            else {
                int ks = e->frz_len - e->frz_left, rd = e->ps0 - e->frz_len + ks; while (rd < 0) rd += PUNCH_BUF;
                float w = fm_minf(1.0f, fm_minf((float)ks, (float)e->frz_left) / 132.0f) * 0.8f;
                float ml = from16(e->pb[0][rd % PUNCH_BUF]) * w, mr = from16(e->pb[1][rd % PUNCH_BUF]) * w;
                fcl += ml; fcr += mr; e->frz_got = fm_maxf(e->frz_got, fm_fabsf(ml) + fm_fabsf(mr));
                if (--e->frz_left == 0 && e->frz_got < fm_maxf(0.2f * e->pk_run, 0.01f)) e->frz_live = (int)(beat * 2.0f);   /* (nothing in it: pressed
                                                  * between the hits. It listens on, up to two beats, till it catches one) */
            }
        }
        if (e->frz_live > 0 && e->pu != PU_FREEZE) e->frz_live = 0;
        {   /* FREEZE listening on: the kit as it plays into the room, from the next hit to a quarter beat after it */
            float tgt = e->frz_live > 0 ? 1.0f : 0.0f;
            e->frz_lv += clampf(tgt - e->frz_lv, -1.0f / 132.0f, 1.0f / 132.0f);
            if (e->frz_lv > 0) { fcl += L * 0.8f * e->frz_lv; fcr += R * 0.8f * e->frz_lv; }
            if (e->frz_live > 0) {
                if (!e->frz_hit && fm_fabsf(L) + fm_fabsf(R) > 0.1f) { e->frz_hit = 1; e->frz_live = (int)(beat * 0.25f); }
                e->frz_live--;
            }
        }
        if (fcl != 0 || fcr != 0 || e->frz_hp[0].z != 0) {   /* (its lows taken out below ~350 Hz (v1.9; 200 before), so
                                                  * the kick's click goes in but not its boom) */
            rl += fcl - op_lp(&e->frz_hp[0], fcl); rr += fcr - op_lp(&e->frz_hp[1], fcr);
            if (fcl == 0 && fcr == 0 && fm_fabsf(e->frz_hp[0].z) + fm_fabsf(e->frz_hp[1].z) < 1e-6f) e->frz_hp[0].z = e->frz_hp[1].z = 0;
        }
        if (pre) {
            float m = (rl + rr) * 0.5f;
            e->room_buf[e->room_w] = to16(m);
            int rd = e->room_w - pre; if (rd < 0) rd += ROOM_BUF;
            float d = from16(e->room_buf[rd]); rl = rr = d;
            if (++e->room_w >= ROOM_BUF) e->room_w = 0;
            float lv = fm_fabsf(m);                /* the gate: open while hits come, closing a sixteenth after the last */
            if (lv > 0.01f) e->gate_hold = hold;
            if (e->gate_hold > 0) { e->gate_hold -= 1.0f; e->gate += (1.0f - e->gate) * 0.02f; }
            else e->gate += (0.0f - e->gate) * 0.004f;
        }
        e->gate_s[i] = e->gate;                  /* (each sample's: the room after it gated sample by sample, no step a block) */
        e->rv_in[0][i] = rl * feed * (rt == RT_FREEZE ? 0.35f : 1.0f); e->rv_in[1][i] = rr * feed * (rt == RT_FREEZE ? 0.35f : 1.0f);
        if (rl != 0.0f || rr != 0.0f) fed = 1;
    }
    /* the delay, in a loop of its own (a short one: lighter on the instruction cache than inside the mix's): two taps
     * crossfaded (a new time, GLITCH's jumps), ping-pong; GRANULAR: grains read from it, jittered, some an octave off,
     * dirty in its loop. Resting: nothing sent, its echoes died away */
    if (!dl_rest) for (int i = 0; i < n; i++) {
        {
            float dsum = any_d ? dSb[i] : 0.0f;
            if (g->glitch) {                      /* (GLITCH's step: worked out only when it can jump) */
              uint32_t st16 = (e->tick + (uint32_t)((float)i * e->rate)) / 24u;
              if (st16 != e->dl_step) {
                e->dl_step = st16;
                if (rng_f(&e->rng) * 100.0f < (float)g->glitch && e->dxf >= 1.0f) {
                    e->dt_a = e->dt_b; e->dt_b = rng_chance(&e->rng, 0.3f) ? want : dly_samples(e, 3 + rng_int(&e->rng, 5)); e->dxf = 0;
                }
              }
            }
            if (!g->glitch && fm_fabsf(want - e->dt_b) > 1.0f && e->dxf >= 1.0f) { e->dt_a = e->dt_b; e->dt_b = want; e->dxf = 0; }
            if (e->dxf < 1.0f) e->dxf = fm_minf(1.0f, e->dxf + 1.0f / (0.004f * SR));
            /* at a quarter of the rate: in, dulled (nothing above its top folds back down) and each four averaged, the
             * line read and written once in four; out, slid from each to the next and smoothed */
            float o[2];
            e->dl_aa += RV_AA_K * (dsum - e->dl_aa); e->dl_acc += e->dl_aa;
            if (++e->dl_k >= DL_DIV) {
            e->dl_k = 0;
            float din = e->dl_acc * (1.0f / DL_DIV), h[2]; e->dl_acc = 0;
            if (e->dly_t_now == DT_GRAIN) {
                float gl = clampf(e->dt_b * 0.5f, 600.0f, 4000.0f);   /* a grain: half the time, 14 to 90 ms */
                e->dg_ph += (float)DL_DIV / gl;       /* (DL_DIV samples a step) */
                if (e->dg_ph >= 1.0f) { e->dg_ph -= 1.0f; e->dg_rate = grain_rate(e); }
                float phb = e->dg_ph + 0.5f; if (phb >= 1.0f) phb -= 1.0f;
                if (phb < (float)DL_DIV / gl) e->dg_rate_t = grain_rate(e);   /* (the second head's new grain) */
                float wa = sine_c(e->dg_ph * 0.5f), wb = sine_c(phb * 0.5f); wa *= wa; wb *= wb;   /* (sin^2: the two sum to one) */
                float da = clampf(e->dt_b + (1.0f - e->dg_rate) * e->dg_ph * gl, 8.0f, (float)(DLY_BUF - 16));
                float db = clampf(e->dt_b + (1.0f - e->dg_rate_t) * phb * gl, 8.0f, (float)(DLY_BUF - 16));
                for (int c = 0; c < 2; c++) h[c] = dl_read(e->dl[c], e->dw, da) * wa + dl_read(e->dl[c], e->dw, db) * wb;
            } else if (e->dxf >= 1.0f)
                for (int c = 0; c < 2; c++) h[c] = dl_read(e->dl[c], e->dw, e->dt_b);
            else
                for (int c = 0; c < 2; c++) { float a = dl_read(e->dl[c], e->dw, e->dt_a); h[c] = a + (dl_read(e->dl[c], e->dw, e->dt_b) - a) * e->dxf; }
            float dirt = e->dly_t_now == DT_GRAIN ? 1.0f : 0.0f;
            float w0 = op_lp(&e->dlp[0], din + h[1] * dfb), w1 = op_lp(&e->dlp[1], h[0] * dfb);
            if (dirt > 0) { w0 = soft_clip(w0 * 2.2f) * 0.6f; w1 = soft_clip(w1 * 2.2f) * 0.6f; }
            e->dl[0][e->dw] = to16(soft_clip(w0)); e->dl[1][e->dw] = to16(soft_clip(w1));
            if (++e->dw >= DLY_H) e->dw = 0;
            for (int c = 0; c < 2; c++) { e->dl_oc[c] = e->dl_ho[c]; e->dl_od[c] = (h[c] - e->dl_ho[c]) * (1.0f / DL_DIV); e->dl_ho[c] = h[c]; }
            }
            for (int c = 0; c < 2; c++) { e->dl_oc[c] += e->dl_od[c]; e->dl_sm[c] += RV_AA_K * (e->dl_oc[c] - e->dl_sm[c]); o[c] = e->dl_sm[c]; }
            e->lev_dly += (t_dly - e->lev_dly) * kb;
            float dg = e->lev_dly * e->dly_dip * 1.1f * e->duck_s[i];
            outL[i] += o[0] * dg; outR[i] += o[1] * dg;
        dl_mx = fm_maxf(dl_mx, fm_fabsf(o[0]) + fm_fabsf(o[1])); if (dsum != 0.0f) dl_in = 1;
        }
    }
    {   /* (the delay's smoothing far gone: zero, not crept on into the denormals) */
        if (fm_fabsf(e->dl_aa) < 1e-20f) e->dl_aa = 0;
        for (int c = 0; c < 2; c++) { if (fm_fabsf(e->dl_sm[c]) < 1e-20f) e->dl_sm[c] = 0; if (fm_fabsf(e->dl_oc[c]) < 1e-20f) e->dl_oc[c] = e->dl_od[c] = 0; }
    }
    e->rv_fed = fed;
    if (!dl_rest) { if (dl_in || dl_mx > 2e-5f) e->dl_quiet = 0; else if (e->dl_quiet < 9) e->dl_quiet++; }
    /* the room: its sound from engine_block_reverb (the last block's sends, run beside the parts) */
    for (int i = 0; i < n && !(e->rv_quiet > 8 && rt != RT_REVERSE && e->lev_room > 0.999f * t_room && t_room > 0); i++) {
        float wl = e->rv_out[0][i], wr = e->rv_out[1][i];
        float fzi = e->frz_prev + (fz - e->frz_prev) * (float)(i + 1) / (float)n;   /* (FREEZE's level glided across the block) */
        if (rt == RT_GATED) { float gk = lerpf(e->gate_s[i] * 1.4f, 1.0f, fzi); wl *= gk; wr *= gk; }   /* (FREEZE holds the gate
                                                  * open: nothing goes in while it holds, and the gate would shut it) */
        if (rt == RT_REVERSE) {                   /* the room's sound in chunks, each played backwards as the next is kept */
            int half = e->rchunk & 1, pos = e->room_w;
            e->room_buf[half * (ROOM_BUF / 2) + pos] = to16((wl + wr) * 0.5f);
            int rd = (1 - half) * (ROOM_BUF / 2) + (chunk - 1 - pos);
            float win = pos < 220 ? (float)pos / 220.0f : pos > chunk - 220 ? (float)(chunk - pos) / 220.0f : 1.0f;
            float rv = from16(e->room_buf[rd]) * win * 1.6f;
            wl = rv + wl * 0.15f; wr = rv + wr * 0.15f;
            if (++e->room_w >= chunk) { e->room_w = 0; e->rchunk++; }
        }
        if (fzi > 0) {                            /* (v1.9, the owner's: the held wash's lows taken out below ~450 Hz, two
                                                  * poles, as it fades in: no boom under the groove) */
            wl -= fzi * op_lp(&e->frz_lo[0][1], op_lp(&e->frz_lo[0][0], wl));
            wr -= fzi * op_lp(&e->frz_lo[1][1], op_lp(&e->frz_lo[1][0], wr));
        } else if (e->frz_lo[0][0].z != 0 || e->frz_lo[1][0].z != 0) e->frz_lo[0][0].z = e->frz_lo[0][1].z = e->frz_lo[1][0].z = e->frz_lo[1][1].z = 0;
        e->lev_room += (t_room - e->lev_room) * kb;
        float rg = (e->lev_room * 0.9f + fzi * 0.35f) * e->duck_s[i] * e->room_dip;   /* (FREEZE's held wash too, 0.35 (v1.9: 0.5, too loud): the kick
                                                  * cuts through it) */
        outL[i] += wl * rg; outR[i] += wr * rg;
    }
    e->frz_prev = fz;
    /* the balance, as After Images': the mix's lows (under 150 Hz) and highs (over 3 kHz) weighed over seconds, the mix
     * tilted round 800 Hz towards the grooves' usual top-to-bottom (up to 5 dB, slowly; held while stopped), then a
     * leveller: every groove, every MOOD, at about the same loudness (+-6 dB at most, over seconds, never pumping) */
    if (!engine_balance_raw) {   /* (1: no balance at all; 2: the parts' gains alone) */
        const float alo = 1.0f - 0.9789f, ahi = 1.0f - 0.6526f, at = 1.0f - 0.8923f;   /* (one-poles: 150 Hz, 3 kHz, 800 Hz) */
        float slo = 0, shi = 0, ss = 0;
        for (int i = 0; i < n; i++) {
            float m = 0.5f * (outL[i] + outR[i]);
            e->tl_lo += alo * (m - e->tl_lo); e->tl_hi += ahi * (m - e->tl_hi);
            float h = m - e->tl_hi; slo += e->tl_lo * e->tl_lo; shi += h * h;
        }
        float bs = (float)n / SR;
        /* (DRIFT, v1.14: held through a breakdown and the bar before a drop, measuring and all, so the quiet, kick-less
         * section isn't turned up and the drop doesn't land hot on the limiter) */
        int lev_hold = e->arr_on && (e->arr_sec == AR_BREAK || e->arr_out[P_KICK]);
        if (e->playing && !lev_hold) {
            e->tl_elo += (slo / (float)n - e->tl_elo) * (bs / 5.0f); e->tl_ehi += (shi / (float)n - e->tl_ehi) * (bs / 5.0f);
            if (e->tl_elo > 1e-9f && e->tl_ehi > 1e-9f) {
                float now_db = 10.0f * 0.30103f * fm_log2f(e->tl_ehi / e->tl_elo);
                float tw = clampf(0.6f * (BAL_TILT - now_db), -5.0f, 5.0f);
                e->tl_db += (tw - e->tl_db) * (bs / 4.0f);
            }
        }
        float g1 = fm_exp2f(-e->tl_db * (3.3219f / 40.0f)), gg = e->tl_g > 0 ? e->tl_g : g1, gi = 1.0f / gg;
        float dg = (g1 - gg) / (float)n, dgi = (1.0f / g1 - gi) / (float)n;   /* (glided sample by sample: no step a block) */
        for (int i = 0; i < n; i++) {
            gg += dg; gi += dgi;
            e->tl_s[0] += at * (outL[i] - e->tl_s[0]); e->tl_s[1] += at * (outR[i] - e->tl_s[1]);
            outL[i] = e->tl_s[0] * gg + (outL[i] - e->tl_s[0]) * gi; outR[i] = e->tl_s[1] * gg + (outR[i] - e->tl_s[1]) * gi;
            if (e->rep_nk || e->glitch_nk || e->skip_nk) {     /* (REPEATS or GLITCH NO KICK: the kick's share tilted as the mix is) */
                e->k_tl[0] += at * (kO0[i] - e->k_tl[0]); e->k_tl[1] += at * (kO1[i] - e->k_tl[1]);
                kO0[i] = e->k_tl[0] * gg + (kO0[i] - e->k_tl[0]) * gi; kO1[i] = e->k_tl[1] * gg + (kO1[i] - e->k_tl[1]) * gi;
            }
            ss += outL[i] * outL[i] + outR[i] * outR[i];
        }
        e->tl_g = g1;
        if (!lev_hold) e->lev_ss += (ss / (2.0f * (float)n) - e->lev_ss) * (bs / 4.0f);
        float lg0 = e->lev_g > 0 ? e->lev_g : 1.0f, lg1 = lg0;
        if (e->lev_ss > 1e-6f && e->playing && !lev_hold) {   /* (stopped: held, so fading tails aren't lifted) */
            float lw = clampf(BAL_RMS * fm_rsqrtf(e->lev_ss), 0.5f, 2.0f);
            lg1 = lg0 + (lw - lg0) * (bs / 3.0f);
        }
        float dl = (lg1 - lg0) / (float)n, lg = lg0;
        for (int i = 0; i < n; i++) { lg += dl; outL[i] *= lg; outR[i] *= lg; kO0[i] *= lg; kO1[i] *= lg; }
        e->lev_g = lg1;
    }
    /* the punch-ins */
    /* the punch-ins quantised (playing): one starts on the next beat (pressed up to a sixteenth late: at once), ends on
     * the sixteenth after it's let go; a tap let go before its beat still plays, a sixteenth's worth. SWELL keeps its
     * own timing (it lands on the beat); the filters their own, below. Stopped: at once */
    int want_pu = e->pu_want;
    if (want_pu == PU_LPF || want_pu == PU_HPF) want_pu = 0;
    if (!e->pu_want && e->playing) for (int k = 0; k < 2; k++)   /* (v1.17: DRIFT's own, in its time, when no key is held) */
        if (e->dpu[k] && (int32_t)(e->tick - e->dpu_from[k]) >= 0 && (int32_t)(e->tick - e->dpu_to[k]) < 0) { want_pu = e->dpu[k]; break; }
    if (e->sq_pu && e->pu != e->sq_pu && e->pu_pend != e->sq_pu && (int32_t)(e->tick - e->sq_to) > (int32_t)(LOOK + 24u)) e->sq_pu = 0;
    int qz = e->playing;
    float a_ = e->rate * (float)n - e->frac;
    uint32_t kq = a_ > 0 ? (uint32_t)a_ + 1u : 0u;
    uint32_t bs = e->tick - kq; float bf = (float)kq - a_;   /* (where this block began: bs ticks and bf of one) */
    if (want_pu && want_pu != e->pu && want_pu != e->pu_pend) {
        uint32_t pos = bs % TPB;
        e->pu_pend = want_pu; e->pu_tap = 0;
        e->pu_at = !qz || pos < 24u ? bs : bs - pos + TPB;
        if (want_pu == PU_SWELL) {               /* SWELL: begun just early enough to land on the next beat (as long as its
                                                  * memory lets it swell; less if pressed late), and held, into every beat */
            float sw = fm_minf((float)(PUNCH_BUF / 2 - 64), 60.0f / e->bpm * SR * 0.75f) * e->rate;   /* (in ticks) */
            uint32_t nb = (bs / TPB + 1u) * TPB, st = nb - (uint32_t)sw;
            if (!qz) e->pu_at = bs;
            else if ((int32_t)(st - bs) >= 0) e->pu_at = st;
            else e->pu_at = (float)(nb - bs) * 1.0f >= sw * 0.4f ? bs : nb + TPB - (uint32_t)sw;   /* (too late for this beat: the next) */
        }
        /* (v1.17) SCRAMBLE and SWAP work on the hits as they're dealt (a little ahead): their span, from the beat they start
         * on; another punch-in ends them where it starts */
        if (want_pu == PU_SWAP || want_pu == PU_SCRAMBLE) {
            if (want_pu == PU_SWAP) swap_deal(e);
            e->sq_pu = want_pu; e->sq_from = e->pu_at; e->sq_to = e->pu_at + 0x40000000u;
        } else if (e->sq_pu && (int32_t)(e->sq_to - e->pu_at) > 0) e->sq_to = e->pu_at;
    }
    if (e->pu_pend == PU_SWELL && want_pu != PU_SWELL) e->pu_pend = 0;   /* (v1.17: DRIFT's SWELL, its moment past before
                                                  * it began: none, not a tap's) */
    if (e->pu_pend && want_pu != e->pu_pend) e->pu_tap = 1;   /* (let go, or another, before it began) */
    if (e->pu && want_pu == e->pu) { e->pu_relq = 0; if (e->pu == e->sq_pu) e->sq_to = e->sq_from + 0x40000000u; }   /* (pressed again
                                                  * before it ended: on) */
    else if (e->pu && !e->pu_rel && !e->pu_relq && e->pu != PU_SWELL) {
        e->pu_relq = 1; e->pu_rel_at = bs;       /* (let go: ends at once, faded over 4 ms. Only its start waits for the
                                                  * beat) */
        if (e->pu == e->sq_pu) e->sq_to = bs;
        if (e->pu == PU_FREEZE) e->frz_go = 1.0f;   /* (FREEZE's wash let go within a quarter of a second) */
    }
    float lpw = e->pu_lpw, hpw = e->pu_hpw;
    for (int i = 0; i < n; i++) {
        if (e->pu_pend || e->pu_relq) {           /* (their moments, to the sample) */
            float ti = bf + e->rate * (float)i;
            if (e->pu_relq && !e->pu_rel && (float)(int32_t)(bs - e->pu_rel_at) + ti >= 0) { e->pu_rel = 1; e->pu_relq = 0; }
            if (e->pu_pend && !e->pu && (float)(int32_t)(bs - e->pu_at) + ti >= 0) {
                punch_engage(e, e->pu_pend, i);
                if (e->pu_tap && e->pu != PU_SWELL) { e->pu_relq = 1; e->pu_rel_at = (qz ? e->pu_at : bs) + 24u; if (e->pu == e->sq_pu) e->sq_to = e->pu_rel_at; }
                e->pu_pend = 0; e->pu_tap = 0;
            }
        }
        float y[2] = { outL[i], outR[i] };
        if (!e->pu_frozen) {
            e->pb[0][e->pw] = to16(y[0]); e->pb[1][e->pw] = to16(y[1]);
            if (e->rep_nk || e->glitch_nk || e->skip_nk) e->kmb[e->pw] = to16(0.5f * (kO0[i] + kO1[i]));   /* (NO KICK: the kick's share) */
        }
        if (e->rep_nk || e->glitch_nk || e->skip_nk) {          /* (where the kick sits, left to right: its share's two sides followed) */
            e->k_aL += (fm_fabsf(kO0[i]) - e->k_aL) * 0.0005f; e->k_aR += (fm_fabsf(kO1[i]) - e->k_aR) * 0.0005f;
        }
        { float a = fm_fabsf(y[0]) + fm_fabsf(y[1]); if (a > e->pk_run) e->pk_run = a; }
        float pu_[2] = { 0, 0 }, pd_[2] = { 0, 0 };
        if (e->pu == PU_PUP || e->pu == PU_PDOWN || want_pu == PU_PUP || want_pu == PU_PDOWN)
        {   /* (only the octave playing or about to: the other's heads not read) */
            int wu = e->pu == PU_PUP || want_pu == PU_PUP, wd = e->pu == PU_PDOWN || want_pu == PU_PDOWN;
            for (int c = 0; c < 2; c++) shifter_run(&e->shf[c], &y[c], wu ? &pu_[c] : 0, wd ? &pd_[c] : 0, 1);
        }
        else for (int c = 0; c < 2; c++) {        /* (only fed, so it's ready the moment a pitch key is pressed) */
            Shifter *s = &e->shf[c]; s->buf[s->pos] = to16(y[c] * 0.999f); s->pos = (s->pos + 1) & (SHIM_LINE - 1);
        }
        int pu = e->pu;
        float tgt = pu && !e->pu_rel ? 1.0f : 0.0f;
        { float st = 1.0f / (0.004f * SR); e->pu_mix += clampf(tgt - e->pu_mix, -st, st); }
        if (pu && e->pu_rel && e->pu_mix < 0.0005f) { e->pu = pu = 0; e->pu_rel = 0; e->pu_frozen = 0; e->pu_mix = 0; }   /* (FREEZE's hold fades on, below) */
        if (pu == PU_FREEZE) {                    /* FREEZE: the room fed a moment, then held, the groove going on over it */
            e->frz_feed = e->rpos < (float)e->frz_len || e->frz_live > 0 || e->frz_lv > 0 ? 1.0f : 0.0f;
            e->frz += ((e->pu_rel ? 0.0f : 1.0f) - e->frz) * (e->pu_rel ? 0.0012f : 0.0004f);
            e->rpos += 1.0f;
        } else if (e->frz > 0) { e->frz += (0.0f - e->frz) * 0.0012f; if (e->frz < 1e-4f) e->frz = 0; }
        if (pu && pu != PU_FREEZE && pu != PU_KILL) {
            float fx[2] = { y[0], y[1] };
            if (pu == PU_PDOWN || pu == PU_PUP) { fx[0] = (pu == PU_PUP ? pu_[0] : pd_[0]) * 1.2f; fx[1] = (pu == PU_PUP ? pu_[1] : pd_[1]) * 1.2f; }
            else if (pu == PU_CRUSH) {            /* CRUSH, its five types (v1.17, the owner's: it was generic and samey). CRUSH
                                                  * BITS: its steps a unit (FOLD: how hard it folds); CRUSH RATE: how often it's
                                                  * held anew (RING: its note's octave and interval) */
                int ct = e->crush_t;
                float q = e->crush_q, hz = e->crush_hz, bt = 60.0f / e->bpm * SR;
                if (!e->pu_want) {                /* (DRIFT's riser, no key held: steady BITS, from clean down to 3 bits and
                                                  * about 5 kHz across a build's last two bars) */
                    float u = clamp01((float)(e->tick - e->dcr_from) / (float)(e->dcr_len ? e->dcr_len : 1u));
                    ct = CRT_BITS; q = 0.75f * fm_exp2f(11.0f - 9.0f * u); hz = 22000.0f * fm_exp2f(-2.0f * u);
                }
                if ((ct == CRT_STEP || ct == CRT_ERROR) && --e->cr_cnt <= 0) {   /* (a new moment every sixteenth (STEP) or
                                                  * 32nd (ERROR), counted from the beat it started on: in time) */
                    e->cr_cnt = (int)(bt * (ct == CRT_STEP ? 0.25f : 0.125f));
                    if (ct == CRT_STEP) {         /* (STEP: the bits and the rate jump, a few steps either side of the knobs) */
                        e->cr_q2 = clampf(q * fm_exp2f((float)(rng_int(&e->rng, 6) - 3)), 1.5f, 2048.0f);
                        e->cr_hz2 = clampf(hz * fm_exp2f((float)(rng_int(&e->rng, 4) - 2)), 500.0f, 22000.0f);
                    } else {                      /* (ERROR: the crushed sound, a dropout, flipped bits or a tiny stutter) */
                        float r = rng_f(&e->rng);
                        e->sk_div = r < 0.45f ? 0 : r < 0.65f ? 1 : r < 0.85f ? 2 : 3;
                        e->cr_gt = e->sk_div == 1 ? 0.0f : 1.0f;
                        e->cr_fq = (float)(88 + rng_int(&e->rng, 180)); e->cr_ph = 0;   /* (the stutter's 2-6 ms) */
                        e->sk_hn = 9 + rng_int(&e->rng, 4);   /* (the bit flipped) */
                    }
                }
                if (ct == CRT_STEP) { q = e->cr_q2; hz = e->cr_hz2; }
                e->crush_h += hz / SR; if (e->crush_h >= 1.0f) { e->crush_h -= 1.0f; e->crush_v[0] = (float)(int)(y[0] * q) / q; e->crush_v[1] = (float)(int)(y[1] * q) / q; }
                fx[0] = e->crush_v[0]; fx[1] = e->crush_v[1];
                if (ct == CRT_ERROR) {
                    e->cr_g += (e->cr_gt - e->cr_g) * (1.0f / 44.0f);   /* (a dropout glided: 1 ms) */
                    float et = e->sk_div >= 2 ? 1.0f : 0.0f; e->sk_e += (et - e->sk_e) * (1.0f / 44.0f);
                    if (e->sk_e > 1e-4f) for (int c = 0; c < 2; c++) {
                        float w;
                        if (e->sk_div == 3 || (e->sk_div != 2 && e->cr_fq > 0 && e->cr_ph > 0)) {   /* (the stutter: the
                                                  * memory's last few ms looped, its ends faded) */
                            int L = (int)e->cr_fq, k = (int)e->cr_ph % L, rd = e->pw - L + k; while (rd < 0) rd += PUNCH_BUF;
                            float wf = fm_minf(1.0f, fm_minf((float)k, (float)(L - k)) / 22.0f);
                            w = from16(e->pb[c][rd % PUNCH_BUF]) * wf;
                        } else {                  /* (a bit flipped: harsh, digital, as loud as what it flips) */
                            int iv = (int)(fx[c] * 32767.0f) ^ (1 << e->sk_hn);
                            w = clampf((float)iv / 32767.0f, -1.0f, 1.0f) * 0.7f;
                        }
                        fx[c] += (w - fx[c]) * e->sk_e;
                    }
                    if (e->sk_div == 3) e->cr_ph += 1.0f;
                    fx[0] *= e->cr_g; fx[1] *= e->cr_g;
                } else if (ct == CRT_FOLD) {      /* (FOLD: a wavefolder, gritty rather than lo-fi: fewer BITS, folded harder) */
                    float dr = 1.0f + (12.0f - fm_log2f(fm_maxf(q, 1.0f) / 0.75f) - 1.0f) * 0.3f;   /* (6 bits: folded about
                                                  * three times over at full level) */
                    float *lp = c_fold_lp(e);
                    for (int c = 0; c < 2; c++) {   /* (a sine's fold: smooth, no corners; then its top softened, above
                                                  * ~5 kHz, so it grinds rather than fizzes) */
                        float t = y[c] * dr * 0.25f; t -= fm_floorf(t);
                        float v = sine_c(t) * 0.7f;
                        lp[c] += (v - lp[c]) * 0.5f; fx[c] = lp[c];
                    }
                } else if (ct == CRT_RING) {      /* (RING: ring-modulated on a note of the key: the root, its fifth or an octave,
                                                  * up with CRUSH RATE) */
                    static const int8_t RI[9] = { 0, 7, 12, 19, 24, 12, 7, 19, 31 };
                    float note = 48.0f + (float)tune_root(e) + (float)RI[e->cr_cnt < 0 ? 0 : (int)(fm_log2f(hz / 1000.0f) * 2.0f + 0.5f) % 9];
                    e->cr_ph += 440.0f * fm_exp2f((note - 69.0f) / 12.0f) / SR; if (e->cr_ph >= 1024.0f) e->cr_ph -= 1024.0f;
                    float m = sine_c(e->cr_ph) * 1.15f;
                    fx[0] = y[0] * m; fx[1] = y[1] * m;
                }
            } else if (pu == PU_SWAP || pu == PU_SCRAMBLE) {   /* (v1.17: on the sequencer, as the hits are dealt: the sound
                                                  * passes as it is) */
                fx[0] = y[0]; fx[1] = y[1];
            } else if (pu == PU_SWELL) {           /* (SWELL, DRIFT's: done above, before the room) */
                fx[0] = y[0]; fx[1] = y[1];
            } else if (pu == PU_GLITCH || pu == PU_REVERSE || pu == PU_SKIP) {   /* the live ones, on the grid from the beat they started on:
                                                  * REVERSE each eighth (or sixteenth) played backwards as the next comes
                                                  * in; GLITCH each sixteenth dealt anew: the groove through, its last
                                                  * sixteenth, 32nd, 64th or triplet repeated, or backwards. Never a
                                                  * repeat of nothing. Each change crossfaded over 1 ms */
                if (e->ch_ph >= e->ch_step) {
                    e->ch_pact = e->ch_act; e->ch_ps0 = e->ch_s0; e->ch_plen = e->ch_len; e->ch_pph = e->ch_ph;
                    e->ch_ph -= e->ch_step; e->ch_s0 = e->pw; e->ch_xf = 44;
                    if (pu == PU_REVERSE) { e->ch_act = CH_REV; e->ch_len = (int)e->ch_step; }
                    else if (pu == PU_SKIP) {     /* SKIP: a skipping CD, hard (v1.19, the owner's: in v1.17 and v1.18 this never
                                                  * ran: the branch above left it out). Every 64th to sixteenth something else,
                                                  * never the same kind of rest twice running: stuck (5-40 ms of what just played,
                                                  * buzzing); a jump back to a hit in the memory; a gap; seldom the music
                                                  * through. Over half of it under a digital error. On the 64th grid from the
                                                  * beat it started on */
                        float bt = 60.0f / e->bpm * SR, r = rng_f(&e->rng); int was = e->cr_cnt;
                        int kind = r < 0.10f ? 0 : r < 0.24f ? 3 : r < 0.62f ? 1 : 2;   /* 0 through, 1 stuck, 2 a jump, 3 a gap */
                        if ((kind == 0 || kind == 3) && (was == 0 || was == 3)) kind = 1 + rng_int(&e->rng, 2);
                        e->ch_step = bt * 0.0625f * (float)(kind == 0 || kind == 3 ? 1 : 1 + rng_int(&e->rng, 4));
                        while (e->ch_step > 8000.0f) e->ch_step *= 0.5f;   /* (slow tempos: inside the memory) */
                        e->ch_act = kind == 0 || kind == 3 ? CH_LIVE : CH_REP;
                        e->ch_len = kind == 1 ? 220 + rng_int(&e->rng, 1600) : 500 + rng_int(&e->rng, 2000);
                        if (kind == 1 && slice_quiet(e, e->ch_s0 - e->ch_len, e->ch_len)) kind = 2;   /* (nothing to stick on: a jump) */
                        if (kind == 2) {
                            int tries = 0;
                            do {                  /* (to a hit: three goes at finding one) */
                                e->ch_s0 = e->pw - e->ch_len - rng_int(&e->rng, PUNCH_BUF - 2 * e->ch_len - 1024 - (int)e->ch_step);
                                while (e->ch_s0 < 0) e->ch_s0 += PUNCH_BUF;
                            } while (slice_quiet(e, e->ch_s0 - e->ch_len, e->ch_len) && ++tries < 3);
                            if (tries == 3) { kind = 0; e->ch_act = CH_LIVE; }
                        }
                        e->cr_cnt = kind; e->cr_gt = kind == 3 ? 0.0f : kind == 0 ? 1.0f : e->skip_nk ? 1.0f : 0.65f;   /* (a hit stuck
                                                  * is far louder than the groove: held down, most with the kick in it) */
                        e->sk_et = rng_chance(&e->rng, kind == 0 ? 0.3f : 0.6f) ? 1.0f : 0.0f;
                        e->sk_div = 3 + rng_int(&e->rng, 10);
                    }
                    else {
                        float r = rng_f(&e->rng); int st = (int)e->ch_step;
                        e->ch_act = r < 0.35f ? CH_LIVE : r < 0.75f ? CH_REP : CH_REV;
                        e->ch_len = e->ch_act == CH_REV ? st : r < 0.45f ? st : r < 0.57f ? st / 2 : r < 0.67f ? st / 4 : st * 2 / 3;
                        if (e->ch_act != CH_LIVE && slice_quiet(e, e->ch_s0 - e->ch_len, e->ch_len)) e->ch_act = CH_LIVE;
                    }
                }
                int gnk = (pu == PU_GLITCH && e->glitch_nk) || (pu == PU_SKIP && e->skip_nk);   /* (GLITCH NO KICK, SKIP NO KICK (its own,
                                                  * v1.17): the kick playing on through it) */
                float gsa = e->k_aL + e->k_aR, gfl = !gnk ? 0.0f : gsa > 1e-6f ? e->k_aL / gsa : 0.5f;
                for (int c = 0; c < 2; c++) {
                    if (pu == PU_REVERSE && e->rev_now >= 0) { fx[c] = y[c]; continue; }   /* (one part's: reversed on its own,
                                                  * above; the grid kept here) */
                    float kf = !gnk ? 0.0f : c ? 1.0f - gfl : gfl, kl = !gnk ? 0.0f : c ? kO1[i] : kO0[i];
                    float v = ch_sample(e, e->ch_act, e->ch_s0, e->ch_len, e->ch_ph, c, y[c], kf, kl);
                    if (e->ch_xf > 0) { float k = (float)e->ch_xf / 44.0f; v += (ch_sample(e, e->ch_pact, e->ch_ps0, e->ch_plen, e->ch_pph, c, y[c], kf, kl) - v) * k; }
                    fx[c] = v;
                }
                if (pu == PU_SKIP) {              /* (SKIP's gaps and its digital error: decimated and crushed to eight levels, each
                                                  * faded in and out over 1 ms; the kick, NO KICK, left out of both) */
                    e->sk_e += (e->sk_et - e->sk_e) * (1.0f / 44.0f); e->cr_g += (e->cr_gt - e->cr_g) * (1.0f / 44.0f);
                    float k0 = gnk ? kO0[i] : 0.0f, k1 = gnk ? kO1[i] : 0.0f, s0 = (fx[0] - k0) * e->cr_g, s1 = (fx[1] - k1) * e->cr_g;
                    if (++e->sk_hn >= e->sk_div) { e->sk_hn = 0; e->crush_v[0] = (float)(int)(s0 * 8.0f) / 7.0f; e->crush_v[1] = (float)(int)(s1 * 8.0f) / 7.0f; }
                    s0 += (e->crush_v[0] - s0) * e->sk_e; s1 += (e->crush_v[1] - s1) * e->sk_e;
                    fx[0] = s0 + k0; fx[1] = s1 + k1;
                }
                e->ch_ph += 1.0f;
                if (e->ch_xf > 0) { e->ch_xf--; e->ch_pph += 1.0f; }
            } else if (e->pu_fwd && e->pu_cap < (int)e->rlen) {   /* capturing: the first pass as it is (its last 1 ms faded
                                                                  * out, as the loop's first fades in: no step between them) */
                int len = (int)e->rlen;
                if (e->pu_cap == len - 48) {      /* (nearly caught: a hit in it? If not, one in the memory before it,
                                                   * whole slices back? If not again, it listens on to the next slice
                                                   * on the grid, the groove playing meanwhile: up to two beats) */
                    int st = slice_with_a_hit(e, e->ps0, len);
                    e->pu_quiet = st == e->ps0 && slice_quiet(e, e->ps0, len - 48) && (float)(e->pu_tries + 1) * (float)len < beat * 2.0f;
                }
                float left = e->rlen - (float)e->pu_cap, fo = left < 44.0f && !e->pu_quiet ? left / 44.0f : 1.0f;
                fx[0] = y[0] * fo; fx[1] = y[1] * fo;
                if (++e->pu_cap >= len) {
                    if (e->pu_quiet) {            /* (the next slice, from here: on the same grid) */
                        e->pu_quiet = 0; e->pu_tries++; e->pu_cap = 0; e->ps0 = (e->pw + 1) % PUNCH_BUF;
                    } else {
                        e->pu_frozen = 1; e->rpos = 0; e->pu_cap = len;
                        e->ps0 = slice_with_a_hit(e, e->ps0, len);   /* (caught between the hits: the nearest slice with
                                                  * one, whole slices back) */
                    }
                }
            } else {                              /* the repeats, GLITCH, REVERSE: the slice looped */
                float len = e->rlen, ph = e->rpos;
                float base = e->pu_fwd ? (float)e->ps0 : (float)e->ps0 - len;   /* (the slice's first sample) */
                float rd = pu == PU_REVERSE ? base + len - 1.0f - ph : base + ph;
                while (rd < 0) rd += (float)PUNCH_BUF;
                float fade = ph < 44.0f ? ph / 44.0f : ph > len - 44.0f ? (len - ph) / 44.0f : 1.0f;
                int i0 = (int)rd % PUNCH_BUF;
                if (e->rep_nk && (pu == PU_REP8 || pu == PU_REP12 || pu == PU_REP16 || pu == PU_REP32)) {
                    /* REPEATS NO KICK: the slice without its kick, the kick playing on live through it */
                    float sa = e->k_aL + e->k_aR, fl = sa > 1e-6f ? e->k_aL / sa : 0.5f, km = 2.0f * from16(e->kmb[i0]);
                    fx[0] = (from16(e->pb[0][i0]) - km * fl) * clamp01(fade) + kO0[i];
                    fx[1] = (from16(e->pb[1][i0]) - km * (1.0f - fl)) * clamp01(fade) + kO1[i];
                } else
                for (int c = 0; c < 2; c++) fx[c] = from16(e->pb[c][i0]) * clamp01(fade);
                e->rpos += 1.0f;
                if (e->rpos >= len) {
                    e->rpos -= len;                /* (the fraction kept: hours of repeats stay on the grid) */
                }
            }
            y[0] += (fx[0] - y[0]) * e->pu_mix; y[1] += (fx[1] - y[1]) * e->pu_mix;
        }
        /* the filter keys: the bottom white key a high-pass from about 350 Hz, the top one a gently sloped low-pass from
         * about 1.5 kHz, further as they're pressed harder; each faded in and out over 25 ms, the filters always running
         * (so nothing starts cold: no click) */
        {
            float st = 1.0f / (0.025f * SR);
            e->lp_c += clampf((lpw > 0 ? 1.0f : 0.0f) - e->lp_c, -st, st);
            e->hp_c += clampf((hpw > 0 ? 1.0f : 0.0f) - e->hp_c, -st, st);
            if (lpw > 0) e->lp_d += (clamp01(lpw - 1.0f) - e->lp_d) * 0.002f;
            if (hpw > 0) e->hp_d += (clamp01(hpw - 1.0f) - e->hp_d) * 0.002f;
            int lon = e->lp_c > 0 || lpw > 0, hon = e->hp_c > 0 || hpw > 0;   /* (each runs only while its key is down or
                                                  * fading: started from rest, faded in over 25 ms from nothing, it never
                                                  * clicks) */
            if (lon || hon) {
                if ((e->pf_cnt++ & 7) == 0) {
                    float fl = 1500.0f * fm_exp2f(-2.0f * e->lp_d), fh = 350.0f * fm_exp2f(2.0f * e->hp_d);
                    for (int c = 0; c < 2; c++) { svf_set_res(&e->plp[c], fl, 0.65f); op_set(&e->plp1[c], fl); svf_set_res(&e->php[c], fh, 0.9f); }
                }
                for (int c = 0; c < 2; c++) {     /* (in series: each filter run once a sample) */
                    if (lon) {
                        float l = svf_lp(&e->plp[c], y[c]) * 0.7f + op_lp(&e->plp1[c], y[c]) * 0.3f;   /* (the low-pass's slope a
                                                  * gentle one: about 9 dB an octave, no bump at its corner) */
                        y[c] += (l - y[c]) * e->lp_c;
                    }
                    if (hon) { float hh = svf_hp(&e->php[c], y[c]); y[c] += (hh - y[c]) * e->hp_c; }
                }
            } else e->pf_cnt = 0;                 /* (from rest: its settings worked out at the first sample) */
            if (!lon && e->plp[0].ic1 != 0) for (int c = 0; c < 2; c++) { e->plp[c].ic1 = e->plp[c].ic2 = 0; e->plp1[c].z = 0; }
            if (!hon && e->php[0].ic1 != 0) for (int c = 0; c < 2; c++) e->php[c].ic1 = e->php[c].ic2 = 0;
        }
        if (!e->pu_frozen || e->pu_rel) { /* (the memory recording again once let go) */ }
        if (!e->pu_frozen) { e->pw = (e->pw + 1) % PUNCH_BUF; if (e->rec_since < PUNCH_BUF) e->rec_since++; }
        else e->rec_since = 0;
        outL[i] = y[0]; outR[i] = y[1];
    }
    e->pk_run *= 0.995f;                         /* (the groove's recent loudest, let go over a couple of seconds) */
    /* a new key while one plays: let go of that first (4 ms), then the new one comes in */
    (void)kb;
}
