/* SPDX-License-Identifier: MPL-2.0 */
/* Expectation Reality: generative percussion for the M-VAVE FM-1, a partner to After Images. Four parts (KICK, SNARE,
 * PERC, HATS), each a pattern on its own length driving a drum engine; REC deals a new groove. Part of fm1-base's
 * unity build (device/unity.c, host/plat_host.c): gfx.c and announce.c are in scope. After Images' app, its pages,
 * its saving and its clock, made over for drums.
 *
 * Controls
 *   K1-K4              at HOME the parts' levels; HOME held + K1-K4 the macros (MOOD, ACTIVITY, EVOLVE, DRIFT); on
 *                      the other pages, their four settings
 *   HOME EDIT SEQ ENV FX LFO GLO ARP   the pages: HOME, SOUND, GROOVE, MIX, SENDS, MOTION, MACROS, MIDI; pressed again
 *                      FX: EFFECTS, TYPES, DELAY; GLO: PERSONALITY, VISUALS, SCALE; ARP: CHANNELS, USB AUDIO
 *   HOME tapped at HOME   the processor's load, and whether saving works
 *   SELECT, SEL        the part the SOUND, GROOVE, MIX and SENDS pages show
 *   PRESET             the chosen part's engine;   ALGORITHM   your saved grooves
 *   REC                a new groove (held: in the same key and tempo); SEL held + REC: the chosen part anew
 *   HOME held + white keys 1-4 mute, 5-8 lock the parts (LOCK: a locked part kept exactly as it is while REC deals the rest)
 *   SAVE               keep the groove; PLAY start / stop;  HOME held + OCT- / OCT+  back and forward through the grooves REC
 *                      replaced; OCT- / OCT+ held as a key is pressed: the key held (to the loop's end, for good); OCT+ alone:
 *                      every hold let go
 *   white keys         punch-ins: the bottom a high-pass, the top a low-pass, between them repeats, pitch, tape stop...
 *   black keys         randomisers: each part's colours thrown at every hit while held (the top one: every part's) */
#include "fastmath.h"
#include "dsp/engine.h"
#include "btdev.h"

static Engine eng PLAT_POOL;

/* ------------------------------------------------------------------ settings */
#define SET_MAGIC 0x45524731u            /* "ERG1" */
#define SET_VER 7                        /* the settings' version (2: MOOD turned round; 3: SCREEN's STYLE; 4: a groove's GENRE; 5: the PUNCH-INS page; 6: TAPE MASH's byte CRUSH TYPE; 7: v2.0, each part where it came from, and RIFF): each update that adds to them moves this on, and
                                          * settings_load brings an older one's forward (nothing saved is ever lost) */
#define NSAVED 16
typedef struct {
    uint32_t magic;
    uint8_t ver, slot, nsaved, playing;  /* slot: the saved groove playing (255: none) */
    uint8_t sync, midi_on, listen, cc_in; /* CLOCK INT / IN / OUT; NOTES OUT; LISTEN (After Images' notes heard); CC IN */
    uint8_t listen_ch, out_ch, palette, peg_n;   /* LISTEN CH (After Images' four layers from here); OUT CH; the screen */
    uint8_t fade, usb_full, usb_lvl, bright;     /* SCREEN's FADE; USB AUDIO's CONTROL (bit 0: FIXED) and OUTPUT (bit 1:
                                                  * CLEAN, the kit without FX's effects), and GAIN; SCREEN's BRIGHT */
    Groove cur;
    Groove saved[NSAVED];
    uint8_t style, sends, bt_on, rep_to; /* sends: PERSONALITY's SENDS, 0 DRY, 1 DEALT (a spare byte, 0 in older settings: DRY).
                                          * bt_on: BT MIDI (ARP four times), bits 0-1: 0 OFF, 1 FIND ME, 2 HOST; bit 2 CLOCK
                                          * THRU (with sync IN), as After Images keeps them. A spare byte, 0 in older
                                          * settings: Bluetooth off, the size and version unchanged. rep_to: REPEATS (FX six
                                          * times): bit 0 the repeat keys, 0 NO KICK (all but the kick loops, the kick
                                          * playing on), 1 ALL; bit 1 GLITCH, 0 ALL, 1 NO KICK. A spare byte, 0 in older
                                          * settings: the repeats NO KICK, GLITCH ALL; bit 2 SKIP (v1.17); bits 3-5 PERSONALITY's
                                          * PERC RIFF (v2.1, RIFF_SET), 0 DEALT.
                                          * style: SCREEN's STYLE: 0 KNOCKOUT (a hit knocks its square out), 1 TONES (the squares in
                                          * greys, a hit flooding one with its colour, fading back to its grey) */
    uint8_t crush_t, crush_bits, crush_rate, rev_to;   /* (5) FX's PUNCH-INS page: CRUSH TYPE (v6; TAPE MASH's 0-100 in 5), CRUSH BITS (1-12),
                                          * CRUSH RATE (CRUSH_HZ's), REVERSE (0 ALL, or the part's 1-4) */
} settings_t;
/* versions 1 to 6 as they were kept: a part 20 bytes, a groove 112 (7 gave each part 8 more). Read into this, then brought
 * into settings_t (from_v6) */
typedef struct { uint8_t b[20]; } PartV6;
typedef struct {
    uint32_t seed;
    uint8_t mood, b1[13], genre, b3[13];     /* (offsets as Groove's: seed 0, mood 4, genre 18) */
    PartV6 p[NPARTS];
} GrooveV6;
typedef struct {
    uint8_t head[20];
    GrooveV6 cur, saved[NSAVED];
    uint8_t style, sends, bt_on, rep_to;
    uint8_t crush_t, crush_bits, crush_rate, rev_to;
} settings6_t;
#define SET_V6_SIZE ((int)sizeof(settings6_t))                         /* (versions 5 and 6: 1932 bytes) */
#define SET_V2_SIZE ((int)__builtin_offsetof(settings6_t, style))     /* (versions 1 and 2: all up to here) */
#define SET_V4_SIZE ((int)__builtin_offsetof(settings6_t, crush_t))   /* (versions 3 and 4: all up to here, 1928 bytes) */
#define NCRUSH_HZ 9
static const uint16_t CRUSH_HZ[NCRUSH_HZ] = { 1000, 2000, 3000, 4000, 6000, 8000, 11000, 16000, 22000 };   /* CRUSH RATE */

static settings_t set;
static void punch_defaults(void) { set.crush_t = CRT_STEP; set.crush_bits = 6; set.crush_rate = 4; set.rev_to = 0; }   /* (as they
                                          * were before the page: CRUSH at 6 kHz and 6 bits, REVERSE on all; v1.17: CRUSH TYPE STEP) */
static uint8_t locks;                            /* LOCK (v2.0): a bit a part, kept while REC deals the others (not saved) */
static uint8_t save_over;
static uint32_t xr_seen, xr_saves, save_end;
#define NPAL 16
#define NPEG_NS 6
static const uint8_t PEG_NS[NPEG_NS] = { 8, 10, 12, 15, 20, 24 };   /* COUNT: squares across */
static uint8_t set_dirty;
static int store_ok = 1;
static uint32_t autosave_at;
#define AUTOSAVE_MS 8000u
enum { SYNC_INT, SYNC_IN, SYNC_OUT, NSYNC };
static const char *const SYNC_NAME[NSYNC + 1] = { "INT", "IN", "OUT", "THRU" };   /* (THRU: IN, passing the clock on) */
#define CLK_IN (set.sync == SYNC_IN)
#define CLK_OUT (set.sync == SYNC_OUT)
#define RIFF_SET ((int)(set.rep_to >> 3 & 7u))   /* PERSONALITY's PERC RIFF (v2.1, kept, as FX SENDS is): 0 DEALT, REC's choice; 1-4 OFF,
                                                  * TIGHT, WALK, LEAP in every groove REC deals */
#define CLK_THRU (set.sync == SYNC_IN && (set.bt_on >> 2 & 1u))   /* CLOCK THRU: following, and the clock, start, stop and
                                                  * song position passed on to USB and Bluetooth, never back where they
                                                  * came from (a clock on the TRS jack on to After Images, say) */
#define BT_MODE (set.bt_on & 3u)                 /* BT MIDI: 0 OFF, 1 FIND ME, 2 HOST */

static void settings_defaults(void)
{
    memset(&set, 0, sizeof set);
    set.magic = SET_MAGIC; set.ver = SET_VER; set.slot = 255;
    set.midi_on = 1; set.listen = 1; set.cc_in = 1; set.sync = SYNC_INT;
    set.listen_ch = 0; set.out_ch = 9; set.palette = 9; set.peg_n = 0;   /* (ACID first) */
    set.fade = 50; set.usb_full = 0; set.usb_lvl = 80; set.bright = 80;
    punch_defaults();
    groove_default(&set.cur);
}

static int settings_ok(void)
{
    if (set.magic != SET_MAGIC || set.ver < 1 || set.ver > SET_VER || set.nsaved > NSAVED || (set.slot != 255 && set.slot >= set.nsaved)) return 0;
    if (set.sync >= NSYNC || set.midi_on > 1 || set.listen > 1 || set.cc_in > 1 || set.listen_ch > 12 || set.out_ch > 15) return 0;
    if (set.palette >= NPAL || set.peg_n >= NPEG_NS || set.fade > 100 || set.usb_full > 3 || set.usb_lvl > 100 || set.bright > 100 || set.style > 1 || set.sends > 1) return 0;
    if (set.crush_t >= NUM_CRT || set.crush_bits < 1 || set.crush_bits > 12 || set.crush_rate >= NCRUSH_HZ || set.rev_to > NPARTS) return 0;
    if (!groove_ok(&set.cur)) return 0;
    for (int i = 0; i < set.nsaved; i++) if (!groove_ok(&set.saved[i])) return 0;
    return 1;
}

/* the settings kept: a version's own, or an older one brought forward (each later version adds its case here, never
 * dropping one), or nothing usable (another firmware's, a first start): the defaults */
static void groove_from_v6(Groove *g, const GrooveV6 *o)
{
    memset(g, 0, sizeof *g);                     /* (each part the groove's own, no RIFF: exactly as it played) */
    memcpy(g, o, __builtin_offsetof(GrooveV6, p));
    for (int p = 0; p < NPARTS; p++) memcpy(&g->p[p], &o->p[p], sizeof(PartV6));
}
_Static_assert(sizeof(GrooveV6) == 112 && __builtin_offsetof(Groove, p) == 32 && __builtin_offsetof(PartP, oseed) == 20
               && __builtin_offsetof(Groove, genre) == __builtin_offsetof(GrooveV6, genre) && __builtin_offsetof(settings_t, cur) == 20
               && sizeof(settings6_t) == 20 + 17 * 112 + 8 && __builtin_offsetof(settings_t, style) == 20 + 17 * sizeof(Groove), "the older settings' layout");
static void settings_load(void)
{
    static union { uint32_t w; uint8_t b[sizeof(settings_t)]; settings6_t o; } u;
    int n = plat_store_load(OBJ_SETTINGS, u.b, sizeof u.b);
    uint32_t magic = n >= 4 ? u.w : 0;
    int ver = n >= 5 ? u.b[4] : 0;
    settings6_t *o = &u.o;
    if (magic == SET_MAGIC && ver == SET_VER && n == (int)sizeof set) memcpy(&set, u.b, sizeof set);
    else if (magic == SET_MAGIC && ((ver == 6 && n == SET_V6_SIZE) || (ver == 5 && n == SET_V6_SIZE) || ((ver == 4 || ver == 3) && n == SET_V4_SIZE)
                                    || ((ver == 2 || ver == 1) && n == SET_V2_SIZE))) {
        /* an older version's, each step brought on in turn. 6 (v1.17 .. v1.19): its grooves' parts 8 bytes shorter. 5 (v0.16
         * .. v1.16): the PUNCH-INS page's first byte TAPE MASH's amount (gone: CRUSH TYPE there, STEP). 4 (v0.10 .. v0.15):
         * no PUNCH-INS page. 3 (v0.3 .. v0.9): each groove's GENRE byte an old, unused delay level: IDM, as they were
         * dealt. 2 (v0.2): no STYLE either. 1 (v0.1): MOOD the other way round */
        if (ver <= 2) o->style = o->sends = o->bt_on = o->rep_to = 0;
        if (ver <= 3) { o->cur.genre = GENRE_IDM; for (int i = 0; i < NSAVED; i++) o->saved[i].genre = GENRE_IDM; }
        if (ver == 1) {
            if (o->cur.mood <= 100) o->cur.mood = (uint8_t)(100 - o->cur.mood);
            for (int i = 0; i < o->head[6] && i < NSAVED; i++) if (o->saved[i].mood <= 100) o->saved[i].mood = (uint8_t)(100 - o->saved[i].mood);
        }
        memset(&set, 0, sizeof set);
        memcpy(&set, o->head, sizeof o->head); set.ver = SET_VER;
        groove_from_v6(&set.cur, &o->cur); for (int i = 0; i < NSAVED; i++) groove_from_v6(&set.saved[i], &o->saved[i]);
        set.style = o->style; set.sends = o->sends; set.bt_on = o->bt_on; set.rep_to = o->rep_to;
        if (ver >= 5) { set.crush_t = ver == 5 ? CRT_STEP : o->crush_t; set.crush_bits = o->crush_bits; set.crush_rate = o->crush_rate; set.rev_to = o->rev_to; }
        else punch_defaults();
        if (settings_ok()) store_ok = plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0;
    }
    else n = -1;
    if (set.bt_on > 7u || (set.bt_on & 3u) > 2u) set.bt_on = 0;
    if (set.rep_to > 63u || RIFF_SET > NUM_RIFFS) set.rep_to = 0;   /* (bit 2, v1.17: SKIP, 0 NO KICK, as older settings have it; bits 3-5, v2.1: PERC RIFF, 0 DEALT) */
    if (n < 0 || !settings_ok()) {
        settings_defaults();
        store_ok = plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0;
    }
    {   /* power-on: a part turned right down was a mute of the moment; it comes back */
        static const uint8_t LEVEL_DEF[NPARTS] = { 85, 72, 62, 58 };
        for (int p = 0; p < NPARTS; p++) if (set.cur.p[p].level < 10) set.cur.p[p].level = LEVEL_DEF[p];
    }
    set.playing = 1;
}

/* ------------------------------------------------------------------ history: the grooves REC replaced (OCT- / OCT+) */
#define NHIST 12
static Groove hist[NHIST];
static int hist_n, hist_at;
static void hist_push(void)
{
    if (hist_at < hist_n) hist_n = hist_at;
    if (hist_n == NHIST) { for (int i = 1; i < NHIST; i++) hist[i - 1] = hist[i]; hist_n--; }
    hist[hist_n++] = set.cur;
    hist_at = hist_n;
}

/* ------------------------------------------------------------------ sound */
#define OUT_GAIN 1.0f                    /* (unity: the volume knob, or USB GAIN at FIXED, at 100) */
#define LIM_CEIL 0.891f                  /* the output's ceiling: -1 dBFS */
static float lim_g = 1.0f;
static volatile int muted;
static float gain_now;
static volatile float out_lvl;
static volatile int save_hold;
static int two_cores;
static uint8_t on2_mask = 0x6u;

static inline float soft(float x)              /* (a last safety, past the limiter: only ever touched above -0.5 dBFS) */
{
    float a = fm_fabsf(x);
    if (a < 0.944f) return x;
    float y = 0.944f + 0.056f * fm_tanhf((a - 0.944f) / 0.056f);
    return x < 0 ? -y : y;
}

#if defined(FM1B_AUDIO_AHEAD) && FM1B_AUDIO_AHEAD
#define AUDIO_AHEAD_BEATS(bpm) ((float)BLKN / SR * (bpm) / 60.0f)   /* (fm1.toml audio_ahead: a block, 5.8 ms, in beats) */
#else
#define AUDIO_AHEAD_BEATS(bpm) 0.0f
#endif
#if defined(FM1B_BLE) && FM1B_BLE
#define MIDI_TO (TO_USB | TO_BLE)       /* (Bluetooth: MIDI out over USB and Bluetooth) */
#else
#define MIDI_TO TO_USB
#endif
static void midi_send(uint32_t pkt) { plat_midi_send(pkt, MIDI_TO); }
static void cc_set(uint8_t *v, uint32_t x) { *v = (uint8_t)(x * 100u / 127u); }

/* MIDI in. After Images' notes, its four layers on LISTEN CH's four channels: heard (busier, the kick leaning into
 * GROUND, LIGHT answered). CC 20-23 the macros, 24-27 the bus's effects, 28-31 MOTION. Clock: its tempo followed, its
 * beat and bar locked to, start and stop obeyed (CLOCK IN). As After Images' own */
static volatile float ext_bpm; static volatile uint32_t ext_at, ext_last;
static uint32_t clk_n;
static int shown_bpm(void) { return eng.ext_bpm > 20.0f ? (int)(eng.ext_bpm + 0.5f) : 40 + set.cur.tempo; }

