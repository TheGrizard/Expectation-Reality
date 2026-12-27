# User guide

Expectation Reality turns the M-VAVE FM-1 into a generative drum machine. You don't program it step by step: you
press REC and it writes a groove, then you steer it. It plays on its own, and it is made to play under
[After Images](https://TheGrizard.github.io/After-Images/): it follows its tempo and listens to what it plays.

The name is the idea. **Expectation** is the groove REC deals: a fixed loop that plays exactly the same every time.
**Reality** is what happens when you turn EVOLVE up: up to halfway the groove bends into weirder loops that still
repeat; past it, it flows freely and rewrites itself.

## Contents

1. Quick reference
2. Installing
3. The first five minutes
4. The screen
5. The four parts
6. Steering a groove: the macros
7. Shaping a part: sound, groove, mix
8. The sounds
9. The grooves and their step components
10. Effects
11. Motion
12. Personality, key, swing and tempo
13. The keys: punch-ins and randomisers
14. Saving your grooves
15. Playing with After Images
16. MIDI, sync and recording
17. Bluetooth MIDI
18. When something's not right

---

## 1. Quick reference

| Control | What it does |
|---|---|
| K1 to K4 at home | the four parts' levels: KICK, SNARE, PERC, HATS |
| HOME held + K1 to K4 | MOOD, ACTIVITY, EVOLVE, DRIFT |
| HOME held + the bottom four white keys | mute and unmute KICK, SNARE, PERC, HATS (lit while playing) |
| HOME held + the next four white keys | lock and unlock KICK, SNARE, PERC, HATS: a locked part stays exactly as it is while REC deals the rest (lit while locked) |
| HOME tapped at home | the FM-1's health: CPU, drops, saving |
| HOME elsewhere | back home |
| REC | a new groove at the end of the loop playing (a new key too; one part's sound carried over, nudged a little so the new loop sounds new; the tempo stays as it is) |
| REC held | a new groove in the same key |
| SEQ held + REC | new patterns only: the sounds, mix and effects kept |
| SEL held + REC | new sounds only: the patterns, mix and effects kept |
| FX held + REC | new effects only: the sounds and patterns kept |
| ENV held + REC | a new MIX, at once |
| LFO held + REC | a new MOTION, at once |
| OCT- / OCT+ held as you press a key, or tapped while you hold it | hold that punch-in or randomiser: to the loop's end (OCT-) or for good (OCT+) |
| OCT+ alone | let every hold go |
| HOME held + OCT- / OCT+ | back and forward through the grooves REC replaced |
| SAVE | keep the groove |
| ALGORITHM knob | step through saved grooves |
| PLAY | stop and start (from the top of the bar) |
| SEL, or SELECT knob | choose the part |
| PRESET knob | the chosen part's engine |
| EDIT | SOUND |
| SEQ | GROOVE |
| ENV | MIX |
| FX, again, again, again, again, again | SENDS, EFFECTS, TYPES, DELAY, PUNCH-INS, REPEATS |
| LFO | MOTION |
| GLO, twice, three, four times | MACROS, PERSONALITY, VISUALS, SCALE |
| ARP, twice, three, four times | MIDI, CHANNELS, USB AUDIO, BLUETOOTH |
| white keys | punch-in effects (section 13) |
| black keys | randomisers (section 13) |

**Locking a part.** Found a kick you love? Hold **HOME** and press the fifth white key from the bottom: the kick is
locked (the sixth is the snare, the seventh the perc, the eighth the hats; press again to unlock). REC now deals
everything else anew round it, as often as you like, and the locked part stays exactly as it is: its sound, its pattern
and its mix. While anything is locked the KEY, SCALE and SWING stay too, so what's new fits what's kept, and no other
part is carried over. It holds through a new PERSONALITY and through SEQ, SEL, FX or ENV held + REC. Lock as many as you
like; with all four locked there's nothing left to deal, and REC says so. The keys light while HOME is held, a padlock
shows beside a locked part's level at home, and a white line under its light on the other pages. Recalling a saved groove,
or going back through history, brings that groove back whole, whatever is locked. Locks last until you unlock or switch
off.

![A part locked](img/lock.png)

**Rolling one side of the groove.** Hold **SEQ**, **SEL**, **FX**, **ENV** or **LFO** and press REC to deal just that
side of it anew, dealt as your PERSONALITY's REC would, everything else kept. SEQ, SEL and FX come in at the end of the
loop, like REC (stopped: at once); ENV and LFO at once, as if you'd turned the knobs. The popup says what's new, and
the groove as it was goes into history (HOME held + OCT- to go back).

| Press | What's new | What's kept |
|---|---|---|
| **SEQ held + REC** | the patterns: each part's generator, length, rate and density, the groove map, SWING, the accents and the bar's weight | the sounds, the mix, the effects, the key, tempo and macros |
| **SEL held + REC** | the sounds: each part's ENGINE, TONE, WEIGHT and ENTROPY (the popup lists the four engines) | the patterns, the mix (LEVEL, DECAY, PITCH, PAN), the effects |
| **FX held + REC** | the effects: REVERB SIZE, COMP and PAN AMOUNT, the four types, DELAY's TIME, FEEDBACK and GLITCH; the sends too when PERSONALITY's SENDS is DEALT (DRY keeps your sends) | the sounds, the patterns, the mix |
| **ENV held + REC** | the MIX: each part's LEVEL (around REC's balance, the kick on top), DECAY (short: 28-50, FUTURA and NEURO 20-40, CLOUDS 45-85), PITCH (a few semitones, the kick a little) and PAN (the kick centred, the perc and hats spread); the popup shows the four levels | everything else |
| **LFO held + REC** | MOTION: LINK, WARP, FLOW and CHAOS, in the personality's way (FLOORS tight, CLOUDS drifting, IMPLODE loose, FUTURA a little loose, NEURO tight, BRAINDANCE anywhere; CHAOS kept moderate) | everything else |

## 2. Installing

You need a computer with **Chrome or Edge** and a USB cable for the FM-1.

1. Open the [installer](../install/) and plug the FM-1 in.
2. Follow the page: it finds the FM-1, checks it, and installs.
3. When it restarts, Expectation Reality plays.

To go back to the original firmware, or to After Images, install that the same way. Each firmware keeps its own
settings: switching doesn't mix them up.

## 3. The first five minutes

1. **Listen.** It starts playing a groove. Turn **K1 to K4** to set KICK, SNARE, PERC and HATS.
2. **Press REC.** A new groove: new sounds, new patterns and colours, at the same tempo, coming in at the end of the
   loop playing (on its bar line, so it stays in time). One part keeps its sound from
   the groove before (its SOUND and MIX settings, with a new pattern), so a run of grooves flows like a set: the
   popup says which. Press it a few times. To keep a part you like, lock it (HOME held + the fifth to eighth white
   keys: section 1).
3. **Hold HOME and turn K3 (EVOLVE).** At 0 the groove loops exactly. Turn it up and the groove's hidden details come
   in one by one: ratchets, ghost notes, nudges, conditions. Past about 70 it starts rewriting itself.
4. **Hold a white key.** The fifth white key from the bottom repeats the last eighth; the ninth and tenth pitch it
   down and up; the bottom key is a high-pass filter, the top one a low-pass.
5. **Hold a black key.** Each hit of that part gets a new random colour while you hold it.
6. **SAVE** a groove you like. Stop with **PLAY** before switching off, and wait a few seconds: it keeps your
   settings.

## 4. The screen

![Home: the grid](img/home.png)

At home the whole screen is a grid of squares in four colours, one for each part. Every hit knocks a square out of
the grid, somewhere at random, and it grows back in that part's colour, as fast as the sound dies away: a hat
blinks, a tom leaves a hole that slowly fills. Whole squares fill their cells and meet their neighbours edge to edge,
so the colours lie in solid fields. Loud kicks and snares knock out a block of four. **The top of the loop** shows:
at the start of each loop (the kick's and snare's patterns, one or two bars) the middle of the grid clears, a 4x4
block at the default size (half the grid's width at others), and grows back; in TONES it goes black and fades back
to its greys. So the hits slowly
repaint the grid: a groove heavy with hats drifts towards their colour. Each REC lays the grid out afresh in a new
palette, dealt from a shuffled deck of sixteen (none twice until all have come): After Images' nine, ACID and
ULTRAVIOLET, and five neon ones, LASER, TOXIC, MIAMI, PLASMA and CANDY.

![TONES](img/tones.png)

VISUALS' **STYLE** (GLO three times) has a second look, **TONES**: the squares in shades from dark grey to white
(each part's grey the shade closest to its colour's own lightness, each square a little either side of it), and a hit floods its square with the
part's colour, fading back to its grey. The palettes still change with each REC, so the colours come and go over the
same tonal layout.

On the other pages the top shows the groove's name, its tempo and four lights (the parts, as they play), and in the
top right corner a square that flashes on every beat: white, and in the kick's colour on the bar's downbeat. The
punch-ins start on the next beat, so it shows you where they'll land. The bottom shows the page's four settings, After Images' way: the one you turn last shows big.

## 5. The four parts

Expectation Reality is always a kit:

- **KICK** (red in the classic palette): the low end. Always dry and in the middle; it also drives the compressor.
- **SNARE**: the backbeat and its ghosts.
- **PERC**: tuned percussion, playing notes in the groove's key (or After Images').
- **HATS**: the top: hats, shakers, crackle, digital noise.

Each part has its own pattern on its own length. The kick and snare usually run in bars of 16 or 32 steps; the perc
and hats run on odd lengths (5, 7, 9, 11, 13 steps) so they drift against the bar and meet again: polymeters.

## 6. Steering a groove: the macros

![The macros](img/macros.png)

Hold **HOME** and turn K1 to K4 (they're also on GLO's first page):

- **MOOD**: how the hits are played. To the left, heavy, long, full and soft, darker; to the right, bright, short,
  hard and staccato. In the middle a mix: each part is dealt its own place between the two (some tight, some ringing), and
  every hit varies a little around it. The kick stays out of it: at every MOOD it plays as at 50, the anchor, never
  thinner or weaker as you turn MOOD up. MOOD never moves a pitch: every engine keeps its notes at every MOOD; only the
  fullness, length, tone and attack change. Outside CLOUDS, turning MOOD down lengthens the snare, perc and hats only a
  little (CLOUDS is the one personality that goes long and slow).
  The mix stays balanced across MOOD: each part is held at the same loudness against the others at every setting,
  and the whole kit at about the same level (After Images' balance: see section 10).
- **ACTIVITY**: how much of each pattern plays. At 0, stripped back: each part's core (about two kicks and two snares a
  bar, a perc and a couple of hats). Turned up, each part's next strongest hits come in, in order, to a full but never
  frantic groove at 100. The kick stays firm however high it goes (a few more hits a bar at most, never rolling).
- **EVOLVE**: expectation to reality, in two halves.
  - **0 to 50: weirder, but fixed.** At 0 the groove loops exactly as dealt. Turning up brings in each step's
    component (see section 9) at its own point on the knob, and neighbouring sixteenths start trading places. Every
    one of these choices is the same each time round (a cycle of four passes of each part's pattern), so however
    weird it gets, it is still a loop that repeats exactly.
  - **50 to 100: free-flowing.** Just past 50 it starts to wander, gently: some choices left to chance, a pattern
    rewriting a step now and then, a beat now and then played from another part of the pattern. All of it grows to
    100, where nothing repeats and the patterns rewrite themselves every bar. SAVE keeps how far the rewrites have got.
  - **KICK and SNARE** keep their groove for longer: they ignore EVOLVE from 0 to 25 and again from 50 to 75, take
    their fixed variations from 25 to 50 and their free flow from 75 to 100. PERC and HATS evolve all the way. The kick
    stays the anchor throughout: EVOLVE gives it accents, ghosts and hits that come and go on a cycle, but never
    pushes, rolls, drops, moves or rewrites it.
  - For an exact loop, keep CHAOS (MOTION) at 0 too: its rolls and skips are random whatever EVOLVE says.
- **DRIFT**: the arranger: the kit plays itself like a track. At 0 everything plays as set. Turned up, it plays the
  groove in sections locked to blocks of 8 and 16 bars (counted from where the groove began), each leading to the next
  as a track does:
  - **FULL**: the groove as it is; **VARY**: the groove a little changed (an extra ghost here, a weak hit left out, an
    accent), the same way every time round for the section;
  - **LIGHT**: stripped back, the hats and perc thinner and lighter;
  - **BUILD** (8 bars, sometimes 16 in FLOORS): busier as it goes, extra notes, the filters opening upwards (a rising
    high-pass), the reverb and delay sends and ENTROPY rising; it ends with a fill; a build always leads to a
    **DROP**: everything back, a few extra notes, dry;
  - **BREAK**: a breakdown: the kick out, the snare out or thinned, the hats darker, long echoes and the reverb
    breathing in and out over two bars, the room growing and shrinking with it. Before one, the reverb (swelling
    through each bar, more bar by bar, the room growing), the delay (its send and its feedback), ENTROPY and a
    high-pass turn slowly up to full over its last 8 bars (the whole of a short section), with a riser of extra notes
    in the last 4: the breakdown is built up to with the effects. Otherwise DRIFT adds no reverb but a one-bar wash
    now and then; NEURO gets half as much, tight.

  The kick is left alone except at the turn into a breakdown or a drop: in that last bar it drops out (most often) or
  sits at one fixed high-pass, and in a breakdown it's out (high-passed when DRIFT only just reaches it). Every 4 bars
  something marks the phrase's end: a delay throw, a reverb wash, an ENTROPY flare, a filter dip, the hats or the perc
  out for a bar (now and then nothing), with a fill now and then at the end of 8 bars; the long sections move in
  4-bar phrases, the hats and perc a little busier or lighter. The build-ups and marks are heard on FX SENDS DRY too:
  DRIFT adds its own send, and grows the room and the echoes itself.
  Which part it reaches, as it turns: its first quarter the hats alone, then the perc, then the snare, the last
  quarter the kick too. It grows stronger as it turns, gentle at first; at 100, a full track. Each personality has its
  own appetite for breakdowns (most in NEURO, the longest too, few in BRAINDANCE), from the owner's reference tracks.
  BRAINDANCE's Autechre grooves arrange themselves as Autechre's *Untilted* does: long stretches (16 and 32 bars) that
  morph rather than drop, every stretch its own variation; the hats and perc busier through a long stretch, creeping
  up; now and then the perc or the hats regroup into threes for a section (sixteenth triplets against the kick's
  sixteenths, the pulse lurching half as fast again, or eighth triplets, three quarters), the 3:2 and 3:4 shifts of
  those tracks; seldom a build; a breakdown is a dissolve (the kick out, the hats and perc rolling and crumbling); the
  marks every 8 bars, no reverb washes, half the reverb.
  DRIFT also plays three effects of its own at its turns, ones no longer on the keys: a reversed **SWELL** landing on
  the downbeat as a section turns into a drop (always), or out of a breakdown or a build (2 in 3), from DRIFT 25; a
  **CRUSH** riser through a build's last two bars, from clean down to 3 bits, from DRIFT 50; a **FREEZE** catching the
  moment a breakdown begins and holding it as a wash through its first two bars, from DRIFT 50 (not in BRAINDANCE's
  Autechre grooves: they stay dry). They never play over your own punch-ins: hold a key and yours plays instead.
  A new groove starts its arrangement from the top. Through a breakdown and the bar before a drop the mix's leveller
  holds still, so the breakdown stays quieter and the drop doesn't land hot.

## 7. Shaping a part: sound, groove, mix

Choose the part with **SEL** (or the SELECT knob), then:

![SOUND](img/sound.png)

**EDIT: SOUND**: ENGINE · TONE · WEIGHT · ENTROPY.

- **ENGINE**: which drum engine (section 8). The PRESET knob changes it from any page.
- **TONE**: After Images' DJ filter: at 12 o'clock open; to the left a low-pass closing down; to the right a
  high-pass going up.
- **WEIGHT**: the hit's fullness: light and short to heavy, long and driven. It also spreads the attack (below):
  longer, lower and wider as it rises.
- **ENTROPY**: mostly the hit's attack, its first moments, where most of a drum's feel is. As it rises the attack
  changes kind, each fading into the next: a softened start (no edge at all), a click, a noise snap, a zap (a tone
  diving from high), a metallic ring-modulated edge, and at the top a crushed stutter. Each leaves its mark on the
  rest of the hit too, so a long hit keeps its character to the end: the click leaves the body ringing, the snap a
  rasp, the zap keeps diving, the ring and the crush stay, lighter. The attack stretches as the hit gets longer
  (DECAY, MOOD). ENTROPY still changes each engine's body a little, in its own way (FOLEY's and BENT's a lot: see
  section 8). The level stays steady as it moves.

  **The kick** is dealt clean: REC never gives it ENTROPY above 25 (past it the attack's noise snap rides the whole
  kick, a white noise), and deals its WEIGHT full, 30 to 60; FLOW, its black keys and harder hits don't push it past
  ENTROPY 25 or WEIGHT 60. You can still turn both higher by hand, and it stays where you put it. Outside CLOUDS, REC
  deals the kick at full LEVEL and a longer DECAY than the other parts, so it hits hard.

![GROOVE](img/groove.png)

**SEQ: GROOVE**: TYPE · LENGTH · DENSITY · RATE.

- **TYPE**: what writes the pattern: MAP (a map of grooves, from half-time to 2-step, electro and broken),
  EUCLID (Euclidean rhythms), TURING (a Turing machine: a loop that can flip as it goes), BROKEN (IDM groupings of
  twos and threes).
- **LENGTH**: its length in steps, 3 to 32.
- **DENSITY**: this part busier or sparser than ACTIVITY has the rest.
- **RATE**: its steps, slow to fast: 1/8, 1/8T, 1/16, 1/16T, 1/32.

**ENV: MIX**: LEVEL · DECAY · PITCH · PAN. DECAY makes every hit longer or shorter than it was dealt; PITCH tunes the
part in semitones from where KEY and SCALE put it, landing on a note of the scale, and shows the note (section 12).

## 8. The sounds

Seventy-one engines, seventeen to nineteen for each part, every one shaped by WEIGHT and ENTROPY (and made harder or softer,
brighter or darker by MOOD). On the ENGINE knob they come grouped by part: the kicks, the snares, the perc, the hats. Any engine can be chosen for any part, and plays in that part's register: a snare's or a hat's engine on the kick
drops to a kick's depth (STRING only to about 86 Hz, made duller there). REC deals from each part's own:

| Part | Engine | What it is | ENTROPY turns it |
|---|---|---|---|
| KICK | 808 | a soft, round kick: a sine, a gentle fall, a softened front | dust, a deeper fall, warmth |
| KICK | MEMBRANE | a struck skin: a falling sine and a drumhead's off-pitch modes | into a growl, the modes bent |
| KICK | BOX | a thump in a box: noise ringing two falling resonances | ringing, then rising instead of falling |
| KICK | FM KICK | two operators, the pitch falling | off the harmonics, fed back on itself |
| KICK | PING | a resonant filter struck (the analogue kick's circuit), the pitch falling | driven harder, a clanging second resonance |
| KICK | FOLD | a falling sine through a wavefolder | folded further and lopsided, the folds closing as it dies |
| KICK | TAPE | a kick on worn tape: saturated, the highs rolled off | wow, flutter, dropouts and hiss |
| KICK | THUD | a felt thump: its air and its skin | from felt to cardboard: a boxy ring, a slap |
| KICK | RUMBLE | a distorted kick and its rumble, two low tones beating | more drive, more rumble |
| SNARE | CLAP | a synthesised clap: bursts of noise a few ms apart and a tail | the bursts loosened and roughened |
| SNARE | WIRES | a body and its wires (noise through a short comb) | the wires ringing into metal |
| SNARE | GRAIN | a cluster of tiny noise bursts | scattered into a stutter, each grain its own pitch |
| SNARE | CRACK | a click ringing three resonances | the resonances pulled apart, glassy |
| SNARE | BENT | a circuit-bent toy: two oscillators wired into each other, pitch jumps, a broken sample rate | rewires it: every WEIGHT and ENTROPY setting its own wild sound |
| SNARE | RIM | a rim click: two short resonances | from wood to metal, ringing |
| SNARE | SNAP | a finger snap: a pop in a band of noise | flammed: two or three snaps |
| SNARE | BRUSH | a brush swished: noise swelling through a sweeping band | bristles catching, grittier, a faster stroke |
| SNARE | SYNTH | the drum machine's: a tuned body and a noise snap | more snap, then crushed |
| SNARE | SPRING | a snare through a spring: a burst boinging round a loop | more boing and chirp |
| PERC | MATERIAL | a struck bar, dull and short | from wood to clay to glass |
| PERC | FM PERC | FM blips with a snap of a pitch fall | inharmonic, fed back, decimated |
| PERC | STRING | a struck string | struck sharp and settling, its overtones stretched |
| PERC | FOLEY | found sounds: a box banged, a plank of wood, a footstep, something dragged | from one to the next (between two, each hit either) |
| PERC | BLOCK | a wood block: a knock in a hollow | towards a slit drum, its two tongues a fourth or fifth apart, each hit either |
| PERC | TABLA | a membrane's harmonic modes | from damped to ringing, the rim's tones |
| PERC | HAND | a hand drum, open | muted, then a slap |
| PERC | TINE | a plucked tine (a kalimba's) | a buzzing rattle and a beating twin |
| PERC | BOTTLE | a struck bottle, glass partials over its note | water in it: a bubbling wobble |
| HATS | METAL | six square waves at metal's ratios | towards the groove's own ratios, ring-modulated |
| HATS | DUST | crackle: noise in sparse grains | pitched grains, smeared like a shaker |
| HATS | DIGITAL | noise at a low sample rate and few bits | the rate jittering, the bits falling, a loop that sings |
| HATS | VOX | almost a voice: breath and a buzz through vowel formants, very short | wider pitch jumps, the vowel sliding |
| HATS | CLICK | impulse clicks through a resonance | a ping whose tone moves hit to hit, then bursts of clicks |
| HATS | SHAKER | a shaker: noise swelling, its beads rattling | more beads, grittier, wider |
| HATS | FM HAT | FM: a high carrier and an inharmonic modulator | further off, fed back |
| HATS | AIR | a breath | tightening into a whistle that wavers |
| HATS | CHIP | an 8-bit console's noise channel, its level in sixteen steps | its short loop's metallic tone, stepping down |
| HATS | FOIL | tin foil crinkled: tiny clicks through two high resonances | denser and ringing: crinkle to tinkle |
| KICK | PUNCH | the tight kick of breaks and drum and bass: a beater's click on a body whose pitch drops in a few milliseconds | a knock layered in, then driven hard |
| KICK | BOOM | the long 808 sub of cloud rap: drops onto its note fast, then booms on, most of a second, saturated so it carries on a small speaker | driven harder, towards distortion |
| SNARE | BREAK | a breakbeat's snare, as if sampled off a record: a stick's crack, the skin, the wires and a small room | compressed, then an old sampler's crunch (lower rate, fewer bits) |
| SNARE | NEURO | a neurofunk snare: a tone diving to about 200 Hz under noise through a resonant filter, driven | the noise torn by a diving comb: a noise synth's growl |
| HATS | RIDE | a ride cymbal: its bell and its wash, short, on its own note | rivets sizzling, the bell louder, towards a trashy china |
| KICK | MICRO | a microsound kick: a pure sine dropping onto its note in a couple of milliseconds, and a tiny tick: clean, exact | its first milliseconds stutter (the attack restarted two to four times), then crushed |
| SNARE | GATE | a modern, processed snare: a tight tuned body and a band of noise round 2 kHz with its sizzle, hard-gated: full, then shut | driven, the gate chopping it, then crushed |
| PERC | BLIP | microsound: a sine grain a few milliseconds long, on its note | a cloud of grains, each its own interval, then roughened (FM) and decimated |
| KICK | DEEP | the deep techno kick, from a set of deep techno kicks: a nearly pure sine falling onto its note over ten or twenty milliseconds, held full, then let go cleanly | warmer (its second harmonic), then driven |
| KICK | DUB | the dub-techno kick: higher (C#2 to D#2), warm, a soft attack and a slower, wobbling drop, its body sagging | warmer, a thud |
| KICK | SQUASH | squashed: driven hard and compressed, a short plateau then a quick fall, mids in its knock | dirtier |
| HATS | PIXEL | digital pips: a square wave's few milliseconds, high and aliased | the pip repeating like a stuck buffer, a step up or down each time, then roughened and crushed |
| SNARE | CRUNCH | a crunched machine snare: a slap of a body near 200 Hz and mid noise, driven and a little decimated (from Autechre's Untilted) | harder driven, coarser, crushed to a few levels |
| PERC | CLONK | a tuned metal-and-wood clonk: two out-of-tune partials struck, a quick fall, a click | from wood to ring-modulated metal, then crushed |
| HATS | TICK | dark tonal ticks in the upper mids, each hit its own pitch, so a run of them plays a little sequence | roughened, then crushed |
| KICK | DISTORT | a clipped, gabber-edged kick, still deep and in key: a sine dropping fast, driven hard (SPLICE's) | harder driven, a crackle on its attack |
| KICK | KNOCK | a woody electro knock: a short sine with a very fast fall and a wooden click | the click harder, then hollow |
| SNARE | AMEN | a bright breakbeat snare: two ringing body modes, a cracking top, a little room of its own (SPLICE's) | more ring and crack, dirtier |
| SNARE | TIGHT | a short, tight electro snare: two tones and a snap of noise | snappier, then noisier |
| PERC | SHARD | a burst of tiny grains, each its own pitch, scattered over a few tens of milliseconds: microsound (SPLICE's) | denser, noisier, crushed |
| PERC | LOG | an electro tom: a sine falling fast, a little second harmonic | a sharper stick, then a metallic edge |
| HATS | STATIC | crackle: vinyl ticks and digital-error hiss in short bursts (SPLICE's) | denser, harsher |
| KICK | RUBBER | a rubbery, tonal kick: its pitch falling fast just past its note and bouncing back onto it, a soft twang (from Autechre's *LP5*) | the bounce deeper, a rubbery FM twang |
| SNARE | FRAG | a fragmented snare: its first moments in three to seven shards of noise and body, gaps between, then a short tail (*LP5*'s) | more shards, spread wider, crushed |
| PERC | COIL | a struck coil: a tone chirping down fast onto its note, an out-of-tune partial, a spring's wobble dying away (*LP5*'s) | the wobble deeper and faster, ring-modulated |
| HATS | TIN | a dark, tinny tick: noise through a short ringing comb in the upper mids, each hit its own pitch, very short (*LP5*'s) | ringing harder, then crushed |
| HATS | SIZZLE | an open hat choked short: six metallic squares, a long sizzle cut off at its end | brighter, ring-modulated |
| KICK | TORN | a torn speaker cone: a deep sine that rips and rattles when it swings too far | tears sooner, rattles harder |
| SNARE | MODEM | a data burst: a short body under two tones switching like a modem's, cut off dead | faster, wider data |
| PERC | THROAT | a buzzing throat through a mouth, on its note | the vowel moving: oo, oh, ah, eh, ee, then a growl |
| PERC | DRIP | a water drop: a tiny, quick blip rising onto its note | a second drop after it, an octave up |
| PERC | MARBLE | a marble dropped: a few taps bunching up inside one hit, on its note | more bounces, harder |
| HATS | KEYS | a bunch of keys shaken: a handful of tiny, dusty metal pings | more of them, scattered wider |

WEIGHT, for every engine, is fullness and length: bigger, lower, longer. The fifty-three newest take ENTROPY's whole
range into their sound as well as their attack. PUNCH, BREAK, NEURO and RIDE are dealt by FUTURA and NEURO, BOOM by
IMPLODE, MICRO, GATE, BLIP and PIXEL by BRAINDANCE, DEEP, DUB and SQUASH by FLOORS; TORN by IMPLODE, FUTURA, NEURO,
SPLICE and BRAINDANCE, MODEM mostly by SPLICE, DRIP and MARBLE mostly by CLOUDS, KEYS by CLOUDS and IMPLODE, THROAT by
all of them; any part can still play them, chosen by hand.

The perc plays low, in the octave just above the kick (C2 to B2, in the groove's key; a PERC RIFF, section 12, from G2
up, where so short a note can still be heard as one); the whole kit plays in key (section 12). Every engine is short and
staccato as dealt; REC deals WEIGHT mostly low, and DECAY short in every personality but CLOUDS (shortest in FUTURA
and NEURO). MIX's DECAY makes them longer, and MOOD a little (in CLOUDS a lot). Open hats ring twice as long as a
closed one (in CLOUDS four times).

Every hit is also shaped by how hard it is: harder hits are a little brighter and heavier, as a real drum is.

## 9. The grooves and their step components

REC writes each part's pattern as steps. Every step has a level (how much it belongs: ACTIVITY decides which play)
and a velocity, and many carry one **component**, like an Elektron or OP-Z step:

- **RATCHET**: the hit rolled into two, three or four.
- **NUDGE**: the hit pushed early or late by a fraction of a step.
- **CONDITION**: plays only on some passes of the loop: 1:2, 2:2, 1:4, 3:4, on FILL bars (every fourth bar), or not.
- **PROBABILITY**: plays only sometimes.
- **GHOST**: a quiet extra hit on an empty step.
- **OPEN / OTHER**: the hats' open hat, the snare's short hit, the perc an octave up.
- **PITCH**: a different note or tuning.
- **ACCENT**: harder.

Each component has its own point on EVOLVE where it switches on: the steady ones (nudges, accents, conditions) early,
chance late. So EVOLVE brings a groove's detail in gradually, and a groove at the same EVOLVE always plays the same
components. Up to 50 even the chances (PROBABILITY) come out the same every time round; past 50 they're dice again.

The velocities have a shape of their own, dealt by REC: the bar's weight (the one strongest, then three, then two and
four, the offbeats softest; the kick leaning on it most), an accent every three, five or seven sixteenths drifting
across the bar, and a slow swell over a few bars.

Every eight bars (every four, EVOLVE well up) a fill may come on the last beat: the kick steps out, the perc and hats
get busier, the snare plays a little variation, the reverb and delay open a little, then the groove comes back. The FILL key (section 13) plays one whenever you like.

## 10. Effects

There are three effects pages, and the keys have their own (section 13).

![SENDS](img/sends.png)

The three pages keep the same order: REVERB, DELAY, PAN, COMP.

**FX: SENDS**, for the chosen part: REVERB · DELAY · PAN · COMP. How much of the part goes into each effect. COMP is how
much of it goes through the compressor, which always listens to the kick: whatever you send pumps under the kick (that
replaces DUCK). Every part starts dry when REC deals a groove: the effects are yours to add, the kick's too.

![EFFECTS](img/effects.png)

**FX again: EFFECTS**, the whole kit's: REVERB SIZE (how big the room is, how long it rings; BRAINDANCE, FLOORS,
FUTURA and NEURO deal a small room, 12-18, CLOUDS and IMPLODE bigger ones) · DELAY TIME (1/4 down
to 1/128, where it turns into a pitched buzz; its memory is a third of a second, so below about 160 BPM 1/4 plays as
1/8, and at the slowest tempos the next ones halve too) · PAN AMOUNT · COMP AMOUNT (how hard it works). How much of each part
reaches the reverb and delay is set by its sends. The reverb and the delay dip lightly under each kick (a few dB,
back within an eighth of a second), so the kick always cuts through the tails.

![TYPES](img/types.png)

**FX a third time: TYPES**, each effect's kind, in the same order:

- **REVERB TYPE**: ROOM (a plain space), GATED (cut off in time: its pre-delay and gate follow the tempo), REVERSE (the
  room's sound played backwards, swelling into the hits), FREEZE (an endless wash).
- **DELAY TYPE**: CLEAN or GRANULAR (dirty: grains of the echo, some an octave up or down).
- **PAN TYPE**: SWEEP (the parts drifting across over two bars), SPIN (round you every eighth), SCATTER (each hit thrown
  somewhere new).
- **COMP TYPE**: CLEAN (glue), TAPE SMASH (squashed into tape, pumping off the kick; extreme turned right up), or
  (v1.19) three distortions: DRIVE (warm, lopsided overdrive into fuzz), FOLD (a wavefolder, folding over again and
  again as it's pushed) and MANGLE (broken hardware: rectified, decimated, clipped hard). COMP AMOUNT sets how hard,
  each part's COMP send how much of it goes in; all of them pump under the kick. REC deals CLEAN and TAPE SMASH only:
  the distortions are yours to choose.

**FX a fourth time: DELAY**: FEEDBACK, GLITCH (how often the time jumps to another, every sixteenth: Autechre's
stutter).

**FX a fifth time: PUNCH-INS**, the white keys' effects tuned (kept with your settings: REC leaves them):
- **CRUSH TYPE** (v1.17, in TAPE MASH's old place): what CRUSH does.
  - **BITS**: fewer bits and a lower sample rate, steady (CRUSH as it was).
  - **STEP** (the default): the same, but the bits and rate jump to a new setting every sixteenth, in time, a few
    steps either side of the two knobs.
  - **ERROR**: digital faults, a new one every 32nd: the crushed sound, a dropout, flipped bits (harsh, digital) or a
    tiny stutter of the last few milliseconds.
  - **FOLD**: a wavefolder: gritty and grinding rather than lo-fi; fewer CRUSH BITS fold harder.
  - **RING**: ring modulation on a note of the key (the root, its fifth or an octave; CRUSH RATE picks which, higher
    going higher): metallic, but in tune with the track.
- **CRUSH BITS**: 1 to 12; fewer is grittier (6 as it was). FOLD: how hard it folds.
- **CRUSH RATE**: how often CRUSH takes a new sample, 1 to 22 kHz; lower is lower-fi (6 kHz as it was). RING: its note.
- **REVERSE**: ALL (the whole kit, as it was), or KICK, SNARE, PERC or HATS: that part alone played backwards, its
  sends with it, the rest going on forwards.

**FX a sixth time: REPEATS**, the kick in or out of the loops (kept with your settings):
- **REPEATS**: the repeat keys (1/8, 1/12, 1/16, 1/32), NO KICK (the default: everything but the kick loops, and the
  kick plays on underneath, its own pattern going on through the repeat) or ALL (the whole kit loops, as before v1.3).
- **GLITCH**: ALL (the default: the whole kit chopped, as it was) or NO KICK (everything but the kick chopped, the
  kick going on as written).
- **SKIP** (v1.17): NO KICK (the default: everything but the kick skips, the kick playing on as written) or ALL (the
  whole kit skips).

**The balance** (always on, as After Images has it): each part is held at the same loudness against the others at
every MOOD (measured in the simulator, weighted as the ear hears it), the mix's tone tilts slowly towards a steady
top-to-bottom, and a leveller keeps every groove at about the same loudness. At the very end a limiter holds the
output under -1 dBFS, so the speaker, the line out and a recorder are never driven past full scale. The volume knob
at full, or USB AUDIO's GAIN at 100, is unity.

## 11. Motion

![MOTION](img/motion.png)

**LFO: MOTION**: LINK · WARP · FLOW · CHAOS, After Images' names:

- **LINK**: how much the parts, and After Images, answer each other: the hats keep out of the kick's way, the kick
  leans into After Images' bass notes, the perc answers its melody.
- **WARP**: the humaniser: every hit's timing loosened and its velocity varied, with a player's lean (the snare a
  touch late, the hats a touch early).
- **FLOW**: each part's sound slowly wandering, and the snare's, perc's and hats' reverb and delay sends gently
  breathing round what they're set to (at 100, up to half again either way; a part not sent stays dry, the kick's
  sends never move; at 0 everything stays as set).
- **CHAOS**: rolls, skipped hits and hits pushed off the grid, at random (never the kick's).

## 12. Personality, key, swing and tempo

![PERSONALITY](img/genre.png)

**GLO twice: PERSONALITY**: what REC deals: BRAINDANCE, FLOORS, CLOUDS, IMPLODE, FUTURA, NEURO or SPLICE. **BRAINDANCE** (IDM, 150 BPM)
deals, in about two grooves of five, its **Autechre** family, modelled on Autechre's *Untilted*: a mechanised kick and
snare groove. The snare is locked on two and four (the second bar's last one now and then a sixteenth off); the kick
pounds on every start of its groups of threes, twos and fives (3-3-2, 5-3, 3-3-3-3-4 ...), the same groups both bars,
never on the snare, so the two trade like a machine. Velocities are machine-even and the timing dead straight. The perc
and hats loop on Untilted's long odd cycles (9, 11, 13, 15 sixteenths). Rolls are written into the loop, about one a bar across the kit, as in those tracks: a handful
of hits over two or three sixteenths, even, speeding up, or slowing like a bouncing ball (the snare's on its ghosts,
played at every ACTIVITY; the perc's and hats' on their loops). Its own machines first: CRUNCH snares, CLONK perc and
TICK hats, tonal and dark, with PUNCH, MICRO and SQUASH kicks; the reverb dry. With DRIFT up it arranges itself
Untilted's way (section 5). Half of these Autechre grooves (v1.17) are modelled instead on *LP5* (*Acroyear2* to
*Drane2*): the grid locked tighter still, one or two **flams** a loop (a grace note just before a hit, a double just
after, or a drag of two graces) on the snare's ghosts, the perc and the hats, rolls fewer and speeding up more often
than slowing, the perc and hats on cycles of 7, 9, 12, 14 and 24, and in about a third of them the kick and snare in
two bars of **7/8** (as *777*: the kick on its threes and fours, the snare on the second beat and the second group's
second sixteenth). Their machines: RUBBER kicks, FRAG snares, COIL perc and TIN hats. *LP5*'s tempos run slower
(about 80 to 127): turn TEMPO down to hear them so. The other three grooves fuse NEURO,
IMPLODE and FUTURA into surgical, punchy drums with microsound glitches. The kick and snare are written over two bars in
one of three families: half-time (IMPLODE's boom-bap at half speed, the snare on the third beat; about two grooves of
five), NEURO's two-step, or FUTURA's breakbeat, with ghosts and extra kicks that ACTIVITY brings in. The perc plays on
odd lengths and the hats are a looping sixteenth machine, both now and then in 32nds, and a few of their hits stutter
three or four times in a step (a snare ghost now and then flams): glitches written into the loop, there from EVOLVE's
first few. Short, tight hits, played machine-straight; MICRO and PUNCH kicks, GATE and NEURO snares, BLIP perc and
PIXEL hats first. **FLOORS** (pounding techno, modelled on a set of
techno drum loops) deals:

- the kick deep and held, like a deep techno kick (DEEP in about half the grooves, DUB and SQUASH, now and then
  PUNCH, RUMBLE or the 808), four on the floor, every beat, always: ACTIVITY only adds a pounding extra on top (a pickup into the one, a
  rolling double), and nothing (EVOLVE, CHAOS, conditions) takes a floor kick away; FILL still drops it for a bar, as
  a breakdown;
- the snare (mostly a clap) on two and four in every groove, with ghosts that ACTIVITY brings in;
- the perc as Euclidean rhythms and the hats off-beat with a looping sixteenth machine round them, both on the bar
  (16 steps, now and then 8, 12 or 32), in sixteenths: driving, not off-beat;
- no rolls: nothing in a FLOORS groove is dealt a ratchet (those steps are accented instead), and CHAOS's rolls
  are a quick flam of two at most;
- the perc and hats clean and surgical: short, tight hits (a shorter DECAY and a lighter WEIGHT dealt; MOOD turned
  down lengthens them only a little, and the open hat is only half open: since v1.8 the other personalities but CLOUDS
  too);
- clean, tight kicks (PUNCH, the 808, THUD, RUMBLE, PING), little in the mids, bright hats up front; and next to no
  swing.

**CLOUDS** (ambient) deals a soft, sparse, straightforward micro groove: a soft, long kick on the one (and the next bar's
one or third beat), a soft snare backbeat on the second bar's third beat (now and then the first's too), and the perc
and hats a few gentle micro-sounds a bar (dust, air, the shaker, wood, foley and hand drums, brushes and grain)
spread evenly over a bar or two, mostly in sixteenths or eighths, the hats leaning on the off-sixteenths. Nothing
piercing: soft attacks, darker tones, gentler hits, and a light, funky swing.

**IMPLODE** (cloud rap and lo-fi hip hop) deals boom-bap with long 808 booms (BOOM, in about two grooves of three): a written hip-hop kick (the one, then a second hit or two that move from groove to groove, with
extras that ACTIVITY brings in), a crack or rim on two and four with quiet ghosts, dusty hats (quarters at ACTIVITY
0, eighths as it rises, sixteenth pickups near the top, an open hat into the bar now and then) and a sparse rim or
shaker for the perc. The hats and snare filtered dark, the snare dealt four semitones down, and played straight.

**FUTURA** (nu skool breaks) deals a breakbeat: the kick on the one and the third beat's "and" (now and then a push
before it), the snare on two and four with quiet ghosts and rolls that ACTIVITY brings in, the hats' off-beats
strongest (often all open, or just the bar's last), each bar of two its own; the perc (bongos, blocks, tabla) rolling
on a length of its own across the break. PUNCH kicks and BREAK snares, metal hats and shakers; short hits, played
straight (a touch of swing at most), a dub delay on the dotted eighth. In about two grooves of five, a half-time, dubstep-style groove instead: the
kick on the one with a second hit or two that change from bar to bar, a hard snare on the third beat, and the hats
sparse, on eighths or in busy sixteenths.

**NEURO** (neurofunk drum and bass) deals a two-step: the kick on the one and the third beat's "and" (or the last
sixteenth before the third beat, or a double; in some grooves the second bar's kick moves to the third sixteenth, the
two-step's answer), the snare on two and four, the second bar's second snare now and then an
eighth late; a quarter of grooves half-time, the snare on the third beat with a flick before the bar. The hats on every eighth
(the off-beats strongest) with a looping sixteenth machine round them, often on a length that isn't 16; the perc FM zaps and metal on odd
lengths. PUNCH kicks, NEURO snares, rides and metal hats; everything short and tight, next to no swing, rooms often
gated and the compressor smashing more often. NEURO's fills are its
own, through the second half of the bar (the FILL key, and EVOLVE's fills), and change every time: eight shapes, never
the same twice running (a rising snare roll, a break's stutter, a stuttered last beat, three-three-two, a drop then a
roll, loud and ghost hits alternating, the kick calling and the snare answering, sparse and heavy), each a little
different in its velocities.

**SPLICE** (v1.17; breakcore and clicks'n'cuts IDM at its peak: Venetian Snares, Bogdan Raczynski, Richard Devine,
Kid606) deals a break chopped: one of four breakbeat bar-pairs cut into eighths and put back in a new order (each eighth
its own or one from anywhere in the two bars, now and then the one before twice, the downbeat kept), the kick and snare
from the same edit, dense with ghosts. In three grooves of five a snare rush ends the loop, a roll of six to eight
speeding up over the last beat; now and then a ghost skips three or four times. One groove in five is two bars of 7/8
against the perc's and hats' own lengths. **Cuts**: once or twice a loop the whole kit falls silent for a sixteenth or an
eighth, the same place each time. The perc a grain cloud on odd lengths, the hats clicks and crackle, often in 32nds.
Its own machines first: DISTORT kicks, AMEN snares, SHARD perc, STATIC hats. Dead straight, next to dry, short, rooms
often gated, the compressor smashing; MOTION's CHAOS a little higher. With DRIFT it switches fast (stretches of 8
bars in two of three, short builds and breakdowns), and a phrase's last beat, and a build's last bar, can be a snare
rush.

v1.17, from the owner's Richard Devine tracks: every SPLICE sound is very short and staccato (the snare, perc and hats
about a third as long as other personalities', the kick about half, still punchy). The perc and hats loop on 6, 9, 12,
15 and the straight 16, 24 and 32, thinner, with space: each takes a rest of three to six sixteenths in its loop (its
own, so the kit isn't cut; the hits there wait for ACTIVITY's top). Flurries (rolls of five to eight) are written in,
mostly on the hats in long loops and on a snare ghost in half the grooves; the perc plays fewer in 32nds, the hats in a
quarter of grooves. Half the grooves are **elastic**: a third of the perc's and hats' hits and a quarter of the snare's
ghosts land a third or two thirds of a sixteenth off the grid, as about half of those tracks do; the kick and the
backbeat stay locked.

**FX SENDS** (the third knob): **DRY**, every part dealt dry, the reverb, delay, pan and compressor yours to add (and
the analogue out as clean as the kit); or **DEALT**, REC deals each personality's own sends for the snare, perc and
hats (BRAINDANCE varied, FLOORS dub delay and a pumping compressor, CLOUDS rooms and trails, IMPLODE a small room and
tape glue, FUTURA the snare's room and the perc's echoes, NEURO tight rooms and everything crushed together, SPLICE
next to dry, the grains and clicks echoing short), all under 50;
BRAINDANCE, FUTURA and NEURO keep the reverb light. The kick is never sent to the reverb, delay or pan; DEALT gives it some compressor (most in
FLOORS, IMPLODE, FUTURA and NEURO). Starts on DRY.

**PERC RIFF** (the fourth knob, v2.0): the perc plays a short tune instead of mostly one note. **DEALT**, REC chooses (as it starts); **OFF**, never; **TIGHT**, the root,
a note close above it and the fifth; **WALK**, up and down a note or two at a time; **LEAP**, wide jumps, up to the octave. Three to five notes, played over the perc's hits in order and round again, every other time ending
somewhere else, like a question and its answer. Because the perc usually runs on an odd length, the tune turns against
the bar. The notes are the scale's five steady ones (the root, third, fourth, fifth and seventh in a minor scale), so a riff
never rubs a semitone against the kick, and a new KEY or SCALE takes the tune with it. It's fixed in the loop: the same every
time round. On DEALT, REC deals one in some grooves (most in BRAINDANCE's Autechre grooves and CLOUDS, least in FUTURA and
NEURO), only on engines with a note.

Turning the knob changes the groove playing at once, and it stays where you leave it (v2.1): on WALK, every new groove
walks; on OFF, none has a tune; back on DEALT, the groove goes back to what REC dealt it and REC chooses again. It's kept
when you switch off. A saved groove, and a locked perc, keep the riff they have, whatever the knob says, until you turn
it. FOLEY, BENT and SHARD have no note, so when REC deals one of those the tune can't be heard; choose another ENGINE and
it's there.

**Turning PERSONALITY leaves the groove playing alone**: it only says what REC deals next. The groove you're hearing goes
on by its own personality's rules (its patterns, its lengths, its tuning).

**The tempo while it plays is yours.** Playing, choosing a personality, REC, a saved groove and history all keep the
tempo as it is, so a set holds together. Stopped, choosing a personality sets its own tempo (BRAINDANCE 150, FLOORS
130, CLOUDS 65, IMPLODE 80, FUTURA 138, NEURO 172, SPLICE 175 BPM), REC deals at the personality's tempo, and a saved groove comes back at its own. A saved groove keeps its personality. MOOD, EVOLVE, DRIFT, MOTION and every punch-in work just the same in each.

![SCALE](img/scale.png)

**GLO four times: SCALE**: KEY · SCALE · SWING · TEMPO. KEY and SCALE put the whole kit in key, so it sits with a
bassline or After Images (with FOLLOW on, After Images' key):

- the **kick** on the key's root or its fifth (the fifth only when the scale has a plain one), deep: between B0 and
  F#1 or so (31-46 Hz) for most kicks, DUB and BOX a little higher; in CLOUDS its own softer, higher register;
- the **snare's** body and the **tonal hats** (PIXEL) on the nearest note of the scale;
- the **perc** on the scale's notes, each engine's own drift as WEIGHT changes taken out;
- the sounds with no note (the clap, brush, snap, BENT, SHARD, the noisy hats, KEYS, CLICK, FM HAT, FOLEY) as they are.

Since v2.0 this is exact in every groove REC deals: each engine's true note is worked out rather than estimated (some kicks,
and the odd snare and tom, used to land up to a semitone off), the kicks settle onto their note within about 70 ms, and
the perc's overtones stay in key as ENTROPY rises. Grooves saved before v2.0 play exactly as they did; SEL held + REC gives
one new sounds, exactly in tune.

Each part's PITCH (ENV) tweaks it from there in semitones, always landing on a note of the scale; the knob shows the
note it lands on (+0 E1). A hit's velocity or FLOW never moves the note: it follows the part's WEIGHT as set.

SWING delays the off
sixteenths (REC deals it: mostly straight). TEMPO is yours: 100 BPM at every power-on, and REC never changes it, so it
holds while you play live. A saved groove keeps its own tempo: recalled while stopped it comes back at that tempo,
and REC goes on from there (going back through history likewise); recalled while playing, it takes the tempo playing. Shown as IN
while it follows a clock.

## 13. The keys: punch-ins and randomisers

![A punch-in](img/punch.png)

**The white keys are punch-in effects** on the whole sound, while you hold them. From the bottom:

| Key | Punch-in |
|---|---|
| 1 (bottom) | HIGH-PASS, from about 350 Hz; press harder for more |
| 2 | KILL KICK |
| 3 | FILL: from the next beat, for a bar (held, for as long as you hold it): a contrast, the kick on the downbeat alone, the perc and hats busier (ACTIVITY low) or back to their core hits (ACTIVITY high) |
| 4 | GLITCH: everything as it plays, chopped: each sixteenth let through, repeated (a 16th, 32nd, 64th or triplet) or played backwards |
| 5 | REPEAT 1/8 |
| 6 | REPEAT 1/12 (triplets) |
| 7 | REPEAT 1/16 |
| 8 | REPEAT 1/32 |
| 9 | PITCH DOWN an octave |
| 10 | PITCH UP an octave |
| 11 | SWAP: four engines picked at random as you press, one for each part from that part's own engines (a kick's for the kick, and so on), every hit with its ENTROPY thrown anew; your sounds back when you let go; each press a new four |
| 12 | REVERSE: everything as it plays, backwards: each eighth (a sixteenth at slower tempos) played backwards as the next comes in (or one part only: REVERSE on FX's PUNCH-INS page) |
| 13 | SKIP: a skipping CD, hard: every 64th to sixteenth something else: a tiny slice stuck and buzzing, a jump back to an earlier hit, a gap, only now and then the music through; a crunching digital error over more than half of it (the kick in or out: SKIP on FX's REPEATS page) |
| 14 | SCRAMBLE: the bar's sixteenths played in a new order, each beat its own (two eighths from anywhere in the bar, now and then one sixteenth twice): the groove chopped and rearranged like a break, the whole kit as one; the hits made anew, so it reaches across the whole bar |
| 15 | CRUSH: five types (CRUSH TYPE, CRUSH BITS and CRUSH RATE on FX's PUNCH-INS page) |
| 16 (top) | LOW-PASS, from about 1.5 kHz, a gentle slope; strike it harder for more |

FILL plays alongside the other white keys. A fill is a contrast, a simple change of the groove, not a roll: the
kick steps out (only the bar's downbeat, if the fill reaches one) and the snare plays a slight variation of its own.
With ACTIVITY low, the perc and hats get busier: their whole patterns, ghosts included, and where a pattern is sparse some sixteenths of their own (a light run on the hats, a 3-3-2 on the perc), never rolled or speeding up; with ACTIVITY high, they drop back to their core hits, a breakdown; in between, each fill goes one way or the
other at random. Then the groove comes back as it was. Each fill is a different variation. A fill also opens the
snare's, perc's and hats' reverb and delay a little (only where they're sent), the echoes carrying over the bar line,
then settling back.

None of them goes silent if you press between the hits. The repeats loop one piece of sound and hold it: if the slice
you pressed on has no hit in it, they take the nearest one before it on the same grid that has, or listen on to the
next slice with a hit (so they stay in time). GLITCH, SKIP and REVERSE work like CRUSH: on everything as it plays, the
beat going on through them, so MOOD and everything else still change what you hear. SKIP's stuck slices and jumps skip
over silence (it plays the music through instead). SCRAMBLE and SWAP work on the hits themselves as they're played, not
on a recording: SCRAMBLE takes each sixteenth from another place in the bar, SWAP plays each hit on another engine, so
ACTIVITY, EVOLVE and the rest go on shaping them.

**On the beat.** While it plays, a punch-in waits for the next beat to start (pressed up to a sixteenth late, it starts
at once), so a loose press still lands in time, and ends the moment you let go. A quick tap let go before
its beat still plays, a sixteenth's worth. The two filters work the instant you press, and stopped, everything is
instant.

The repeats are held to the grid: however late you press, the loop starts on a line of its own grid (an eighth, a
sixteenth...) and repeats in time with the groove. GLITCH, SKIP and REVERSE keep to the grid from the beat they start on.

**Mutes.** Hold **HOME** and the bottom four white keys mute and unmute the parts: KICK, SNARE, PERC and HATS, lit
while the part plays and dark while it's muted. A muted part's new hits aren't played (no sound, no MIDI note, no
square knocked out), and what's ringing fades out in a moment, so nothing clicks. HOME's levels show MUTE under a
muted part. Mutes stay through REC and saved grooves, until you unmute or switch off. While HOME is held those four
keys only mute: their punch-ins (HIGH-PASS, KILL KICK, FILL, GLITCH) come back when you let go of HOME and the key.

**Locks.** With HOME held, the next four white keys lock and unlock the same four parts against REC (section 1). Their
punch-ins (the repeats) come back when you let go.

**Holds.** Hold **OCT-** as you press a key, or hold the key and tap OCT-, and it stays on to the end of the loop
(the kick's pattern, at least a beat away); **OCT+** the same way and it stays on for good. Either order works, for
the white keys and the black. A held key stays lit. Press it again to let it go,
or press OCT+ on its own to let every hold go.

**One white key at a time.** Only the newest white key plays: a punch-in or one of the filters (pitch up and down
would cancel, two loops would fight, and stacked effects can overload the FM-1's processor); FILL, which only changes
the pattern, plays alongside. Press a second white key while holding the first and the second takes over; let it go and the first comes back, if you're still holding it
(or it's held with OCT- or OCT+). Holding a new white key with OCT- or OCT+ lets go of the one held before. The black
keys play together, alongside it: hold or latch as many as you like (the snare's, perc's and hats' all latched, say,
with the kick left as it is). Everything fades in and out over a few milliseconds, so nothing clicks.

**The black keys are randomisers.** While you hold one, every hit of its part takes a new random value of one of its
SOUND settings, and holds it until the next hit (sample and hold). Press harder for wilder values. By the black keys'
groups, low to high:

| Keys | Randomise |
|---|---|
| the first three | KICK's TONE, WEIGHT, ENTROPY |
| the next two | SNARE's WEIGHT, ENTROPY |
| the next three | PERC's TONE, WEIGHT, ENTROPY |
| the next two | HATS' WEIGHT, ENTROPY |
| the last one | every part's TONE, WEIGHT and ENTROPY |

## 14. Saving your grooves

**SAVE** keeps the groove playing (up to 16); **ALGORITHM** steps through them. While it plays, the groove you step to
comes in at the end of the loop playing, on its bar line (the list says NEXT LOOP); stopped, at once. REC and going
back through history (HOME held + OCT- / OCT+) wait for the loop's end the same way. If you've changed a saved groove,
its name shows a star (not for the tempo: recalled while playing, a groove takes the tempo playing). EVOLVE's rewrites are part of a groove, so SAVE keeps them too.

Your settings and the groove playing are kept by themselves once you stop with **PLAY**: after a few seconds of
silence (writing to the FM-1's memory interrupts the sound, so it never does it while playing). Updates keep
everything you've saved.

## 15. Playing with After Images

Expectation Reality listens to After Images' notes: After Images sends each layer on its own channel (GROUND 1,
BODY 2, LIGHT 3, DUST 4), and Expectation Reality hears them (ARP: MIDI, LISTEN on; CHANNELS, LISTEN CH 1-4).

- the busier After Images is, the busier the drums (with LINK up)
- the kick leans into GROUND's bass notes
- the perc plays in the key GROUND is in (ARP again: CHANNELS, FOLLOW on), and now and then answers LIGHT's melody

**Connecting them.** On After Images set CLOCK OUT and NOTES OUT; on Expectation Reality CLOCK IN and LISTEN on.
Then join them one of these ways:

- **Bluetooth, straight from one to the other** (no cable, no hub): one FM-1's BT MIDI on FIND ME, the other on HOST,
  then connect from the HOST one (section 17).
- **Bluetooth, both to an iPad**: both on FIND ME, both connected in AUM, and AUM routes After Images' MIDI to
  Expectation Reality (or AUM's own clock to both).
- **USB, through a computer, an iPad (AUM) or another USB host** that routes After Images' MIDI to Expectation Reality.
- **An Ableton Move or other clock**: both FM-1s follow its clock (CLOCK IN on both) and play in time, though
  Expectation Reality won't hear After Images' notes that way.

## 16. MIDI, sync and recording

**ARP: MIDI**: CLOCK · NOTES OUT · LISTEN · CC IN.

- **CLOCK**: INT (its own tempo), IN (following another device's clock, locked to its beats and bars; its Start
  and Stop obeyed), OUT (leading: sending its clock, Start and Stop) or **THRU** (following, as IN, and passing the
  clock, Start and Stop on to USB and Bluetooth, never back where they came from). THRU links a chain: a drum machine
  or sequencer into the TRS jack, Expectation Reality following it, and After Images following Expectation Reality
  over Bluetooth.
- **NOTES OUT**: every hit sent as a MIDI note on OUT CH (channel 10 by default): kick 36, snare 38, perc its own
  note, closed hat 42, open hat 46.
- **LISTEN**: After Images' notes heard.
- **CC IN**: CC 20-23 move the macros, 24-27 the effects (REVERB SIZE, DELAY TIME, PAN AMOUNT, COMP AMOUNT), 28-31 MOTION.

**ARP again: CHANNELS**: LISTEN CH (the four channels After Images' layers come on), OUT CH, FOLLOW (the perc's key
from After Images' GROUND).

**ARP a third time: USB AUDIO**: OUTPUT · CONTROL · GAIN, as After Images has it. Plugged into a computer the FM-1 is
a stereo audio input.

- **OUTPUT**: MIX, the kit as you hear it; or CLEAN, the kit without FX's effects (no REVERB, DELAY, PAN or COMP),
  to record dry and add your own. CLEAN goes to the speaker too, so you hear what's recorded; the switch glides, so it
  never clicks. The punch-ins still play.
- **CONTROL**: MASTER (the recording follows the volume knob) or FIXED (at GAIN, whatever the volume knob says).
- **GAIN**: the level with CONTROL at FIXED; 100 is unity, never past -1 dBFS.

## 17. Bluetooth MIDI

Bluetooth MIDI, wireless: to an iPad, a phone or a computer, or straight to After Images, no cable and no hub. It's on
ARP's fourth page, **BLUETOOTH**, as After Images' own BLUETOOTH page.

- **BT MIDI** chooses what it does, and stays as you leave it from one start to the next:
  - **OFF** (the default): the radio is quiet. Turning it on from OFF may pause the sound for about a second while
    the radio starts.
  - **FIND ME**: it waits for something to connect to it: an iPad, a Mac, a Bluetooth MIDI adapter or After Images
    set to HOST. The line under the page shows its name, **FM-1** and four characters (each FM-1 its own), and
    **WAITING** or **CONNECTED**. That name is what the other end lists.
  - **HOST**: it connects to a Bluetooth MIDI device itself, such as After Images set to FIND ME. While this page is
    up it looks for devices nearby (the line says LOOKING FOR MIDI DEVICES, then CONNECTED and the name).
- **DEVICE** (HOST): turn to choose one of the devices found. After Images shows as FM-1 and four characters, the name
  on its own BLUETOOTH page.
- **CONNECT** (HOST): turn right to connect to it (WAIT, then ON), left to let it go.
- Connected either way, it works like USB: clock, start and stop and NOTES OUT go to it, and its clock and notes come
  in, as the MIDI page sets. A clock followed over Bluetooth is timed by when it was sent, so the tempo doesn't wobble
  with Bluetooth's uneven delivery. No pairing is needed.
- **One connection at a time**: as HOST to one device, or in FIND ME from one iPad, Mac or FM-1. (An iPad can hold
  several: it can have both FM-1s at once.)

**Setups**

- **To AUM on an iPad.** BT MIDI on FIND ME. In AUM open its own Bluetooth MIDI page (Settings, Bluetooth MIDI
  Devices) and tap this FM-1's name: Bluetooth MIDI devices don't appear in the iPad's own Bluetooth settings. It
  now shows in AUM's MIDI routing as a source and a destination. Send it AUM's clock with CLOCK IN, and its hits
  (NOTES OUT, channel 10) can play a drum app in AUM.
- **Both FM-1s under AUM.** Both on FIND ME, both connected the same way; AUM's clock to both, CLOCK IN on each, and
  AUM's tempo-synced effects sit in time with them. Their audio goes into the iPad through an audio interface.
- **Straight to After Images.** One on FIND ME, the other on HOST; on the HOST one choose the other under DEVICE and
  turn CONNECT right. Whichever leads sets CLOCK OUT, the other CLOCK IN (and LISTEN on here, to hear After Images'
  layers).
- **A clock on the TRS jack, passed on.** A drum machine, sequencer or MIDI interface into the TRS jack, CLOCK on
  THRU: Expectation Reality follows it and passes the clock on to After Images over Bluetooth (CLOCK IN there).
- **A Bluetooth MIDI adapter** (a WIDI Bud Pro in a MIDI interface's USB host port, say): BT MIDI on FIND ME; the
  adapter does the connecting, and its own app can keep both FM-1s in a group that reconnects at every power-on.

**If it won't connect**

- **The other end can't find it**: is BT MIDI on FIND ME, and the line WAITING? On HOST, or while connected to
  something else, it can't be found. On an iPad, look in the app's Bluetooth MIDI page, not the iPad's settings.
- **HOST finds nothing** (DEVICE says SEARCHING): is the other one on FIND ME and not already connected to an iPad or
  computer? Keep the BLUETOOTH page up: it only looks while the page is on screen.
- **The line says BLUETOOTH FAILED TO START**: turn BT MIDI to OFF and back, or power off and on.

## 18. When something's not right

- **No sound**: is it stopped (STOPPED on the screen)? Press PLAY. Are the levels at home turned up?
- **Following a clock and nothing plays**: with CLOCK IN it waits for the leader's Start. Press play on the
  leader, or set CLOCK to INT.
- **The perc sounds out of key with After Images**: set the same KEY and SCALE (GLO four times), or turn FOLLOW on.
- **It seems busy or tired, or crackles**: tap HOME at home: it shows the processor's load, any audio drops (each
  drop is a crackle) and 2 CORES or 1 CORE. It needs both of the FM-1's cores: if the second one ever stumbles it is
  stood down rather than let crash the FM-1, and stays off until you power off, so 1 CORE means drops on a busy groove.
  Beside it, why: MISREAD (it read its memory wrong, a quirk some FM-1s have, more often under load), LATE (it fell
  behind), FAULT, NO START or BARRED (stood down earlier, until power-off). Power off and on again for both cores.
  Drops climbing? Tell me what it shows, the groove and the settings.
- **At power-on**: it stays silent until it has read the volume knob, then fades in, so with the volume down nothing
  comes through.

Expectation Reality is free and open source (MPL-2.0), by TheGrizard, built on fm1-base by Charles Vestal.
