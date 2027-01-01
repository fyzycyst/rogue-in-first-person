"""Talk to rogue-core from Python: start it, send keys, read snapshots."""
import ctypes as C, os, select, struct, subprocess

ROWS, COLS = 24, 80
FRAME, WAIT, FINAL = 1, 2, 3
W_COMMAND, W_MORE, W_PROMPT, W_SCREEN = 0, 1, 2, 3
HERE = os.path.dirname(os.path.abspath(__file__))


class Mon(C.Structure):
    _fields_ = [("id", C.c_uint32), ("y", C.c_int16), ("x", C.c_int16)]


class Snap(C.Structure):
    _fields_ = [("magic", C.c_uint32), ("seq", C.c_uint32)] + \
        [(n, C.c_int32) for n in """type wait overlay hero_y hero_x under cur_y cur_x level max_level
         purse hp maxhp str maxstr arm xl xp hungry flags amulet lit room_y room_x room_h room_w
         in_passage weapon armor end_how nmon""".split()] + \
        [("mon", Mon * 64), ("s_weapon", C.c_char * 80), ("s_armor", C.c_char * 80),
         ("s_ringl", C.c_char * 80), ("s_ringr", C.c_char * 80), ("s_killer", C.c_char * 80),
         ("save_path", C.c_char * 512)] + \
        [(n, C.c_ubyte * (ROWS * COLS)) for n in ("map", "map_hi", "scr", "scr_hi")]

    def rows(self, which="scr"):
        b = bytes(getattr(self, which))
        return [b[i * COLS:(i + 1) * COLS].decode("latin1") for i in range(ROWS)]

    def screen(self):
        """The same bytes tests/refshim.c logs: 24 x (80 chars + 80 standout flags), cursor."""
        c, h = bytes(self.scr), bytes(self.scr_hi)
        out = b"".join(c[y * 80:y * 80 + 80] + bytes(48 + v for v in h[y * 80:y * 80 + 80]) for y in range(24))
        return out + b"%02d%02d" % (self.cur_y, self.cur_x)


class Core:
    def __init__(self, exe, seed=None, time=None, restore=None, opts="name=Rodney", env=None):
        a = [exe]
        if seed is not None: a += ["--seed", str(seed)]
        if time is not None: a += ["--time", str(time)]
        if restore: a += ["--restore", restore]
        e = dict(os.environ, ROGUEOPTS=opts, **(env or {}))
        self.p = subprocess.Popen(a, stdin=subprocess.PIPE, stdout=subprocess.PIPE, env=e, bufsize=0)
        self.frames = []; self.hung = False

    def read(self):
        """Next wait or final snapshot (None once the core has gone)."""
        self.frames = []
        while True:
            if not select.select([self.p.stdout], [], [], 6)[0]:
                self.hung = True; self.p.kill(); return None
            b = b''
            while len(b) < C.sizeof(Snap):
                t = self.p.stdout.read(C.sizeof(Snap) - len(b))
                if not t: break
                b += t
            if len(b) < C.sizeof(Snap): return None
            s = Snap.from_buffer_copy(b)
            assert s.magic == 0x52465031
            if s.type != FRAME: return s
            self.frames.append(s)

    def key(self, k):
        self.p.stdin.write(k if isinstance(k, bytes) else bytes([k])); self.p.stdin.flush()

    def save_copy(self, path):
        b = path.encode(); self.key(b"\xffS" + struct.pack("<H", len(b)) + b)
        return self.read()

    def close(self):
        try: self.p.stdin.close()
        except OSError: pass
        self.p.stdout.close(); self.p.wait()