static void midi_in(void)
{
    uint32_t pkt; int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24 & 0x7Fu, ch = st & 15u, ty = st & 0xF0u;
        if (CLK_THRU && (st == 0xF8u || st == 0xFAu || st == 0xFBu || st == 0xFCu || st == 0xF2u)) {
            uint32_t to = MIDI_TO & ~plat_midi_in_from();   /* (CLOCK THRU: never back where it came from) */
            if (to) plat_midi_send(pkt & ~0xF0u, to);       /* (cable 0) */
        }
        if (st == 0xF8u) {
            static uint32_t count, bt[9]; static int bn, odd;
            uint32_t now = plat_ms(), age = 0;
            if (port == PORT_BLE) {               /* (Bluetooth: when After Images sent it, not when the radio's
                                                  * connection event brought it, bunched: ble_midi_time) */
                age = (plat_ticks24() - plat_midi_in_t24()) / (PLAT_TICKS_PER_US * 1000u);
                if (age > 60u) age = 0;
                now -= age;
            }
            if ((int32_t)(now - ext_last) > 500) { count = 0; bn = 0; }
            ext_last = now;
            if (count++ % 24u == 0) {
                if (bn == 9) { for (int i = 0; i < 8; i++) bt[i] = bt[i + 1]; bn = 8; }
                bt[bn++] = now;
                if (CLK_IN && bn >= 2) {
                    uint32_t one = bt[bn - 1] - bt[bn - 2], all = bt[bn - 1] - bt[0];
                    float b1 = one ? 60000.0f / (float)one : 0.0f, b = 60000.0f * (float)(bn - 1) / (float)(all ? all : 1u);
                    if (ext_bpm > 0 && b1 > 0 && fm_fabsf(b1 - ext_bpm) > 0.04f * ext_bpm && bn > 2) {
                        if (++odd >= 2) { bt[0] = bt[bn - 2]; bt[1] = bt[bn - 1]; bn = 2; b = b1; odd = 0; }
                    } else odd = 0;
                    if (b >= 20.0f && b <= 300.0f) ext_bpm = b;
                }
            }
            if (CLK_IN && set.playing && ++clk_n % 24u == 0) {   /* locked to the leader's beat and bar, not only its tempo */
                float err = (float)(clk_n / 24u) + (float)age * eng.bpm * (1.0f / 60000.0f) - eng.beat;
                err += AUDIO_AHEAD_BEATS(eng.bpm);   /* (our sound comes out a block later than it's made: made that
                                                  * much ahead, so it lands on the leader's beat) */
                err -= 4.0f * fm_floorf(err * 0.25f + 0.5f);
                eng.beat_adj = err;
            }
            if (CLK_IN) ext_at = now;
        } else if ((st == 0xFAu || st == 0xFBu) && CLK_IN) {
            eng.playing = set.playing = 1;
            if (st == 0xFAu) { eng.sync_req = 1; clk_n = 0; }
            else clk_n = (uint32_t)(eng.beat + 0.5f) * 24u;
        }
        else if (st == 0xFCu && CLK_IN) { eng.playing = set.playing = 0; engine_all_off(&eng); }
        else if (ty == 0x90u || ty == 0x80u) {
            if (set.listen && ch >= set.listen_ch && ch < set.listen_ch + 4u) engine_hear(&eng, (int)(ch - set.listen_ch), (int)d1, ty == 0x90u ? (int)d2 : 0);
        } else if (ty == 0xB0u && set.cc_in) {
            uint8_t *g[12] = { &set.cur.mood, &set.cur.activity, &set.cur.evolve, &set.cur.drift, &set.cur.room, &set.cur.dtime,
                               &set.cur.pan, &set.cur.comp,   /* (as the EFFECTS page's knobs) */ &set.cur.link, &set.cur.warp, &set.cur.flow, &set.cur.chaos };
            if (d1 == 25u) set.cur.dtime = (uint8_t)(d2 * (uint32_t)NUM_DTIMES / 128u);   /* (DELAY TIME: its steps) */
            else if (d1 >= 20u && d1 < 32u) cc_set(g[d1 - 20u], d2);
        }
    }
    if (ext_bpm > 0 && plat_ms() - ext_at > 1000u) ext_bpm = 0;
    eng.ext_bpm = CLK_IN ? ext_bpm : 0.0f;
}

static void parts_job(uint32_t mask) { for (int p = 0; p < NPARTS; p++) if (mask >> p & 1u) engine_block_part(&eng, p); }
static void core2_job(uint32_t mask) { parts_job(mask); engine_block_reverb(&eng); }   /* (the second core's: its parts, the reverb) */
static uint8_t balance(void)             /* the split that leaves the busier core least to do */
{
    uint8_t best = 0x6u; float best_t = 1e30f, total = 0;
    for (int p = 0; p < NPARTS; p++) total += eng.cost[p];
    total += eng.rv_cost;
    if (total <= 0) return best;
    for (uint8_t m = 0; m < 15; m++) {
        float t2 = eng.rv_cost;                  /* (the reverb: always the second core's) */
        for (int p = 0; p < NPARTS; p++) if (m >> p & 1u) t2 += eng.cost[p];
        float t1 = total - t2, t = t2 > t1 ? t2 : t1;
        if (t < best_t - 1.0f) { best_t = t; best = m; }
    }
    return best;
}
static volatile uint32_t c2_late;

static volatile int vol_ready;            /* the volume knob's reading settled (app_frame) */
static volatile int audio_in;             /* the sound come in at power-on (faded in): drops counted from then */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static float L[BLKN], R[BLKN];
    /* the volume knob: its bottom few percent silent (the knob rarely reads a true 0 there, and the drums' hits came
     * through faintly), the rest as it was */
    float mq = (float)master_q12 < 6.0f ? 0.0f : ((float)master_q12 - 6.0f) / (4096.0f - 6.0f);
    float g = muted || save_hold ? 0.0f : mq * OUT_GAIN;
    /* power-on: silent until the volume knob has really been read (the FM-1 starts it at halfway and eases it to the
     * knob a step each pass of its loop, slow while it's busy starting: turned down, that was a blast), at least 0.8 s,
     * then faded in over 0.3 s */
    static uint32_t since_boot, since_ok;
    if (since_ok < (uint32_t)(0.3f * SR)) {
        if (since_boot < (uint32_t)(0.8f * SR)) since_boot += n; else if (vol_ready) since_ok += n;
        g *= clamp01((float)since_ok / (0.3f * SR));
    } else audio_in = 1;
    if (set.usb_full & 1) { float u = (float)set.usb_lvl * 0.01f; g *= u * u; }
    int nsub = (int)(n / BLK);
    if (nsub > ENGINE_SUB) nsub = ENGINE_SUB;
    midi_in();
    eng.midi_on = set.midi_on; eng.midi_ch = set.out_ch; eng.midi_clock = CLK_OUT;
    {   static int was_out = -1; int out = CLK_OUT;
        if (was_out >= 0 && out != was_out && set.playing) { if (out) eng.sync_req = 1; plat_midi_send(0x0Fu | (out ? 0xFAu : 0xFCu) << 8, MIDI_TO); }
        was_out = out;
    }
    engine_block_begin(&eng, nsub);
    uint8_t mask = two_cores && plat_cpu2_on() ? on2_mask : 0;
    int sent = two_cores && plat_cpu2_on() && plat_cpu2_run(core2_job, mask);
    parts_job(sent ? (uint32_t)(~mask & 0xFu) : 0xFu);
    if (sent && plat_cpu2_wait() != 0) { c2_late++; core2_job(mask); }
    if (!sent) engine_block_reverb(&eng);
    engine_block_mix(&eng, L, R);
    if (two_cores) on2_mask = balance();
    uint32_t frames = n < (uint32_t)(nsub * BLK) ? n : (uint32_t)(nsub * BLK);
    for (uint32_t i = 0; i < frames; i++) {
        gain_now += (g - gain_now) * 0.002f;
        out_lvl += (fm_fabsf(L[i]) + fm_fabsf(R[i]) - out_lvl) * 0.0005f;
        /* the limiter: the two sides together, held under -1 dBFS (a peak over it turned down at once, let back up over
         * ~80 ms), so neither the speaker, the line out nor a recorder is ever driven past full scale */
        float l = L[i] * gain_now, r = R[i] * gain_now, pk = fm_maxf(fm_fabsf(l), fm_fabsf(r));
        if (pk * lim_g > LIM_CEIL) lim_g = LIM_CEIL / pk; else lim_g += (1.0f - lim_g) * 0.00028f;
        lr[2 * i] = (int32_t)(soft(l * lim_g) * 8388000.0f);
        lr[2 * i + 1] = (int32_t)(soft(r * lim_g) * 8388000.0f);
    }
}

void app_panic(void) { muted = 1; gain_now = 0; }

void app_init(void)
{
    dsp_init(); drums_init();
    settings_load(); locks = 0;
    set.cur.tempo = 100 - 40;                    /* (100 BPM at every power-on; from then on only you change it) */
    save_end = plat_ms() | 1u;
    engine_init(&eng, &set.cur);
    eng.clock = plat_ticks24;
    eng.midi = midi_send;
    eng.playing = set.playing;
    two_cores = plat_cpu2_set(1) == 0;
}

#ifdef PLAT_HOST
#define TA_RECORD
#include "tests/textaudit.h"                /* (the simulator only: the screen's text checked; not in the firmware) */
#undef TA_RECORD
#define cv_text ta_text
#endif

