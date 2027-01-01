#!/usr/bin/env python3
"""Open every dialog and text page in both modes, press Space, and see where that leads.

usage: screens.py path/to/rogue3d [another build to compare]

Expected results are in CASES: (name, keys that open it, the screen that should be up,
the screen Space should lead to). Needs a display; xvfb-run works.
"""
import subprocess, sys, tempfile, os

K = lambda s: 'keys ' + s
P = lambda *k: '\n'.join('press ' + x + '\nframes 3' for x in k)
G = '\nsettle\nframes 4\n'
PLAY, TITLE = '8 command', '0 menu'
ALT = lambda k: 'mode hardcore\nkeys ' + k + G + 'mode standard'     # reached with Alt on a real keyboard
STD = [
    ('keymap', P('F1'), '8 keymap', PLAY), ('map', P('TAB'), '8 automap', PLAY), ('pause', P('ESC'), '8 paused', PLAY),
    ('pause, last line', P('ESC', 'UP'), '8 paused', PLAY),
    ('keys from pause', P('ESC', 'DOWN', 'DOWN', 'DOWN', 'ENTER'), '8 keymap', PLAY),
    ('settings from pause', P('ESC', 'DOWN', 'DOWN', 'DOWN', 'DOWN', 'ENTER'), '5 menu', PLAY),
    ('pack', K('i'), '8 page', PLAY), ('item actions', K('i') + G + K('b'), '8 verbs', '8 page'),
    ('choose an item: throw', K('t'), '8 page', PLAY), ('choose an item: drop', K('g'), '8 page', PLAY), ('choose an item: name', K('c'), '8 page', PLAY),
    ('options', K('o'), '8 page', PLAY), ('options, line 3', K('o') + G + P('DOWN', 'DOWN'), '8 page', PLAY),
    ('options, inventory style', K('o') + G + P(*['ENTER'] * 6), '8 page', PLAY), ('options, name', K('o') + G + P(*['ENTER'] * 7), '8 page', PLAY),
    ('options, last line', K('o') + G + P(*['ENTER'] * 9), '8 page', PLAY), ('options, past the last line', K('o') + G + P(*['ENTER'] * 10), '8 command', PLAY),
    ('discoveries: which kind', ALT('D'), '8 prompt', PLAY), ('discoveries: list', ALT('D') + G + K('*'), '8 page', PLAY),
    ('help on which key', ALT('?'), '8 prompt', PLAY), ('help list', ALT('?') + G + K('*'), '8 page', PLAY),
    ('identify a symbol', K('/'), '8 prompt', PLAY), ('one item of the pack', K('I'), '8 prompt', PLAY), ('quit?', K('Q'), '8 prompt', PLAY),
]
HARD = [
    ('map', P('TAB'), '8 automap', PLAY), ('pause', P('ESC'), '8 paused', PLAY), ('settings from pause', P('ESC', 'DOWN', 'DOWN', 'DOWN', 'ENTER'), '5 menu', PLAY),
    ('pack', K('i'), '8 page', PLAY), ('help list', K('?') + G + K('*'), '8 page', PLAY), ('help key', P('F1'), '8 page', PLAY),
    ('item list', K('t') + G + K('l') + G + K('*'), '8 page', '8 prompt'), ('discoveries: list', K('D') + G + K('*'), '8 page', PLAY),
    ('discoveries: which kind (Rogue asks again)', K('D'), '8 prompt', '8 more'), ('quit?', K('Q'), '8 prompt', PLAY),
    ('options (Rogue\'s own: Esc, then Space)', K('o') + G + P('ESC'), '8 page', PLAY),
]
MENUS = [
    ('new game (typing a name)', 'state 1', '1 menu', '1 menu'), ('continue', 'state 2', '2 menu', TITLE), ('top ten', 'state 4', '4 menu', TITLE),
    ('settings', 'state 5', '5 menu', TITLE), ('credits', P('C'), '6 menu', TITLE), ('monsters (Space attacks)', 'state 7', '7 menu', '7 menu'),
    ('keys', P('LEFT', 'LEFT', 'LEFT', 'ENTER'), '0 keymap', TITLE), ('the end', 'state 10', '10 menu', TITLE),
]


def run(exe, start, cases):
    s = ''
    for i, (_, keys, _, _) in enumerate(cases):
        s += start + G + 'set first_launch 0\n' + keys + G + f'where a{i}\nspace' + G + 'frames 10\n' + f'where b{i}\n'
    with tempfile.TemporaryDirectory() as d:
        open(d + '/s', 'w').write(s + 'quit\n'); os.mkdir(d + '/data')
        out = subprocess.run([exe, '--data', d + '/data', '--script', d + '/s', '--size', '640x400'], capture_output=True, text=True, timeout=300).stdout
    r = {}
    for l in out.splitlines():
        if l.startswith('@'):
            n, st, what, _ = l[1:].split('|', 3); r[n] = st + ' ' + what
    return [(r.get(f'a{i}'), r.get(f'b{i}')) for i in range(len(cases))]


bad = 0
for title, start, cases in (('Standard', 'new standard 5', STD), ('Hardcore', 'new hardcore 5', HARD), ('Menus', 'state 0\npress ESC', MENUS)):
    res = [run(os.path.abspath(e), start, cases) for e in sys.argv[1:3]]
    print('\n' + title)
    for i, (n, _, a, b) in enumerate(cases):
        ok = res[0][i] == (a, b); bad += not ok
        print(('ok   ' if ok else 'WRONG'), f'{n:42} {res[0][i][0]} -> {res[0][i][1]}', '' if len(res) < 2 or res[1][i] == res[0][i] else f'   (other build: {res[1][i][0]} -> {res[1][i][1]})')
print('\n%d wrong' % bad); sys.exit(bad > 0)
