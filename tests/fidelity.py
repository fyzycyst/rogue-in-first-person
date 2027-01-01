"""
The fidelity test. A bot plays a seed on our core; its keystrokes are then played
into the unmodified terminal game (real ncurses), and every screen the player
would have seen, at every keypress, must match exactly.

  fidelity.py CORE REFERENCE SHIM [--seeds A-B] [--keys N]
"""
import argparse, os, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bot import *
REC = 24 * 160 + 4
OPTS = "name=Rodney,file=/tmp/rfps-test.save"
NOW = "1000000000"


def reference(ref, shim, seed, keys, tmp):
    k, l = os.path.join(tmp, "k%s" % seed), os.path.join(tmp, "l%s" % seed)
    open(k, "wb").write(keys)
    env = dict(os.environ, TERM="vt100", LINES="24", COLUMNS="80", ROGUEOPTS=OPTS, HOME=tmp, LD_PRELOAD=shim,
               REF_KEYS=k, REF_LOG=l, REF_SEED=str(seed), REF_TIME=NOW)
    hung = False
    try: subprocess.run([ref], env=env, cwd=tmp, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=8)
    except subprocess.TimeoutExpired: hung = True
    b = open(l, "rb").read()
    return [b[i:i + REC] for i in range(0, len(b) - REC + 1, REC)], hung


def compare(a, b):
    for i, (p, q) in enumerate(zip(a, b)):
        if p != q: return i
    return None if len(a) == len(b) else min(len(a), len(b))


def show(rec): return "\n".join(rec[y * 160:y * 160 + 80].decode("latin1") for y in range(24)) + "\ncursor " + rec[-4:].decode()


def one(a, seed, tmp):
    c = Core(a.core, seed=seed, time=NOW, opts=OPTS, env={"HOME": tmp}); bot = Bot(seed, dive=.15 + .8 * (seed % 5) / 4, wizard=a.wizard)
    keys, ours, pend, s, deep = bytearray(), [], "", c.read(), 1
    while s:
        ours.append(s.screen()); deep = max(deep, s.level)
        if s.type == FINAL or len(keys) >= a.keys: break
        if not pend or s.wait != W_COMMAND and s.wait != W_PROMPT: pend = bot.key(s)
        k, pend = pend[0], pend[1:]
        keys.append(ord(k)); c.key(ord(k)); s = c.read()
    over = s is not None and s.type == FINAL
    c.close()
    theirs, hung = reference(a.ref, a.shim, seed, bytes(keys), tmp)
    return seed, len(keys), deep, over, ours, theirs, compare(ours, theirs), bytes(keys), c.hung, hung


if __name__ == "__main__":
    p = argparse.ArgumentParser(); p.add_argument("core"); p.add_argument("ref"); p.add_argument("shim")
    p.add_argument("--seeds", default="1-40"); p.add_argument("--keys", type=int, default=1500)
    p.add_argument("--wizard", action="store_true", help="both builds have MASTER and PASSWD=crypt('x'): go deep")
    a = p.parse_args(); lo, hi = map(int, a.seeds.split("-"))
    bad = tot = hangs = 0; deaths = 0; deepest = 0
    with tempfile.TemporaryDirectory() as tmp, ThreadPoolExecutor(4) as ex:
        for seed, n, deep, over, o, t, at, keys, h1, h2 in ex.map(lambda s: one(a, s, tmp), range(lo, hi + 1)):
            tot += len(o); deaths += over; deepest = max(deepest, deep)
            if h1 or h2: print('seed %d: the original level builder never finishes here (ours %s, terminal %s)' % (seed, h1, h2)); hangs += h1
            if at is not None or h1 != h2:
                at = at or 0
                bad += 1
                print("seed %d: DIFFERS at screen %d of %d/%d, after keys %r" % (seed, at, len(o), len(t), keys[max(0, at - 6):at]))
                if bad <= 2:
                    if at < len(o) and at < len(t):
                        for y in range(24):
                            if o[at][y*160:y*160+160] != t[at][y*160:y*160+160]: print(y, "ours", o[at][y*160:y*160+80], "\n   term", t[at][y*160:y*160+80], o[at][y*160+80:y*160+160]==t[at][y*160+80:y*160+160])
                        print("cursors", o[at][-4:], t[at][-4:]); print(show(o[at-1]))
    print("%d games, %d screens compared, deepest level %d, %d played to the end: %s" %
          (hi - lo + 1, tot, deepest, deaths, "all identical" if not bad else "%d DIFFER" % bad))
    sys.exit(bad != 0)
