# MegaGammaForce: Picocomputer 6502 (RP6502) vertical shmup (llvm-mos, C)

README.md is the manual and explains how the game is made: read its "How it's made" before changing the
engine. HANDOFF.md has the current state and the backlog.

## Build / run
- `cmake --preset llvm-mos/Release`, then `cmake --build --preset llvm-mos/Release -j8` →
  `build/llvm-mos/release/MegaGammaForce/` (`.rp6502`, `.elf`, `.sym`, `rp6502-emu`). llvm-mos is in
  `~/.rp6502/llvm-mos/bin`. New source files go in `target_sources` in CMakeLists.txt.
- **The `.sav` beside the ROM is the player's own high scores.** Give every emulator run its own `--save-file`
  (`playtest.py` does); it also can't be shared by runs at the same time.
- Every push to main builds and publishes https://jasonfrowe.github.io/MegaGammaForce/MegaGammaForce/.
- Hardware and OS docs: https://picocomputer.github.io/ (`vga`, `ria`, `os`, `emu`). `src/xram.h` holds their
  snippets, copied unchanged.

## Test
- `python3 tests/run.py` (a minute, eight at a time; `--no-lag` 15 seconds): run it before every commit to the game.
  All must pass, which includes `lag_frames` 0 at 8 MHz on every stage and boss. A new feature or a fixed bug gets a
  test: `tests/<name>.txt`, whose commands are explained at the top of run.py. Look at the pictures too (`--out DIR`).
- `python3 tools/playtest.py boss|soak --stage N [--phi2 7000] [--out DIR]`, or a script of your own, for one look.
- Script commands: `run n`, `press`/`release key`, `pad 0 connect western sticks`, `pad 0 press a`, `poke sym[+off] b…`,
  `dump sym n`, `shot "f.png"`, `wav "f.wav" frames` (not with `--mute`).
- Hooks: `no_cutscenes` (poke 1 on the title, or a stage waits for its scene), `first_stage` (0-8, 9 boss rush,
  10 jukebox), `difficulty` (0 EXPERT, the heaviest), `invuln`, `pl_lives`, `sword_gauge`. To go to a boss, as
  `playtest.py`'s `boss` does, also set `next_wave` and `next_ground` to 99.
- What starts, ends or leaves a fight or a screen must survive **losing the last ship during each boss**, with the
  title's controls and music after it: `die_fighting` and `die_arriving`.

## Memory: the hard limit
- RAM: `__heap_start` (`llvm-nm` on the .elf) must stay 1 KB below 0xFF00; the link fails otherwise. Check it after
  every change. A small edit can cost hundreds of bytes: LTO inlines and chooses what goes in the zero page. Keep
  often-called functions tiny leaves, keep new work out of the big loops (`enemies_update`, `player_update`), and
  put cold variables in a `.bss.x` section, as `SLOW` does in sfx.c. `e_y` should stay in the zero page.
- Overlays (`src/overlay.ld`, `overlay_load()` in stage.c): 1-9 the bosses, S story, H high scores, J jukebox,
  B start-up. All share one address. **Never use an overlay's code, tables or function pointers unless it is the one
  loaded.** Entry points are `__attribute__((noinline))`. Their variables stay resident; string literals do too, so use
  `static const char x[]` for text that should be in the overlay.
- XRAM: a stage and its boss, or one screen's picture, share `XRAM_BANK`. Whatever overwrites it calls
  `stage_forget()`, and `stage_load()` must follow before play.
- `sfx_stop_pcm()` before a long ROM load, or a sample starves.

## Frame order (main.c)
- Straight after VSYNC: `bg_commit_scroll()`, then the sprites, then the rest. The sprites take until the display is
  about 30 lines down, so anything that scrolls goes first, or it tears. Don't write positions to XRAM from
  game logic: leave them for the commit.
- `sfx_play()` only notes a request; `sfx_update()` acts on it.

## Art, music, story
- `images/`, `music/*.vgm`, `music/fur_levels/*.fur` and `music/pcm/` are the masters: hand-made, or remastered by
  the user. The build packs them with standard-library Python (`tools/`).
- `gtools/` holds the generators. It is git-ignored, so it exists only on the user's Mac: never delete or clean it.
  **Never run `gen_art.py`, or `generate_music.py` without `--scratch`: they overwrite the remastered files.**
  `gen_sfx.py` and `gen_story.py` still make what is in the repo, but look first for hand edits.
- `story/script.txt` is the story's text and `story/jukebox.txt` the track list. Pictures: `images/story/`.
- Music is plain OPL2, on all nine channels if wanted; effects are on the PSG and PCM.

## Conventions
- Gamepad buttons go by their Xbox names in all text (A, B, X, Y, LB, RB, LT, RT, Menu). In code, C is RB and Z is LB.
- Playfield text is at most 24 columns, `src/help.txt` 71.
- `src/gen/` is generated: never edit it by hand.
- Comments say why, briefly. Commits: a subject naming the area ("Stage 9: ..."), then prose on why.
- Keep README.md, `src/help.txt` and HANDOFF.md in step with behavior. HANDOFF.md holds state and backlog, not history.
- The sister game is `../../Sega/GenesisGammaForce`. A fix to shared rules may belong there as well.
