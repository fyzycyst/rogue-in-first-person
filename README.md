# Rogue in First Person

The real Rogue 5.4.5, seen from inside. The dungeon, the fights and the deaths are worked out by the
original C source, unmodified. A new front end draws what a terminal would have shown, as a place you
stand in, with each monster built from its own letter.

## Running it on a Mac (Apple Silicon, macOS 11 or later)

1. Download `Rogue-in-First-Person-1.1-Mac.zip` from the
   [Releases page](https://github.com/fyzycyst/rogue-in-first-person/releases), unzip it, and put the app
   wherever you like.
2. Double-click it. The app is signed and notarized by Apple, so at most macOS asks once whether you want to
   open something downloaded from the internet.

Nothing is installed. Saves, scores and settings live in
`~/Library/Application Support/RogueFirstPerson`. To remove the game, delete the app and that folder.

Only load saves you made yourself. The save reader is the original 1980s code and does not guard against a
file made to do harm.

### Or build it on the Mac

It needs only Apple's Command Line Tools (`xcode-select --install`), no other downloads:

    cd rogue-in-first-person
    make app
    open "build/Rogue in First Person.app"

An app you build yourself is not stopped by Gatekeeper.

To make a copy to give to others, sign it with your own Developer ID, then notarize it with Apple's `notarytool`:

    make release SIGN_ID="Developer ID Application: Your Name (TEAMID)"

## Playing

**Standard**: mouse to look, WASD or arrows to step (steps snap to the eight directions), Shift to run,
left click to step or strike, right click to fight until someone drops, Space to search, Enter for stairs,
Tab for the map, F1 for the keys, F2 for the small map, F5 to save and keep playing, Esc for the menu.
Every original Rogue key works too. The letters that WASD covers are on Option (Option+S searches,
Option+D drops, and so on), and X, V and G wield, wear and drop.

**Hardcore Rogue**: the original keys only, --More-- and all. Up and Down step, Left and Right turn.
Saving ends the session, loading uses up the save, death is final.

The mode is chosen when a game starts and stays for that session. You may choose again when you load a save.
A score from a game that went back to a kept save has a `*` after it.

Space closes any list, page or menu, as Esc does. The exceptions: where you are typing a name, a space is a
space; on the Monsters screen it sets off the attack. In Hardcore, Rogue's own option page keeps Rogue's own
way out, Esc and then Space.

## Changes in 1.1 (December 31, 2026)

* Options in Standard: no key closed the page, and none changed anything on it. Now the current line is lit,
  T and F (or O, S, C, or typing) change it, the arrows move, and Space closes.
* Space closes every other list, page and menu too. The map, the pause menu, the settings, the item lists,
  the top ten, the credits, Continue and the last screen used to ignore it.
* Doorways no longer show rock where the way on has not been seen yet, or where a dark room lies behind.
* Pack lists read properly in Standard with Rogue's "overwrite" inventory style.
* The rules program is the same as in 1.0, so saves from 1.0 load.

## What is done, and what is not (January 1, 2027)

Done and checked on Linux: the unchanged rules (over 500,000 screens compared with the terminal game),
both modes and their displays, saves, autosave, going back after a death, the top ten with its `*`, the
keymap, the map, all 26 monsters, the items, the hand, blindness, floating, confusion and hallucination,
winning and dying, and stepping back when the original level builder gets stuck.

Confirmed on an Apple Silicon Mac on January 1, 2027: `make app` builds the game with no changes to the source,
and the game opens, has sound and loads a save. The signed app works too, and Apple has notarized it. Full
screen, speed and each sound have not been reported on one by one, and older versions of macOS have not been tried.

`tests/screens.py` can report a few wrong screens on a Mac, mostly the pause menu. It presses Esc before the new
game has answered; given a slightly longer wait, the pause menu opened every time.

Different from the design brief:

* The monsters were sculpted in code (tools/creatures.c), not by hand in Blender. They move as a few rigid
  parts (jaw, arms, head, tail, eyes) that also bend and squash. They have no skeletons.
* The phantom shows only when you can see invisible things. A shimmer the rest of the time would tell you
  something the terminal game does not.
* A restored game does not always carry on exactly as if it had never been saved. That is how 5.4.5 behaves.
* Text is drawn at normal resolution, so it may look a little soft on a Retina screen.

## How it fits together

    core/rogue54/   Rogue 5.4.5, untouched (checksums in core/rogue54.sha256)
    core/term/      a stand-in for the curses library: keeps the 80x24 screen in memory
    core/observer.c the outer shell: feeds keys in, sends the screen and status out
    src/            the front end (raylib): dungeon, monsters, displays, saves, sound
    tools/          sculpt.c + creatures.c make assets/models.bin; glyphs.py reads the letter shapes
    tests/          proof that the rules are unchanged; see tests/README.md

`rogue-core` runs as a separate small program. One key goes in, a copy of the screen comes back. The view
is built only from that screen, so it cannot show anything a terminal player would not see.

## Where the parts came from

* Rogue: https://github.com/BenjiWiebe/rogue, commit fbaf8978f59fe41db1d429ba1549313309cd32c4
  (Rogue Forge 5.4.5 with Fedora's fixes). Copyright Michael Toy, Ken Arnold and Glenn Wichman;
  parts by Nicholas J. Kisseberth and David Burren. BSD-style license.
* raylib 6.0, Ramon Santamaria and contributors, zlib license.
* VT323 by Peter Hull (SIL Open Font License); Glass TTY VT220 by Viacheslav Slavinsky (public domain).

All the notices are in `licenses/` and inside the app.

## License

Everything written for this project (the front end, the stand-in terminal, the tools and the tests) is under the
MIT license, in `LICENSE`. Rogue, raylib and the fonts keep their own licenses, listed above.
