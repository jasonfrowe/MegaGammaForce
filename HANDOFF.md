# Handoff: 2026-12-31 (v2.1.1)

## State
- v2.1.1 is published, with its ROM. Its tag is `07db061` on main; the web player has the same game.
  The user tests on real hardware. It needs firmware 0.43 or later (OPL2, PSG and PCM together). SDK 0.47.
- Everything planned from GenesisGammaForce (its `docs/CHANGES_FROM_MGF.md`) is in: three weapon levels and
  the difficulty modes; boss code in overlays; the new boss rules; stage 5's blizzards and stage 7's rockets; effects
  on the PSG and PCM; the story, high score tables and jukebox.
- Controls, the same as in the user's other games (v2.1.0's approved on hardware):
  - Guns, the user's own layout: A Vulcan, B Homing, RB Spread, RT sword, LT Hyper Sword; LB (or A+B) Homing Plasma,
    Y (or A+RB) Wide Shot, X (or B+RB) Homing Missiles.
  - Menu pauses, with RESUME and TITLE SCREEN, and goes on whatever is chosen. TITLE SCREEN goes by the high scores if
    the score is one for the table. View and Xbox do nothing.
  - The title is a list: stage, difficulty, QUIT. A chooses; B or Esc goes back, and on the title only points at QUIT.
  - High score initials: every direction chooses a letter, only a button enters it, B or Esc goes back.
    New in v2.1.1; the user tried it and likes it.
- Room left: RAM 337 bytes above the 1 KB stack reserve (runs measured used about 150 bytes of that reserve). The
  overlay slot is 2358 bytes, set by boss 3; stage 1, the high scores and the jukebox (about 2300 each) are close
  behind. XRAM: about 2 KB beside the largest stage and boss, 1.3 KB beside a screen. ROM: 2.3 MB, no limit in sight.
- Tests: `tests/run.py`, 66 of them, all passing. The web build does not run them.
- Speed: no dropped frames at 8 MHz on any stage or boss, on EXPERT. At 7 MHz only stage 8's waves drop any: two.
- Not committed, and the user's: music edits in `music/fur_levels/` (`Boss7.fur`, `Boss8.fur`, and `*_cut.fur` for
  stages 5, 7, 8, 9 and boss 5). The build uses only `music/*.vgm`.

## The crash fixed in v2.0.0, as a warning
Losing the last ship during a boss fight left the title without controls or music. The high scores' overlay had
replaced the boss's, then `boss_reset()` called the boss's `finish()` through its table. `overlay_load()` now
calls `boss_reset()` first. The tests had missed it because their game overs were never at a boss;
`tests/die_fighting.txt` now fails without the fix.

## Next
Nothing is agreed. Fix what the user or players find in v2.1.1 first. Not yet confirmed by the user in particular:
- whether flying into enemies is fair on NORMAL, above all darts and wasps diving at the ship (`BODY_W` and `BODY_H`
  in enemies.c);
- the gusts in stage 5, and how NORMAL and TEDDY BEAR feel over a whole run;
- the four story tunes. They are as generated, not mastered: Prologue, Briefing, ActBreak, Epilogue in
  `music/fur_levels/`.

## Backlog
- RAM is the first problem for any new feature. Ideas: more of main.c (title, results) into overlays; the 816 bytes of
  `waves` and `ground` in stage.c, only used in play.
- The sprite copy still ends about 30 lines down, so a fast sprite at the very top can be a frame late there. Not seen
  so far.
- `gtools/` has no backup outside the user's Mac.

## Notes
- `git push` of a few MB can fail with "the remote end hung up unexpectedly":
  `git -c http.postBuffer=157286400 push` gets past it.
- `genesis-changes`, now only on GitHub, is merged and can go when the user says so.
- High scores are in `SAVE:megagammaforce.hi`, with the mark `MGF2`. Files from 1.x are imported, with the initials YOU.
