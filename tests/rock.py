#!/usr/bin/env python3
"""Play many games and count squares drawn as rock that are open ground (see rock.c).

usage: rock.py rogue-core rock [games] [keys]
"""
import sys, subprocess, tempfile
from concurrent.futures import ProcessPoolExecutor
from rfcore import *
from bot import Bot


def one(a):
    core, rock, seed, nkeys = a
    c = Core(core, seed=seed); b = Bot(seed, .15 + .8 * (seed % 5) / 4); pend = ""; out = tempfile.TemporaryFile(); n = 0
    while n < nkeys:
        s = c.read()
        if not s: break
        for f in c.frames: out.write(bytes(f))
        out.write(bytes(s))
        if s.type == FINAL: break
        if not pend or s.wait not in (W_COMMAND, W_PROMPT): pend = b.key(s)
        k, pend = pend[0], pend[1:]; c.key(ord(k)); n += 1
    c.close(); out.seek(0)
    return [int(v) for v in subprocess.run([rock], stdin=out, capture_output=True, text=True).stdout.split()]


if __name__ == '__main__':
    core, rock = sys.argv[1:3]; games = int((sys.argv[3:] or [60])[0]); keys = int((sys.argv[4:] or [600])[0])
    with ProcessPoolExecutor() as p: r = list(p.map(one, [(core, rock, s, keys) for s in range(1, games + 1)]))
    t = [sum(c) for c in zip(*r)]
    print(f'{games} games, {t[0]} turns: {t[1]} squares known open but drawn as rock, {t[2]} drawn as rock and later found open')
