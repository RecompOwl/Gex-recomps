#!/usr/bin/env python3
"""Plays all levels with generated input, without window and sound, and compares every tick with an earlier version.

    python tests/play_levels.py build/gex "Gex.iso"

checks the recordings against tests/checksums.txt. All systems, compilers and processors have the same checksums. After a
change that is meant to change the game, look at the differences to the program from before the change

    python tests/play_levels.py build/gex "Gex.iso" --against old/gex

and then write the new checksums with --update.

A build with -DGEX_SANITIZE=ON also finds memory errors and undefined behaviour this way: every crash and every message of
it counts as an error.

With --look-ahead the option "60fps rendering" is on. The checksums stay the same: the secret ticks must not change
the game.

With seed 0 the recording begins with the loading screen of the level, if it has one, and nobody touches the pad.
"""
import argparse
import concurrent.futures
import hashlib
import os
import subprocess
import sys
import tempfile

NUM_LEVELS = 144
CHECKSUMS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "checksums.txt")


def record(program, disc, level, seed, ticks, timeout):
    """Returns the lines of the recording and the error, if there was one"""
    handle, name = tempfile.mkstemp(suffix=".txt")
    os.close(handle)
    environment = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
                       GEX_TRACE="%d,%d,%d,%s" % (level, seed, ticks, name.replace("\\", "/")))
    environment.setdefault("ASAN_OPTIONS", "detect_leaks=0")
    if seed == 0:
        environment["GEX_LOAD_SCENE"] = "1"
    try:
        result = subprocess.run([program, disc], env=environment, timeout=timeout, stdout=subprocess.DEVNULL,
                                stderr=subprocess.PIPE)
        message = result.stderr.decode(errors="replace")
        error = None
        if result.returncode != 0:
            error = "exit code %d\n%s" % (result.returncode, message)
        elif "runtime error" in message:
            error = message
    except subprocess.TimeoutExpired:
        error = "no end after %d s" % timeout
    with open(name) as file:
        lines = file.read().splitlines()
    os.unlink(name)
    return lines, error


def checksum(lines):
    return hashlib.md5("\n".join(lines).encode()).hexdigest()


def read_checksums():
    checksums = {}
    with open(CHECKSUMS) as file:
        for line in file:
            if not line.startswith("#"):
                seed, level, ticks, value = line.split()
                checksums[int(seed), int(level)] = int(ticks), value
    return checksums


def write_checksums(checksums):
    with open(CHECKSUMS, "w", newline="\n") as file:
        file.write("# seed, level, recorded ticks, checksum of the recording. Written by play_levels.py --update\n")
        for (seed, level), (ticks, value) in sorted(checksums.items()):
            file.write("%d %d %d %s\n" % (seed, level, ticks, value))


def first_difference(old, new):
    for i, (a, b) in enumerate(zip(old, new)):
        if a != b:
            return "tick %d\n  old %s\n  new %s" % (i, a, b)
    return "old has %d ticks, new has %d" % (len(old), len(new))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("program")
    parser.add_argument("disc", help="image of the 3DO disc, or a folder with its files")
    parser.add_argument("--seeds", type=int, nargs="+", default=[0, 1, 2],
                        help="each gives another input (default: 0 1 2)")
    parser.add_argument("--levels", type=int, nargs="+", default=range(NUM_LEVELS))
    parser.add_argument("--ticks", type=int, default=600, help="default: 600 = 20 seconds of play")
    parser.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) // 2))
    parser.add_argument("--timeout", type=int, default=60, help="seconds for one level")
    parser.add_argument("--against", metavar="PROGRAM", help="compare with another program instead of the checksums")
    parser.add_argument("--update", action="store_true", help="write the checksums")
    parser.add_argument("--only-errors", action="store_true", help="compare nothing, look for crashes only")
    parser.add_argument("--look-ahead", action="store_true", help="with a secret tick before each tick")
    options = parser.parse_args()
    if options.look_ahead:
        os.environ["GEX_LOOK_AHEAD"] = "1"
    program = os.path.abspath(options.program)
    disc = os.path.abspath(options.disc)
    other = os.path.abspath(options.against) if options.against else None

    def play(run):
        seed, level = run
        new = record(program, disc, level, seed, options.ticks, options.timeout)
        old = record(other, disc, level, seed, options.ticks, options.timeout) if other else None
        return run, new, old

    if options.update or other or options.only_errors:
        expected = {}
    else:
        expected = read_checksums()
    runs = [(seed, level) for seed in options.seeds for level in options.levels]
    found = {}
    errors = 0
    different = 0
    unknown = 0
    with concurrent.futures.ThreadPoolExecutor(options.jobs) as pool:
        for (seed, level), (lines, error), old in pool.map(play, runs):
            name = "level %d, seed %d" % (level, seed)
            if error is not None:
                errors += 1
                print("ERROR %s: %s" % (name, error[:2000]))
                continue
            found[seed, level] = len(lines), checksum(lines)
            if other:
                if old[0] != lines:
                    different += 1
                    print("DIFFERENT %s: %s" % (name, first_difference(old[0], lines)))
            elif expected:
                if (seed, level) not in expected:
                    unknown += 1
                elif expected[seed, level] != found[seed, level]:
                    different += 1
                    print("DIFFERENT %s: %d ticks, expected %d" % (name, len(lines), expected[seed, level][0]))
    if options.update and errors == 0:
        write_checksums(found)
    print("%d recordings, %d ticks, %d errors, %d different, %d without a checksum" %
          (len(runs), sum(ticks for ticks, _ in found.values()), errors, different, unknown))
    return 1 if errors or different or unknown else 0


if __name__ == "__main__":
    sys.exit(main())
