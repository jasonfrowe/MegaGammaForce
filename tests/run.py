#!/usr/bin/env python3
"""Run the tests: emulator scripts that check the game's variables.

  python3 tests/run.py                 everything, eight at a time, in about a minute
  python3 tests/run.py die_fighting    some of them; --list names them all
  python3 tests/run.py --no-lag        without playing every stage and boss for dropped frames
  python3 tests/run.py --rom FILE      another build's ROM, with its .sym and emulator beside it

A test is tests/<name>.txt, an emulator script with a few commands more:

  tap KEY             press it, two frames, and let go; pad:a is the gamepad's A
  expect NAME B...    the variable's bytes must be these
  expect exit 0       the program must have ended (the emulator's own)
  moves NAME N F      its N bytes must change within F frames
  repeat N ... end    the lines between, N times
  goto_boss           to the end of the stage, its waves done
  alive N             N x 30 frames in which the ship can't be lost

and, at the top: "stages A-B" runs it once for each, {stage} being the stage
from 0 and {number} from 1; "save FILE" starts it with a copy of that save file.
{out} is the folder for screenshots, {rom} the ROM. Each run has a save file of its
own. The lag tests are playtest.py's boss and soak, on every stage.
"""

import argparse
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "tools"))
import playtest  # noqa: E402

MACROS = {
    "goto_boss": ["poke view_top 0x40 0x01", "poke bg_distance 0x00 0x0B", "poke next_wave 99", "poke next_ground 99",
                  "poke sky_top 0 0"],
}
ALIVE = ["poke invuln 200", "poke pl_lives 3", "run 30"]


def expand(lines):
    out, stack = [], []
    for ln in lines:
        ln = ln.strip()
        word, _, rest = ln.partition(" ")
        if not ln or ln.startswith("#"):
            continue
        if word == "repeat":
            stack.append((out, int(rest)))
            out = []
        elif word == "end":
            body, (out, n) = out, stack.pop()
            out += body * n
        elif word == "tap":
            down, up = (f"pad 0 {w} {rest[4:]}" if rest.startswith("pad:") else f"{w} {rest}" for w in ("press", "release"))
            out += [down, "run 2", up, "run 2"]
        elif word == "alive":
            out += ALIVE * int(rest)
        else:
            out += MACROS.get(ln, [ln])
    return out


def compile_script(text):
    """The emulator's script, and what each of its dumps should show."""
    script, checks = [], []
    for ln in expand(text.splitlines()):
        word, *rest = ln.split()
        if word == "expect" and rest[0] != "exit":
            want = [int(b, 0) for b in rest[1:]]
            script.append(f"dump {rest[0]} {len(want)}")
            checks.append((rest[0], want))
        elif word == "moves":
            script += [f"dump {rest[0]} {rest[1]}", f"run {rest[2]}", f"dump {rest[0]} {rest[1]}"]
            checks += [(rest[0], None), (rest[0], "moved")]
        elif word == "dump":
            script.append(ln)
            checks.append((rest[0], None))
        else:
            script.append(ln)
    return "\n".join(script) + "\n", checks


def load(path):
    text = path.read_text()
    save = re.search(r"^save (\S+)$", text, re.M)
    stages = re.search(r"^stages (\d)-(\d)$", text, re.M)
    text = re.sub(r"^(save|stages) .*$", "", text, flags=re.M)
    save = HERE / save[1] if save else None
    if not stages:
        return [(path.stem, text, save)]
    return [(f"{path.stem} {n}", text.replace("{stage}", str(n - 1)).replace("{number}", str(n)), save)
            for n in range(int(stages[1]), int(stages[2]) + 1)]


def lag_tests():
    return [(f"lag {kind} {n}", re.sub(r"dump lag_frames 2", "expect lag_frames 0 0", playtest.BUILTIN[kind]).replace(
        "{stage}", str(n - 1)), None) for kind in ("boss", "soak") for n in range(1, 10)]


def run(test, rom, out):
    name, text, save = test
    out = out / name.replace(" ", "_")
    out.mkdir(parents=True, exist_ok=True)
    script, checks = compile_script(text.replace("{out}", str(out)).replace("{rom}", str(rom)))
    (out / "script.txt").write_text(script)
    sav = out / "test.sav"
    sav.unlink(missing_ok=True)  # an earlier run's, in the same --out
    if save:
        shutil.copyfile(save, sav)
    try:
        r = subprocess.run([str(rom.parent / playtest.EMU.name), str(rom), "--memseed", "3", "--mute", "--save-file", str(sav),
                            "--script", str(out / "script.txt")], capture_output=True, text=True, timeout=150)
    except subprocess.TimeoutExpired:
        return name, ["timed out"]
    got = [[int(b, 16) for b in ln.split()] for ln in r.stdout.splitlines() if re.fullmatch(r"([0-9A-F]{2} ?)+", ln.strip())]
    bad = [] if r.returncode == 0 else [r.stderr.strip().split("\n")[0] or f"the emulator returned {r.returncode}"]
    if not bad and len(got) != len(checks):
        bad.append(f"{len(checks)} checks, but {len(got)} answers")
    for i, ((var, want), have) in enumerate(zip(checks, got)):
        if want == "moved":
            if have == got[i - 1]:
                bad.append(f"check {i + 1}: {var} stands still")
        elif want is not None and have != want:
            show = [" ".join(f"{b:02X}" for b in x) for x in (have, want)]
            bad.append(f"check {i + 1}: {var} is {show[0]}, not {show[1]}")
    return name, bad


def main():
    ap = argparse.ArgumentParser(description="Run the tests.")
    ap.add_argument("names", nargs="*", help="tests to run, by name (default: all)")
    ap.add_argument("--rom", type=Path, default=playtest.ROM)
    ap.add_argument("--out", type=Path, help="folder for scripts and screenshots (default: a new temporary one)")
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--no-lag", action="store_true")
    ap.add_argument("--list", action="store_true")
    args = ap.parse_args()
    tests = [t for p in sorted(HERE.glob("*.txt")) for t in load(p)] + ([] if args.no_lag else lag_tests())
    if args.names:
        tests = [t for t in tests if t[0] in args.names or t[0].split()[0] in args.names]
    if args.list:
        print("\n".join(t[0] for t in tests))
        return
    if not tests:
        sys.exit("no such test: see --list")
    if not args.rom.exists():
        sys.exit(f"{args.rom} is missing: build the llvm-mos/Release preset first")
    out = (args.out or Path(tempfile.mkdtemp(prefix="mgf-tests-"))).resolve()
    failed = 0
    with ThreadPoolExecutor(args.jobs) as pool:
        for name, bad in pool.map(lambda t: run(t, args.rom.resolve(), out), tests):
            print(f"{'FAIL' if bad else 'ok  '} {name}", *(f"       {b}" for b in bad[:4]), sep="\n", flush=True)
            failed += bool(bad)
    print(f"{len(tests) - failed} of {len(tests)} pass. Scripts and pictures: {out}")
    sys.exit(failed != 0)


if __name__ == "__main__":
    main()
