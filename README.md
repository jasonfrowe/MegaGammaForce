# MegaGammaForce

A vertical shoot-'em-up for the [Picocomputer 6502](https://picocomputer.github.io/)
in the spirit of *Radiant Silvergun*: three weapons that combine into
seven attacks, a color chain, weapons that level up, and nine stages, each
ending in a boss you take apart piece by piece, with a story between them,
plus a boss rush mode and a jukebox.
Written in C with [llvm-mos](https://llvm-mos.org/).

<!-- rp6502
preset: llvm-mos/Release
publish: MegaGammaForce.zip
frames: 120
-->
[![MegaGammaForce](https://jasonfrowe.github.io/MegaGammaForce/MegaGammaForce/screenshot.png)](https://jasonfrowe.github.io/MegaGammaForce/MegaGammaForce/)

## How to play

### Controls

There are three guns. Hold two at once to combine them, or use the
combination's own button. The gamepad's buttons are named as on an Xbox
controller.

| Action | Keyboard | Gamepad |
|---|---|---|
| Move | Arrows or WASD | D-pad or left stick |
| **Vulcan** | Z or J | A |
| **Homing** | X or K | B |
| **Spread** | C or L | RB |
| Vulcan + Homing: **Homing Plasma** | V (or Z+X) | LB (or A+B) |
| Vulcan + Spread: **Wide Shot** | Z+C | Y (or A+RB) |
| Homing + Spread: **Homing Missiles** | B (or X+C) | X (or B+RB) |
| **Radiant Sword** | Space | RT |
| **Hyper Sword** | Z+X+C | LT |
| Pause: a menu, with the title screen | Enter, P or Esc | Menu |
| Menus: choose, back | Enter, Esc | A, B |

The ship slows down while it fires, and slows further with the sword out.
Holding all three guns fires the Vulcan; on the keyboard, pressing Z+X+C
with a full gauge also unleashes the Hyper Sword.

### Weapons

From strongest to weakest:

- **Vulcan**: fast twin bolts straight ahead. The strongest weapon, if you
  aim it.
- **Spread**: a five-way fan for crowds. Medium, and best up close where
  more of the fan connects.
- **Radiant Sword**: a blade arc above the ship that cuts anything it
  touches and **absorbs pink bullets**. Blue bullets pass through it.
- **Wide Shot**: a forward bolt plus weak shots to the sides and behind.
- **Homing Missiles**: hold it and a lock-on ring grows out from the ship.
  Everything the ring sweeps over gets a reticle and, a moment later, a
  missile of its own that chases that target and no other. Two locks a
  sweep at LV1, four at LV3, then the ring starts again. Strong against bosses with many
  parts, slow against a lone target.
- **Homing**: lock-on darts from the wingtips. They never miss, so they
  hit softly.
- **Homing Plasma**: a crackling link that latches onto the nearest target
  ahead. The weakest: it does the aiming for you.
- **Hyper Sword**: every absorbed bullet charges the SWORD gauge. When it
  reads HYPER!, press the Hyper Sword button: every bullet on screen is
  cancelled for points, and for a few seconds the blade grows, a beam
  lances up the screen, and the ship cannot be hit. Filling the gauge while
  holding the sword never sets it off.

Damage per second, against the Vulcan's 45: Spread 30 (all five orbs
hitting), Sword 22, Homing Plasma 7.5, Homing 7.5. Homing Missiles do 5 per
locked target per sweep of the ring, about half a second: enough to destroy
darts, wasps and saucers in one hit. These are the LV1
numbers; the table is in `src/shots.c` and `src/player.c`.

### Weapon levels

As in Radiant Silvergun, each gun and the Radiant Sword gains experience
from what it destroys: a point or two for small fry, more for gunships,
gunboats and boss parts. The kill goes to the weapon that fired the shot.
At 100 and 300 experience the weapon goes up a level, to LV3, and
LEVEL UP! flashes in the playfield. The HUD shows the level and the
progress to the next under the weapon's name.

Most weapons fire faster with every level, about a third faster at LV3.
The sword gains more, and hits harder too. Homing Missiles lock more targets and sweep
faster. The Spread fires seven orbs at LV3, but its rate only climbs a
little. The Vulcan, already the strongest, gains experience at half the
rate and speeds up least, so the weaker weapons are the ones worth using to
level up. Levels carry over between stages and reset with a new game.

The bigger enemies (turrets, drones, tanks, gunboats, trains and gunships)
toughen to match: a quarter more armor once you have finished three stages,
and half more after six, counted from wherever the game began.

### Difficulty

It is the title screen's second line: left and right change it. Each keeps its
own high scores.

- **NORMAL**, the default: about half of EXPERT's bullets.
- **EXPERT**: everything fires.
- **TEDDY BEAR**: NORMAL's bullets, five ships instead of three, and
  armor. Each ship takes one hit before it is lost, and is blue while it
  still can.

### The chain

Enemies come in red, blue and yellow (gray ones don't count). Destroy
three of the **same color in a row** to complete a set: the chain goes up
and pays 100, 200, 500, 750, 1,000 … up 250 a step to 10,000 points. Each further kill of that
same color pays again, one step higher. Switching color starts a new set:
if the run you left was complete, the chain carries on once you get three
of the new color; if you switch in the middle of a set, the chain breaks.

    red red red    -> bonus x1
    red            -> bonus x2
    blue blue blue -> bonus x3
    red blue ...   -> broken: the lone red was an unfinished set

The three pips under CHAIN show the current run. Losing a ship loses the
chain, and the Hyper Sword charge with it.

Flying into an enemy in the air destroys the ship. Turrets, tanks, boats and
trains are below you and can be flown over.

Extra lives (EXTEND!) come at 50,000 and 100,000 points, then every 100,000 after that, up to seven ships.

### The story

Captain Maya Kestrel flies the GF-01, and Dr. Nathan Thorne is on the radio. A
scene plays before each stage, and another once GAMMA PRIME is gone. A gun or
the sword finishes the page, then turns it; Start skips the scene. The boss
rush has none, nor has a stage 9 you have to play again.

### High scores

Each difficulty and the boss rush has a table of the five best, saved with
three initials: any direction chooses a letter (up and right forward, down and
left back), A (Z on the keyboard) enters it, and B (Esc) goes back one. They show
after a game, and on the title when nobody plays. A high score saved by an
older version is kept, as YOU.

### The stages

| Stage | Where | What's new | Boss |
|---|---|---|---|
| 1 | **Sky Fortress**, a fortress deck over the sea | Ground turrets | GAMMA CORE |
| 2 | **Neon Spires**, a city at night | Tall towers to dodge (flying into one is fatal), tanks on the roads, wasps | SPIRE WARDEN |
| 3 | **Iron Tide**, open ocean and jungle islands | Gunboats, island bunkers | Battleship LEVIATHAN |
| 4 | **Scorched Sands**, desert dunes, plateaus and oases | Armoured trains on a railway, a sandstorm drifting over | DUNE WYRM |
| 5 | **Frozen Strait**, pack ice and open leads | Icebergs to dodge, icebreakers in the water, snow tanks on plowed roads; two blizzards, whose wind pushes the ship | GLACIER CRAWLER |
| 6 | **Ascent**, climbing out of the atmosphere | The ocean darkens below, the Earth's glowing limb passes under you into black space; satellites to dodge | HALO STATION |
| 7 | **Sea of Tranquility**, the Moon | Craters, lunar bases with domes and landing pads, rovers on the roads; rockets from behind the ship; open sky | MASS DRIVER |
| 8 | **Deep Field**, open space | Two starfields at two depths and a nebula; drifts of asteroids to dodge and hide behind | HIVE MOTHERSHIP |
| 9 | **Corona**, over the surface of the Sun | A boiling surface and sunspots; solar flares that erupt in turn | GAMMA PRIME |

The title screen is a menu: up and down choose a line, and left and right
change it. A (Z or Enter on the keyboard) or Menu goes on.

- **The stage** a game starts on. Past stage 9 comes the **BOSS RUSH**: all
  nine bosses in order, each over its own stage, with the results between them
  and no waves. It keeps its own high scores (RUSH HI). After it comes the
  **JUKEBOX**: all 24 tracks, with a meter for each voice. There, left and right
  change the track, A (Z) plays or stops it, and B (Esc) goes back.
- **The difficulty**.
- **QUIT**, if a launcher, such as the
  [Arcade](https://github.com/jasonfrowe/RP6502_Arcade), started the game. B (Esc)
  goes to this line, but doesn't leave the game by itself.

Menu (Enter, P or Esc) pauses. Up and down choose **RESUME** or **TITLE
SCREEN**, and A (Z or Enter) confirms; a score good enough for the high scores still
gets its initials on the way to the title. Menu or B (Esc) goes on with the
game, whichever is chosen.

Score, lives and the chain carry from one stage to the next. Clearing
the last stage ends the game, once GAMMA PRIME is destroyed.

Stage 2's towers, stage 5's icebergs, stage 6's satellites and stage 8's asteroids stand as high as you fly. Flying into one is fatal, and
they stop your Vulcan, Spread, Homing darts and the Wide Shot's rear shots,
and every enemy bullet too, so they make cover as well as walls. Homing
Missiles and Homing Plasma reach over them, and so do the swords.

Stage 9's solar flares are another kind of hazard. They lie on the
surface as dark filaments, flicker faster and faster in warning, then
erupt for a moment, and flying through one then is fatal. They come in
two sets that take turns. Shots, bullets and enemies pass through them.

Stage 5's blizzards blow over two stretches of the stage. The wind pushes the
ship to the left, twice as hard in gusts, when the ice turns paler too and
what stands on it is harder to see.

Stage 7's bases fire rockets up the screen from behind you, at where the ship
is. One shows its nose at the bottom of the screen for most of a second,
blinking and hissing, then shoots up. Touching it is fatal, and shots stop on
it. They go on through the boss fight, less often.

Enemy waves are laid out clear of them, and enemies that hold station while
the sky slides under them or turn on you steer around obstacles: each stage
file carries a mask per sky row of which 16-pixel columns are clear, and an
enemy with something solid ahead picks the nearest clear place across and
banks toward it, easing in and out, its weave narrowed until it is past.

### The bosses

Every boss is built from parts, each with its own armor. Shooting a part
off raises the DESTROY percentage; destroying the core ends the fight.
Strip everything else first for **100% destruction** and a perfect bonus.
Every hit on a boss scores 20 points a point of damage. Destroying one
plays the victory music over the results.
Absorb pink bullets with the sword to charge the Hyper Sword.

- **Shut cores**: some cores stay shut until the parts that guard them
  fall. The panel says SHUT; shots stop on it, and nothing homes on it.
- **Contact**: flying into an airborne boss destroys the ship. LEVIATHAN
  and the GLACIER CRAWLER are below you and can be flown over.
- **Reinforcements**: with its core under half, a boss calls in up to four
  waves of fighters.
- After four minutes, the boss escapes. If GAMMA PRIME does, you play its
  stage again.

- **GAMMA CORE**: the core, two wings with two turrets each,
  and a belly cannon that lobs big pink orbs. The part nearest you flashes,
  then fires a quick burst, and every so often the whole ship swoops at you.
- **SPIRE WARDEN**: three pods orbit the core, faster as they
  fall, and its core is shut until all three are gone. A twin cannon sweeps
  needles across the screen. Two turrets sit behind the core, out of reach
  of most guns: use the sword, up close.
- **LEVIATHAN**: a battleship longer than the screen, sailing
  bow first. Six deck turrets, two main guns, a bridge, and two missile
  bays that open to launch fighters. Its core, the reactor, is at the
  stern, so it has to sail past before you can finish it. Destroyed parts
  leave craters in the deck.
- **DUNE WYRM**: a sandworm whose head winds a figure of
  eight, down to the bottom of the screen, with nine armoured segments and
  a tail trailing its path. Every segment can be shot off, but after three,
  six and nine parts it gives chase. The head is the core.
- **GLACIER CRAWLER**: a tracked fortress grinding up the
  ice at you. Twin guns, four turrets, two hatches that launch fighters,
  and an ice drill at the front that sprays pink. The cryo reactor at the
  rear is the core, and wakes up once the drill is gone or late in the
  fight. A blizzard blows up with it, or once the core is under half.
- **HALO STATION**: an orbital ring station. Six turrets on
  the ring, four gun satellites orbiting outside it (faster as they fall),
  and the core in the hub, shut until all four are down. It calls in a
  gunship.
- **MASS DRIVER**: a hovering gun platform built round a
  rail cannon. Every few seconds its muzzle glows and fires a burst of fast
  slugs straight down, so get out from under it. Capacitor pods spray pink,
  turrets and hatches cover the rest. The breech is the core, and sprays
  at you once the muzzle is gone.
- **GAMMA PRIME**: the Gamma Core's true form, a sunburst fortress of gold
  plate that dives at you. Its core is sealed, and only the Hyper Sword can
  break the two nodes at its top. The first opens the core; at half its
  health it seals again and its three prisms grow back, until the second
  node goes. Ring cannons, prisms and a beam emitter throw plenty of pink
  to charge the sword.
- **HIVE MOTHERSHIP**: an alien ship grown, not built, its
  honeycomb carapace pulsing with veins. Two spore pods launch saucers,
  two mandibles spray pink, four turrets cover the rest. The great eye is
  the core, shut until a mandible falls. Then it glares before each ring
  of blue orbs, and needles come from the maw.

## Building

You need the [RP6502 SDK](https://picocomputer.github.io/sdk.html) tools
(CMake 3.21+, Python 3, [llvm-mos](https://llvm-mos.org/)). The build uses
only Python's standard library to pack the static PNG and binary assets into
the ROM:

```sh
cmake --preset llvm-mos/Release
cmake --build --preset llvm-mos/Release
cd build/llvm-mos/release/MegaGammaForce
./rp6502-emu MegaGammaForce.rp6502
```

## How it's made

### Screen layout

The 320x240 canvas uses all three planes:

| Plane | Fill layer | Sprite layer |
|---|---|---|
| 0 | Mode 2 ground map, 16x16 4bpp tiles | Ground units: turrets, tanks, gunboats (8, 12 or 16 by stage) |
| 1 | Mode 2 sky layer: stage 2's towers and clouds, stage 3's clouds, then the battleship's hull | Everything airborne: boss, enemies, shots, ship, sword, explosions, bullets (Mode 5 custom, 4bpp) |
| 2 | Mode 1 text HUD | HUD graphics: big score digits, weapon icon, chain gems, lives ship, Hyper sign, boss portrait, stage banner |

The playfield is 192 pixels wide, close to an arcade's vertical screen.
The HUD's two side panels are opaque, so they also hide sprites leaving
the playfield. The whole stage map lives in XRAM, so scrolling is one
16-bit write a frame. Its top holds two copies of the same stretch of sea
for the boss fight to scroll over forever. The sky layer scrolls 1.5
times as fast, for parallax, and stops at its empty top before the boss
arrives. A stage can also fade part of the ground's palette toward black
as it scrolls: stage 6 darkens its ocean and clouds as you climb, while
the Earth's limb and the stars keep their light. Fill layers cost no sprite time, which is why the battleship's
hull is a tile map that the game moves around, with its guns as sprites
on top. Stage 5's crawler, stage 6's station, stage 7's mass driver, stage 8's mothership and stage 9's GAMMA PRIME are built the same way,
but from tables alone:
a scripted boss can name a `hull_t` (its map, tiles and each part's
socket), and the boss engine shows and moves the layer and writes craters
for it. The boss file is reloaded whenever a stage starts, so the craters
from the last attempt are gone.

XRAM holds what every stage shares (the ship, weapons, enemies, effects,
sound effects, HUD) and, after it, about 34 KB for the current stage, in
two parts. `ROM:stage<N>.bin` holds the stage's script (its air waves and
ground units), ground and sky tiles and maps, its palettes and any art
only it uses (stage 4's trains, stage 5's snow, stage 7's rockets, GAMMA PRIME's nodes); it loads into `XRAM_BANK`.
`ROM:boss<N>.bin` holds the boss's art and palettes and loads into
`XRAM_BOSS`. The HUD blacks out the
playfield while they load. The title uses stage 1's files, which also
hold the logo. The build checks that the largest stage and boss fit.

Bosses 1-3 are code (`boss1.c`-`boss3.c`). Later ones are data: a
`motion_t` (entry, hover, parts that orbit, parts that trail the head like a
snake's body) and a table of `pattern_t` attacks (aimed fans, downward
fans, rings, spirals, launched enemies, each from a part, on a period,
always or once the core is angry or another part is gone), run by
`boss.c`. DUNE WYRM and GAMMA PRIME add a `fight()` of their own to that. That costs a few hundred bytes a boss instead of a few KB,
which matters: the program and its data live in the 6502's 64 KB too.

Only one boss's code and tables are in RAM at a time. Each `boss<N>.c` is
an overlay: `src/overlay.ld` links them all at the same address, after the
rest of the program, and the build cuts them out as `ROM:code<N>.bin`.
`boss_bank_load()` loads one over the last, along with the boss's art. The
slot is as big as the largest (boss 3, about 2.4 KB). The story
(`cutscene.c`), the high scores (`hiscore.c`) and the jukebox (`jukebox.c`) are
overlays too, S, H and J, and B loads the high scores at the start. Together
they save about 17 KB. An overlay also holds what only its stage needs: `weather.c` is in
stage 5's and `rockets.c` in stage 7's, and are called only on those stages.
Other code may reach into a `boss<N>.c` only through its `boss_def_t`, once it
is loaded. Variables stay resident.

Those three screens share `src/screen.c`. Each has a picture, a 256-color
Mode 3 bitmap on plane 0, 320 wide and up to 104 tall, which loads over the
stage and boss in XRAM, 4 KB a frame so that the music keeps playing. A fade
is eight palettes from the ROM, worked out by the build. The stage loads again
afterwards.

The boss engine spreads its work out: it fires one volley a frame, so
patterns that come due together go off on successive frames, and each
turret turns toward the ship every fourth frame. Whether the ship touches
an airborne boss is read from the art itself in XRAM, two pixels a frame
for the hull and for each part near enough.

Every sprite list is mirrored in RAM and copied to XRAM once a frame,
right after VSYNC. Bullets and shots keep 8.8 fixed point positions in a
"bullet space" where the visible playfield fits in a byte, so collision
tests are byte compares. `src/xram.h` is the whole XRAM map.

### Graphics and audio assets

The build packs static graphics and audio assets directly from `images/` and
`music/`:

| Tool | Role in the build / workflow |
|---|---|
| `tools/png2bin.py` | Run by the build: converts indexed 16-color PNG sprite and tile sheets (`images/*.png`) into 4bpp VGA data |
| `tools/mkbank.py` | Run by the build: packs `images/stage<N>/{stage,boss}.json` and their PNGs/binaries into `ROM:stage<N>.bin` and `ROM:boss<N>.bin` |
| `tools/mkstory.py` | Run by the build: packs each scene of `story/script.txt` with its pictures from `images/story/` into `ROM:scene<N>.bin`, and the high scores' and jukebox's screens |
| `tools/mkpcm.py` | Run by the build: packs the sampled sound effects, `music/pcm/*.wav`, into `ROM:pcm.bin` |
| `tools/export_vgm.py` | Exports hand-edited Furnace projects (`music/fur_levels/*.fur`) to `music/*.vgm` with Furnace's headless exporter |

The PNG sheets in `images/*.png` and `images/stage<N>/*.png` are indexed
16-color images with frames side by side, so they open directly in Aseprite.
Edit and save one, rebuild, and your change is in the game; a sheet must
keep its frame size and frame count.

The story's text is `story/script.txt`; its header explains it, and the build
says if a page is too long. Its pictures are 256-color PNGs, and
`images/story/anims.json` says how some of their colors move. The jukebox's
track list is `story/jukebox.txt`.

The OPL2 music tracks in `music/*.vgm` are streamed from the ROM while
playing.

Sound effects play on the PSG, from streams in XRAM (`music/sfx.bin`), and the
big moments are samples on the PCM device: the Hyper Sword, losing the ship, a
big explosion, and a boss going up. The PSG's eight channels are four pairs, for
guns, chimes, enemies and explosions, so they don't cut each other off. The
samples stream from the ROM through 1 KB of XRAM (`src/sfx.c`). To change one,
replace its WAV in `music/pcm/` (22050 Hz, mono, 16-bit, up to 2.9 seconds)
and rebuild. The WAVs in `music/sfx/` are only for listening to the PSG
effects; the game doesn't use them. The OPL2, the PSG and PCM together need
firmware 0.43 or later.

Editable [Furnace](https://github.com/tildearrow/furnace) tracker projects
live in `music/fur_levels/*.fur`, one per track (`Stage1.fur` becomes
`music/Stage1.vgm`). To remaster a track in Furnace and export to VGM:

```sh
python3 tools/export_vgm.py              # export every .fur
python3 tools/export_vgm.py Boss Title   # or just these
cmake --build --preset llvm-mos/Release
```

Exported VGMs must be plain OPL2 (YM3812) on its nine channels. The
tracks so far use 1-7: 8 and 9 used to be for sound effects, and are free.

### Testing in the emulator

`tools/playtest.py` runs emulator scripts against the build, with the
emulator the build puts beside the ROM. Scripts name the game's variables
directly (`poke first_stage 2`). `boss` warps to the boss and fights it
invulnerable; `soak` plays the stage holding fire. Both print
`lag_frames`, on EXPERT, the count of frames where the game logic overran, which
stays at 0. `--stage N` picks the stage (scripts of your own can poke
`first_stage` on the title screen, and `no_cutscenes` to go straight into the
stage), and `--phi2` slows the 6502 to
measure headroom: at 7 MHz no stage drops more than two frames. A run has a save file
of its own, so your high scores are safe.

```sh
python3 tools/playtest.py boss --stage 3 --out /tmp
```

`tests/run.py` runs all the tests, eight at a time, in about a minute: the
story, the high scores and their save file, the jukebox, the gamepad, flying
into enemies, losing the last ship to each boss, and dropped frames on every
stage and boss. The top of the file explains how a test is written.

```sh
python3 tests/run.py            # everything
python3 tests/run.py --no-lag   # without the dropped frames, in 15 seconds
```
