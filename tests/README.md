# Tests

`build-reference.sh` compiles the same Rogue source against the real ncurses library: the terminal game.
Everything here compares against that. Linux, Python 3 and a C compiler are needed; the shim that feeds
keys to the terminal game uses LD_PRELOAD.

* `fidelity.py CORE REFERENCE SHIM --seeds 1-80` a bot plays our core; the same keys go to the terminal
  game; every 80x24 screen at every keypress must match, characters, highlighting and cursor.
  `--wizard` does the same with debug builds, to reach the deep levels quickly.
* `saves.py` saves in the middle of a game, restores in both programs and compares again.
* `journal.py GAME REFERENCE SHIM` drives the finished first-person game through its own controls in both
  modes, then replays the keys it recorded into the terminal game and compares the last screen.
* `screens.py GAME` opens every dialog and page in both modes, presses Space and checks where that leads (needs a display).
* `rock.py CORE ROCK` plays games and counts squares the first-person view shows as rock that are open ground.
  Build ROCK with `gcc -std=gnu99 -Ithird_party/raylib/src -Isrc -Icore -o rock tests/rock.c -lm`. An occasional
  "later found open" is a secret passage.

Two things these tests turned up about the 1985 code, both the same in the terminal game:

* A restored save does not always carry on exactly as the unsaved game would have. "Save and keep
  playing" therefore copies the running game instead of saving and loading.
* The level builder can loop forever on rare dungeons (seed 44 in debug play). The first-person game
  keeps a quiet copy before every staircase and steps back to it if that happens.
