# BLG223E Homework 3: Rescue Robots

## Layout

```
sim/             the simulated world (rescue_sim.h, rescue_sim.c)   - do not change
src/rescue.h     your structures and function signatures              - do not change
src/main.c       runs one stage on a mission and prints the results   - do not change
src/check.c      Stage 1: is it a tree?                               - YOU WRITE THIS
src/map.c        Stage 2: the map                                     - YOU WRITE THIS
src/rescue1.c    Stage 3: rescue with one robot                       - YOU WRITE THIS
src/rescue2.c    Stage 4: rescue with several robots                  - YOU WRITE THIS
src/rescue3.c    Stage 5: hospitals                                   - YOU WRITE THIS
missions/        scenarios s1-s4 and check maps A-E (8x8 and 40x40)
renders_8x8/     pictures of the 8x8 maps (the 40x40 maps have none)
tests/expected/  expected output of ./rescue for the 8x8 scenarios
```

## Build and run

With make:

```
make                                        # builds ./rescue
make run CMD=check MAP=missions/check_8x8_A.txt
make check                                  # compares your output with tests/expected/
make check STAGE=map                        # only the tests of one command
make asan                                   # builds ./rescue_asan with the memory checker
```

Without make (for example on Windows):

```
gcc -std=c99 -Wall -Wextra -Isim -Isrc sim/rescue_sim.c src/check.c src/map.c src/rescue1.c src/rescue2.c src/rescue3.c src/main.c -o rescue
./rescue check missions/s1_8x8.txt
```

`./rescue <command> <mission>` runs one stage:

| Command   | Stage                 | Maps              |
|-----------|-----------------------|-------------------|
| `check`   | 1 Is it a tree?       | `check_*`         |
| `map`     | 2 The map             | `s1`-`s4`         |
| `rescue1` | 3 One robot           | `s1`, `s2`        |
| `rescue2` | 4 Several robots      | `s1`, `s2`, `s3`  |
| `rescue3` | 5 Hospitals           | `s4`              |

`map`, `rescue1`, `rescue2` and `rescue3` first run your `check_tree` and reject a
maze that is not a tree, so finish Stage 1 first. `rescue2` prints the results for
1, 2, 3 and 4 robots; `./rescue rescue2 <mission> <k>` runs it for k robots only.

`make check` only covers the 8x8 scenarios. There are no expected outputs for the
check maps and the 40x40 maps: finding out what they look like is your job.
