# Expectation Reality

A generative percussion firmware for the M-VAVE FM-1, built on
[fm1-base](https://github.com/charlesvestal/fm1-base) (a git submodule in `base/`, as in After Images). Press REC and
it deals a new groove; macros steer it rather than programming steps by hand. It runs on its own, but its main job
is to play under [After Images](https://github.com/TheGrizard/After-Images): following its MIDI clock and listening
to the notes it sends (one channel a layer) so the percussion reacts to what's playing.

Sound world: synthetic, interesting percussion. Autechre, Burial, Boards of Canada, Objekt; ambient and electronica.
Generative at its core, with macros across the main features, as After Images has.

## Direction from the owner (November 2026)

- A partner firmware to After Images, inheriting the look and feel of its menu system. Keep a lot of After Images:
  its pages and setting names wherever they mean the same thing (EDIT's SOUND page: ENGINE, TONE, WEIGHT, ENTROPY,
  with TONE as After Images' DJ filter: 12 o'clock open, left a low-pass, right a high-pass); rename only where the
  drum meaning differs. ENTROPY focuses on the hit's attack (its first moments: a soft start, click, noise snap, zap,
  ring-modulated edge, crushed stutter), its character carried through the rest of the hit and stretched as the hit
  gets longer; WEIGHT is the hit's fullness and spreads the exciter (longer, lower, wider).
- Always a kit: four roles (KICK, SNARE, PERC, HATS) that hold the groove, with really interesting synthesised
  engines and really interesting patterns: lots of polymeters. Sounds short and staccato, not cliché or predictable;
  perc low (just above the kick); pitch falls fast, never slow sweeps. Engines include a soft 808, a synthesised clap,
  a circuit-bent BENT (wild, every WEIGHT/ENTROPY setting its own), FOLEY (box and wood bangs, footsteps, drags: low,
  never metallic), an almost-vocal hat and impulse-click hats; and (v0.13, the owner's ask: five more a part, expressive across WEIGHT
  and ENTROPY, their bodies taking ENTROPY's whole range) PING, FOLD, TAPE, THUD, RUMBLE; RIM, SNAP, BRUSH, SYNTH,
  SPRING; BLOCK, TABLA, HAND, TINE, BOTTLE; SHAKER, FM HAT, AIR, CHIP, FOIL; and (v1.16, BRAINDANCE's Autechre family) CRUNCH, CLONK, TICK; and (v1.17) SPLICE's DISTORT, AMEN, SHARD, STATIC and everyone's KNOCK, TIGHT, LOG, SIZZLE; and (v1.17, the owner's Autechre LP5) RUBBER, FRAG, COIL, TIN (EL/GW/AEW 19 columns, NCOL: RUBBER the kick's 19th, the others' 17th); and (v2.0) TORN, MODEM, THROAT, DRIP, MARBLE, KEYS (NCOL 20); and (v1.7, for FUTURA and NEURO) PUNCH,
  BREAK, NEURO, RIDE, and (v1.10, IMPLODE's) BOOM, and (v1.11, BRAINDANCE's) MICRO, GATE, BLIP, PIXEL, and (v1.13, FLOORS') DEEP, DUB, SQUASH (PUNCH's attack character kept to its first moments: no hiss riding the kick; RIDE, v1.8: its
  own pitch, short). The kick (v1.8, the owner's, every personality): dealt ENTROPY 25 at most (past it the attack's
  noise snap rides the whole kick) and WEIGHT 40 at most, folded into 10-25 and 20-40; FLOW, the black keys and
  velocity capped there too, unless set past by hand. v1.9, the owner finding the kicks soft and quiet but in CLOUDS:
  WEIGHT dealt 30-60 (cap 60), outside CLOUDS LEVEL 100 (ENV + REC 94-100; CLOUDS 80-92) and DECAY 48 (FUTURA 44, NEURO
  42) +0-7. The kick's share of the mix moves little with level (the compressor and leveller): fullness does the work. The ENGINE knob steps through them
  grouped by part. The owner may send reference samples to tune towards.
- The kick is the anchor: ACTIVITY adds only a few kicks a bar (never neighbouring sixteenths unless written strong),
  CHAOS never touches it, EVOLVE gives it only accents, ghosts and conditions (no nudges, rolls, drops, swapped beats
  or rewrites), WARP loosens it least. ACTIVITY at 0 is a simple, sparse beat: each part's core hits.
- Any engine can play on any part, in that part's register (a snare's or hat's engine on the kick dropped down).
- REC generates a fixed groove that loops exactly; the macros add evolution into it: probability and step components
  like Teenage Engineering's and Elektron's sequencers (conditions, ratchets, nudges and so on).
- HOME held + K1-K4 (and GLO's MACROS page) keep After Images' names: MOOD (how the hits are played: heavy, long,
  full and soft (darker) at 0; bright, short, hard and staccato at 100; in the middle a variety, each part dealt its own place;
  the kick out of its reach since v1.4, always as at 50: turned up it went weak; v1.8, the owner's: MOOD never moves a
  pitch (HitP pw/pb, MOOD's share taken out, feed every engine's pitches, resonances and pitch falls), and outside
  CLOUDS its lengthening is x1.15 at most for the snare, perc and hats, the open hat x2),
  ACTIVITY (density), EVOLVE (from the fixed loop, expectation, towards variation and evolving, reality), DRIFT (the
  arranger since v1.14, the owner's: the kit playing itself like a track; 0 keeps everything as set). Timing lives in MOTION's WARP.
  DRIFT (v1.14, engine.c arr_*): sections locked to 8- and 16-bar blocks from the groove's start, FULL, VARY (a
  deterministic per-step variation, no pattern copy: the engine's pool had no room), LIGHT, BUILD (ACTIVITY, a rising
  high-pass through TONE, the sends and ENTROPY ramping; a fill on its last bar; the kick out for that bar), DROP,
  BREAK (the kick out, the snare out or thinned, the hats darker, the sends up). The owner's, after the first demos:
  the kick touched only at the turn into a breakdown or a drop (that last bar: out, 6 in 10, or a fixed high-pass,
  TONE +0.25) and in a breakdown (out; high-passed if DRIFT barely reaches it), never otherwise (no extras, accents,
  variations or ramps); the build-ups made with the effects: the next section chosen as one begins (arr_nxt), so before
  a BREAK the reverb (+0.55), delay (+0.4) and ENTROPY (+0.5) ramp to full over its last 8 bars (all of a short one);
  each 8-bar block's last bar marked (a delay throw, a reverb wash, an ENTROPY flare, or nothing). DRIFT's sends added
  (heard on DRY), a drop's dryness scaled, capped at 1. The owner: "doesn't sound like much is going on", so v1.14 went
  big: the room's size (arr_size, +0.55 before a breakdown, +0.5 in one) and the delay's feedback (arr_fb, up to 0.85)
  moved too, glided; sends to +0.9/+0.7, a high-pass and a riser (ACTIVITY) in the build-up's last 4 bars; a mark every
  4 bars (throw, wash, flare, filter dip, the hats or perc out for a bar), 4-bar phrases of busier or lighter hats and
  perc in long sections, a last-beat fill now and then every 8 bars. Measured on 200 s renders: the loudness moving
  ~6 dB (DRIFT 0: ~1), the stereo width ~7 dB (~1.5), the brightness 3x; CPU unchanged; then, the owner: "the reverb too much and not
  modulated enough", "scale back NEURO's": no reverb added in LIGHT or held anywhere; the reverb moving (arr_lfo: a build
  and the build-up to a breakdown swelling through each bar, 0.1-1.0 on the bar's saw; a breakdown breathing over two
  bars, 0.15-1.0 on a cosine; the room's size with it; washes one bar), NEURO's DRIFT reverb halved; measured: the
  wet share typically as at DRIFT 0 (+1-3 dB), swinging 14-19 dB beat to beat (5-13 at DRIFT 0); track rules (a build into a drop, a
  breakdown into a build or a drop, after a drop the groove riding a while), each personality's weights (breakdowns from
  the owner's tracks: the kick out in 3% of braindance bars, 8-10% of IMPLODE's and FUTURA's, 17% of NEURO's, NEURO's the
  longest). Its reach: the hats from 0, the perc from 25, the snare from 50, the kick from 75 (arr_strength, its depth
  x(0.3 + 0.7 DRIFT): the first quarter gentle, 100 a full track). The leveller and tilt hold through a breakdown and
  the bar before a drop (else the drop landed hot on the limiter). Its own dice (seed, genre, section count). The render
  tool's ARRLOG=1 logs the sections.
- The kit in key (v1.15, the owner's: "the whole kit in key", each part's PITCH tweaking from there): KEY and SCALE
  (with FOLLOW, After Images' key) tune every tonal engine; ENGINE_TUNE (drums.c) each engine's own note at note 60 as
  measured (a + b WEIGHT + c (brightness - 0.53); 0 for those with no note: CLAP, BRUSH, SNAP, BENT, METAL, DUST,
  DIGITAL, SHAKER, AIR, CHIP, FOIL, RIDE, VOX, CLICK, FM HAT, FOLEY); engine.c tuned(): the kick on the root or the fifth
  (the fifth when the scale has it) nearest 6 below its own note (the owner: the kicks sounded high, like low toms;
  better 5-7 down; outside CLOUDS: CLOUDS keeps its own register), B0 at the lowest; the snare and tonal hats the
  nearest scale note; the perc its scale note at the octave nearest the engine's own; the note chosen from the part's
  WEIGHT as set, each hit's drift (pw, pb) corrected onto it; PITCH a semitone offset, snapped to the scale. The PITCH
  knob shows the note (engine_part_note). Checked by rendering every engine through make_hit in several keys: ~95%
  within half a semitone (the misses FM KICK's octave drop at high WEIGHT, FM PERC's and STRING's partials).
- BRAINDANCE's Autechre family (v1.16, the owner's: "more of an Autechre vibe, like 4 out of 5 rolls", his Untilted
  tracks; "update DRIFT for their styles"): groove_ae (groove.c, from the seed) two grooves in five (the owner, after
  the first demos: four in five too many); the rest v1.11's three families exactly as before (other personalities
  bit-identical). Measured on the eight tracks: a 16th grid,
  few triplets, cycles of 3, 5, 9, 11, 13, 14, 15 over the bar; sections regrouping 3:2 or 3:4 (90 -> 136, 100 -> 75);
  mid and high rolls 25-50 a minute, 5-6 hits at ~25/s, half speeding up or slowing; tonal, dark sounds (hats 0.6-3
  kHz), snare bodies 170-260 Hz; tracks morphing over minutes, endings dissolving into rolls. The owner on the first demos: the
  groove whose snare interlocked with the kick, the one whose second bar took other groups (and a 5-step perc), rubbish;
  then "more of a kick snare groove, more mechanised": the snare locked on 2 and 4 (bar two's last now and then a 16th
  late or early), the kick strong on every start of its additive groups (GS: 3-3-2, 5-3, 3-3-3-3-4 ...), the same set
  both bars (now and then turned), never on the snare (a reserve just after), now and then a double after the one;
  velocities fixed; swing 0, breathe 10-25; perc APL 9-15 (no 32nds) / hats AHL odd lengths; rolls written (ae_roll:
  C_RATCHET's ca: n | shape << 4 | (span - 1) << 6, shape 1 even, 2 speeding, 3 slowing; 0 the old ratchet; engine.c
  plays them over span steps, the speeding louder as it goes, the slowing softer): the snare two per 32 steps on ghosts
  lifted to 255, the perc one a loop of 9+ (3 in 4), the hats one a loop of 12+, none on 32nds or triplets; measured
  ~21/22/37 a minute. AEW engine weights; three engines in the snare's, perc's and hats' spare fourteenth column (0
  elsewhere): CRUNCH (driven, decimated snare, body ~200 Hz), CLONK (two inharmonic partials, ring-mod with ENTROPY),
  TICK (pinged pair in the upper mids, each hit its own pitch: untuned). DRIFT (engine.c, ae): WAE weights (VARY most,
  seldom a build), FULL 32 bars in 2 of 3, VARY 16/32, every stretch a variation (arr_var on FULL too), the density
  creeping up through a long stretch (no phrases), marks every 8 bars (no washes), half the reverb, a breakdown a
  dissolve (arr_roll: the hats and perc rolling, the snare thinned); arr_rate: the perc or hats regrouped for a section
  (VARY 1 in 3, FULL/LIGHT 1 in 7; R_16T 65%, else R_8T; only parts on R_16), applied in engine_block_begin like a rate
  knob. CPU as v1.15 (two cores avg 48.8% vs 48.5%, worst 75% vs 77%).
- SPLICE (v1.17, GENRE_SPLICE, the seventh personality, 175 BPM; the owner's: "clicks n cuts but not too ambient, more like
  breakcore, peak level IDM", no references, from the style): the kick and snare written from one of four break
  bar-pairs (BRK), cut into eighths and re-ordered from the seed (45% kept, 13% the one before again, else any; the
  downbeats kept), a snare rush (a speeding roll of 6-8 over the last beat, span 4) in 3 grooves of 5, two micro-stutter
  ghosts; 7/8 (28 steps) in 1 of 5 (splice_seven); cuts (groove_cut: 1-2 a loop, a 16th or an 8th, the whole kit, never
  a downbeat, deal_step); perc SPL odd lengths, 32nds 3 in 10; hats Turing, 32nds 55%; DC 40/28/24/18; swing 0-6; DTB
  and room types as NEURO's; CORE 2.5/2.5/1/4, FRAC .55/.6/.6/.7; DRIFT W {2,3,1,3,2}, stretches 8 bars in 2 of 3,
  BUILD 4 or 8, BREAK 4 or 8, a snare rush (arr_rush) on a phrase's last beat (mark 5) and a build's last bar. CPU at
  the extremes on two cores: avg 46-49%, worst 66-78% (v1.16's AE 75%). Engine pool 160 B left.
  Then, the owner's: "the sounds all have too long release" (SPLICE's): make_hit's decay x0.5 (the kick x0.75), DC
  36/20/16/12, WEIGHT dealt lower, ENV + REC 10-24 (measured: the snare's ring under half, the kick about half). And from
  his Richard Devine tracks (13; measured with tools like Untilted's, /tmp/rds runs.py and ioi.py, the same on tracks
  and renders): perc SPL {9,15,6,12,11,13,9} (85% R_16), hats SHL {15,9,12,24,16,32} (25% R_32), thinner (perc density
  12-24, hats 22-36, half the stray snare ghosts in reserve); a rest a loop per perc/hats part (3-6 sixteenths, two in
  loops of 12+; lvl < 30, rolls kept); written rolls (ae_roll) on a snare ghost in half the grooves, the hats one in loops
  of 24+, a third of 12-16, the perc none (a roll in a short loop comes round every cycle: the tracks roll ~6 a minute
  in the mids, ~18 in the highs); splice_elastic (1 in 2, from the seed; render DUMP marks it): C_NUDGE +8/+16/-8 ticks,
  cu 0, on a third of the perc's and hats' hits and a quarter of the snare's ghosts (lvl 100+, not the backbeat).
- BRAINDANCE's Autechre family, LP5 (v1.17, the owner's: Acroyear2 to Drane2): ae_tight, half the family (from the seed;
  render DUMP marks tight/long): measured a tighter 16th grid, twice Untilted's flams (gaps < 20 ms 10-27%), rolls
  speeding more than slowing, cycles of 7/14, 9, 12/24, tempos 80-127 (BRAINDANCE stays 150). ae_seven (a third of them):
  kick and snare 28 steps, GS7 groups of 14, the snare on 4 and 10 (bar two's second 9 or 10). CPL {9,7,14,12,9,15,7},
  CHL {14,7,12,24,9,16}; breathe 4-12; rolls fewer (snare 1, perc 35% in loops of 9+, hats loops of 16+), their shapes
  re-dealt (speeding 50%, slowing 20%); flams written, one or two a loop (snare ghosts, perc, hats; never the kick or
  backbeat): C_RATCHET shape 0 with a span (ca n | 1 << 6; old ratchets never set bit 6): 2 a grace 3 ticks before (x0.5),
  3 a double 3 after (x0.7), 4 a drag (-6, -3); engine.c deal_step, graces clamped to -LOOK. Engines RUBBER (kick: falls
  past its note, bounces back; FM twang), FRAG (snare: 3-7 shards, gaps, then a tail), COIL (perc: chirp onto its note,
  a spring's wobble), TIN (hats: noise through a short resonant comb, untuned): GAIN by render calibrate, LEVEL rows
  appended (render levels; the other rows left as they were), ENGINE_TUNE by /tmp/tune; AEW 4/5/5/6, BRAINDANCE 1/2/2/2,
  SPLICE 1/3/1/3, 0 elsewhere (other personalities' deals bit-identical). CPU two cores at the extremes: LP5 avg
  37-42%, worst 59-74%; SPLICE 35%/59%.
  v1.17's first release failed on the device compiler (pi32v2 clang 4: "fixup_extend_jump_imm17m2: imm out of range"):
  hit_render and hit_start had grown too big for its jumps (x86 -O2: 47 KB and 46 KB; v1.16's 42 and 40 built). v1.18
  splits them (drums.c render_new / start_new: PUNCH and every engine after it; sample_tail and render_end shared):
  every engine's sweep and three grooves bit-identical, CPU 0.1% lower; the largest function now engine_block_mix,
  31.5 KB. Keep every function well under ~40 KB on x86 -O2 (nm -S --size-sort) before a release: no local device compiler.
- v2.0 (the owner: "call it v2.0"; 71 engines):
  - LOCK: HOME held + white keys 5-8, app.c `locks` (a bit a part, not saved, cleared at power-on): REC (and SEQ, SEL, FX, ENV +
    REC, a new personality) keeps a locked part exactly, KEY, SCALE, SWING, accent and breathe too, no carried part; all four:
    nothing dealt. A part keeps its origin: PartP's oseed, ogen, omapx/y (part_seed, part_genre, groove_keep_part; groove_stamp when
    PERSONALITY is turned, so the groove playing keeps its own rules). app/tests/lock.txt (expect lock_ok, lock_new).
  - PERC RIFF (PERSONALITY's K4; PartP.riff bits 0-1 OFF, TIGHT, WALK, LEAP): riff_write, from the seed, 3-5 notes over the perc's hits,
    every other time another end; riff_degree: five steady notes a scale, never a semitone off the kick's; root G2 at the
    lowest (PITCH takes it down). v2.1 (the owner: "I thought it would be sticky"): the knob a setting, kept as FX SENDS is
    (RIFF_SET, rep_to's bits 3-5: 0 DEALT, REC's choice, the default; else 1 + the kind, put in every groove REC deals and at once
    in the one playing, riff_apply; a locked perc and a saved groove keep theirs; app/tests/riff.txt). Dealt BRAINDANCE 50%, Autechre 70, FLOORS 35, CLOUDS 55, IMPLODE 35, FUTURA 30, NEURO 30, SPLICE 40.
  - In scale (the owner, of the first demos: "It needs to be in scale"): PartP.riff's RF_TRUE, every part of a groove dealt since
    v2.0 (0 in older saves: they play sample-identical to v1.19): engine.c true_note, each engine's own note exactly from drums.c's
    formula ((a + b bright)(c - d WEIGHT) Hz) in place of ENGINE_TUNE's straight line (up to most of a semitone off: DEEP, DUB,
    SQUASH, TAPE, FOLD, NEURO's snare); HitP.tune: falls capped at 15 ms (DEEP, DUB, SQUASH's settle 24 ms), whole overtones and
    octave grains in the perc (BLIP's grains 6-8 cycles at least, its level held). A new tonal engine needs its row in
    true_note. Measured on 270 dealt grooves: kicks 59% -> 97% within a third of a semitone (cycles timed, 60 ms on), tonal perc
    97% (damped sinusoids fitted, matrix pencil: a plain spectrum can't read notes this low and short; rolls left out).
  - Settings v7 (parts 28 bytes, 20 before): versions 1-6 brought forward together (GrooveV6, groove_from_v6).
  - Levels: an engine with a big GAIN (THROAT) has to be levelled with it in place, `render levels` then `calibrate`, repeated until
    steady (the front's level goes by GAIN). CPU as v1.19 (dealt grooves worst 66-68% on two cores; every heaviest engine
    forced at once 82%). Engine pool 88 B left.
- The LFO page keeps After Images' MOTION settings by name (LINK, WARP, FLOW, CHAOS), read for drums: LINK the
  parts (and After Images) answering each other, WARP swing and push/drag, FLOW slow drift of the sounds, CHAOS
  ratchets, skips and displacement (v1.8: FLOW also breathes the snare's, perc's and hats' reverb and delay sends, x(1 ± 0.5
  FLOW), their own dice (Part srng), the sends glided per sample; a fill, the key's or its own, opens them x1.6 / x1.8,
  e fill_lift glided). v1.9, the owner's: BRAINDANCE, FLOORS, FUTURA and NEURO deal REVERB SIZE 12-18 (12 + the draw
  % 7); FREEZE's wash quieter (0.35, was 0.5) and its lows cut (the catch high-passed at 350 Hz, the held wash two
  poles at 450 Hz): about 7 dB down, little below 150 Hz. WARP is a humaniser (timing and velocity); SWING is its own setting (GLO's
  SCALE page), dealt by REC.
- Velocity is shaped for groove, experimental but groovy (Autechre, Boards of Canada): the bar's weight (downbeats
  strongest), a drifting accent cycle of 3, 5 or 7 sixteenths, a slow wave; harder hits brighter and heavier.
- First iteration: IDM in feel and machine-like. GLO's PERSONALITY (its own page, GLO twice; GLO is MACROS,
  PERSONALITY, VISUALS, SCALE; in the code, a groove's genre) chooses what REC deals: BRAINDANCE (IDM, the first),
  FLOORS (techno: four on the floor always, the snare or clap on two and four, perc Euclid's and Turing hats round an
  off-beat, on the bar since v1.12: pounding; next to no swing; v1.6, the owner's: clean, surgical techno, the
  perc and hats short: DECAY 30-36 / 27-34 dealt from the groove's seed (not REC's draws), WEIGHT 12-35 / 9-29, MOOD's
  lengthening x1.15 at most, the open hat x2), CLOUDS (ambient: soft and sparse,
  micro-sounds; v1.6, the owner's: it was too random, so a straightforward, sparse, slightly funky micro groove: the
  kick on the one, a soft snare backbeat on bar two's third beat, the perc and hats Euclid's, a few a bar, mostly in
  sixteenths or eighths, the hats leaning on the off-sixteenths, a light swing 22-40, nothing piercing) IMPLODE (lo-fi hip hop: boom-bap, written kicks, a crack on two and four with ghosts,
  dusty hats, dark tones, heavy swing), FUTURA (v1.7, the owner's: nu skool breaks, Stanton Warriors: a written breakbeat,
  ghosts and rolls in reserve, off-beat hats often open, perc polymetric, swing 22-51) or NEURO (v1.7: neurofunk, Phace
  and Noisia: a written two-step or (a quarter) half-time, Turing hats round the off-beat, perc Euclid's on odd
  lengths, near straight). Both deal every part short (DECAY 24-43 from the groove's seed, MOOD's lengthening x1.15 at
  most for all but the kick: the owner found the first renders rang on) and the kick a low ENTROPY (a clean click).
  v1.8, the owner's: nothing too long but in CLOUDS (long and slow): DECAY dealt from the seed, BRAINDANCE and IMPLODE
  40/38/36/34 +0-7, FLOORS' kick 40, snare 36, FUTURA 32/30/25/22, NEURO 30/27/24/20; ENV + REC 28-50 (FUTURA, NEURO
  20-40). v1.10, from the owner's references (measured: tempo, swing, kick and snare pitch, band balance): FLOORS (20
  techno drum loops): the kick about 125 ms to -20 dB (DECAY 32+), the clean kicks dealt (PUNCH, 808, THUD, RUMBLE, PING;
  FM KICK, MEMBRANE, BOX, FOLD seldom: 9 dB too much 300 Hz-2 kHz), a backbeat in 2 grooves of 5 (floors_backbeat; else
  the snare a Euclid's on an odd length), levels 100/60/50/64, hats TONE 54-62, CLICK seldom; FUTURA (Stanton
  Warriors-style tracks) 138, straight (swing 0-12), BREAK's body ~183 Hz; NEURO (Phace/Noisia) 172, NEURO's body
  ~191 Hz; BRAINDANCE (electro, braindance) 132, swing 0-25; IMPLODE (cloud rap) 80, straight (0-18), the snare PITCH
  -4 (~217 Hz), and BOOM, the long 808 sub (the one kick allowed to ring long), dealt in ~2 grooves of 3. Choosing one
  sets its tempo (BRAINDANCE 150, FLOORS 130, CLOUDS 65, IMPLODE 80, FUTURA 138, NEURO 172); a groove keeps its
  personality.
  v1.11: the owner's artist tracks are the gospel; his Ghosthack "MD" library loops (clean, named by genre) only add
  detail, never against the tracks (the kicks' and snares' pitch, length and the personalities' tempos stay the tracks').
  From them: FUTURA two grooves in five (futura_half from the seed; the owner wants the dubstep feel too) a half-time,
  dubstep groove; IMPLODE's
  kick more second hits (the second beat's "a", the third's "and", or both); NEURO the second bar's kick on the third
  sixteenth in some grooves (from the seed), the hats on every eighth (the tracks agree), level 52, and its own fill,
  the owner's ask: the snare rolling in sixteenths through the bar's second half, rising, the kick out of the way
  (fill_start; the no-rolls rule kept elsewhere). FLOORS: the first set of 20 loops the better source.
  v1.11, BRAINDANCE anew, the owner's: NEURO, IMPLODE and FUTURA fused at 150, surgical punchy drums, microsound
  glitches (his two IDM library tracks for the feel). The kick and snare written, 32 steps, in one of three families
  (idm_family, from the seed: half-time boom-bap 4 in 10, NEURO's two-step 3, FUTURA's breakbeat 3); the perc odd
  lengths, the hats Turing, both now and then in 32nds; glitch stutters written in (C_RATCHET 3-4 on a few perc and hat
  hits, 2-3 on a snare ghost, unlocking at EVOLVE 1-12); straight (swing 0-12); DECAY 44/30/26/22; four new engines,
  its first choices: MICRO (kick), GATE (snare), BLIP (perc), PIXEL (hats), from the sounds his library loops had that
  no engine covered (mid-forward gated snares, short tonal blips and pips); 0 weight in the other personalities.
  v1.12, FLOORS fixed: v1.10's backbeat rule had slipped the kick, snare and perc into the hats' sequencer (a Turing
  machine on odd lengths and triplets: glitchy, the kick at the wrong speed); each part its own again. No rolls in FLOORS
  (floors_no_rolls: dealt ratchets accented instead; CHAOS's a flam of two at most, its draw kept).
  v1.12, the owner's: pounding techno, not off-beat: the clap or snare on two and four in every groove (floors_backbeat
  gone), the perc and hats on the bar (16, now and then 8, 12 or 32 steps), sixteenths, no triplets.
  v1.13, the owner's: FLOORS' kicks the problem; three kick engines from his Wave Alchemy deep kicks (measured: G1-A1,
  the pitch from ~3.5x over 10-20 ms, settled by ~75 ms; held near full 150-250 ms, then cut; nearly pure sine, little
  click): DEEP (held then let go: clen samples, then ek = ak[0]), DUB (C#2-D#2, second harmonic, sagging), SQUASH
  (driven, short plateau); FLOORS deals DEEP 14 / DUB 4 / SQUASH 3 / PUNCH 2 / RUMBLE, 808 1 (EL/GW 16 columns, the
  other parts' three spare at 0). REC's carried part nudged (app.c nudge: TONE ±3-6, WEIGHT, ENTROPY ±5-12, DECAY
  ±3-6, now and then PITCH a step; the kick inside its dealt bounds), so the new loop sounds new. NEURO's fills: eight
  shapes (engine.c fill_start, SV/KK/RT), never the same twice running, velocities moved, their own dice (seed and
  fill_n); NEURO's fill kick follows the shape (others: the downbeat alone). BRAINDANCE, FUTURA and NEURO deal about a
  third of the reverb (SND), the owner finding too much on everything.
- Generators: Turing machines for the high percussion (hats, shakers); Euclidean rhythms, a Grids-style groove map,
  polymeters, fills as simple groove changes (no rolls, nothing accelerating), probability and ghost notes.
- Effects, in three places:
  - The white keys are always punch-ins, OP-XY-style, for performance: a high-pass (from about 350 Hz)
    on the bottom white key and a low-pass on the top one, each faded in and out so it never clicks; pitch up and
    pitch down (the owner especially likes these), FILL on the third white key (v0.16's order, the owner's: HIGH-PASS, KILL KICK, FILL, GLITCH, the repeats, PITCH DOWN, PITCH
    UP, SWAP, REVERSE, SKIP, SCRAMBLE, CRUSH, LOW-PASS; v1.17, the owner's: TAPE MASH, FREEZE and SWELL replaced, "generic and
    samey": SWAP (PU_SWAP in TAPE MASH's code: four engines dealt on the press, one a part from its own (swap_deal), each
    hit's ENTROPY thrown; on the sequencer, make_hit's at), SKIP (FREEZE's code: a skipping CD on the live ch_* machinery,
    every 64th/32nd/dotted 32nd live, a stuck 5-40 ms slice or a jump back, a digital error (decimated, 5 bits) 3 in 10,
    never the same twice; v1.17 and v1.18 never ran it (the branch in engine_block_mix left PU_SKIP out: it fell to the repeats' code), v1.19
    runs it, harder, the owner's: 64th to a sixteenth, through 1 in 10, a gap 1 in 7, else stuck or a jump to a hit, the error 6 in 10; its own NO KICK, rep_to bit 2, 0 NO KICK the default), SCRAMBLE (SWELL's code: on the
    sequencer, deal_step's step taken from another sixteenth of the bar, each beat two eighths from anywhere, now and then
    one sixteenth twice; sq_pu/sq_from/sq_to, the span from the beat it starts on); their old code asleep (PU_GONE);
    CRUSH TYPE (settings v6, TAPE MASH's byte; v5 migrated to STEP): BITS, STEP (bits and rate jumping each 16th), ERROR
    (each 32nd: crushed, a dropout, a bit flipped, a 2-6 ms stutter), FOLD (a sine fold, softened above ~5 kHz), RING
    (on the key's root, fifth or octaves)); the owner's: SWELL, FREEZE (and CRUSH) kept for DRIFT's rises: PU_SWELL and
    PU_FREEZE hidden (NUM_PU + 0/1, no key, no name), arr_bar's dpu[2] windows (dpu_from/to): SWELL into a drop always,
    out of a BREAK or BUILD 2 in 3 (DRIFT 25+; let go as it lands, a pending one dropped when its window passes), CRUSH a
    BITS riser over a BUILD's last 2 bars (dcr_from/len: 2^11 down to 3 bits, 22 kHz to 5.5; DRIFT 50+, 3 in 4), FREEZE a
    BREAK's first 2 bars (DRIFT 50+, 65%, not the Autechre family); only when no key is held (pu_want 0); ARRLOG logs them) (a simple change of the groove, every
    part a slight variation of its pattern, for a bar or while held; never rolls or frenetic runs, never accelerating), repeats, glitch, tape mash (a held, chewed-tape wobble), reverse, a
    skip, scramble, swap, crush, kill kick. Repeats, glitch, skip and reverse are held to the grid.
    Quantised (the owner's timing is loose): a punch-in starts on the next beat (up to a sixteenth late: at once), ends
    the moment it's let go; the filters instant.
    FILL is a contrast: ACTIVITY low it adds (perc and hats busier), high it takes away (their core hits), in between
    either at random.
    Holds: OCT- held as a key (white or black) is pressed holds it to the loop's end, OCT+ for good; pressed again it
    is let go; OCT+ alone lets every hold go. One white key at a time, the filters included, FILL alongside (v0.16, the owner's
    rule: stacked effects overloaded the FM-1): the newest plays, letting it go hands back to the one before if still
    held; a new hold replaces the old. The black keys together, any number (the owner latches all but the kick's). Groove history (REC's replaced grooves) is on HOME held + OCT- / OCT+.
  - The black keys are randomisers on each part's SOUND settings, sample and hold at every hit while held: the
    first group of three KICK's, the next two SNARE's, the next three PERC's, the next two HATS', the lone top one
    every part's (in the two-key groups WEIGHT and ENTROPY; TONE left out: to confirm with the owner).
  - The three FX pages in one order, REVERB, DELAY, PAN, COMP. FX: SENDS for the chosen part (SEL): REVERB, DELAY,
    PAN, COMP (how much goes through the compressor, which always hears the kick: it pumps; this replaced DUCK).
    PERSONALITY's SENDS: DRY (REC deals every part dry; the owner adds them; the kick can be sent too) or DEALT (each
    personality's own sends for the snare, perc and hats, all under 50 for now; the kick never to the reverb, delay or
    pan, only some COMP).
  - FX a fifth time, PUNCH-INS (settings, v5; v6 CRUSH TYPE in TAPE MASH's place): CRUSH TYPE, CRUSH BITS, CRUSH RATE, REVERSE (ALL or one part,
    reversed alone before the mix from its own memory, prb, on the whole kit's grid).
  - FX a sixth time, REPEATS (v1.3, settings' spare byte rep_to: bit 0 the repeats, 0 NO KICK the default, 1 ALL;
    bit 1 GLITCH (v1.4), 0 ALL the default, 1 NO KICK; bit 2 SKIP (v1.17), 0 NO KICK the default, 1 ALL): the loops of all but the kick, the kick playing on (the owner
    found the whole kit looping cheesy): the kick's own share of the punch memory (kmb, mono, tilted and levelled as
    the mix) taken out of the slice and the live kick added.
  - HOME held + the bottom four white keys mute KICK, SNARE, PERC, HATS (v1.3; lit while playing; not saved): new hits
    not played, no note out, no square; the part's gain faded over 20 ms.
  - FX again: REVERB SIZE, DELAY TIME, PAN AMOUNT, COMP AMOUNT (CCs 24-27 in that order; the reverb's and delay's
    levels come from the sends). FX a fourth time: DELAY's FEEDBACK and GLITCH. FX a third time: each one's type,
    REVERB TYPE, DELAY TYPE, PAN TYPE, COMP TYPE (a knob each, its name on
    screen, a change crossfaded), as After Images' second effects page offers DIRT's varieties and CHORUS's
    ensemble. ROOM: room, gated (pre-delay and gate synced to the tempo), reverse, freeze. COMP: clean, tape smash, and (v1.19, the owner's
    "distortion/wavefolder") drive, fold, mangle (engine.c dist_run, cd_*; after the pumping gain; REC deals only the first two).
    DELAY: clean, granular (dirty). PAN: sweep, spin, scatter.
  - COMP is tape-style, simple and musical, extreme when cranked. It takes the whole kit, kick included (glue, and
    dirt on the kick), and the kick is hard-wired as its sidechain. DELAY is tempo-synced and can go very fast, into
    Autechre glitch. Room for anything else weird and wonderful.
- Visuals: After Images' MATRIX turned inside out, squares instead of circles, brighter and more extreme. REC lays
  the grid out anew in a random arrangement of colours; each hit knocks a square out somewhere on the grid
  (scattered, not in rows), and it fades back in in that part's colour, so the hits slowly repaint the layout
  (After Images adds a dot on a hit; this removes one). Whole squares meet edge to edge (no black line); a knocked-out
  one grows back. 8x8 by default (the owner loves it), with After Images'
  COUNT setting on the SCREEN page for other sizes. Only loud kicks and snares knock out a 2x2 block. The top of
  the loop (the kick and snare patterns' cycle) clears the middle of the grid (4x4 at 8x8, half its width at other
  sizes), growing back; in TONES, black fading back to grey.
  Colours: four clearly contrasting hues a palette, one per part, as After Images' rule has it; REC deals one from a
  shuffled deck: After Images' nine (classic, sunset, ocean, neon, ember, forest, slate, jade, amber) and the owner's
  favourites ACID (#d7ff00, #ff00a8, #00e5ff, #ffffff) and ULTRAVIOLET (#8a2bff, #ff00f7, #00f0ff, #f4e8ff), in the
  order KICK, SNARE, PERC, HATS; and, the owner asking for more neon, LASER, TOXIC, MIAMI, PLASMA and CANDY.
- The balance, as After Images': each part held at its MOOD 50 loudness at every MOOD (a table measured in the
  simulator, BS.1770-weighted), the mix tilted slowly to a steady top-to-bottom, a leveller (BAL_RMS; the owner finds
  it hot: never nudge it up), a limiter at -1 dBFS last. The volume knob at full and USB GAIN at 100 are unity.
- CPU: the device ran 94% with 1136 drops at v0.2; v0.7 (reverb and delay at half rate, idle filters and pans skipped)
  ran 52%, no drops, with every send and the delay's feedback up (some power-ons fell back to one core: 93%). Measure instruction counts (callgrind on the render tool: about
  240 M a second matched 94%) before and after every DSP change; per block, `CGBLOCK=1` under callgrind (a count after
  each stage: the worst block on one core and on two). Calibrated on v0.7: device % ≈ 4 + 2.3 × the model's (one block's
  instructions against 255 M a second). v0.13 with FX SENDS DEALT and punch-ins: two cores ~66% (worst ~85%); one core
  can't carry it (even dry, over 100% at worst): the second core stood down (MISREAD on some units) means drops; v0.13 still dropped on two cores at ACTIVITY 100,
  EVOLVE 100 (worst blocks ~100%): v0.14 sets fm1.toml audio_ahead (a block rendered ahead, a lone late block rides
  through; clock-following allows for the 5.8 ms). The device's own readings: with sends DRY ~50% whatever is played; DEALT
  far heavier than the model's instruction counts show (memory and the shared instruction cache, likely), so v0.14 also
  runs the reverb and delay at a quarter of the rate (RV_DIV, DL_DIV), the reverb's smear on one channel and its work
  from RAM (.c1_text, fx.h ER_RAM, reached through a pointer), the delay in a loop of its own. v1.0 at the extremes (dealt, ACTIVITY and EVOLVE 100, MOOD 40) read 75% on the device, 70%
  with OUTPUT CLEAN, 67% with COMP and PAN at 0: the drums' voices the weight, the effects light. v1.1: the load guard
  (past 66%) a level deeper, one voice a part at its bottom (model 80% -> 64%); the reverb runs on the second core and rests when
  silent, the delay rests, the compressor works only on what's sent, each part's filters rest at TONE's middle.
- SCREEN's STYLE: KNOCKOUT, or TONES (greys from each part's colour's lightness; a hit floods the square with the
  colour, fading back to its grey).
- SEQ, SEL or FX held + REC (v1.5, as Bubble Gardens'): new patterns, sounds or effects only, the rest kept, at the
  loop's end and into history (app.c roll_some; SEL + REC was one part anew before). ENV and LFO held + REC: a new
  MIX or MOTION (groove_roll_mix, groove_roll_motion), at once like knob turns.
- REC carries one part (at random) into the new groove: its ENGINE, LEVEL and PAN as they were, its TONE, WEIGHT,
  ENTROPY and DECAY nudged a little (v1.13, the owner's: so the new loop sounds new), its pattern new: flow between
  grooves when building a set.
- TEMPO the owner's: 100 BPM at power-on. Playing, nothing changes it but the owner: PERSONALITY chosen, REC, a saved
  groove recalled, history stepped (v0.17, for consistency between tracks). Stopped: a personality chosen brings its
  own tempo, REC deals at the personality's, a saved groove (or history) comes back at its own.
- While playing, REC, a saved groove and history wait for the loop's end (the kick's loop, to the bar line at or after
  it, counted from where the groove began: engine pend, groove_switch): the old groove dealt to the line, the new from
  its first steps, the time unbroken. REC's carries the macros and MOTION as they are then; a knob turned while one
  waits is turned in it too. Stopped: at once.
- ACTIVITY by rank within each pattern: 0 stripped back (each part's core), 100 what 40 was in v0.2.
- USB AUDIO as After Images: OUTPUT (MIX, or CLEAN: the kit without FX's effects, the speaker too), CONTROL (MASTER
  or FIXED), GAIN.
- Linking two FM-1s: Bluetooth MIDI (v1.2, as After Images': ARP's fourth page, BLUETOOTH; BT MIDI OFF, FIND ME or
  HOST, kept in the settings' spare byte with CLOCK THRU; one link at a time; fm1.toml ble_central = 3,
  ble_midi_time). Both on FIND ME under AUM works too; or one HOST to the other. Wired: a computer, a hub with a USB
  host, or an Ableton Move.

## Working rules

- Build and test in the host simulator before every push. The device build only runs on GitHub when the owner
  publishes a release.
- To release, give the owner the link https://github.com/TheGrizard/Expectation-Reality/releases/new?tag=vX.Y with
  the next version number and remind them to leave pre-release unticked. After they say "published", check the
  firmware build and the install site runs with `gh` and tell them they passed.
- Never post, comment on or close GitHub issues without asking first.
- The screen's text: app/tests/text.txt (expect textaudit 0, app/tests/textaudit.h, simulator only) draws every page, knob and
  value and the pop-ups, failing on text touching, cut or past its frame. A new punch-in or type: measure that it changes the
  sound (SKIP shipped twice doing nothing).
- Performance must be 100% perfect: no clicks, crackles, dropouts or CPU spikes. Measure in the simulator rather
  than guess, and say honestly if something is only proposed and not yet in the code.
- Saved patches and settings must survive every update (settings carry a version number and are migrated).
- When a change affects how it sounds, render audio examples the owner can listen to before committing to it.
- Keep the manual, README and site up to date with every feature.
- No commercial artists, albums, tracks or sample makers named in the manual, README, site, app text or source comments (the
  owner, December 2026), only the credits a licence needs and those in the README's Credits. BRAINDANCE's Autechre family is
  its "mechanised" grooves there, of two kinds, long and tight.
- Explain things in plain words; the owner is a musician, not a programmer.

## Reference: After Images

Reuse After Images' approaches where they fit rather than reinventing them: the page and knob layout style, the host
simulator scripts and test runner (tests fail on any compiler warning in the app's code), versioned settings with
migration, the release workflow (build and attest firmware on a tag, then the install site), the installer site with
manual and browser emulator, `fmhub.json` for the FM-1 Firmware Hub, the visuals, and the click-free audio work
(per-sample gain glides, a short declick on note starts, nothing stepping once per block). Don't copy its
ambient-specific design unless asked.
