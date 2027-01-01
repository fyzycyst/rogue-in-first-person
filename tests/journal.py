"""
Replays what the finished game sent to Rogue. The front end records every keystroke
it passes to the rules core; this feeds that recording to the unmodified terminal
game and compares the last screen. Run it on both modes.

  journal.py GAME REFERENCE SHIM [--runs N]      (needs xvfb-run)
"""
import argparse, os, re, subprocess, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fidelity as F
from concurrent.futures import ThreadPoolExecutor


def one(a, i, tmp):
    mode = "hardcore" if i % 2 else "standard"; d = os.path.join(tmp, "d%d" % i); os.mkdir(d); n = 350 if i % 2 == 0 else 700
    open(d + "/s", "w").write("new %s %d\nframes 6\nauto %d %d\nsettle\ndump %s/end.scr\nquit\n" % (mode, 100 + i, n, i, d))
    subprocess.run(["xvfb-run", "-a", "-s", "-screen 0 800x600x24", a.game, "--data", d, "--script", d + "/s", "--size", "480x300"],
                   env=dict(os.environ, LIBGL_ALWAYS_SOFTWARE="1", LP_NUM_THREADS="1"), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=90)
    j = open(d + "/journals/last.jrn", "rb").read()
    m = re.match(rb"rogue-fps journal 1\nseed (\d+)\nopts ([^\n]*)\nkeys\n", j)
    if not m or not os.path.exists(d + "/end.scr"): return i, mode, 0, None
    keys = j[m.end():]; F.OPTS = m[2].decode()
    k, l = d + "/k", d + "/l"; open(k, "wb").write(keys)
    env = dict(os.environ, TERM="vt100", LINES="24", COLUMNS="80", ROGUEOPTS=m[2].decode(), HOME=d, LD_PRELOAD=a.shim, REF_KEYS=k, REF_LOG=l, REF_SEED=m[1].decode(), REF_TIME="1796000000")
    subprocess.run([a.ref], env=env, cwd=d, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=10)
    log = open(l, "rb").read(); last = log[-F.REC:]; end = open(d + "/end.scr", "rb").read()
    return i, mode, len(keys), last == end, last, end


if __name__ == "__main__":
    p = argparse.ArgumentParser(); p.add_argument("game"); p.add_argument("ref"); p.add_argument("shim"); p.add_argument("--runs", type=int, default=12); p.add_argument("--from", type=int, default=0, dest="lo")
    a = p.parse_args(); bad = 0; tot = [0, 0]
    with tempfile.TemporaryDirectory() as tmp, ThreadPoolExecutor(4) as ex:
        for r in ex.map(lambda i: one(a, i, tmp), range(a.lo, a.lo + a.runs)):
            tot[r[1] == "hardcore"] += r[2]
            if not r[3]:
                bad += 1; print("run", r[0], r[1], "keys", r[2], "DIFFERS" if r[3] is False else "no result")
                if r[3] is False: print(F.show(r[5])); print(F.show(r[4]))
    print("%d sessions (%d keys from Standard, %d from Hardcore): %s" % (a.runs, tot[0], tot[1], "every final screen matches the terminal game" if not bad else "%d BAD" % bad))
    sys.exit(bad != 0)
