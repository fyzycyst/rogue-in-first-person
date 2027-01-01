"""A clumsy but busy Rogue player: explores, fights, uses everything it finds, dives."""
import random
from collections import deque
from rfcore import *

DIRS = {'h': (0, -1), 'j': (1, 0), 'k': (-1, 0), 'l': (0, 1), 'y': (-1, -1), 'u': (-1, 1), 'b': (1, -1), 'n': (1, 1)}
ITEMS = "!?:)]=/,*"
SOLID = " |-"


class Bot:
    def __init__(self, seed, dive=0.5, wizard=False):
        self.r = random.Random(seed); self.seen = {}; self.level = 0; self.dive = dive; self.stuck = 0
        self.typing = 0; self.wizard = wizard; self.first = "+x\n\t" if wizard else ""

    def path(self, m, sy, sx, goal):
        q = deque([(sy, sx)]); prev = {(sy, sx): None}
        while q:
            y, x = q.popleft()
            if (y, x) != (sy, sx) and goal(y, x):
                while prev[(y, x)][0] != (sy, sx): y, x = prev[(y, x)][0]
                return prev[(y, x)][1]
            for k, (dy, dx) in DIRS.items():
                ny, nx = y + dy, x + dx
                if not (1 <= ny < 23 and 0 <= nx < 80) or (ny, nx) in prev: continue
                if m[ny][nx] in SOLID or m[ny][nx] == '^': continue
                if dy and dx and (m[y][nx] in SOLID or m[ny][x] in SOLID): continue
                prev[(ny, nx)] = ((y, x), k); q.append((ny, nx))
        return None

    def key(self, s):
        r = self.r
        if self.first:
            if s.wait == W_MORE: return ' '
            k, self.first = self.first[0], self.first[1:]
            return k
        if s.wait in (W_MORE, W_SCREEN): return ' '
        top = s.rows()[0]
        if s.wait == W_PROMPT and self.wizard:      # answering "create object"
            if "type of item" in top: return r.choice("!?!?/:)]=/,")
            if "which" in top and "do you want" in top and "object" not in top: return r.choice("0123456789abcdef")
            if "lessing" in top: return r.choice("+-n")
        if s.wait == W_PROMPT:
            if self.typing > 0:
                self.typing -= 1
                return r.choice("abcxyz ") if self.typing else '\n'
            if "irection" in top: return r.choice("hjklyubn")
            if "which object" in top or "* for list" in top: return r.choice("abcdefghijklmnop*") if r.random() < .9 else '\x1b'
            if "?" in top and ("(" in top or "really" in top): return r.choice("nnnnnn\x1b") if "really" in top or "save" in top else r.choice("ynlr\x1b")
            if ":" in top or "call" in top.lower(): self.typing = r.randint(1, 6); return r.choice("abc")
            return r.choice("\x1b\n lryn")
        m = s.rows("map"); y, x = s.hero_y, s.hero_x
        if s.level != self.level: self.level = s.level; self.seen = {}; self.stuck = 0
        self.seen[(y, x)] = self.seen.get((y, x), 0) + 1
        u = r.random()
        if self.wizard:
            if u < .03: return '\x04'                # down a level
            if u < .08: return 'C'                   # make something
            if s.hp < s.maxhp / 3 and u < .5: return '\t'
        if u < .13: return r.choice("qqqrrrzztwWTPReedi/IDcs.a)]=^@v?,m\x10\x12f3FHJKLYUBN\x08\x0a\x0b\x0c")
        for k, (dy, dx) in DIRS.items():
            if 0 < y + dy < 23 and 0 <= x + dx < 80 and m[y + dy][x + dx].isupper(): return ('f' + k) if u < .3 else k
        if s.hungry and u < .4: return 'e'
        if s.under == ord('%') and r.random() < self.dive: return '>'
        k = self.path(m, y, x, lambda a, b: m[a][b] in ITEMS and self.seen.get((a, b), 0) < 2)
        if not k and r.random() < self.dive: k = self.path(m, y, x, lambda a, b: m[a][b] == '%')
        if not k:
            low = min([self.seen.get((a, b), 0) for a in range(1, 23) for b in range(80) if m[a][b] not in SOLID] or [0])
            k = self.path(m, y, x, lambda a, b: self.seen.get((a, b), 0) <= low)
        if self.seen[(y, x)] > 4 and r.random() < .5: return r.choice("ssss" + "hjklyubn")
        k = k or r.choice("hjklyubnssss")
        return k.upper() if r.random() < .2 and k in DIRS else k
