# Handoff: 2026-12-31 (v2.1.1)

## State
- v2.0.0, "The Story Update", is published, with its ROM. Its tag is `40585bf` on main; the web player has the same code.
  The user tests on real hardware. It needs firmware 0.43 or later (OPL2, PSG and PCM together).
- Everything planned from GenesisGammaForce (its `docs/CHANGES_FROM_MGF.md`) is in: SDK 0.46; three weapon levels and
  the difficulty modes; boss code in overlays; the new boss rules; stage 5's blizzards and stage 7's rockets; effects
  on the PSG and PCM; the story, high score tables and jukebox.
- After it, from the user's play-testing: flying into an airborne enemy kills; the tear 29 rows down is gone; Xbox
  button names; and the crash below.
- Room left: RAM 388 bytes above the 1 KB stack reserve (runs measured used about 150 bytes of that reserve). The
  overlay slot is 2377 bytes, set by boss 3; the jukebox (2342), stage 1 (2246) and the high scores (2231) are close
  behind. XRAM: about 2 KB beside the largest stage and boss, 1.3 KB beside a screen. ROM: 2.3 MB, no limit in sight.
- Tests: `tests/run.py`, 66 of them, all passing. The web build does not run them.
- Speed: no dropped frames at 8 MHz on any stage or boss, on EXPERT. At 7 MHz stage 8's waves drop one or two.

After v2.0.0: Same controls as the other games (2026-12-30, for v2.1.0; the user approved it on hardware): Start pauses, with RESUME and TITLE SCREEN; B or Esc goes back, and on the title only points at QUIT, the last line; Start goes on whatever is chosen; View and Xbox do nothing. New gun buttons: A Vulcan, B Homing, RB Spread, RT sword, LT Hyper Sword; LB (or A+B) Homing Plasma, Y (or A+RB) Wide Shot, X (or B+RB) Homing Missiles: the user's own layout. The title is a list: stage, difficulty, QUIT. TITLE SCREEN goes by the high scores if the score is one for the table. SDK 0.47. v2.1.1 (2026-12-31, tried and liked by the user): for the high score initials every direction chooses a letter, only A enters it, B or Esc goes back.

## The crash fixed last, as a warning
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
- `stash@{0}` ("stage 9 tuning") is the user's: leave it.
- `genesis-changes` (also on GitHub) and `fix-boss-overlay` (local) are merged and can go when the user says so.
- High scores are in `SAVE:megagammaforce.hi`, with the mark `MGF2`. Files from 1.x are imported, with the initials YOU.
