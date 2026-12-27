# Expectation Reality

**Generative percussion for the M-VAVE FM-1, a partner to [After Images](https://github.com/TheGrizard/After-Images).**
Press REC and it writes a groove: four parts (KICK, SNARE, PERC, HATS), each a pattern on its own length driving one
of seventy-one synthesised drum engines. **Expectation** is the groove it deals, a loop that plays the same every time.
Turn up EVOLVE and it becomes **reality**: to halfway the groove's step components come in one by one, weirder but still
looping exactly; past halfway it flows freely and rewrites itself.

Free and open source (MPL-2.0). By [TheGrizard](https://github.com/TheGrizard), built on
[fm1-base](https://github.com/charlesvestal/fm1-base). Works on both FM-1 flash chips.

![Expectation Reality on the FM-1's screen](docs/screen.png)

**[Install it in your browser](https://TheGrizard.github.io/Expectation-Reality/install/)** ·
**[User guide](https://TheGrizard.github.io/Expectation-Reality/manual/)** ·
[Try it in the emulator](https://TheGrizard.github.io/Expectation-Reality/emu/) ·
[Releases](https://github.com/TheGrizard/Expectation-Reality/releases)

## What makes it different

- **Always a kit, never the same groove.** REC deals four sounds (one carried over from the last groove), four patterns, a palette, the effects and
  a name. IDM and machine-like first: Autechre, Boards of Canada, Burial, Objekt. BRAINDANCE deals Autechre's Untilted in two grooves of five
  (a mechanised kick and snare in threes and fives, written rolls that speed up or bounce, crunchy tonal machines; DRIFT
  morphing it Untilted's way; half of them LP5's instead: flams, speeding rolls, 7/8); the rest fuse NEURO, IMPLODE and FUTURA at 150. GLO's PERSONALITY also
  has FLOORS (pounding techno: four on the floor, a clap on two and four, driving perc and hats), CLOUDS (ambient: a soft, sparse micro groove),
  IMPLODE (cloud rap and lo-fi hip hop: boom-bap, long 808 booms), FUTURA (nu skool breaks: a breakbeat, ghosts and
  rolls, often half-time, dubstep), NEURO (neurofunk drum and bass at 172: a two-step or half-time, tight and crushed, with rolling snare fills)
  and SPLICE (breakcore and clicks'n'cuts at 175: a break chopped and rearranged, snare rushes, cuts of silence, grain clouds and crackle,
  every sound staccato, flurries and space after Richard Devine, half its grooves elastic, off the grid).
- **In key.** KEY and SCALE tune the whole kit: the kick deep on the root or fifth, the snare and tonal hats on the
  scale, the perc playing its notes, every engine's true note worked out; each part's PITCH tweaks it from there and
  shows the note. PERC RIFF gives the perc a short tune (TIGHT, WALK or LEAP) on the scale's steady notes, turning
  against the bar on its own length: REC's choice, or yours in every groove.
- **Lock what you love.** HOME held + the fifth to eighth white keys lock a part: REC deals everything else anew round it.
- **Polymeters.** The kick and snare hold the bar; the perc and hats loop on odd lengths (5, 7, 11, 13 ...), drifting
  against it and meeting again.
- **Generators.** A groove map that blends half-time, 2-step, electro and broken grooves; Euclidean rhythms; Turing
  machines for the hats; broken groupings of twos and threes.
- **Step components.** Like an Elektron's or an OP-Z's: ratchets, nudges, conditions (1:2, 3:4, FILL), probabilities,
  ghosts, open hats, pitches, accents. Each switches on at its own point on EVOLVE.
- **A groove that breathes.** Velocities shaped by the bar's weight, a drifting accent cycle and a slow swell; WARP a
  humaniser; fills that change the groove a little, and a FILL key.
- **Seventy-one drum engines**: kicks 808, MEMBRANE, BOX, FM KICK, PING, FOLD, TAPE, THUD, RUMBLE, PUNCH, BOOM, MICRO, DEEP, DUB, SQUASH, DISTORT, KNOCK, RUBBER, TORN; snares CLAP,
  WIRES, GRAIN, CRACK, BENT (circuit-bent), RIM, SNAP, BRUSH, SYNTH, SPRING, BREAK, NEURO, GATE, CRUNCH, AMEN, TIGHT, FRAG, MODEM; perc MATERIAL, FM PERC, STRING, FOLEY
  (boxes, wood, footsteps, drags), BLOCK, TABLA, HAND, TINE, BOTTLE, BLIP, CLONK, SHARD, LOG, COIL, THROAT, DRIP, MARBLE; hats METAL, DUST, DIGITAL, VOX, CLICK, SHAKER,
  FM HAT, AIR, CHIP, FOIL, RIDE, PIXEL, TICK, STATIC, SIZZLE, TIN, KEYS. WEIGHT sets a hit's
  fullness; ENTROPY its attack (a soft start, a click, a snap, a zap, a metal edge, a crushed stutter), carried
  through the whole hit; MOOD plays the kit heavy and long or bright and short.
- **Punch-ins on the white keys** (high-pass, kill kick, a fill key, glitch, repeats, pitch down and up, swap (four
  random engines, ENTROPY thrown every hit), reverse, skip (a skipping CD), scramble (the bar's sixteenths reordered),
  crush (BITS, STEP, ERROR, FOLD or RING), low-pass; one at a time, FILL alongside; quantised to the beat, the repeats held to the
  grid, a beat light in the corner of the screen, holds on OCT- and OCT+ in either order; crush and reverse
  tuned on their own page, reverse on the whole kit or one part, the repeats, glitch and skip with or without the kick); **mutes**
  on HOME held + the bottom four white keys; and **randomisers on the black keys** (each part's
  colours thrown at every hit, as many together as you like).
- **The kit's bus.** Sends a part: REVERB, DELAY, PAN, COMP (all dry as dealt). A tape compressor with the kick wired to
  its sidechain (CLEAN, TAPE SMASH, or the distortions DRIVE, FOLD and MANGLE); a reverb that is ROOM, GATED, REVERSE or FREEZE, its size yours; a delay CLEAN or
  GRANULAR, with GLITCH. The mix balanced as After Images' is, and limited under -1 dBFS.
- **Plays with After Images.** Follows its MIDI clock to the beat and the bar and hears its notes: busier when it's
  busier, the kick leaning into GROUND, the perc in its key and answering LIGHT.
- **MIDI over USB or Bluetooth.** Bluetooth MIDI (ARP a fourth time, off until turned on): FIND ME for an iPad (AUM),
  a Mac or After Images to connect to it, or HOST to connect to After Images itself, no cable and no hub. CLOCK THRU
  follows a clock on the TRS jack and passes it on.
- **After Images' look.** The same pages, knobs and names, and its MATRIX turned inside out: every hit knocks a
  square out of the grid.

## Quick start

1. **Install.** Open the [web installer](https://TheGrizard.github.io/Expectation-Reality/install/) in Chrome or Edge
   on a computer, plug in the FM-1 by USB and follow the page.
2. **Listen.** It starts playing. **K1 to K4** set the four parts' levels.
3. **Press REC** for a new groove, coming in at the end of the loop (the tempo stays yours). Hold it for one in the same key;
   hold SEQ, SEL, FX, ENV or LFO and press REC for new patterns, sounds, effects, mix or motion only, the rest kept.
   **Lock a part you love** (HOME held + the fifth to eighth white keys) and REC deals the rest round it.
4. **Hold HOME and turn K1 to K4** for the macros: MOOD, ACTIVITY, EVOLVE and DRIFT (the arranger: builds, drops and
   breakdowns in blocks of 8 and 16 bars, reaching the hats first, then the perc, snare and kick).
5. **Hold a white key** for a punch-in, **a black key** for a randomiser.
6. **SAVE** keeps a groove; ALGORITHM steps through your saved ones.
7. **Stop with PLAY before switching off**, and wait a few seconds: it then keeps your settings.

The [user guide](app/docs/MANUAL.md) has everything.

## Building

    git clone --recursive https://github.com/TheGrizard/Expectation-Reality
    ./build.sh --host              # the simulator
    sh tests/run_tests.sh          # the simulator's checks (any compiler warning fails them)
    make -C app/tools && app/tools/render 42 30 groove.wav    # a groove to a WAV, on the computer

Releases are built from source on GitHub (`.github/workflows/release.yml`), their packages signed with build
provenance, and the install site made from them (`site.yml`).

## Credits

Built on [fm1-base](https://github.com/charlesvestal/fm1-base) by Charles Vestal and
[felucca-bsp](https://github.com/hugelton/felucca-bsp) by Leo Kuroshita. After Images' app, effects and tests are its
starting point. Grids (Émilie Gillet) for the idea of a groove map; the Turing Machine (Music Thing Modular) for the
locked loop that can flip.
