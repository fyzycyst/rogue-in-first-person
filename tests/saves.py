"""
Saves. Each game is saved mid-play with "save and keep playing". Checks:
  1. writing the save did not disturb the game in progress;
  2. the save restored in our core and in the unmodified terminal game gives
     identical screens for the same keys afterwards;
  3. how often a restored game carries on exactly like the one that never stopped
     (Rogue's own save format decides that, so it is reported, not required).

  saves.py CORE REFERENCE SHIM [--seeds A-B] [--wizard]
"""
import argparse, os, shutil, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fidelity as F
from bot import *


def play(core, nkeys, bot=None, keys=None, save_at=None, path=None):
    out, used, s, saved = [], bytearray(), core.read(), False
    pend = ""
    while s:
        out.append(s.screen())
        if save_at is not None and not saved and len(used) >= save_at and s.wait == W_COMMAND and s.type == WAIT:
            n = core.save_copy(path); saved = len(used)
            assert n.screen() == s.screen(), "saving changed the screen"
        if s.type == FINAL or len(used) >= (len(keys) if keys is not None else nkeys): break
        if keys is not None: k = chr(keys[len(used)])
        else:
            if not pend or s.wait not in (W_COMMAND, W_PROMPT): pend = bot.key(s)
            k, pend = pend[0], pend[1:]
        used.append(ord(k)); core.key(ord(k)); s = core.read()
    core.close()
    return out, bytes(used), saved


def one(a, seed, tmp):
    e = {"HOME": tmp}; path = os.path.join(tmp, "s%d" % seed)
    mk = lambda **k: Core(a.core, time=F.NOW, opts=F.OPTS, env=e, **k)
    base, keys, at = play(mk(seed=seed), 700, bot=Bot(seed, .8, a.wizard), save_at=150 + seed % 200, path=path)
    if at is False or not os.path.exists(path): return seed, None
    again, _, _ = play(mk(seed=seed), 0, keys=keys)
    undisturbed = again == base
    p1 = path + "a"; shutil.copy(path, p1)
    mine, _, _ = play(mk(restore=p1), 0, keys=keys[at:])
    left = os.path.exists(p1)
    if not left: shutil.copy(path, p1)
    theirs = restored_reference(a, p1, keys[at:], tmp, seed)
    same = F.compare(mine, theirs)
    cont = F.compare(mine[1:], base[at + 1:])
    return seed, undisturbed, same, cont, len(mine), left


def restored_reference(a, save, keys, tmp, seed):
    import subprocess
    k, l = os.path.join(tmp, "rk%s" % seed), os.path.join(tmp, "rl%s" % seed)
    open(k, "wb").write(keys)
    env = dict(os.environ, TERM="vt100", LINES="24", COLUMNS="80", ROGUEOPTS=F.OPTS, HOME=tmp, LD_PRELOAD=a.shim,
               REF_KEYS=k, REF_LOG=l, REF_SEED="0", REF_TIME=F.NOW)
    try: subprocess.run([a.ref, save], env=env, cwd=tmp, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=8)
    except subprocess.TimeoutExpired: pass
    b = open(l, "rb").read()
    return [b[i:i + F.REC] for i in range(0, len(b) - F.REC + 1, F.REC)]


if __name__ == "__main__":
    p = argparse.ArgumentParser(); p.add_argument("core"); p.add_argument("ref"); p.add_argument("shim")
    p.add_argument("--seeds", default="1-40"); p.add_argument("--wizard", action="store_true")
    a = p.parse_args(); lo, hi = map(int, a.seeds.split("-")); n = bad = exact = 0
    with tempfile.TemporaryDirectory() as tmp, ThreadPoolExecutor(4) as ex:
        for r in ex.map(lambda s: one(a, s, tmp), range(lo, hi + 1)):
            if r[1] is None: continue
            seed, und, same, cont, ln, left = r; n += 1; exact += cont is None
            if not und or same is not None or left:
                bad += 1; print("seed", seed, "undisturbed", und, "differs from terminal at", same, "of", ln, "save left behind", left)
    print("%d saves: %s; %d carried on exactly as if never saved" % (n, "all match the terminal game" if not bad else "%d BAD" % bad, exact))
    sys.exit(bad != 0)