/* ------------------------------------------------------------------ text */
static void text_cat(char *d, const char *s) { while (*d) d++; while (*s) *d++ = *s++; *d = 0; }
static int strlen_(const char *s) { int n = 0; while (s[n]) n++; return n; }
static void int_text(int32_t v, char *b)
{
    char t[12]; int n = 0; uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do t[n++] = (char)('0' + u % 10u); while ((u /= 10u) && n < 11);
    if (v < 0) *b++ = '-';
    while (n) *b++ = t[--n];
    *b = 0;
}
static const char *const NOTE_NAME[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

/* ------------------------------------------------------------------ the pages */
enum { PG_HOME, PG_SOUND, PG_SEQ, PG_MIX, PG_SENDS, PG_FXBUS, PG_TYPES, PG_DELAY, PG_PUNCH, PG_REPEATS, PG_MOTION, PG_MACROS, PG_GENRE, PG_SCREEN, PG_SCALE,
       PG_MIDI, PG_CHAN, PG_USB, PG_BT, NPAGES };
static const char *const PAGE_NAME[NPAGES] = { "HOME", "SOUND", "GROOVE", "MIX", "SENDS", "EFFECTS", "TYPES", "DELAY", "PUNCH-INS", "REPEATS", "MOTION",
                                                "MACROS", "PERSONALITY", "VISUALS", "SCALE", "MIDI", "CHANNELS", "USB AUDIO", "BLUETOOTH" };
static const uint8_t PAGE_BTN[NPAGES] = { B_HOME, B_EDIT, B_SEQ, B_ENV, B_FX, B_FX, B_FX, B_FX, B_FX, B_FX, B_LFO, B_GLO, B_GLO, B_GLO, B_GLO, B_ARP, B_ARP, B_ARP, B_ARP };
enum { K_NONE, K_PCT, K_ENGINE, K_GEN, K_LEN, K_RATE, K_PITCH, K_PAN, K_TONE, K_SEND, K_RT, K_CT, K_DT, K_PT, K_DTIME,
       K_KEY, K_SCALE, K_TEMPO, K_ONOFF, K_SYNC, K_LCH, K_CH, K_PEGN, K_REC, K_ULVL, K_DECAY, K_ROUTE, K_STYLE, K_GENRE, K_RIFF, K_DEALT,
       K_BITS, K_CRATE, K_CRT, K_REVTO, K_REPTO, K_GLTO, K_SKTO, K_BT, K_BTDEV, K_BTLINK };   /* (K_BT on: Bluetooth's) */
typedef struct { const char *name; uint8_t kind, where; uint16_t off; } Knob;   /* where: 0 the groove, 1 the part, 2 the settings */
#define GO(f) (uint16_t)__builtin_offsetof(Groove, f)
#define PO(f) (uint16_t)__builtin_offsetof(PartP, f)
#define SO(f) (uint16_t)__builtin_offsetof(settings_t, f)
static const Knob PAGES[NPAGES][4] = {
    { { "MOOD", K_PCT, 0, GO(mood) }, { "ACTIVITY", K_PCT, 0, GO(activity) }, { "EVOLVE", K_PCT, 0, GO(evolve) }, { "DRIFT", K_PCT, 0, GO(drift) } },
    { { "ENGINE", K_ENGINE, 1, PO(engine) }, { "TONE", K_TONE, 1, PO(tone) }, { "WEIGHT", K_PCT, 1, PO(weight) }, { "ENTROPY", K_PCT, 1, PO(entropy) } },
    { { "TYPE", K_GEN, 1, PO(gen) }, { "LENGTH", K_LEN, 1, PO(len) }, { "DENSITY", K_PCT, 1, PO(density) }, { "RATE", K_RATE, 1, PO(rate) } },
    { { "LEVEL", K_PCT, 1, PO(level) }, { "DECAY", K_DECAY, 1, PO(decay) }, { "PITCH", K_PITCH, 1, PO(pitch) }, { "PAN", K_PAN, 1, PO(pan) } },
    /* the three effects pages in the same order: REVERB, DELAY, PAN, COMP */
    { { "REVERB", K_SEND, 1, PO(s_room) }, { "DELAY", K_SEND, 1, PO(s_delay) }, { "PAN", K_SEND, 1, PO(s_pan) }, { "COMP", K_SEND, 1, PO(s_comp) } },
    { { "REVERB SIZE", K_PCT, 0, GO(room) }, { "DELAY TIME", K_DTIME, 0, GO(dtime) }, { "PAN AMOUNT", K_PCT, 0, GO(pan) }, { "COMP AMOUNT", K_PCT, 0, GO(comp) } },
    { { "REVERB TYPE", K_RT, 0, GO(room_t) }, { "DELAY TYPE", K_DT, 0, GO(delay_t) }, { "PAN TYPE", K_PT, 0, GO(pan_t) }, { "COMP TYPE", K_CT, 0, GO(comp_t) } },
    { { "FEEDBACK", K_PCT, 0, GO(dfb) }, { "GLITCH", K_PCT, 0, GO(glitch) }, { "", K_NONE, 0, 0 }, { "", K_NONE, 0, 0 } },
    /* the white keys' effects, tuned (the settings', not a groove's: REC leaves them) */
    { { "CRUSH TYPE", K_CRT, 2, SO(crush_t) }, { "CRUSH BITS", K_BITS, 2, SO(crush_bits) }, { "CRUSH RATE", K_CRATE, 2, SO(crush_rate) }, { "REVERSE", K_REVTO, 2, SO(rev_to) } },
    { { "REPEATS", K_REPTO, 2, SO(rep_to) }, { "GLITCH", K_GLTO, 2, SO(rep_to) }, { "SKIP", K_SKTO, 2, SO(rep_to) }, { "", K_NONE, 2, 0 } },   /* (the
                                                  * repeat keys, 1/8 to 1/32, and GLITCH: the whole kit, or all but the kick) */
    { { "LINK", K_PCT, 0, GO(link) }, { "WARP", K_PCT, 0, GO(warp) }, { "FLOW", K_PCT, 0, GO(flow) }, { "CHAOS", K_PCT, 0, GO(chaos) } },
    { { "MOOD", K_PCT, 0, GO(mood) }, { "ACTIVITY", K_PCT, 0, GO(activity) }, { "EVOLVE", K_PCT, 0, GO(evolve) }, { "DRIFT", K_PCT, 0, GO(drift) } },
    { { "PERSONALITY", K_GENRE, 0, GO(genre) }, { "", K_NONE, 0, 0 }, { "FX SENDS", K_DEALT, 2, SO(sends) }, { "PERC RIFF", K_RIFF, 2, SO(rep_to) } },   /* (SENDS on
                                                  * the third: PERSONALITY's long name and value need the room beside it) */
    { { "COUNT", K_PEGN, 2, SO(peg_n) }, { "FADE", K_PCT, 2, SO(fade) }, { "BRIGHT", K_PCT, 2, SO(bright) }, { "STYLE", K_STYLE, 2, SO(style) } },
    { { "KEY", K_KEY, 0, GO(key) }, { "SCALE", K_SCALE, 0, GO(scale) }, { "SWING", K_PCT, 0, GO(swing) }, { "TEMPO", K_TEMPO, 0, GO(tempo) } },
    { { "CLOCK", K_SYNC, 2, SO(sync) }, { "NOTES OUT", K_ONOFF, 2, SO(midi_on) }, { "LISTEN", K_ONOFF, 2, SO(listen) }, { "CC IN", K_ONOFF, 2, SO(cc_in) } },
    { { "LISTEN CH", K_LCH, 2, SO(listen_ch) }, { "OUT CH", K_CH, 2, SO(out_ch) }, { "FOLLOW", K_ONOFF, 0, GO(follow) }, { "", K_NONE, 2, 0 } },
    { { "OUTPUT", K_ROUTE, 2, SO(usb_full) }, { "", K_NONE, 2, 0 }, { "CONTROL", K_REC, 2, SO(usb_full) }, { "GAIN", K_ULVL, 2, SO(usb_lvl) } },
    { { "BT MIDI", K_BT, 2, SO(bt_on) }, { "DEVICE", K_BTDEV, 2, 0 }, { "", K_NONE, 2, 0 }, { "CONNECT", K_BTLINK, 2, 0 } },   /* (the
                                                  * BLUETOOTH page: DEVICE's name has the third's room) */
};
static int page_has_part(int pg) { return pg == PG_SOUND || pg == PG_SEQ || pg == PG_MIX || pg == PG_SENDS; }

#define C_TXT RGB(232, 232, 232)
#define C_SUB RGB(150, 150, 160)
#define C_RULE RGB(40, 40, 48)
#define C_WELL RGB(30, 30, 36)
#define C_RED RGB(255, 90, 78)
/* each part its colour, everywhere: the palettes REC deals, KICK SNARE PERC HATS, four clearly different hues each
 * (After Images' nine, ACID and ULTRAVIOLET, and five more neon ones) */
static const uint16_t LPAL[NPAL][NPARTS] = {
    { RGB(255, 72, 64), RGB(70, 140, 255), RGB(70, 230, 110), RGB(240, 240, 240) },    /* classic */
    { RGB(225, 45, 75), RGB(150, 85, 255), RGB(255, 150, 50), RGB(255, 235, 165) },    /* sunset */
    { RGB(45, 95, 235), RGB(255, 110, 90), RGB(60, 230, 210), RGB(255, 225, 240) },    /* ocean */
    { RGB(150, 70, 255), RGB(255, 60, 170), RGB(60, 215, 255), RGB(205, 255, 90) },    /* neon */
    { RGB(225, 45, 30), RGB(40, 190, 180), RGB(255, 180, 45), RGB(255, 240, 205) },    /* ember */
    { RGB(95, 180, 50), RGB(185, 70, 175), RGB(245, 205, 60), RGB(215, 255, 235) },    /* forest */
    { RGB(90, 135, 215), RGB(215, 100, 55), RGB(150, 205, 115), RGB(245, 245, 245) },  /* slate */
    { RGB(30, 175, 95), RGB(235, 60, 125), RGB(95, 180, 255), RGB(250, 250, 165) },    /* jade */
    { RGB(215, 120, 20), RGB(100, 85, 230), RGB(205, 230, 60), RGB(255, 222, 205) },   /* amber */
    { RGB(215, 255, 0), RGB(255, 0, 168), RGB(0, 229, 255), RGB(255, 255, 255) },      /* acid */
    { RGB(138, 43, 255), RGB(255, 0, 247), RGB(0, 240, 255), RGB(244, 232, 255) },     /* ultraviolet */
    /* the neon five: every colour at full saturation, as ACID and ULTRAVIOLET */
    { RGB(255, 32, 64), RGB(0, 255, 159), RGB(61, 92, 255), RGB(255, 242, 0) },        /* laser */
    { RGB(57, 255, 20), RGB(255, 0, 230), RGB(0, 200, 255), RGB(255, 230, 0) },        /* toxic */
    { RGB(255, 46, 151), RGB(0, 245, 212), RGB(255, 159, 28), RGB(181, 255, 58) },     /* miami */
    { RGB(255, 94, 0), RGB(0, 225, 255), RGB(200, 0, 255), RGB(228, 255, 26) },        /* plasma */
    { RGB(255, 0, 85), RGB(0, 255, 102), RGB(123, 97, 255), RGB(255, 222, 0) },        /* candy */
};
static uint16_t PART_C[NPARTS] = { RGB(215, 255, 0), RGB(255, 0, 168), RGB(0, 229, 255), RGB(255, 255, 255) };
static void palette_apply(void) { for (int p = 0; p < NPARTS; p++) PART_C[p] = LPAL[set.palette % NPAL][p]; }

static struct {
    uint32_t btn, keys;
    int page, sel;
    int last_knob; uint32_t knob_at;
    char pop_t[28], pop_s[28], pop_3[64]; uint16_t pop_c; uint32_t pop_until;
    uint32_t list_until;
    uint32_t rec_t; int rec_used, sel_used, home_used; uint8_t roll_mask;
    uint32_t panel_until; int panel_kind;
    uint32_t last_view, last_head;
    float t;
    uint32_t uiq_tail;
    uint32_t splash_t0; int splash_on, touched;
    uint8_t pu_order[16], pu_n;           /* the white keys playing (held or latched), in the order pressed: the newest
                                          * plays, alone (v0.16: the filters too, for the processor's sake; FILL alongside;
                                          * the black keys still together: snare, perc and hats latched, the kick left) */
    /* the holds: OCT- held as a key is pressed latches it to the loop's end, OCT+ for good; pressed again, it's let go;
     * OCT+ alone lets every hold go. w: the white keys, b: the black; until: the tick it ends (0 for good) */
    uint32_t mute_keys;                  /* (the white keys pressed for mutes, HOME held: kept from the punch-ins till let go) */
    uint16_t lat_w, lat_b; uint32_t lat_w_until[16], lat_b_until[11]; float lat_w_dep[16], lat_b_dep[11];
    int oct_used[2], kept_ok;
    int pu_shown;
    uint8_t pend_kind, pend_slot; uint32_t swaps_seen;   /* (a groove waiting for the loop's end: REC's, a slot's, history's) */
} ui;

static void settings_apply(void);
static const Knob *knob_of(int pg, int k) { return &PAGES[pg][k]; }
static uint8_t *knob_ptr(int pg, int k)
{
    const Knob *kn = knob_of(pg, k);
    if (kn->where == 1) return (uint8_t *)&set.cur.p[ui.sel] + kn->off;
    if (kn->where == 2) return (uint8_t *)&set + kn->off;
    return (uint8_t *)&set.cur + kn->off;
}

enum { BT_OFF, BT_FINDME, BT_HOST };            /* BT MIDI (ARP four times; kept): OFF; FIND ME, found by an iPad, a Mac
                                                  * or another FM-1 set to HOST (it waits, advertising); HOST, it looks
                                                  * for a device (After Images) while the page is up and connects to it.
                                                  * One link at a time: looking, it can't be found. As After Images' */
#define BT_ON (BT_MODE != BT_OFF)
int app_ble_load(struct plat_ble_rec *r) { (void)r; return 0; }   /* (Bluetooth's record kept nowhere: no pairing, and
                                                  * the address and the name come from this FM-1's own ID every start) */
int app_ble_save(const struct plat_ble_rec *r) { (void)r; return 1; }
int app_bt_at_boot(void) { return FM1B_BLE && BT_ON; }

static const char *bt_hint(void)                 /* the line under the page's name: this FM-1's name as an iPad, a Mac or
                                                  * After Images lists it ("FM-1 " and four hex digits from its own ID,
                                                  * device/bt_own.c's), and whether anything is connected; in HOST the
                                                  * devices' line (LOOKING FOR MIDI DEVICES, CONNECTED: ...). As After Images' */
{
    static char s[40];
    static const char hex[] = "0123456789ABCDEF";
    const uint8_t *u = plat_chip_uid();
    uint32_t h = 0, i = 1;
    while (u && i < 16u && u[i] == u[0]) i++;
    s[0] = 0;
    if (!FM1B_BLE) { text_cat(s, "NO BLUETOOTH IN THIS BUILD"); return s; }
    if (!BT_ON) { text_cat(s, "OFF: THE RADIO QUIET"); return s; }
    int st = plat_ble_state();
    if (st != BLE_READY) { text_cat(s, st == BLE_FAILED ? "BLUETOOTH FAILED TO START" : "STARTING"); return s; }
    if (BT_MODE == BT_HOST) {
        btdev_title(s);
        for (char *c = s; *c; c++) if (*c >= 'a' && *c <= 'z') *c = (char)(*c - 32);
        return s;
    }
    text_cat(s, "FM-1 ");
    if (u && i < 16u) {
        char n[5];
        h = 2166136261u;
        for (i = 0; i < 16u; i++) h = (h ^ u[i]) * 16777619u;
        h ^= h >> 16;
        for (i = 0; i < 4u; i++) n[i] = hex[h >> (12u - 4u * i) & 15u];
        n[4] = 0; text_cat(s, n);
    }
    text_cat(s, plat_ble_connected() ? ": CONNECTED" : plat_ble_linked() ? ": LINKED" : ": WAITING");
    return s;
}

static void bt_dev_text(char *s)                 /* DEVICE: the one connecting or connected, or the pick of those found */
{
    char n[21];
    if (BT_MODE != BT_HOST) { text_cat(s, "-"); return; }
    if (btdev_busy()) { text_cat(s, btdev_name()); return; }
    if (btdev_found(btdev_pick(), n, 0)) { text_cat(s, n); return; }
    text_cat(s, plat_ble_state() == BLE_READY ? "SEARCHING" : "-");
}

static void knob_text(int pg, int k, char *s)
{
    const Knob *kn = knob_of(pg, k); uint8_t v = *knob_ptr(pg, k);
    s[0] = 0;
    switch (kn->kind) {
    case K_NONE: break;
    case K_SEND: if (!v) text_cat(s, "DRY"); else int_text(v, s); break;
    case K_REC: text_cat(s, v & 1 ? "FIXED" : "MASTER"); break;
    case K_ROUTE: text_cat(s, v >> 1 & 1 ? "CLEAN" : "MIX"); break;
    case K_STYLE: text_cat(s, v ? "TONES" : "KNOCKOUT"); break;
    case K_ULVL: int_text(v, s); break;
    case K_TONE: if (v >= 48 && v <= 52) text_cat(s, "OPEN"); else { text_cat(s, v < 50 ? "LP " : "HP "); int_text(v < 50 ? (50 - v) * 2 : (v - 50) * 2, s + strlen_(s)); } break;
    case K_PEGN: int_text(PEG_NS[v % NPEG_NS], s); break;
    case K_SYNC: text_cat(s, SYNC_NAME[CLK_THRU ? NSYNC : v % NSYNC]); break;
    case K_ENGINE: text_cat(s, ENGINE_NAME[v % NUM_ENGINES]); break;
    case K_GEN: text_cat(s, GEN_NAME[v % NUM_GENS]); break;
    case K_LEN: int_text(v, s); break;
    case K_RATE: text_cat(s, RATE_NAME[v % NUM_RATES]); break;
    case K_GENRE: text_cat(s, GENRE_NAME[v % NUM_GENRES]); break;
    case K_RIFF: { unsigned r = (unsigned)v >> 3 & 7u; text_cat(s, r ? RIFF_NAME[(r - 1u) & 3u] : "DEALT"); break; }
    case K_DEALT: text_cat(s, v ? "DEALT" : "DRY"); break;
    case K_BITS: int_text(v, s); text_cat(s, v == 1 ? " BIT" : " BITS"); break;
    case K_CRATE: { int hz = CRUSH_HZ[v % NCRUSH_HZ]; int_text(hz / 1000, s); text_cat(s, " KHZ"); break; }
    case K_REVTO: text_cat(s, v ? PART_NAME[(v - 1) % NPARTS] : "ALL"); break;
    case K_CRT: text_cat(s, CRT_NAME[v % NUM_CRT]); break;
    case K_REPTO: text_cat(s, v & 1 ? "ALL" : "NO KICK"); break;   /* (0, as older settings have it: NO KICK) */
    case K_GLTO: text_cat(s, v >> 1 & 1 ? "NO KICK" : "ALL"); break;   /* (0, as older settings have it: ALL) */
    case K_SKTO: text_cat(s, v >> 2 & 1 ? "ALL" : "NO KICK"); break;   /* (v1.17: 0, as older settings have it: NO KICK) */
    case K_PITCH: { int o = (int8_t)v; if (o > 0) text_cat(s, "+"); int_text(o, s + (o > 0));
        int n = engine_part_note(&eng, ui.sel, o);   /* (v1.15: the note it lands on, in key) */
        if (n >= 0 && n < 128) { text_cat(s, " "); text_cat(s, NOTE_NAME[n % 12]); int_text(n / 12 - 1, s + strlen_(s)); }
        break; }
    case K_PAN: if (v >= 49 && v <= 51) text_cat(s, "C"); else { text_cat(s, v < 50 ? "L" : "R"); int_text(v < 50 ? 50 - v : v - 50, s + 1); } break;
    case K_DECAY: { int d = (int)v - 50; if (!d) text_cat(s, "AS DEALT"); else { if (d > 0) text_cat(s, "+"); int_text(d, s + strlen_(s)); } break; }
    case K_RT: text_cat(s, RT_NAME[v % NUM_RT]); break;
    case K_CT: text_cat(s, CT_NAME[v % NUM_CT]); break;
    case K_DT: text_cat(s, DT_NAME[v % NUM_DT]); break;
    case K_PT: text_cat(s, PT_NAME[v % NUM_PT]); break;
    case K_DTIME: text_cat(s, DTIME_NAME[v % NUM_DTIMES]); break;
    case K_KEY: text_cat(s, NOTE_NAME[v % 12]); break;
    case K_SCALE: text_cat(s, SCALES[v % NUM_SCALES].name); break;
    case K_TEMPO: if (eng.ext_bpm > 20.0f) { int_text(shown_bpm(), s); text_cat(s, " IN"); } else int_text(40 + v, s); break;
    case K_ONOFF: text_cat(s, v ? "ON" : "OFF"); break;
    case K_BT: text_cat(s, BT_MODE == BT_HOST ? "HOST" : BT_MODE == BT_FINDME ? "FIND ME" : "OFF"); break;
    case K_BTDEV: bt_dev_text(s); break;
    case K_BTLINK: text_cat(s, BT_MODE != BT_HOST ? "-" : btdev_ready() ? "ON" : btdev_busy() ? "WAIT" : "OFF"); break;
    case K_LCH: { int_text(v + 1, s); text_cat(s, "-"); char n[4]; int_text(v + 4, n); text_cat(s, n); break; }
    case K_CH: int_text(v + 1, s); break;
    default: int_text(v, s); break;
    }
}
/* ENGINE on the knob grouped by part (the kicks, the snares, the perc, the hats), each group's newer five after its
 * older; kept in a groove by its own number */
static const uint8_t ENG_ORD[NUM_ENGINES] = {
    D_MEMBRANE, D_BOX, D_FMKICK, D_808, D_PING, D_FOLD, D_TAPE, D_THUD, D_RUMBLE, D_PUNCH, D_BOOM, D_MICRO, D_DEEP, D_DUB, D_SQUASH, D_DISTORT, D_KNOCK, D_RUBBER, D_TORN,
    D_WIRES, D_GRAIN, D_CRACK, D_CLAP, D_BENT, D_RIM, D_SNAP, D_BRUSH, D_SYNTH, D_SPRING, D_BREAK, D_NEURO, D_GATE, D_CRUNCH, D_AMEN, D_TIGHT, D_FRAG, D_MODEM,
    D_MATERIAL, D_FMPERC, D_STRING, D_FOLEY, D_BLOCK, D_TABLA, D_HAND, D_TINE, D_BOTTLE, D_BLIP, D_CLONK, D_SHARD, D_LOG, D_COIL, D_THROAT, D_DRIP, D_MARBLE,
    D_METAL, D_DUST, D_DIGITAL, D_VOX, D_CLICK, D_SHAKER, D_FMHAT, D_AIR, D_CHIP, D_FOIL, D_RIDE, D_PIXEL, D_TICK, D_STATIC, D_SIZZLE, D_TIN, D_KEYS };
static int eng_pos(int e) { for (int i = 0; i < NUM_ENGINES; i++) if (ENG_ORD[i] == e) return i; return 0; }

/* SEQ's RATE on the knob slow to fast (1/8, 1/8T, 1/16, 1/16T, 1/32); kept in a groove by its own number, as saved
 * grooves have it */
static const uint8_t RATE_ORD[NUM_RATES] = { R_8, R_8T, R_16, R_16T, R_32 };
static int rate_pos(int r) { for (int i = 0; i < NUM_RATES; i++) if (RATE_ORD[i] == r) return i; return 0; }

static float knob_frac(int pg, int k)
{
    const Knob *kn = knob_of(pg, k); uint8_t v = *knob_ptr(pg, k);
    switch (kn->kind) {
    case K_NONE: return 0.0f;
    case K_REC: return (float)(v & 1);
    case K_ROUTE: return (float)(v >> 1 & 1);
    case K_STYLE: return (float)v;
    case K_PEGN: return (float)v / (NPEG_NS - 1);
    case K_SYNC: return (float)(CLK_THRU ? NSYNC : v) / NSYNC;
    case K_ENGINE: return (float)eng_pos((int)(v % NUM_ENGINES)) / (NUM_ENGINES - 1);
    case K_GEN: return (float)v / (NUM_GENS - 1);
    case K_LEN: return (float)(v - MINLEN) / (float)(MAXLEN - MINLEN);
    case K_RATE: return (float)rate_pos((int)(v % NUM_RATES)) / (NUM_RATES - 1);
    case K_GENRE: return (float)v / (NUM_GENRES - 1);
    case K_RIFF: return (float)(v >> 3 & 7) / NUM_RIFFS;
    case K_DEALT: return (float)v;
    case K_BITS: return (float)(v - 1) / 11.0f;
    case K_CRATE: return (float)v / (NCRUSH_HZ - 1);
    case K_REVTO: return (float)v / NPARTS;
    case K_CRT: return (float)v / (NUM_CRT - 1);
    case K_REPTO: return (float)(v & 1);
    case K_GLTO: return (float)(v >> 1 & 1);
    case K_SKTO: return (float)(v >> 2 & 1);
    case K_PITCH: return ((float)(int8_t)v + 24.0f) / 48.0f;
    case K_RT: return (float)v / (NUM_RT - 1);
    case K_CT: return (float)v / (NUM_CT - 1);
    case K_DT: return (float)v / (NUM_DT - 1);
    case K_PT: return (float)v / (NUM_PT - 1);
    case K_DTIME: return (float)v / (NUM_DTIMES - 1);
    case K_KEY: return (float)v / 11.0f;
    case K_SCALE: return (float)v / (NUM_SCALES - 1);
    case K_TEMPO: return (float)v / 160.0f;
    case K_ONOFF: return v ? 1.0f : 0.0f;
    case K_BT: return (float)BT_MODE * 0.5f;
    case K_BTDEV: { int n = btdev_count(); return n > 1 ? (float)btdev_pick() / (float)(n - 1) : (float)(n > 0); }
    case K_BTLINK: return btdev_ready() ? 1.0f : btdev_busy() ? 0.5f : 0.0f;
    case K_LCH: return (float)v / 12.0f;
    case K_CH: return (float)v / 15.0f;
    default: return (float)v / 100.0f;
    }
}

/* ------------------------------------------------------------------ messages */
static void say_text(const char *a, const char *b)
{
    if (!ann_on()) return;
    char t[72] = "";
    text_cat(t, a); text_cat(t, " "); text_cat(t, b);
    ann_say(t, 0, ANN_NOW);
}
void app_say(const char *a, const char *b)
{
    int i;
    for (i = 0; i < 27 && a && a[i]; i++) ui.pop_t[i] = a[i];
    ui.pop_t[i] = 0;
    for (i = 0; i < 27 && b && b[i]; i++) ui.pop_s[i] = b[i];
    ui.pop_s[i] = 0;
    ui.pop_3[0] = 0; ui.pop_c = C_TXT;
    ui.pop_until = plat_ms() + 1500u;
    ui.list_until = 0;
    say_text(ui.pop_t, ui.pop_s);
}
static void pop(const char *a, const char *b, uint16_t c) { app_say(a, b); ui.pop_c = c; }
static void pop_engines(const Groove *g)         /* (the four engines) */
{
    for (int p = 0; p < NPARTS; p++) { if (p) text_cat(ui.pop_3, " "); text_cat(ui.pop_3, ENGINE_NAME[g->p[p].engine]); }
}
static void pop_types(int rt, int dt, int pt, int ct)
{
    text_cat(ui.pop_3, RT_NAME[rt]); text_cat(ui.pop_3, " "); text_cat(ui.pop_3, DT_NAME[dt]);
    text_cat(ui.pop_3, " "); text_cat(ui.pop_3, PT_NAME[pt]); text_cat(ui.pop_3, " "); text_cat(ui.pop_3, CT_NAME[ct]);
}

/* ------------------------------------------------------------------ actions */
static void changed(void) { set_dirty = 1; autosave_at = plat_ms() + AUTOSAVE_MS; }
static void groove_label(char *t)
{
    groove_name(set.cur.seed, t);
    if (set.slot != 255) {                       /* (edited since saved: a star. The tempo isn't counted: recalled while playing,
                                                  * a groove takes the tempo as it is) */
        Groove a = set.saved[set.slot]; a.tempo = set.cur.tempo;
        if (memcmp(&set.cur, &a, sizeof(Groove))) text_cat(t, "*");
    }
}

static uint8_t deck[NPAL]; static int deck_n;
static void palette_next(void)           /* REC's palettes: a shuffled deck, none twice till all have come */
{
    if (deck_n == 0) {
        for (int i = 0; i < NPAL; i++) deck[i] = (uint8_t)i;
        for (int i = NPAL - 1; i > 0; i--) { int j = (int)((plat_ticks24() ^ (uint32_t)i * 2654435761u) % (uint32_t)(i + 1)); uint8_t t = deck[i]; deck[i] = deck[j]; deck[j] = t; }
        deck_n = NPAL;
        if (deck[deck_n - 1] == set.palette) { uint8_t t = deck[0]; deck[0] = deck[deck_n - 1]; deck[deck_n - 1] = t; }
    }
    set.palette = deck[--deck_n];
    palette_apply();
}

static void vis_deal(void);
static const uint8_t GT[NUM_GENRES] = { 150, 130, 65, 80, 138, 172, 175 };   /* (v1.10: BRAINDANCE, FUTURA and
                                                  * NEURO from the owner's reference tracks: 132, 138 and 172; IMPLODE's, 80; v1.11:
                                                  * BRAINDANCE 150, the owner's) */   /* each personality's own tempo (BRAINDANCE, FLOORS, CLOUDS,
                                                  * IMPLODE, FUTURA, NEURO) */
enum { PEND_REC = 1, PEND_SLOT, PEND_HIST, PEND_ROLL };   /* (PEND_ROLL: SEQ, SEL or FX held + REC, a part of it new) */

/* the switch: the end of the loop playing (the kick's pattern, to the bar line at or after its end), counted from where
 * the groove began; not within a sixteenth of now (the next one then) */
static uint32_t next_switch(void)
{
    const Pattern *pt = &eng.P[P_KICK].pat;
    uint32_t lk = (uint32_t)(pt->len ? pt->len : 16) * RATE_TICKS[pt->rate % NUM_RATES];
    uint32_t lb = (lk + BAR - 1u) / BAR * BAR; if (lb < BAR) lb = BAR;
    uint32_t t = eng.tick, b0 = eng.loop0, end = b0 + ((t - b0) / lb + 1u) * lb;
    if (end - t < (uint32_t)(TPB / 4)) end += lb;
    return end;
}

/* a groove switched in (by the engine, at the loop's end; at once when stopped): the screen's part of it */
static void after_switch(int kind, int slot)
{
    if (kind == PEND_REC) { palette_next(); set.slot = 255; vis_deal(); }
    else if (kind == PEND_SLOT) set.slot = (uint8_t)slot;
    else set.slot = 255;
    changed();
    if (kind == PEND_SLOT) set_dirty = 0;
}

/* REC, a saved groove, history: while it plays, waiting for the loop's end (the engine switches it in on its bar line,
 * the time going on unbroken, the tempo as it is); stopped, at once */
static void groove_queue(const Groove *ng, int kind, int slot)
{
    if (set.playing) {
        eng.pend_on = 0; __asm__ volatile("" ::: "memory");   /* (not switched in half written) */
        eng.pend = *ng; eng.pend_carry = kind == PEND_REC || kind == PEND_ROLL; eng.pend_at = next_switch();
        ui.pend_kind = (uint8_t)kind; ui.pend_slot = (uint8_t)slot;
        __asm__ volatile("" ::: "memory"); eng.pend_on = 1;
    } else { set.cur = *ng; after_switch(kind, slot); }
}
static const Groove *groove_next(void) { return eng.pend_on ? &eng.pend : &set.cur; }   /* (the newest: waiting, or playing) */


/* REC's carried part moved a little (v1.13): v, a step of at least lo and at most hi either way, inside [mn, mx] (turned
 * back if it would leave them) */
static int nudge(uint32_t *h, int v, int lo, int hi, int mn, int mx)
{
    *h = *h * 1664525u + 1013904223u;
    int d = lo + (int)((*h >> 16) % (uint32_t)(hi - lo + 1));
    if ((*h >> 8) & 1u) d = -d;
    if (v + d > mx || v + d < mn) d = -d;
    int r = v + d; return r < mn ? mn : r > mx ? mx : r;
}

/* LOCK (v2.0): HOME held + the next four white keys: a part kept exactly as it is, its sound and its hits, while REC (and
 * SEQ, SEL, FX or ENV held + REC) deals the others round it. With one locked, REC keeps the KEY, SCALE, SWING and the
 * velocities' shape too, so the locked part plays the same. Not saved: every part unlocked at power-on, as the mutes */
#define LOCKED(p) (locks >> (p) & 1u)
#ifdef PLAT_HOST
/* the simulator's check of a deal: the locked parts exactly as they were (their hits and their sound), the others new */
static uint32_t part_hash(const Groove *g, int p)
{
    static Pattern pt; pattern_make(&pt, g, p); uint32_t h = 2166136261u;
    for (int i = 0; i < pt.len; i++) { const Step *s = &pt.s[i]; const uint8_t v[7] = { s->lvl, s->vel, (uint8_t)s->pitch, s->alt, s->ct, s->cu, s->ca }; for (int k = 0; k < 7; k++) h = (h ^ v[k]) * 16777619u; }
    const uint8_t *b = (const uint8_t *)&g->p[p]; for (int k = 0; k < 16; k++) h = (h ^ b[k]) * 16777619u;   /* (ENGINE .. the sends) */
    h = (h ^ (uint32_t)part_genre(g, p)) * 16777619u; return h ^ h >> 16;
}
static int lock_ok, lock_new;                     /* (the locked parts the same: 1; how many of the others changed) */
static void lock_check(const Groove *a, const Groove *b)
{
    lock_ok = 1; lock_new = 0;
    for (int p = 0; p < NPARTS; p++) { int same = part_hash(a, p) == part_hash(b, p); if (LOCKED(p)) lock_ok &= same; else lock_new += !same; }
}
#else
#define lock_check(a, b) ((void)0)
#endif
static void pop_locked(void)
{
    text_cat(ui.pop_3, "LOCKED:"); for (int p = 0; p < NPARTS; p++) if (LOCKED(p)) { text_cat(ui.pop_3, " "); text_cat(ui.pop_3, PART_NAME[p]); }
}
static int all_locked(void)                      /* (nothing left to deal: say so) */
{
    if (locks != (1u << NPARTS) - 1u) return 0;
    pop("ALL LOCKED", "NOTHING TO DEAL", C_TXT); return 1;
}

/* PERC RIFF as set in g: the one chosen, or (DEALT) the one REC dealt it */
static void riff_apply(Groove *g) { g->p[P_PERC].riff = (uint8_t)(RF_TRUE | (unsigned)(RIFF_SET ? RIFF_SET - 1 : groove_riff_dealt(g))); }

static void new_groove(int keep)          /* REC: a new groove (a new key too); held: in the same key. Playing, the tempo as
                                           * it is (yours, live); stopped, the personality's own */
{
    if (all_locked()) return;
    const Groove *base = groove_next();
    int key = base->key, scale = base->scale;
    int tempo = set.playing || CLK_IN ? set.cur.tempo : GT[base->genre % NUM_GENRES] - 40;
    PartP was[NPARTS]; for (int p = 0; p < NPARTS; p++) was[p] = base->p[p];
    Groove old = *base;
    if (!eng.pend_on) hist_push();               /* (the one playing; one never heard isn't kept) */
    uint32_t seed = (base->seed * 1664525u + 1013904223u) ^ plat_ms() * 2654435761u ^ plat_ticks24();
    Groove ng = *base;
    groove_roll(&ng, seed, 1);
    if (RIFF_SET) riff_apply(&ng);               /* (PERC RIFF chosen: in every new groove; a locked perc keeps its own) */
    if (keep || CLK_IN || locks) { ng.key = (uint8_t)key; ng.scale = (uint8_t)scale; }
    ng.tempo = (uint8_t)tempo;
    if (locks) { ng.swing = old.swing; ng.accent = old.accent; ng.breathe = old.breathe; for (int p = 0; p < NPARTS; p++) if (LOCKED(p)) groove_keep_part(&ng, &old, p); }
    /* one part's sound carried over from the last groove, a part at random: its ENGINE, LEVEL and PAN as they were, its
     * pattern new. Grooves dealt one after another share a thread, for a set that flows. v1.13, the owner's: the carried
     * sound moved a little (TONE, WEIGHT, ENTROPY and DECAY a few steps each way, now and then its PITCH a step), so the
     * new loop sounds new, not the old one's sound on a new pattern. The kick kept inside its dealt bounds */
    int kp = (int)((seed >> 11) % NPARTS);
    if (!locks) {                                /* (a part locked: it's the thread, the others all new) */
        PartP *q = &ng.p[kp]; const PartP *o = &was[kp]; uint32_t h = seed ^ 0x5bd1e995u;
        int kick = kp == P_KICK;
        q->engine = o->engine; q->level = o->level; q->pan = o->pan;
        q->tone = (uint8_t)nudge(&h, o->tone, 3, 6, kick ? 40 : 0, kick ? 60 : 100);
        q->weight = (uint8_t)nudge(&h, o->weight, 5, 12, kick ? (o->weight < 30 ? o->weight : 30) : 0, kick ? (o->weight > 60 ? o->weight : 60) : 100);
        q->entropy = (uint8_t)nudge(&h, o->entropy, 5, 12, 0, kick ? (o->entropy > 25 ? o->entropy : 25) : 100);
        q->decay = (uint8_t)nudge(&h, o->decay, 3, 6, 0, 100);
        q->pitch = o->pitch;
        if (!kick && (h >> 7) % 3u == 0u) q->pitch = (int8_t)(o->pitch + ((h >> 9) & 1u ? 1 : -1));
    }
    ui.kept_ok = 0;                              /* (the parts carried over, their ENGINE, LEVEL and PAN as before: one, at
                                                  * least; for the tests) */
    for (int p = 0; p < NPARTS; p++) {
        const PartP *q = &ng.p[p], *o = &was[p];
        if (q->engine == o->engine && q->level == o->level && q->pan == o->pan) ui.kept_ok++;
    }
    lock_check(&old, &ng);
    groove_queue(&ng, PEND_REC, 255);
    char nm[32]; groove_name(seed, nm);
    {
        pop(set.playing ? (keep ? "SAME KEY, NEXT LOOP" : "NEW GROOVE, NEXT LOOP") : keep ? "SAME KEY" : "NEW GROOVE", nm, PART_C[(seed >> 3) % NPARTS]);
        text_cat(ui.pop_3, NOTE_NAME[ng.key]); text_cat(ui.pop_3, " "); text_cat(ui.pop_3, SCALES[ng.scale].name);
        if (locks) { ui.pop_3[0] = 0; pop_locked(); }
        else { text_cat(ui.pop_3, "  KEPT: "); text_cat(ui.pop_3, PART_NAME[kp]); }
    }
}

/* a key held + REC (as Bubble Gardens'): one side of the groove new, the rest kept, at the loop's end (stopped: at once),
 * in history like REC's. SEQ: the patterns (each part's generator, length, rate, density and its seed; the groove map,
 * SWING, the accents and the bar's weight). SEL: the sounds (each part's ENGINE, TONE, WEIGHT, ENTROPY; MIX kept). FX:
 * the effects (REVERB SIZE, COMP and PAN AMOUNT, the four types, DELAY's TIME, FEEDBACK and GLITCH; the sends too when
 * PERSONALITY's SENDS is DEALT: DRY keeps yours). Dealt as the personality's REC would */
enum { ROLL_SEQ, ROLL_SOUND, ROLL_FX, ROLL_MIX, ROLL_MOTION };
static void roll_some(int what)
{
    if (what != ROLL_MOTION && what != ROLL_FX && all_locked()) return;
    const Groove *base = groove_next();
    if (!eng.pend_on) hist_push();
    uint32_t seed = (base->seed * 1664525u + 1013904223u) ^ plat_ms() * 2654435761u ^ plat_ticks24() ^ (uint32_t)what * 0x9E3779B9u;
    if (what >= ROLL_MIX) {                      /* ENV and LFO held + REC: a new MIX or MOTION, at once, as if the knobs
                                                  * were turned (in a groove waiting for the loop's end too) */
        Groove *gs[2] = { &set.cur, eng.pend_on ? &eng.pend : 0 };
        for (int k = 0; k < 2; k++) if (gs[k]) {
            if (what == ROLL_MIX) {
                PartP o[NPARTS]; for (int p = 0; p < NPARTS; p++) o[p] = gs[k]->p[p];
                groove_roll_mix(gs[k], seed);
                for (int p = 0; p < NPARTS; p++) if (LOCKED(p)) gs[k]->p[p] = o[p];
            }
            else groove_roll_motion(gs[k], seed);
        }
        changed(); set.slot = 255;
        ui.roll_mask = what == ROLL_MIX ? 8 : 16;
        char t[8];
        if (what == ROLL_MIX) {
            pop("NEW MIX", "", C_TXT);
            for (int p = 0; p < NPARTS; p++) { if (p) text_cat(ui.pop_3, " "); int_text(set.cur.p[p].level, t); text_cat(ui.pop_3, t); }
        } else {
            pop("NEW MOTION", "", C_TXT);
            static const char *const NM[4] = { "L", " W", " F", " C" };
            const uint8_t v[4] = { set.cur.link, set.cur.warp, set.cur.flow, set.cur.chaos };
            for (int k = 0; k < 4; k++) { text_cat(ui.pop_3, NM[k]); int_text(v[k], t); text_cat(ui.pop_3, t); }
        }
        return;
    }
    Groove ng = *base, d = *base, old = *base;
    groove_roll(&d, seed, 0);
    if (RIFF_SET) riff_apply(&d);
    if (what == ROLL_SEQ) {
        ng.seed = d.seed; ng.mapx = d.mapx; ng.mapy = d.mapy; ng.swing = d.swing; ng.accent = d.accent; ng.breathe = d.breathe;
        for (int p = 0; p < NPARTS; p++) {
            PartP *q = &ng.p[p]; const PartP *o = &d.p[p];
            q->gen = o->gen; q->len = o->len; q->density = o->density; q->rate = o->rate; q->salt = o->salt; q->muts = 0;
            q->oseed = 0; q->ogen = q->omapx = q->omapy = 0; q->riff = p == P_PERC ? o->riff : q->riff;
        }
        if (locks) { ng.swing = old.swing; ng.accent = old.accent; ng.breathe = old.breathe; }
    } else if (what == ROLL_SOUND) {
        for (int p = 0; p < NPARTS; p++) {
            PartP *q = &ng.p[p]; const PartP *o = &d.p[p];
            q->engine = o->engine; q->tone = o->tone; q->weight = o->weight; q->entropy = o->entropy;
            q->riff |= RF_TRUE;                  /* (a new sound: truly in tune) */
        }
    } else {
        ng.room = d.room; ng.comp = d.comp; ng.pan = d.pan; ng.room_t = d.room_t; ng.comp_t = d.comp_t;
        ng.delay_t = d.delay_t; ng.pan_t = d.pan_t; ng.dtime = d.dtime; ng.dfb = d.dfb; ng.glitch = d.glitch;
        if (groove_sends) for (int p = 0; p < NPARTS; p++) {
            PartP *q = &ng.p[p]; const PartP *o = &d.p[p];
            q->s_room = o->s_room; q->s_delay = o->s_delay; q->s_pan = o->s_pan; q->s_comp = o->s_comp;
        }
    }
    for (int p = 0; p < NPARTS; p++) if (LOCKED(p)) groove_keep_part(&ng, &old, p);
    {   /* (for the tests: which sides of it came out changed: 1 the patterns, 2 the sounds, 4 the effects, 8 anything else) */
        int m = 0;
        if (base->seed != ng.seed || base->mapx != ng.mapx || base->mapy != ng.mapy || base->swing != ng.swing) m |= 1;
        if (base->room != ng.room || base->pan != ng.pan || base->comp != ng.comp || base->room_t != ng.room_t || base->delay_t != ng.delay_t
            || base->pan_t != ng.pan_t || base->comp_t != ng.comp_t || base->dtime != ng.dtime || base->dfb != ng.dfb) m |= 4;
        for (int p = 0; p < NPARTS; p++) {
            const PartP *x = &base->p[p], *y = &ng.p[p];
            if (x->gen != y->gen || x->len != y->len || x->density != y->density || x->rate != y->rate || x->salt != y->salt) m |= 1;
            if (x->engine != y->engine || x->tone != y->tone || x->weight != y->weight || x->entropy != y->entropy) m |= 2;
            if (x->s_room != y->s_room || x->s_delay != y->s_delay || x->s_pan != y->s_pan || x->s_comp != y->s_comp) m |= 4;
            if (x->level != y->level || x->decay != y->decay || x->pitch != y->pitch || x->pan != y->pan) m |= 8;
        }
        if (base->key != ng.key || base->scale != ng.scale || base->tempo != ng.tempo || base->genre != ng.genre || base->mood != ng.mood
            || base->activity != ng.activity || base->evolve != ng.evolve || base->drift != ng.drift) m |= 8;
        ui.roll_mask = (uint8_t)m;
    }
    lock_check(&old, &ng);
    groove_queue(&ng, PEND_ROLL, 255);
    static const char *const WHAT[3] = { "NEW PATTERNS", "NEW SOUNDS", "NEW EFFECTS" };
    pop(WHAT[what], set.playing ? "NEXT LOOP" : "", C_TXT);
    if (locks && what != ROLL_FX) pop_locked();
    else if (what == ROLL_SOUND) pop_engines(&ng);
    else if (what == ROLL_FX) pop_types(ng.room_t, ng.delay_t, ng.pan_t, ng.comp_t);
    else {
        char sw[8]; int_text(ng.swing, sw); text_cat(ui.pop_3, "SWING "); text_cat(ui.pop_3, sw);
    }
}

static void hist_step(int d)
{
    char nm[32];                                  /* (a groove recalled: playing, at the tempo as it is; stopped, at its own) */
    Groove ng;
    if (d < 0) {
        if (hist_at == 0) { pop("HISTORY", "THE FIRST", C_SUB); return; }
        if (hist_at == hist_n) { hist_push(); hist_at = hist_n - 1; }
        ng = hist[--hist_at];
    } else {
        if (hist_at + 1 >= hist_n) { pop("HISTORY", "THE LATEST", C_SUB); return; }
        ng = hist[++hist_at];
    }
    if (set.playing) ng.tempo = set.cur.tempo;
    groove_queue(&ng, PEND_HIST, 255);
    groove_name(ng.seed, nm);
    pop(d < 0 ? (set.playing ? "BACK TO, NEXT LOOP" : "BACK TO") : (set.playing ? "FORWARD, NEXT LOOP" : "FORWARD TO"), nm, C_TXT);
}

/* SAVE while it plays: the flash's erase stops the sound for tens of ms, so the sound fades out first, the save, and
 * back in: a soft dip, not a crunch (After Images' way) */
static int save_pending; static uint32_t save_t;
static int store_save(void) { int ok = plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0; save_end = plat_ms() | 1u; return ok; }
static uint32_t drops(void) { return plat_xruns() - xr_saves; }
static void store_now(int slot)
{
    store_ok = store_save();
    char s[12] = "SLOT ", n[4]; int_text(slot + 1, n); text_cat(s, n);
    if (store_ok && save_over) { save_over = 0; text_cat(s, ": OVER IT"); pop("ALL 16 FULL", s, C_RED); }
    else if (store_ok) pop("SAVED", s, C_TXT);
    else pop("NOT SAVED", "UNTIL POWER OFF", C_RED);
}
static void save_groove(void)
{
    save_over = set.slot == 255 && set.nsaved >= NSAVED;
    int slot = set.slot != 255 ? set.slot : set.nsaved < NSAVED ? set.nsaved++ : NSAVED - 1;
    set.saved[slot] = set.cur; set.slot = (uint8_t)slot;
    set_dirty = 0; autosave_at = 0;
    if (set.playing) { save_pending = slot + 1; save_hold = 1; save_t = plat_ms(); return; }
    store_now(slot);
}
static void load_step(int d)
{
    if (!set.nsaved) { pop("NO GROOVES", "SAVE ONE FIRST", C_SUB); return; }
    int cur = eng.pend_on && ui.pend_kind == PEND_SLOT ? ui.pend_slot : set.slot;   /* (stepping on from one waiting) */
    int at = cur == 255 ? (d > 0 ? 0 : set.nsaved - 1) : (cur + d % set.nsaved + set.nsaved) % set.nsaved;
    if (set.slot == 255 && !eng.pend_on) hist_push();
    Groove ng = set.saved[at];
    if (set.playing) ng.tempo = set.cur.tempo;   /* (playing: the tempo as it is, for a set that holds together; stopped,
                                                  * its own saved tempo: REC goes on from there) */
    groove_queue(&ng, PEND_SLOT, at);
    ui.list_until = plat_ms() + 2000u; ui.pop_until = 0;
    char nm[32]; groove_name(ng.seed, nm); say_text("GROOVE", nm);
}

static uint32_t stopped_at;
static void play_toggle(void)
{
    set.playing = (uint8_t)!set.playing;
    if (!set.playing) stopped_at = plat_ms();
    if (set.playing) eng.sync_req = 1;           /* (from the top of the bar) */
    eng.playing = set.playing;
    if (CLK_OUT) midi_send(0x0Fu | (set.playing ? 0xFAu : 0xFCu) << 8);
    if (!set.playing) engine_all_off(&eng);
    pop(set.playing ? "PLAY" : "STOP", "", C_TXT);
}

static void info(void)
{
    char s[28] = "CPU ", n[8];
    int_text((int32_t)plat_cpu_pct(), n); text_cat(s, n); text_cat(s, "%");
    pop("EXPECTATION", s, store_ok ? C_TXT : C_RED);
    text_cat(ui.pop_3, two_cores && plat_cpu2_on() ? "2 CORES" : "1 CORE");
    if (!(two_cores && plat_cpu2_on())) {        /* why the second core stopped (fm1-base: it gives up rather than restart) */
        static const char *const WHY[6] = { "", " MISREAD", " LATE", " BARRED", " FAULT", " NO START" };
        int w = plat_cpu2_gave_up(); if (w > 0 && w < 6) text_cat(ui.pop_3, WHY[w]);
    }
    {   char m[12]; text_cat(ui.pop_3, "  "); int_text((int32_t)drops(), m); text_cat(ui.pop_3, m); text_cat(ui.pop_3, " DROPS"); }
    if (c2_late) { char m[12]; text_cat(ui.pop_3, "  "); int_text((int32_t)c2_late, m); text_cat(ui.pop_3, m); text_cat(ui.pop_3, " LATE"); }
    if (!store_ok || (two_cores && plat_cpu2_on())) text_cat(ui.pop_3, store_ok ? "  SAVING OK" : "  NO SAVING");   /* (on one core: room
                                                  * for why) */
    ui.pop_until = plat_ms() + 3500u;
}

static void select_part(int p)
{
    ui.sel = (p % NPARTS + NPARTS) % NPARTS;
    pop("PART", PART_NAME[ui.sel], PART_C[ui.sel]);
    text_cat(ui.pop_3, GEN_NAME[set.cur.p[ui.sel].gen]); text_cat(ui.pop_3, " + "); text_cat(ui.pop_3, ENGINE_NAME[set.cur.p[ui.sel].engine]);
}

static void knob_turn(int k, int d)
{
    const Knob *kn = knob_of(ui.page, k); uint8_t *p = knob_ptr(ui.page, k); uint8_t was = p ? *p : 0;
    int v = kn->kind == K_PITCH ? (int8_t)*p : kn->kind == K_RIFF ? *p >> 3 & 7 : kn->kind == K_REC ? *p & 1 : kn->kind == K_ROUTE ? *p >> 1 & 1 : kn->kind == K_RATE ? rate_pos(*p % NUM_RATES) : kn->kind == K_ENGINE ? eng_pos(*p % NUM_ENGINES) : kn->kind == K_SYNC && CLK_THRU ? NSYNC : kn->kind == K_REPTO ? *p & 1 : kn->kind == K_GLTO ? *p >> 1 & 1 : kn->kind == K_SKTO ? *p >> 2 & 1 : *p, lo = 0, hi = 100, step = 2, wrap = 0;
    if (kn->kind == K_NONE) return;
    if (kn->kind >= K_BT) {                      /* (Bluetooth: BT MIDI, kept; DEVICE the one found to connect to;
                                                  * CONNECT it, or let it go) */
        if (kn->kind == K_BT) {                  /* (kept: settings_apply switches the radio) */
            int m = (int)BT_MODE + (d > 0) - (d < 0);
            m = m < BT_OFF ? BT_OFF : m > BT_HOST ? BT_HOST : m;
            if (m != (int)BT_MODE) {
                set.bt_on = (uint8_t)((set.bt_on & ~3u) | (unsigned)m);
                autosave_at = plat_ms() + AUTOSAVE_MS; settings_apply();
            }
        }
        if (kn->kind == K_BTDEV && BT_MODE == BT_HOST && !btdev_busy()) btdev_choose(btdev_pick() + d);
        if (kn->kind == K_BTLINK && BT_MODE == BT_HOST && (d > 0) != (btdev_busy() != 0)) {
            int ev = btdev_save();
            if (ev == BTDEV_NO_DEVICE) app_say("BT MIDI", "NO DEVICE FOUND");
        }
        ui.last_knob = k; ui.knob_at = plat_ms(); ui.pop_until = 0;
        if (ann_on()) { char s[24]; knob_text(ui.page, k, s); say_text(kn->name, s); }
        return;
    }
    switch (kn->kind) {
    case K_REC: case K_ROUTE: case K_STYLE: hi = 1; step = 1; break;
    case K_ULVL: step = 5; break;
    case K_PEGN: hi = NPEG_NS - 1; step = 1; break;
    case K_SYNC: hi = NSYNC; step = 1; break;   /* (INT, IN, OUT, THRU) */
    case K_ENGINE: hi = NUM_ENGINES - 1; step = 1; wrap = 1; break;
    case K_GEN: hi = NUM_GENS - 1; step = 1; wrap = 1; break;
    case K_LEN: lo = MINLEN; hi = MAXLEN; step = 1; break;
    case K_RATE: hi = NUM_RATES - 1; step = 1; break;
    case K_GENRE: hi = NUM_GENRES - 1; step = 1; break;
    case K_RIFF: hi = NUM_RIFFS; step = 1; break;
    case K_DEALT: hi = 1; step = 1; break;
    case K_BITS: lo = 1; hi = 12; step = 1; break;
    case K_CRATE: hi = NCRUSH_HZ - 1; step = 1; break;
    case K_REVTO: hi = NPARTS; step = 1; break;
    case K_CRT: hi = NUM_CRT - 1; step = 1; break;
    case K_REPTO: case K_GLTO: case K_SKTO: hi = 1; step = 1; break;
    case K_PITCH: lo = -24; hi = 24; step = 1; break;
    case K_PAN: case K_DECAY: step = 1; break;
    case K_RT: hi = NUM_RT - 1; step = 1; break;
    case K_CT: hi = NUM_CT - 1; step = 1; break;
    case K_DT: hi = NUM_DT - 1; step = 1; break;
    case K_PT: hi = NUM_PT - 1; step = 1; break;
    case K_DTIME: hi = NUM_DTIMES - 1; step = 1; break;
    case K_KEY: hi = 11; step = 1; wrap = 1; break;
    case K_SCALE: hi = NUM_SCALES - 1; step = 1; wrap = 1; break;
    case K_TEMPO: hi = 160; step = 1; break;
    case K_ONOFF: hi = 1; step = 1; break;
    case K_CH: hi = 15; step = 1; break;
    case K_LCH: hi = 12; step = 1; break;
    default: break;
    }
    v += d * step;
    if (wrap) v = ((v - lo) % (hi - lo + 1) + (hi - lo + 1)) % (hi - lo + 1) + lo;
    else v = v < lo ? lo : v > hi ? hi : v;
    if (kn->kind == K_PITCH) *(int8_t *)p = (int8_t)v;
    else if (kn->kind == K_REC) *p = (uint8_t)((*p & 2u) | (unsigned)v);          /* (CONTROL and OUTPUT share a byte) */
    else if (kn->kind == K_ROUTE) *p = (uint8_t)((*p & 1u) | (unsigned)v << 1);
    else if (kn->kind == K_REPTO) *p = (uint8_t)((*p & ~1u) | (unsigned)v);         /* (REPEATS, GLITCH, SKIP and PERC RIFF share a byte) */
    else if (kn->kind == K_GLTO) *p = (uint8_t)((*p & ~2u) | (unsigned)v << 1);
    else if (kn->kind == K_SKTO) *p = (uint8_t)((*p & ~4u) | (unsigned)v << 2);
    else if (kn->kind == K_RIFF) {               /* (kept for REC; and in the groove playing at once, and one waiting: truly in
                                                  * tune, as new grooves are; DEALT: what REC dealt that groove) */
        if ((int)(*p >> 3 & 7u) != v) {
            *p = (uint8_t)((*p & 7u) | (unsigned)v << 3);
            riff_apply(&set.cur); if (eng.pend_on) riff_apply(&eng.pend);
            changed();
        }
    }
    else if (kn->kind == K_RATE) *p = RATE_ORD[v];
    else if (kn->kind == K_ENGINE) *p = ENG_ORD[v];
    else if (kn->kind == K_SYNC) {               /* THRU: IN, with bt_on's bit 2 */
        set.sync = (uint8_t)(v == NSYNC ? SYNC_IN : v);
        set.bt_on = (uint8_t)((set.bt_on & 3u) | (v == NSYNC ? 4u : 0u));
    }
    else *p = (uint8_t)v;
    if (kn->kind == K_ENGINE) groove_part_engine(&set.cur, ui.sel);   /* (a new engine: its colours dealt to suit) */
    if (kn->kind == K_GENRE && v != was) groove_stamp(&set.cur, was);   /* (v2.0: the groove playing keeps the personality it was
                                                  * dealt in; the new one from the next REC) */
    if (kn->kind == K_GENRE && v != was && !set.playing)   /* (stopped: a personality's own tempo when you choose it;
                                                  * playing, the tempo stays as it is) */
        set.cur.tempo = (uint8_t)(GT[v % NUM_GENRES] - 40);
    if (eng.pend_on && kn->where != 2) {         /* (a groove waiting for the loop's end: the knob turned in it too) */
        uint8_t *q = kn->where == 1 ? (uint8_t *)&eng.pend.p[ui.sel] + kn->off : (uint8_t *)&eng.pend + kn->off;
        int pg = *q; *q = *p;
        if (kn->kind == K_GENRE && pg != *q) groove_stamp(&eng.pend, pg);
        if (kn->kind == K_ENGINE) groove_part_engine(&eng.pend, ui.sel);
    }
    if (kn->where == 2) { autosave_at = plat_ms() + AUTOSAVE_MS; settings_apply(); }
    else changed();
    if (kn->kind == K_ONOFF && kn->off == SO(midi_on) && kn->where == 2 && !v) engine_all_off(&eng);
    ui.last_knob = k; ui.knob_at = plat_ms(); ui.pop_until = 0;
    if (ann_on()) { char s[24]; knob_text(ui.page, k, s); say_text(kn->name, s); }
}

static void settings_apply(void)
{
    {   static int bt_was = -1;                  /* BT MIDI: the radio on or off, out of HOST the device let go (at the
                                                  * start Bluetooth starts by itself when on: APP_BLE_AT_BOOT) */
        if ((int)BT_MODE != bt_was) {
            if (bt_was == BT_HOST && btdev_busy()) btdev_save();
            if (FM1B_BLE && bt_was >= 0 && (BT_MODE != 0) != (bt_was != 0)) plat_ble_enable(BT_MODE != 0);
            bt_was = (int)BT_MODE;
        }
    }
    plat_usb_audio_full(set.usb_full & 1);
    eng.clean = set.usb_full >> 1 & 1;   /* OUTPUT CLEAN: the kit without FX's effects, to the computer and the speaker */
    groove_sends = set.sends;            /* PERSONALITY's SENDS: REC deals the sends (DEALT), or every part dry (DRY) */
    eng.crush_t = set.crush_t % NUM_CRT;   /* the PUNCH-INS page: CRUSH's type, bits and rate, REVERSE's part */
    eng.crush_q = 0.75f * (float)(1u << (set.crush_bits - 1));   /* (6 bits: 24 steps a unit, CRUSH as it was) */
    eng.crush_hz = (float)CRUSH_HZ[set.crush_rate % NCRUSH_HZ];
    eng.rev_part = set.rev_to ? set.rev_to - 1 : -1;
    eng.rep_nk = !(set.rep_to & 1u);             /* (REPEATS: 0 NO KICK, 1 ALL) */
    eng.glitch_nk = (uint8_t)(set.rep_to >> 1 & 1u);   /* (GLITCH: 0 ALL, 1 NO KICK) */
    eng.skip_nk = (uint8_t)!(set.rep_to >> 2 & 1u);    /* (SKIP, v1.17: 0 NO KICK, 1 ALL) */
    palette_apply();
}

static void level_turn(int p, int d)
{
    PartP *q = &set.cur.p[p];
    q->level = (uint8_t)clamp(q->level + 2 * d, 0, 100);
    changed();
    ui.panel_kind = 0; ui.panel_until = plat_ms() + 2000u; ui.last_knob = p; ui.knob_at = plat_ms(); ui.pop_until = 0;
    if (ann_on()) { char n[8]; int_text(q->level, n); say_text(PART_NAME[p], n); }
}

static void page_to(int pg)
{
    ui.page = pg; ui.knob_at = 0; ui.pop_until = 0;
    if (ann_on()) say_text(PAGE_NAME[pg], page_has_part(pg) ? PART_NAME[ui.sel] : "");
}

/* ------------------------------------------------------------------ the keys: punch-ins and randomisers
 * White keys, low to high: HIGH-PASS, KILL KICK, FILL, GLITCH, REPEAT 1/8, 1/12, 1/16, 1/32, PITCH DOWN, PITCH UP,
 * SWAP, REVERSE, SKIP, SCRAMBLE, CRUSH, LOW-PASS (v1.17: TAPE MASH, FREEZE and SWELL replaced, the owner's). The latest held plays, alone.
 * Black keys, in their groups: KICK's TONE, WEIGHT, ENTROPY; SNARE's WEIGHT, ENTROPY; PERC's TONE, WEIGHT, ENTROPY;
 * HATS' WEIGHT, ENTROPY; the top one every part's three. Held, each hit of the part takes new values. */
static const uint8_t PU_KEY[16] = { PU_HPF, PU_KILL, PU_FILL, PU_GLITCH, PU_REP8, PU_REP12, PU_REP16, PU_REP32, PU_PDOWN, PU_PUP,
                                    PU_SWAP, PU_REVERSE, PU_SKIP, PU_SCRAMBLE, PU_CRUSH, PU_LPF };   /* (v0.16, the owner's order:
                                                  * HIGH-PASS, KILL KICK, FILL, GLITCH, the repeats, then the rest) */
static const struct { int8_t part; uint8_t bits; } RND_KEY[11] = {
    { P_KICK, 1 }, { P_KICK, 2 }, { P_KICK, 4 }, { P_SNARE, 2 }, { P_SNARE, 4 }, { P_PERC, 1 }, { P_PERC, 2 }, { P_PERC, 4 },
    { P_HATS, 2 }, { P_HATS, 4 }, { -1, 7 } };
static float key_depth(uint32_t kk, int pressure_ok)
{
    float v = (float)touch_vel(kk); if (v <= 0) v = 90.0f;
    float d = clamp01((v - 60.0f) / 67.0f);
    if (pressure_ok && touch_sensed(kk)) d = fm_maxf(d * 0.5f, (float)touch_pressure(kk) / 127.0f);
    return d;
}

static uint32_t loop_end(void)          /* where the groove's loop ends next (the kick's pattern), at least a beat away */
{
    const Pattern *pt = &eng.P[P_KICK].pat;
    uint32_t loop = (uint32_t)(pt->len ? pt->len : 16) * RATE_TICKS[pt->rate % NUM_RATES], t = eng.tick, b0 = eng.loop0;
    if (loop < (uint32_t)TPB) loop = TPB * 4u;
    uint32_t end = b0 + ((t - b0) / loop + 1u) * loop;   /* (counted from where the groove began) */
    if (end - t < (uint32_t)TPB) end += loop;
    return end ? end : 1u;
}

static void pu_drop(int i)               /* a white key no longer playing (let go and not held, or its hold ended) */
{
    int w = 0; for (int j = 0; j < ui.pu_n; j++) if (ui.pu_order[j] != i) ui.pu_order[w++] = ui.pu_order[j];
    ui.pu_n = (uint8_t)w;
}

static void holds_clear(void)
{
    static const uint8_t WK[16] = PLAT_WHITE_KEYS;
    for (int i = 0; i < 16; i++) if ((ui.lat_w >> i & 1u) && !(ui.keys >> WK[i] & 1u)) pu_drop(i);
    ui.lat_w = 0; ui.lat_b = 0;
}

/* a key held (OCT-: to the loop's end, 2 OCT+: for good). One white key held at a time (they never play together:
 * pitch up and down would cancel, two loops fight, and the processor's room), so it takes the place of the one before:
 * since v0.16 the two filters and FILL too */
static void hold_w(int i, int hold, uint32_t keys)
{
    static const uint8_t WK[16] = PLAT_WHITE_KEYS;
    int pu = PU_KEY[i];
    if (pu != PU_FILL)                   /* (FILL, only the pattern changed, held alongside: it costs the processor nothing) */
        for (int k = 0; k < 16; k++) if (k != i && PU_KEY[k] != PU_FILL && (ui.lat_w >> k & 1u)) { ui.lat_w &= (uint16_t)~(1u << k); if (!(keys >> WK[k] & 1u)) pu_drop(k); }   /* (one
                                                  * white key at a time, the filters and FILL too: a hold takes the place
                                                  * of the one before) */
    ui.lat_w |= (uint16_t)(1u << i); ui.lat_w_until[i] = hold == 2 ? 0 : loop_end();
    ui.lat_w_dep[i] = key_depth(WK[i], i == 0); ui.oct_used[hold - 1] = 1;
    pop(hold == 2 ? "HELD" : "HELD TO THE LOOP'S END", PU_NAME[pu], C_TXT);
    ui.pop_until = plat_ms() + 700u;
}
#define RND_WHAT(j) (RND_KEY[j].bits == 7 ? "TONE, WEIGHT, ENTROPY" : RND_KEY[j].bits == 1 ? "TONE" : RND_KEY[j].bits == 2 ? "WEIGHT" : "ENTROPY")
static void hold_b(int j, int hold)
{
    static const uint8_t BK[11] = PLAT_BLACK_KEYS;
    const char *what = RND_KEY[j].part < 0 ? "EVERY PART" : PART_NAME[RND_KEY[j].part];
    uint16_t c = RND_KEY[j].part < 0 ? C_TXT : PART_C[RND_KEY[j].part];
    ui.lat_b |= (uint16_t)(1u << j); ui.lat_b_until[j] = hold == 2 ? 0 : loop_end();
    ui.lat_b_dep[j] = 0.4f + 0.6f * key_depth((uint32_t)BK[j], 1); ui.oct_used[hold - 1] = 1;
    pop(hold == 2 ? "RANDOM, HELD" : "RANDOM, TO THE LOOP'S END", what, c);
    text_cat(ui.pop_3, RND_WHAT(j)); ui.pop_until = plat_ms() + 900u;
}

static void keys_input(uint32_t keys, uint32_t btn)
{
    static const uint8_t WK[16] = PLAT_WHITE_KEYS, BK[11] = PLAT_BLACK_KEYS;
    int hold = btn >> B_OCTUP & 1u ? 2 : btn >> B_OCTDN & 1u ? 1 : 0;   /* (OCT+: for good; OCT-: to the loop's end) */
    /* or the other way round: a key held, then OCT- or OCT+ tapped */
    static uint32_t btn_was; uint32_t bdn = btn & ~btn_was; btn_was = btn;
    int tap = bdn >> B_OCTUP & 1u ? 2 : bdn >> B_OCTDN & 1u ? 1 : 0;
    uint32_t now_t = eng.tick;
    /* the holds that have reached the loop's end */
    for (int i = 0; i < 16; i++)
        if ((ui.lat_w >> i & 1u) && ui.lat_w_until[i] && (int32_t)(now_t - ui.lat_w_until[i]) >= 0 && set.playing) {
            ui.lat_w &= (uint16_t)~(1u << i); if (!(keys >> WK[i] & 1u)) pu_drop(i);
        }
    for (int j = 0; j < 11; j++)
        if ((ui.lat_b >> j & 1u) && ui.lat_b_until[j] && (int32_t)(now_t - ui.lat_b_until[j]) >= 0 && set.playing) {
            ui.lat_b &= (uint16_t)~(1u << j);
        }
    for (int i = 0; i < 16; i++) {
        int kk = WK[i]; uint32_t b = 1u << kk;
        if (kk >= NKEYS) continue;
        int pu = PU_KEY[i];
        if ((keys & b) && !(ui.keys & b)) {      /* pressed */
            if (hold) {                          /* a hold: one punch-in held at a time (they never play together: pitch up and
                                                  * down would cancel, two loops fight), so it takes the place of the one
                                                  * before; the two filters are held alongside it */
                hold_w(i, hold, keys);
            } else if (ui.lat_w >> i & 1u) {     /* pressed again: its hold let go (it plays while pressed) */
                ui.lat_w &= (uint16_t)~(1u << i);
                pop("LET GO", PU_NAME[pu], C_TXT);
            } else pop("PUNCH-IN", PU_NAME[pu], C_TXT);
            if (pu != PU_FILL) { pu_drop(i); if (ui.pu_n < 16) ui.pu_order[ui.pu_n++] = (uint8_t)i; }   /* (FILL alongside) */
            ui.pop_until = plat_ms() + 700u;
        }
        else if ((keys & b) && tap) hold_w(i, tap, keys);   /* (held, then OCT- or OCT+ tapped: held from now) */
        if (!(keys & b) && (ui.keys & b) && !(ui.lat_w >> i & 1u)) pu_drop(i);   /* let go, not held */
    }
    /* the newest white key plays, alone: a punch-in, or a filter, or FILL (letting it go hands back to the one before,
     * if that's still held or held for it) */
    int top = ui.pu_n ? ui.pu_order[ui.pu_n - 1] : -1, tpu = top >= 0 ? PU_KEY[top] : 0;
    int tfilt = tpu == PU_HPF || tpu == PU_LPF;
    eng.pu_want = top >= 0 && !tfilt ? tpu : 0;
    eng.pu_press = top < 0 || tfilt ? 0.0f : keys >> WK[top] & 1u ? key_depth(WK[top], 1) : ui.lat_w_dep[top];   /* (how hard: TAPE MASH's depth) */
    {   /* FILL: a fill each beat while held, alongside whichever white key plays */
        int fk = 0; for (int k = 0; k < 16; k++) if (PU_KEY[k] == PU_FILL) fk = k;
        eng.fill_want = (keys >> WK[fk] & 1u) || (ui.lat_w >> fk & 1u);
    }
    eng.pu_hpw = top != 0 ? 0.0f : keys >> WK[0] & 1u ? 1.0f + key_depth(WK[0], 1) : 1.0f + ui.lat_w_dep[0];          /* (the bottom key: pressure) */
    eng.pu_lpw = top != 15 ? 0.0f : keys >> WK[15] & 1u ? 1.0f + key_depth(WK[15], 0) : 1.0f + ui.lat_w_dep[15];   /* (the top: how hard it was struck) */
    uint8_t bits[NPARTS] = { 0, 0, 0, 0 }; float dep[NPARTS] = { 0, 0, 0, 0 };
    for (int j = 0; j < 11; j++) {
        int kk = BK[j];
        if (kk >= NKEYS) continue;
        int held = keys >> kk & 1u, pressed = held && !(ui.keys >> kk & 1u);
        if (pressed) {
            const char *what = RND_KEY[j].part < 0 ? "EVERY PART" : PART_NAME[RND_KEY[j].part];
            uint16_t c = RND_KEY[j].part < 0 ? C_TXT : PART_C[RND_KEY[j].part];
            if (hold) hold_b(j, hold);
            else if (ui.lat_b >> j & 1u) { ui.lat_b &= (uint16_t)~(1u << j); pop("RANDOM, LET GO", what, c); }
            else pop("RANDOM", what, c);
            if (!hold) { text_cat(ui.pop_3, RND_WHAT(j)); ui.pop_until = plat_ms() + 900u; }
        } else if (held && tap) hold_b(j, tap);   /* (held, then OCT- or OCT+ tapped: held from now) */
        float d = held ? 0.4f + 0.6f * key_depth((uint32_t)kk, 1) : ui.lat_b >> j & 1u ? ui.lat_b_dep[j] : -1.0f;
        if (d < 0) continue;
        for (int p = 0; p < NPARTS; p++) if (RND_KEY[j].part < 0 || RND_KEY[j].part == p) { bits[p] |= RND_KEY[j].bits; if (d > dep[p]) dep[p] = d; }
    }
    for (int p = 0; p < NPARTS; p++) { eng.rnd_depth[p] = dep[p]; eng.rnd_bits[p] = bits[p]; }
}

static uint32_t holds_lit(void)          /* the held keys lit */
{
    static const uint8_t WK[16] = PLAT_WHITE_KEYS, BK[11] = PLAT_BLACK_KEYS;
    uint32_t m = 0;
    for (int i = 0; i < 16; i++) if ((ui.lat_w >> i & 1u) && WK[i] < NKEYS) m |= 1u << WK[i];
    for (int j = 0; j < 11; j++) if ((ui.lat_b >> j & 1u) && BK[j] < NKEYS) m |= 1u << BK[j];
    return m;
}

/* ------------------------------------------------------------------ input */
static int32_t enc(int e) { int32_t d = plat_enc(e); if (d) ui.touched = 1; return d; }

static void input(void)
{
    uint32_t btn = plat_buttons(), keys;
    touch_poll();
    keys = touch_keys();
    uint32_t down = btn & ~ui.btn, up = ui.btn & ~btn;
    int32_t d;
    if (down || (keys & ~ui.keys)) ui.touched = 1;
    {   /* a page's button: its page; pressed again, the next of its pages */
        static const uint8_t BTNS[7] = { B_EDIT, B_SEQ, B_ENV, B_FX, B_LFO, B_GLO, B_ARP };
        for (int b = 0; b < 7; b++) {
            if (!(down >> BTNS[b] & 1u)) continue;
            int first = -1, next = -1, here = PAGE_BTN[ui.page] == BTNS[b];
            for (int pg = 1; pg < NPAGES; pg++) if (PAGE_BTN[pg] == BTNS[b]) {
                if (first < 0) first = pg;
                if (here && pg > ui.page && next < 0) next = pg;
            }
            page_to(here ? (next >= 0 ? next : first) : first);
        }
    }
    if (down >> B_HOME & 1u) { ui.home_used = ui.page != PG_HOME; if (ui.page != PG_HOME) page_to(PG_HOME); }
    if ((up >> B_HOME & 1u) && !ui.home_used) info();
    if (down >> B_SEL & 1u) ui.sel_used = 0;
    if ((up >> B_SEL & 1u) && !ui.sel_used) select_part(ui.sel + 1);
    if (down >> B_REC & 1u) {                    /* (SEQ, SEL or FX held: one side of it new; REC alone: all of it) */
        if (btn >> B_SEL & 1u) { roll_some(ROLL_SOUND); ui.sel_used = 1; ui.rec_t = 0; }
        else if (btn >> B_SEQ & 1u) { roll_some(ROLL_SEQ); ui.rec_t = 0; }
        else if (btn >> B_FX & 1u) { roll_some(ROLL_FX); ui.rec_t = 0; }
        else if (btn >> B_ENV & 1u) { roll_some(ROLL_MIX); ui.rec_t = 0; }
        else if (btn >> B_LFO & 1u) { roll_some(ROLL_MOTION); ui.rec_t = 0; }
        else { ui.rec_t = plat_ms(); ui.rec_used = 0; }
    }
    if (ui.rec_t && (btn >> B_REC & 1u) && !ui.rec_used && plat_ms() - ui.rec_t >= 900u) { new_groove(1); ui.rec_used = 1; }
    if (ui.rec_t && (up >> B_REC & 1u)) { if (!ui.rec_used) new_groove(0); ui.rec_t = 0; }
    if (down >> B_SAVE & 1u) save_groove();
    if (down >> B_PLAY & 1u) play_toggle();
    /* OCT- and OCT+: the holds (held as a key is pressed; OCT+ alone lets them all go). With HOME held: back and forward
     * through the grooves REC replaced */
    for (int k = 0; k < 2; k++) {
        int bt = k ? B_OCTUP : B_OCTDN;
        if (down >> bt & 1u) {
            ui.oct_used[k] = 0;
            if (btn >> B_HOME & 1u) { hist_step(k ? 1 : -1); ui.oct_used[k] = 1; ui.home_used = 1; }
        }
        if ((up >> bt & 1u) && !ui.oct_used[k] && k == 1 && (ui.lat_w || ui.lat_b)) { holds_clear(); pop("HOLDS", "ALL LET GO", C_TXT); ui.pop_until = plat_ms() + 700u; }
    }
    {   /* HOME held: the bottom four white keys mute and unmute KICK, SNARE, PERC, HATS (lit while playing). Those keys
         * are kept from the punch-ins while HOME is held, and a key pressed for a mute till it's let go */
        static const uint8_t WKM[16] = PLAT_WHITE_KEYS;
        uint32_t mk = 0; int home = btn >> B_HOME & 1u;
        for (int p = 0; p < NPARTS; p++) {
            uint32_t b = 1u << WKM[p]; mk |= b;
            if (home && (keys & b) && !(ui.mute_keys & b) && !(ui.keys & b)) {
                eng.mute[p] = (uint8_t)!eng.mute[p]; ui.mute_keys |= b; ui.home_used = 1;
                pop(eng.mute[p] ? "MUTED" : "PLAYING", PART_NAME[p], PART_C[p]); ui.pop_until = plat_ms() + 700u;
            }
        }
        for (int p = 0; p < NPARTS; p++) {       /* (v2.0: the next four lock and unlock them) */
            uint32_t b = 1u << WKM[NPARTS + p]; mk |= b;
            if (home && (keys & b) && !(ui.mute_keys & b) && !(ui.keys & b)) {
                locks ^= (uint8_t)(1u << p); ui.mute_keys |= b; ui.home_used = 1;
                pop(LOCKED(p) ? "LOCKED" : "UNLOCKED", PART_NAME[p], PART_C[p]); ui.pop_until = plat_ms() + 700u;
            }
        }
        ui.mute_keys &= keys;                    /* (let go: the key the punch-in's again) */
        uint32_t keep = (home ? mk : 0u) | ui.mute_keys;   /* (those keys as the punch-ins last saw them) */
        keys = (keys & ~keep) | (ui.keys & keep);
    }
    keys_input(keys, btn & ~(btn >> B_HOME & 1u ? (1u << B_OCTDN | 1u << B_OCTUP) : 0u));
    for (int k = 0; k < 4; k++) {
        if ((d = enc(EN_K1 + k)) == 0) continue;
        if (ui.page != PG_HOME) knob_turn(k, (int)d);
        else if (btn >> B_HOME & 1u) { knob_turn(k, (int)d); ui.home_used = 1; ui.panel_kind = 1; ui.panel_until = plat_ms() + 1500u; }
        else level_turn(k, (int)d);
    }
    if (btn >> B_HOME & 1u) { ui.panel_kind = 1; ui.panel_until = plat_ms() + 300u; }
    if ((d = enc(EN_SELECT)) != 0) select_part(ui.sel + (int)d);
    if ((d = enc(EN_ALGO)) != 0) load_step((int)d);
    if ((d = enc(EN_PRESET)) != 0) {
        int pg = ui.page, lk = ui.last_knob; uint32_t ka = ui.knob_at;
        ui.page = PG_SOUND; knob_turn(0, (int)d); ui.page = pg;
        if (pg != PG_SOUND) { ui.last_knob = lk; ui.knob_at = ka; char s[24]; knob_text(PG_SOUND, 0, s); pop(PART_NAME[ui.sel], s, PART_C[ui.sel]); }
    }
    ui.btn = btn; ui.keys = keys;
    {   /* the lights: the page's button lit, the others that do something glowing; SAVE lit while unsaved; PLAY green */
        uint32_t used = 1u << B_SEL | 1u << B_REC | 1u << B_SAVE | 1u << B_OCTDN | 1u << B_OCTUP | 1u << B_PLAY;
        for (int pg = 0; pg < NPAGES; pg++) used |= 1u << PAGE_BTN[pg];
        uint32_t lit = (btn & used) | 1u << PAGE_BTN[ui.page] | (set_dirty ? 1u << B_SAVE : 0u) | (set.playing ? LED_PLAY_GREEN : 0u);
        uint32_t klit = keys | holds_lit();
        if (btn >> B_HOME & 1u) {                /* (HOME held: the four mute keys lit for the parts playing) */
            static const uint8_t WKM[16] = PLAT_WHITE_KEYS;
            for (int p = 0; p < NPARTS; p++) klit = eng.mute[p] ? klit & ~(1u << WKM[p]) : klit | 1u << WKM[p];
            for (int p = 0; p < NPARTS; p++) klit = LOCKED(p) ? klit | 1u << WKM[NPARTS + p] : klit & ~(1u << WKM[NPARTS + p]);   /* (and the locks) */
        }
        plat_lights(lit, klit, used | LED_PLAY_GREEN, 0x7FFFFFFu, 1);
    }
}

void app_overload(void) { engine_overload(&eng); }
void app_input_only(void) { input(); }

/* ------------------------------------------------------------------ the view: After Images' MATRIX turned inside out
 * A grid of lit squares, laid out anew by each REC in the palette's four colours. Each hit knocks a square out, somewhere
 * on the grid, and it fades back in in its part's colour, as long as the sound takes to die away; the loud kicks and
 * snares knock out a block of four. So the hits slowly repaint the layout: a hat-heavy groove drifts towards the hats'
 * colour, a sparse one keeps more of what REC laid out. A whole square fills its cell, meeting its neighbours edge to
 * edge; one knocked out grows back to it. SCREEN: COUNT (squares across), FADE, BRIGHT. */
#define HEAD_H 30
static int full_now(void) { return ui.page == PG_HOME; }
#define VIEW_Y (full_now() ? 0 : HEAD_H)
#define VIEW_H (240 - VIEW_Y)
#define PANEL_H 110
#define PANEL_TOP (VIEW_H - PANEL_H)
#define VG_MAX 24
typedef struct { uint8_t part, base, loop; uint16_t f; uint32_t t; } VCell;   /* its colour (a part's), its brightness, a hit
                                                  * in the loop's first beat (loop), its fade (ms), its last hit */
static VCell vg[VG_MAX][VG_MAX];
static int vg_n_now = -1;
static uint32_t jrng = 0x2545F491u;
static uint32_t jr(void) { jrng ^= jrng << 13; jrng ^= jrng >> 17; jrng ^= jrng << 5; return jrng; }
static int splash_grid;
static int vg_cols(void) { return splash_grid ? 12 : PEG_NS[set.peg_n % NPEG_NS]; }
static int vg_cell(void) { return 240 / vg_cols(); }
static int vg_rows_all(void) { int r = 240 / vg_cell(); return r > VG_MAX ? VG_MAX : r; }

static uint16_t grey(float v)
{
    v = clamp01(v);
    uint32_t r = (uint32_t)(v * 31.0f + 0.5f), g = (uint32_t)(v * 63.0f + 0.5f);
    return (uint16_t)(r << 11 | g << 5 | r);
}
static uint16_t mix_c(uint16_t a, uint16_t b, float t)   /* a to b, t 0..1 */
{
    float ra = (float)(a >> 11 & 31u), ga = (float)(a >> 5 & 63u), ba = (float)(a & 31u);
    float rb = (float)(b >> 11 & 31u), gb = (float)(b >> 5 & 63u), bb = (float)(b & 31u);
    return (uint16_t)((uint32_t)(ra + (rb - ra) * t + 0.5f) << 11 | (uint32_t)(ga + (gb - ga) * t + 0.5f) << 5 | (uint32_t)(ba + (bb - ba) * t + 0.5f));
}
static uint16_t dim(uint16_t c, float k)
{
    if (k >= 1) return c;
    if (k <= 0) return C_BLACK;
    uint32_t r = (c >> 11) & 31u, g = (c >> 5) & 63u, b = c & 31u;
    return (uint16_t)(((uint32_t)((float)r * k) << 11) | ((uint32_t)((float)g * k) << 5) | (uint32_t)((float)b * k));
}

static void vis_deal(void)               /* REC: the grid laid out anew, patches of the four colours and loose squares */
{
    int cols = vg_cols(), rows = vg_rows_all(), ns = 2 + (int)(jr() % 3u);
    struct { float x, y; uint8_t p; } sd[4];
    for (int i = 0; i < ns; i++) { sd[i].x = (float)(jr() % 1000u) * 0.001f * (float)cols; sd[i].y = (float)(jr() % 1000u) * 0.001f * (float)rows; sd[i].p = (uint8_t)(jr() % NPARTS); }
    uint32_t loose = jr() % 50u;
    for (int y = 0; y < VG_MAX; y++)
        for (int x = 0; x < VG_MAX; x++) {
            int best = 0; float bd = 1e9f;
            for (int i = 0; i < ns; i++) { float dx = sd[i].x - (float)x, dy = sd[i].y - (float)y, dd = dx * dx + dy * dy; if (dd < bd) { bd = dd; best = i; } }
            VCell *c = &vg[y][x];
            c->part = jr() % 100u < loose ? (uint8_t)(jr() % NPARTS) : sd[best].p;
            c->base = (uint8_t)(90 + jr() % 166u); c->t = 0; c->f = 1; c->loop = 0;
        }
    vg_n_now = splash_grid ? -2 : set.peg_n;
}

static void vis_hit(const UiHit *h, uint32_t now)
{
    static const uint16_t FADE[NPARTS] = { 650, 420, 900, 160 };
    int cols = vg_cols(), rows = (VIEW_H) / vg_cell(); if (rows > VG_MAX) rows = VG_MAX; if (rows < 1) rows = 1;
    int big = h->vel > 95 && h->part <= P_SNARE && cols >= 8 ? 2 : 1;
    int x0 = (int)(jr() % (uint32_t)(cols - big + 1)), y0 = (int)(jr() % (uint32_t)(rows - big + 1));
    float fk = 0.4f + (float)set.fade * 0.021f;                /* FADE: 0.4 .. 2.5 */
    float f = (float)FADE[h->part % NPARTS] * fk * (h->part == P_HATS && h->alt ? 3.0f : 1.0f);
    for (int a = 0; a < big; a++)
        for (int b = 0; b < big; b++) { VCell *c = &vg[y0 + a][x0 + b]; c->part = h->part; c->t = now | 1u; c->f = (uint16_t)clamp((int)f, 60, 6000); c->base = 255; c->loop = 0; }
}

/* the top of the loop (the kick's and snare's patterns' cycle, one or two bars): the middle of the grid cleared, half
 * its width (4x4 at 8x8), growing back (TONES: black, back to its greys) */
static void vis_loop(uint32_t now)
{
    static uint32_t last = 0xFFFFFFFFu;
    uint32_t lk = (uint32_t)eng.P[P_KICK].pat.len * RATE_TICKS[eng.P[P_KICK].pat.rate % NUM_RATES],
             ls = (uint32_t)eng.P[P_SNARE].pat.len * RATE_TICKS[eng.P[P_SNARE].pat.rate % NUM_RATES], lp = lk > ls ? lk : ls;
    if (lp < (uint32_t)TPB * 4u) lp = TPB * 4u;
    uint32_t t = eng.tick - eng.loop0, n = t / lp + eng.swaps * 65536u;   /* (counted from where the groove began) */
    if (n == last || !set.playing) { last = set.playing ? n : 0xFFFFFFFFu; return; }
    int fresh = last != 0xFFFFFFFFu && t % lp < (uint32_t)TPB;   /* (the loop came round, not a jump) */
    last = n;
    if (!fresh && t % lp >= (uint32_t)TPB) return;
    int cols = vg_cols(), rows = (VIEW_H) / vg_cell(); if (rows > VG_MAX) rows = VG_MAX;
    int w = cols / 2 < 2 ? 2 : cols / 2, hgt = rows / 2 < 2 ? 2 : rows / 2, x0 = (cols - w) / 2, y0 = (rows - hgt) / 2;
    float f = 600.0f * (0.4f + (float)set.fade * 0.021f) * 0.6f + 240.0f;   /* (about 0.6 s at FADE 50) */
    for (int y = y0; y < y0 + hgt; y++)
        for (int x = x0; x < x0 + w; x++) { VCell *c = &vg[y][x]; c->t = now | 1u; c->f = (uint16_t)f; c->loop = 1; }
}

static void vis_step(void)
{
    if (vg_n_now != (splash_grid ? -2 : set.peg_n)) vis_deal();
    uint32_t head = eng.uiq_head, now = plat_ms();
    if (head - ui.uiq_tail > UI_Q) ui.uiq_tail = head - UI_Q;
    while (ui.uiq_tail != head) { UiHit h = eng.uiq[ui.uiq_tail % UI_Q]; ui.uiq_tail++; if (set.playing) vis_hit(&h, now); }
    vis_loop(now);
}

static void draw_grid(void)
{
    int cols = vg_cols(), cell = vg_cell(), rows = VIEW_H / cell;
    if (rows > VG_MAX) rows = VG_MAX;
    int y0 = (VIEW_H - rows * cell) / 2;
    uint32_t now = plat_ms();
    float br = 0.35f + 0.65f * (float)set.bright * 0.01f;
    for (int y = 0; y < rows; y++) {
        int py = y0 + y * cell;
        if (py + cell + cv_oy < cv_y0 || py + cv_oy >= cv_y1) continue;
        for (int x = 0; x < cols; x++) {
            VCell *c = &vg[y][x];
            float k = 1.0f;
            if (c->t) { float e = (float)(now - c->t) / (float)c->f; if (e < 1.0f) { k = e < 0 ? 0 : e; k = k * k * (3.0f - 2.0f * k); } else { c->t = 0; c->loop = 0; } }
            uint16_t own = PART_C[c->part % NPARTS];
            if (set.style) {                     /* TONES: each square a grey (its part's colour's own lightness, times its
                                                  * shade), a hit flooding it with the colour, fading back to its grey */
                uint16_t pc = PART_C[c->part % NPARTS];
                float lum = (0.30f * (float)(pc >> 11 & 31u) / 31.0f + 0.59f * (float)(pc >> 5 & 63u) / 63.0f + 0.11f * (float)(pc & 31u) / 31.0f);
                /* (dark grey to white, never near-black: each part's grey the shade closest to its colour's own
                 * lightness, each square a little either side of it) */
                float gv = clampf(0.25f + 0.75f * lum + ((float)c->base - 172.0f) * (0.25f / 166.0f), 0.25f, 1.0f) * br;
                uint16_t gc = grey(gv), hc = c->loop ? C_BLACK : dim(pc, br);   /* (the loop's top: black, back to grey) */
                cv_rect(x * cell, py, cell, cell, k >= 1.0f ? gc : mix_c(hc, gc, k));
                continue;
            }
            float lv = k * (float)c->base / 255.0f * br;
            if (lv < 0.03f) continue;
            /* a square knocked out grows back as it fades in; whole, it fills its cell: no line, it meets its neighbours */
            int sz = k >= 1.0f ? cell : (int)((float)cell * (0.3f + 0.7f * k) + 0.5f), off = (cell - sz) / 2;
            cv_rect(x * cell + off, py + off, sz, sz, dim(own, lv));
        }
    }
}

/* ------------------------------------------------------------------ the panel, the header, the popups (After Images') */
static int panel_on_(void) { return ui.page != PG_HOME || plat_ms() < ui.panel_until; }
static void frame_box(int x, int y, int w, int h, uint16_t c)
{
    cv_rect(x, y, w, h, C_BLACK);
    cv_rect(x, y, w, 2, c); cv_rect(x, y + h - 2, w, 2, c); cv_rect(x, y, 2, h, c); cv_rect(x + w - 2, y, 2, h, c);
}
static void draw_popup(void)
{
    /* (each line in the largest letters that fit inside the frame) */
    const felucca_font_t *ft = text_w(&FONT_S, ui.pop_t) <= 220 ? &FONT_S : &FONT_XS, *fs = text_w(&FONT_M, ui.pop_s) <= 220 ? &FONT_M : &FONT_B,
                         *f3 = text_w(&FONT_S, ui.pop_3) <= 220 ? &FONT_S : &FONT_XS;
    int wt = text_w(ft, ui.pop_t), ws = text_w(fs, ui.pop_s), w3 = ui.pop_3[0] ? text_w(f3, ui.pop_3) : 0;
    int w = wt > ws ? wt : ws; if (w3 > w) w = w3;
    w = clamp(w + 28, 120, 236);
    int h = ui.pop_3[0] ? 78 : 58, y0 = ((panel_on_() ? PANEL_TOP : VIEW_H) - h) / 2 + 4;
    frame_box(120 - w / 2, y0, w, h, ui.pop_c);
    cv_text(120 - wt / 2, y0 + 7, ft, ui.pop_t, ui.pop_c);
    cv_text(120 - ws / 2, y0 + (fs == &FONT_M ? 25 : 29), fs, ui.pop_s, C_TXT);
    if (ui.pop_3[0]) cv_text(120 - w3 / 2, y0 + (f3 == &FONT_S ? 54 : 57), f3, ui.pop_3, C_SUB);
}
static void draw_list(void)
{
    int sl = eng.pend_on && ui.pend_kind == PEND_SLOT ? ui.pend_slot : set.slot;   /* (one waiting for the loop's end: that one) */
    int n = set.nsaved, cur = sl == 255 ? 0 : sl, rows = 4;
    int first = clamp(cur - rows / 2, 0, n > rows ? n - rows : 0);
    frame_box(6, 4, 228, 94, C_TXT);
    cv_text(14, 6, &FONT_S, eng.pend_on && ui.pend_kind == PEND_SLOT ? "GROOVES: NEXT LOOP" : "GROOVES", C_TXT);
    for (int i = 0; i < rows && first + i < n; i++) {
        char t[40], nm[32]; int y = 26 + i * 18;
        int_text(first + i + 1, t); text_cat(t, "  "); groove_name(set.saved[first + i].seed, nm); text_cat(t, nm);
        if (first + i == cur) { cv_rect(10, y - 1, 220, 18, C_TXT); cv_text(16, y, &FONT_S, t, C_BLACK); }
        else cv_text(16, y, &FONT_S, t, C_SUB);
    }
}
static void draw_panel_rows(int y0);

static void draw_view(void)
{
    uint32_t now = plat_ms();
    int panel = panel_on_();
    for (int top = 0; top < VIEW_H; top += 60) {
        int h = VIEW_H - top < 60 ? VIEW_H - top : 60;
        cv_begin(240, (uint32_t)h, C_BLACK);
        cv_oy = -top; cv_y0 = 0; cv_y1 = h;
        draw_grid();
        if (!set.playing) { int w = text_w(&FONT_M, "STOPPED"); int yy = (panel ? PANEL_TOP : VIEW_H) / 2 - 12; cv_rect(120 - w / 2 - 6, yy - 3, w + 12, 28, C_BLACK); cv_text(120 - w / 2, yy, &FONT_M, "STOPPED", C_SUB); }
        if (panel && top + h > PANEL_TOP) { cv_rect(0, PANEL_TOP, 240, PANEL_H, C_BLACK); draw_panel_rows(PANEL_TOP); }
        if (now < ui.list_until) draw_list();
        else if (now < ui.pop_until) draw_popup();
        cv_blit(0, (uint32_t)(VIEW_Y + top));
    }
}

/* the beat: a square in the header's corner lit on every beat (white), the bar's downbeat in the kick's colour, dark
 * between; for timing the punch-ins, which start on the next beat. Redrawn the moment it changes, not every 100 ms */
#define BEAT_X 214
#define BEAT_Y 5
#define BEAT_S 18
static int beat_state(void)
{
    if (!set.playing) return 0;
    float b = eng.beat, ph = b - fm_floorf(b);
    if (ph >= 0.2f) return 0;
    return (int)b % 4 == 0 ? 2 : 1;
}
static void beat_rect(int x, int y, int st)
{
    uint16_t c = st == 2 ? PART_C[P_KICK] : st == 1 ? C_WHITE : RGB(34, 34, 42);
    cv_rect(x, y, BEAT_S, BEAT_S, c);
}
static int beat_shown = -1;
static void beat_box(void)
{
    int st = beat_state();
    if (st == beat_shown || full_now()) return;
    beat_shown = st;
    cv_begin(BEAT_S, BEAT_S, C_BLACK);
    beat_rect(0, 0, st);
    cv_blit(BEAT_X, BEAT_Y);
}

static void draw_header(void)
{
    char name[40];
    groove_label(name);
    cv_begin(240, HEAD_H, C_BLACK);
    cv_text(4, 2, &FONT_B, name, C_TXT);
    {
        char t[16]; int_text(shown_bpm(), t); text_cat(t, eng.ext_bpm > 20.0f ? " BPM IN" : " BPM");
        cv_text(4, 17, &FONT_XS, t, C_SUB);
        int x = 4 + text_w(&FONT_XS, t) + 10;
        for (int p = 0; p < NPARTS; p++) { cv_rect(x, 19, 6, 6, dim(PART_C[p], 0.3f + 0.7f * eng.meter[p])); if (LOCKED(p)) cv_rect(x, 26, 6, 1, C_WHITE); x += 10; }   /* (a
                                                  * line under it: locked) */
    }
    beat_shown = beat_state(); beat_rect(BEAT_X, BEAT_Y, beat_shown);
    cv_rect(0, HEAD_H - 1, 240, 1, C_RULE);
    cv_blit(0, 0);
}

static void draw_levels(int y0)
{
    cv_rect(0, y0, 240, 1, C_RULE);
    for (int p = 0; p < NPARTS; p++) {
        int cx = 30 + 60 * p, top = y0 + 26, h = 54, hot = ui.knob_at && plat_ms() - ui.knob_at < 2000u && ui.last_knob == p;
        const char *nm = PART_NAME[p];
        if (hot) cv_rect(60 * p + 1, y0 + 1, 58, PANEL_H - 1, RGB(20, 20, 26));
        cv_text(cx - text_w(&FONT_B, nm) / 2, y0 + 6, &FONT_B, nm, PART_C[p]);
        if (LOCKED(p)) {                         /* (a padlock beside its level) */
            int lx = cx + 17, ly = top + 3;
            cv_rect(lx, ly + 5, 9, 7, C_WHITE); cv_rect(lx + 1, ly + 1, 1, 4, C_WHITE); cv_rect(lx + 7, ly + 1, 1, 4, C_WHITE); cv_rect(lx + 2, ly, 5, 1, C_WHITE);
            cv_rect(lx + 4, ly + 7, 1, 3, C_BLACK);
        }
        cv_rect(cx - 9, top, 18, h, C_WELL);
        int m = (int)(eng.meter[p] * (float)h);
        cv_rect(cx - 7, top + h - m, 14, m, dim(PART_C[p], 0.65f));
        int lv = set.cur.p[p].level, my = top + h - lv * h / 100;
        cv_rect(cx - 13, my - 1, 26, 3, C_WHITE);
        char v[8]; int_text(lv, v);
        if (eng.mute[p]) { v[0] = 0; text_cat(v, "MUTE"); }   /* (HOME held + its white key) */
        cv_text(cx - text_w(&FONT_B, v) / 2, top + h + 5, &FONT_B, v, eng.mute[p] ? PART_C[p] : hot ? C_WHITE : C_TXT);
    }
}

static void draw_panel_rows(int y0)
{
    int pg = ui.page, lay = page_has_part(pg);
    uint16_t pc = lay ? PART_C[ui.sel] : C_TXT;
    if (pg == PG_HOME && ui.panel_kind == 0) { draw_levels(y0); return; }
    cv_rect(0, y0, 240, lay ? 2 : 1, lay ? pc : C_RULE);
    int tx = cv_text(6, y0 + 4, &FONT_B, pg == PG_HOME ? "MACROS" : PAGE_NAME[pg], lay ? pc : C_TXT);
    if (pg != PG_HOME) {
        int n = 0, at = 0;
        for (int q = 1; q < NPAGES; q++) if (PAGE_BTN[q] == PAGE_BTN[pg]) { if (q < pg) at++; n++; }
        for (int d = 0; n > 1 && d < n; d++) cv_rect(tx + 8 + d * 8, y0 + 10, 5, 5, d == at ? (lay ? pc : C_TXT) : C_RULE);
    }
    if (lay) { const char *n = PART_NAME[ui.sel]; cv_text(234 - text_w(&FONT_B, n), y0 + 4, &FONT_B, n, pc); }
    int focus = ui.knob_at && plat_ms() - ui.knob_at < 2500u;
    if (focus) {
        char v[24]; knob_text(pg, ui.last_knob, v);
        int x = cv_text(6, y0 + 24, &FONT_S, knob_of(pg, ui.last_knob)->name, C_SUB);
        cv_text(x + 10, y0 + 20, &FONT_M, v, pc);
    } else {
        static const char *const HINT[NPAGES] = {
            "WHERE THE GROOVE GOES", "SELECT CHOOSES THE PART", "ITS PATTERN: ITS OWN LENGTH", "SELECT CHOOSES THE PART",
            "THIS PART INTO EACH EFFECT", "THE WHOLE KIT'S EFFECTS", "EACH EFFECT'S KIND", "THE DELAY, IN TIME", "THE WHITE KEYS' EFFECTS", "THE KICK IN THEM, OR PLAYING ON",
            "HOW THE PARTS MOVE", "WHERE THE GROOVE GOES", "WHAT REC DEALS", "THE SQUARES", "THE PERC'S NOTES, THE TEMPO",
            "SYNC, AND AFTER IMAGES HEARD", "AFTER IMAGES' LAYERS, THE DRUMS OUT", "THE RECORDING'S LEVEL", "" };
        const char *h = HINT[pg];
        if (pg == PG_BT) {                       /* (what Bluetooth is doing: LOOKING FOR MIDI DEVICES, CONNECTED: ...) */
            h = bt_hint();
        }
        cv_text(6, y0 + 26, &FONT_XS, h, dim(C_SUB, 0.8f));
    }
    for (int k = 0; k < 4; k++) {
        int cx = 60 * k + 30, y = y0 + 50, hot = focus && k == ui.last_knob;
        const char *nm = knob_of(pg, k)->name;
        {   /* a name too wide for its column (REVERB SIZE...) on two lines, its first word above */
            char w1[16]; int sp = -1;
            for (int j = 0; nm[j] && j < 15; j++) if (nm[j] == ' ') { sp = j; break; }
            if (sp > 0 && (text_w(&FONT_XS, nm) > 56 || pg == PG_FXBUS || pg == PG_TYPES)) {   /* (those two pages all alike) */
                for (int j = 0; j < sp; j++) w1[j] = nm[j];
                w1[sp] = 0;
                cv_text(cx - text_w(&FONT_XS, w1) / 2, y - 10, &FONT_XS, w1, hot ? pc : C_SUB);
                cv_text(cx - text_w(&FONT_XS, nm + sp + 1) / 2, y, &FONT_XS, nm + sp + 1, hot ? pc : C_SUB);
            } else { int tx = cx - text_w(&FONT_XS, nm) / 2; cv_text(tx < 4 ? 4 : tx, y, &FONT_XS, nm, hot ? pc : C_SUB); }   /* (one word
                                                  * too wide for its column, PERSONALITY: from the edge, not cut off) */
        }
        char v[24]; knob_text(pg, k, v);
        int room = k < 3 && knob_of(pg, k + 1)->kind == K_NONE && (k == 0 || knob_of(pg, k - 1)->kind == K_NONE || knob_of(pg, k)->kind == K_BTDEV) ? 112 : 56;   /* (centred,
                                                  * so a wide one needs the space on its left too) */
        const felucca_font_t *f = text_w(&FONT_M, v) <= room ? &FONT_M : text_w(&FONT_B, v) <= room - 2 ? &FONT_B : &FONT_XS;   /* (a gap always left
                                                  * between neighbours: NO KICK beside NO KICK ran together) */
        {   /* a two-word value too wide for its column (NO KICK, TAPE SMASH): a word a line, never cut */
            int sp = -1, kd = knob_of(pg, k)->kind;
            for (int j = 0; v[j]; j++) if (v[j] == ' ') { sp = j; break; }
            if (sp > 0 && room < 100 && f == &FONT_XS && kd != K_PITCH && kd != K_TONE && kd != K_BTDEV) {
                v[sp] = 0;
                for (int j = 0; j < 2; j++) {
                    const char *t = j ? v + sp + 1 : v;
                    const felucca_font_t *g = text_w(&FONT_B, t) <= room - 2 ? &FONT_B : &FONT_XS;
                    cv_text(cx - text_w(g, t) / 2, y + (j ? 26 : 12) + (g == &FONT_B ? 0 : 3), g, t, hot ? C_WHITE : C_TXT);
                }
                v[0] = 0;
            }
        }
        for (int n = strlen_(v); n > 1 && text_w(f, v) > room + 2; ) v[--n] = 0;   /* (too long even so, a device's name: what fits) */
#ifdef PLAT_HOST
        { char full[24]; knob_text(pg, k, full); if (v[0]) ta_whole(full, v); }
#endif
        int vx = cx - text_w(f, v) / 2; if (vx < 4) vx = 4;
        if (knob_of(pg, k)->kind == K_BTDEV) vx = cx - 26;   /* (a device's name: from its column's left, into the next) */
        cv_text(vx, y + (f == &FONT_M ? 14 : 18), f, v, hot ? C_WHITE : C_TXT);
        if (knob_of(pg, k)->kind == K_NONE) continue;
        int bw = 48, fill = (int)(knob_frac(pg, k) * (float)bw + 0.5f);
        cv_rect(cx - bw / 2, y + 44, bw, 4, C_WELL);
        cv_rect(cx - bw / 2, y + 44, fill, 4, dim(pc, hot ? 1.0f : 0.7f));
    }
}

static void speak(void)
{
    if (ann_on() && ann_where()) {
        char t[160] = "", n[40];
        groove_label(n); text_cat(t, n); text_cat(t, ". ");
        text_cat(t, PAGE_NAME[ui.page]); text_cat(t, " page");
        if (page_has_part(ui.page)) { text_cat(t, ", "); text_cat(t, PART_NAME[ui.sel]); }
        for (int k = 0; k < 4; k++) {
            char v[24];
            if (ui.page == PG_HOME) { int_text(set.cur.p[k].level, v); text_cat(t, ". "); text_cat(t, PART_NAME[k]); }
            else { knob_text(ui.page, k, v); text_cat(t, ". "); text_cat(t, knob_of(ui.page, k)->name); }
            text_cat(t, " "); text_cat(t, v);
        }
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
}

/* ------------------------------------------------------------------ the opening: the grid, the name knocked out of it */
#define SPLASH_MS 2700u
static const char SPLASH_TXT[2][12] = { "EXPECTATION", "REALITY" };
static struct { uint8_t gx, gy; char ch; uint16_t at; } sp_let[18];
void app_splash(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    splash_grid = 1; vis_deal();
    int n = 0;
    for (int w = 0; w < 2; w++) for (int i = 0; SPLASH_TXT[w][i]; i++) { sp_let[n].gx = (uint8_t)(i + (w ? 2 : 0)); sp_let[n].gy = (uint8_t)(4 + w * 2); sp_let[n].ch = SPLASH_TXT[w][i]; sp_let[n].at = 0; n++; }
    for (int k = 0; k < 18; k++) { int i; do i = (int)(jr() % 18u); while (sp_let[i].at); sp_let[i].at = (uint16_t)(250 + k * 85 + (int)(jr() % 40u)); }
}
static void splash_frame(uint32_t ms)
{
    float fade = 1.0f - clampf(((float)ms - 2050.0f) / 550.0f, 0.0f, 1.0f);
    for (int top = 0; top < 240; top += 60) {
        cv_begin(240, 60, C_BLACK);
        cv_oy = -top; cv_y0 = 0; cv_y1 = 60;
        for (int y = 0; y < 12; y++) for (int x = 0; x < 12; x++) {
            int py = y * 20; if (py + 20 + cv_oy < 0 || py + cv_oy >= 60) continue;
            VCell *c = &vg[y][x];
            int out = 0;
            for (int i = 0; i < 18; i++) if (sp_let[i].gx == x && sp_let[i].gy == y && (int)ms >= sp_let[i].at) out = 1;
            if (!out) cv_rect(x * 20 + 1, py + 1, 18, 18, dim(PART_C[c->part % NPARTS], (float)c->base / 255.0f * 0.55f * fade));
        }
        for (int i = 0; i < 18; i++) {
            if ((int)ms < sp_let[i].at) continue;
            int cx = sp_let[i].gx * 20 + 10, cy = sp_let[i].gy * 20 + 10;
            if (cy + 12 < top || cy - 12 >= top + 60) continue;
            char t[2] = { sp_let[i].ch, 0 };
            cv_text(cx - text_w(&FONT_B, t) / 2, cy - 7, &FONT_B, t, dim(PART_C[i % NPARTS], fade));
        }
        cv_blit(0, (uint32_t)top);
    }
}
static void splash_end(void)
{
    ui.splash_on = 0; splash_grid = 0;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    vis_deal();
    ui.last_view = plat_ms();
}

void app_ui_init(void)
{
    touch_on(1);
    ui.sel = P_HATS;
    settings_apply();
    ui.page = PG_HOME;
    ui.uiq_tail = eng.uiq_head; ui.swaps_seen = eng.swaps;   /* (no switch to answer at start-up) */
    lcd_fill(0, 0, 240, 240, C_BLACK);
    app_splash();
    ui.splash_on = 1; ui.splash_t0 = plat_ms(); ui.touched = 0;
}

void app_frame(void)
{
    if (eng.swaps != ui.swaps_seen) { ui.swaps_seen = eng.swaps; after_switch(ui.pend_kind, ui.pend_slot); }   /* (a groove
                                                  * switched in at the loop's end: the screen's part of it) */
    if (!vol_ready) {                            /* the volume knob: settled once its reading has stopped moving for a
                                                  * dozen passes (or after 5 s, whatever) */
        static uint32_t last_m = 0xFFFFFFFFu; static int calm, passes;
        uint32_t m = plat_master();
        if (last_m != 0xFFFFFFFFu && (m > last_m ? m - last_m : last_m - m) <= 4u) calm++; else calm = 0;
        last_m = m; passes++;
        if ((passes >= 20 && calm >= 12) || plat_ms() > 5000u) vol_ready = 1;
    }
    uint32_t now = plat_ms();
    {   uint32_t xr = plat_xruns();
        if (xr != xr_seen) { if (!audio_in || (save_end && now - save_end < 500u)) xr_saves += xr - xr_seen; xr_seen = xr; }   /* (not
                                                  * counted: a save's, and any before the sound comes in at power-on,
                                                  * silent, unheard) */
    }
    input();
    {   int ev;                                  /* Bluetooth MIDI devices: looked for while the BLUETOOTH page is up */
        btdev_page(ui.page == PG_BT && BT_MODE == BT_HOST);
        while ((ev = btdev_event()) != BTDEV_NONE)
            if (ev != BTDEV_COMPUTER && ev != BTDEV_COMPUTER_GONE) app_say("BT MIDI", btdev_word(ev));
    }
    speak();
    if (ui.splash_on) {
        static uint32_t last;
        if (ui.touched || now - ui.splash_t0 >= SPLASH_MS) splash_end();
        else { if (now - last >= 30u) { last = now; splash_frame(now - ui.splash_t0); } return; }
    }
    {   static uint32_t mut_seen;               /* EVOLVE rewrote a pattern: the groove changed (kept at the next save) */
        if (eng.mutated != mut_seen) { mut_seen = eng.mutated; changed(); }
    }
    if (now - ui.last_view >= 40u) {
        float dt = (float)(now - ui.last_view) / 1000.0f;
        if (dt > 0.2f) dt = 0.2f;
        ui.last_view = now; ui.t += dt;
        vis_step();
        draw_view();
    }
    {   /* the load guard: past 66 % of the render's time, fewer voices; back slowly as it eases */
        static uint32_t last_g;
        if (now - last_g >= 20u) {
            last_g = now;
            uint32_t cpu = plat_cpu_pct();
            float g = eng.gov;
            if (cpu > 66u) g -= 0.04f; else if (cpu < 55u) g += 0.004f;
            eng.gov = g < 0.3f ? 0.3f : g > 1.0f ? 1.0f : g;
        }
    }
    if (save_pending && (gain_now < 0.004f || now - save_t > 250u)) { store_now(save_pending - 1); save_pending = 0; save_hold = 0; }
    /* the settings kept, never while it plays (the flash's erase would drop the audio): once stopped and faded */
    static int auto_fading;
    if (auto_fading && set.playing) { auto_fading = 0; save_hold = 0; }
    if (autosave_at && (int32_t)(now - autosave_at) >= 0 && !set.playing && now - stopped_at >= 2500u && !save_pending
        && (out_lvl < 0.002f || now - stopped_at >= 6000u)
        && (auto_fading || (save_hold = 1, auto_fading = 1, save_t = now, 0)) && (gain_now <= 0.004f || now - save_t >= 250u)) {
        autosave_at = 0; auto_fading = 0;
        store_ok = store_save();
        save_hold = 0;
    }
    if (now - ui.last_head >= 100u && !full_now()) { ui.last_head = now; draw_header(); }
    else beat_box();
}

#ifdef PLAT_HOST
#include "tests/textaudit.h"
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "page")) *got = ui.page;
    else if (!strcmp(what, "textaudit")) *got = text_audit();
    else if (!strcmp(what, "sel")) *got = ui.sel;
    else if (!strcmp(what, "nsaved")) *got = set.nsaved;
    else if (!strcmp(what, "slot")) *got = set.slot == 255 ? -1 : set.slot;
    else if (!strcmp(what, "playing")) *got = set.playing;
    else if (!strcmp(what, "dirty")) *got = set_dirty;
    else if (!strcmp(what, "seed")) *got = (int)(set.cur.seed & 0x7FFFFFFF);
    else if (!strcmp(what, "tempo")) *got = 40 + set.cur.tempo;
    else if (!strcmp(what, "mood")) *got = set.cur.mood;
    else if (!strcmp(what, "clean")) *got = eng.clean;
    else if (!strcmp(what, "kept")) *got = ui.kept_ok >= 1;
    else if (!strcmp(what, "style")) *got = set.style;
    else if (!strcmp(what, "usb_full")) *got = set.usb_full;
    else if (!strcmp(what, "activity")) *got = set.cur.activity;
    else if (!strcmp(what, "evolve")) *got = set.cur.evolve;
    else if (!strcmp(what, "drift")) *got = set.cur.drift;
    else if (!strcmp(what, "warp")) *got = set.cur.warp;
    else if (!strcmp(what, "link")) *got = set.cur.link;
    else if (!strcmp(what, "room")) *got = set.cur.room;
    else if (!strcmp(what, "comp_t")) *got = set.cur.comp_t;
    else if (!strcmp(what, "sync")) *got = set.sync;
    else if (!strcmp(what, "thru")) *got = CLK_THRU;
    else if (!strcmp(what, "bt_on")) *got = (int)BT_MODE;
    else if (!strcmp(what, "palette")) *got = set.palette;
    else if (!strcmp(what, "peg_n")) *got = set.peg_n;
    else if (!strcmp(what, "hist")) *got = hist_n;
    else if (!strcmp(what, "pu")) *got = eng.pu;
    else if (!strcmp(what, "pu_want")) *got = eng.pu_want;
    else if (!strcmp(what, "fill_want")) *got = eng.fill_want;
    else if (!strcmp(what, "hpf")) *got = eng.pu_hpw > 0;
    else if (!strcmp(what, "lpf")) *got = eng.pu_lpw > 0;
    else if (!strcmp(what, "heard")) *got = (int)eng.ai_notes;
    else if (!strcmp(what, "clockbpm")) *got = (int)(eng.bpm + 0.5f);
    else if (!strcmp(what, "beatlag")) {
        float err = ((float)clk_n / 24.0f) - eng.beat; err -= 4.0f * fm_floorf(err * 0.25f + 0.5f);
        *got = (int)(err * 100.0f + (err < 0 ? -0.5f : 0.5f));
    }
    else if (!strcmp(what, "engine")) *got = set.cur.p[ui.sel].engine;
    else if (!strcmp(what, "rate")) *got = set.cur.p[ui.sel].rate;
    else if (!strcmp(what, "genre")) *got = set.cur.genre;
    else if (!strcmp(what, "sends")) *got = set.sends;
    else if (!strcmp(what, "crush_t")) *got = set.crush_t;
    else if (!strcmp(what, "crush_bits")) *got = set.crush_bits;
    else if (!strcmp(what, "crush_rate")) *got = set.crush_rate;
    else if (!strcmp(what, "rev_to")) *got = set.rev_to;
    else if (!strcmp(what, "rep_to")) *got = set.rep_to & 7;
    else if (!strcmp(what, "riff_set")) *got = RIFF_SET;
    else if (!strcmp(what, "rollmask")) *got = ui.roll_mask;
    else if (!strcmp(what, "glitch_nk")) *got = eng.glitch_nk;
    else if (!strncmp(what, "lock", 4) && what[4] >= '0' && what[4] <= '3') *got = (int)LOCKED(what[4] - '0');
    else if (!strcmp(what, "locks")) *got = locks;
    else if (!strcmp(what, "lock_ok")) *got = lock_ok;
    else if (!strcmp(what, "lock_new")) *got = lock_new;
    else if (!strncmp(what, "parth", 5) && what[5] >= '0' && what[5] <= '3') *got = (int)(part_hash(&set.cur, what[5] - '0') & 0xFFFFu);
    else if (!strcmp(what, "riff")) *got = RIFF_KIND(&set.cur.p[P_PERC]);
    else if (!strncmp(what, "mute", 4) && what[4] >= '0' && what[4] <= '3') *got = eng.mute[what[4] - '0'];
    else if (!strcmp(what, "setver")) *got = set.ver;
    else if (!strcmp(what, "pend")) *got = eng.pend_on;
    else if (!strcmp(what, "sent")) { int n = 0; for (int p = 0; p < NPARTS; p++) n += set.cur.p[p].s_room + set.cur.p[p].s_delay + set.cur.p[p].s_pan; *got = n; }
    else if (!strcmp(what, "kicksent")) *got = set.cur.p[P_KICK].s_room + set.cur.p[P_KICK].s_delay + set.cur.p[P_KICK].s_pan;
    else if (!strcmp(what, "ratepos")) *got = rate_pos(set.cur.p[ui.sel].rate % NUM_RATES);
    else if (!strcmp(what, "tone")) *got = set.cur.p[ui.sel].tone;
    else if (!strcmp(what, "weight")) *got = set.cur.p[ui.sel].weight;
    else if (!strcmp(what, "entropy")) *got = set.cur.p[ui.sel].entropy;
    else if (!strcmp(what, "len")) *got = set.cur.p[ui.sel].len;
    else if (!strcmp(what, "s_room")) *got = set.cur.p[ui.sel].s_room;
    else if (!strncmp(what, "rnd", 3)) *got = eng.rnd_bits[atoi(what + 3) & 3];
    else if (!strncmp(what, "level", 5)) *got = set.cur.p[atoi(what + 5) & 3].level;
    else if (!strncmp(what, "events", 6)) *got = eng.events[atoi(what + 6) & 3];
    else if (!strcmp(what, "muts")) { int m = 0; for (int p = 0; p < NPARTS; p++) m += set.cur.p[p].muts; *got = m; }
    else return 0;
    return 1;
}
#endif
