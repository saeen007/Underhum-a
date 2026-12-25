# SPDX-License-Identifier: GPL-3.0-or-later
# The jungle of UNDERHUM, painted and packed: python3 tools/make_art.py  ->  art.h (stamps, and the ground a foot can feel)
import sys, os
sys.path.insert(0, os.path.dirname(__file__))
from paint import *
HERE = os.path.dirname(os.path.abspath(__file__)); rnd = random.Random(7)
stamps = []                                                       # name, Art

def add(name, art): stamps.append((name, art)); return art
def gy(h, a, b): return np.linspace(a, b, h, dtype=np.float32)[:, None]

# ------------------------------------------------------------------ the far layer: Oum, asleep. A ridge, until you know.
def oum():
    w, h = 344, 128; A = Art(w, h)
    x = np.arange(w)
    pts = [(0,96),(26,88),(50,72),(66,64),(80,62),(92,70),(104,77),(122,66),(146,40),(176,20),(206,14),(236,24),(262,44),(290,58),(318,76),(344,92)]
    from scipy.interpolate import PchipInterpolator
    top = PchipInterpolator(*zip(*pts))(x) + (noise(1, w, 14, 1, 3)[0] - .5) * 5 + (noise(1, w, 4, 1, 4)[0] - .5) * 2.4
    yy = np.mgrid[0:h, 0:w][0]
    m = np.clip(yy - top + .5, 0, 1).astype(np.float32)
    g = np.gradient(ndi.gaussian_filter1d(top, 5))
    d = yy - top
    sh = .5 + np.clip(g * .35, -.3, .3) * np.exp(-d / 34) + (noise(h, w, 16, 8, 6) - .5) * .28 + (noise(h, w, 40, 60, 8) - .5) * .2
    # folds: ribs and shoulders, soft
    for cx, s in ((150, 1), (178, 1), (206, 1), (234, 1), (110, -1), (60, 1)):
        sh += .10 * np.exp(-((x - cx - d * .35 * s) / 7.0) ** 2) * np.exp(-d / 46) * (d > 0)
    A.put(m, LEAF, sh.astype(np.float32)); return A
add('OUM', oum())

def hills():
    w, h = 360, 70; A = Art(w, h); x = np.arange(w); yy = np.mgrid[0:h, 0:w][0]
    top = 26 + 13 * np.sin(x / 41.) + 7 * np.sin(x / 17. + 1) - 5 * np.abs(np.sin(x / 5.3)) * noise(1, w, 9, 1, 12)[0]
    A.put(np.clip(yy - top + .5, 0, 1).astype(np.float32), LEAF, (.5 + (noise(h, w, 8, 6, 13) - .5) * .5 - .004 * (yy - top)).astype(np.float32)); return A
add('HILLS', hills())

# ------------------------------------------------------------------ the distant trees
def thin_tree(seed, w, h, lean):
    A = Art(w, h); r = random.Random(seed); cx = w * .5
    tube(A, [(cx - lean, h + 4), (cx - lean * .5, h * .55), (cx + lean * .4, -4)], 17, 9, BARK, .22, .75, seed, moss=.4)
    tube(A, [(cx - lean - 14, h + 6), (cx - lean * .8 - 4, h * .82), (cx - lean * .5, h * .6)], 9, 3, BARK, .2, .6, seed + 1)
    tube(A, [(cx - lean + 16, h + 6), (cx - lean * .8 + 5, h * .86), (cx - lean * .5, h * .66)], 9, 3, BARK, .25, .75, seed + 2)
    for k in range(3): tube(A, [(cx, h * (.3 - .08 * k)), (cx + (18 + 6 * k) * (1 if k % 2 else -1), h * (.2 - .08 * k))], 4, 1.5, BARK, .2, .6, seed + 3 + k)
    return A
add('THIN', thin_tree(21, 60, 250, 9))
def canopy(seed, w, h, n, size, lo, hi):
    A = Art(w, h); r = random.Random(seed)
    for _ in range(n): 
        x = r.uniform(.2, .8) * w; y = r.uniform(.18, .55) * h
        clump(A, x, y, w * .2, h * .24, 90, size, lo, hi, r)
    return A
add('CROWN', canopy(31, 150, 84, 6, 9, .12, .92))
def falls():
    w, h = 84, 190; A = Art(w, h)
    x = np.arange(w); yy, xx = np.mgrid[0:h, 0:w]
    l = 12 + 6 * (noise(1, h, 18, 1, 41)[0]) ; rr = 74 - 9 * noise(1, h, 15, 1, 42)[0]
    top = 12 + 9 * noise(1, w, 10, 1, 43)[0]
    m = np.clip(xx - l[:, None], 0, 1) * np.clip(rr[:, None] - xx, 0, 1) * np.clip(yy - top, 0, 1)
    A.put(m.astype(np.float32), ROCK, (.45 + (noise(h, w, 7, 22, 44) - .5) * .8).astype(np.float32))
    clump(A, 24, 16, 15, 7, 60, 7, .3, .9, random.Random(4)); clump(A, 62, 16, 12, 6, 50, 7, .3, .9, random.Random(5))
    clump(A, 18, 80, 7, 14, 40, 6, .25, .8, random.Random(6)); clump(A, 70, 120, 7, 16, 40, 6, .25, .8, random.Random(8))
    return A
add('CLIFF', falls())

# ------------------------------------------------------------------ the middle layer: the big trees
def giant(seed, w, h, lean, girth):
    A = Art(w, h); r = random.Random(seed); cx = w * .5
    for k in (-1, 1, -.55, .6):                                     # buttress roots behind, then the trunk
        tube(A, [(cx + k * w * .46, h + 4), (cx + k * w * .27, h * .86), (cx + k * girth * .3, h * .62)], girth * .42, girth * .2, BARK, .12, .55, seed + int(k * 10) + 20, moss=.5)
    tube(A, [(cx - lean * .2, h + 6), (cx, h * .6), (cx + lean * .4, h * .3), (cx + lean, -8)], girth, girth * .72, BARK, .12, .72, seed, moss=.45)
    for k in range(5):                                             # ridges twisting up it
        o = (k - 2) * girth * .17
        tube(A, [(cx + o * 1.5, h + 4), (cx + o, h * .6), (cx + lean * .4 + o * .8, h * .3), (cx + lean + o * .7, -8)], 4.5, 2, BARK, .18, .8, seed + 40 + k)
    for k in range(7):                                             # ivy
        y = r.uniform(.12, .9) * h; clump(A, cx + lean * (1 - y / h) + r.uniform(-.4, .4) * girth, y, 9, 16, 26, 5.5, .3, .95, r, MOSS)
    return A
add('GIANT', giant(51, 120, 300, 14, 50))
add('ELDER', giant(77, 96, 300, -20, 34))
add('BOUGH', canopy(61, 190, 96, 9, 12, .06, .98))
def bank(seed, w, h, flowers=True):
    A = Art(w, h); r = random.Random(seed); x = np.arange(w); yy = np.mgrid[0:h, 0:w][0]
    top = h * .42 + 7 * np.sin(x * math.tau / w) + 3 * np.sin(x * 3 * math.tau / w + 1)
    A.put(np.clip(yy - top, 0, 1).astype(np.float32), MOSS, (.62 - .010 * (yy - top) + (noise(h, w, 14, 5, seed) - .5) * .5).astype(np.float32))
    for k in range(int(w / 11)):
        px = r.uniform(8, w - 8); clump(A, px, top[int(px)] + 1, r.uniform(8, 17), r.uniform(4, 9), 34, 6, .2, .9, r, r.choice((LEAF, MOSS)))
    for k in range(4): px = r.uniform(16, w - 16); fern(A, px, top[int(px)] + 3, 26, -math.pi / 2 + r.uniform(-.9, .9), r, .3, .85)
    return A
add('BANK', bank(71, 200, 74))

# ------------------------------------------------------------------ things that grow where he walks
def fern_stamp(seed, n, L, w, h):
    A = Art(w, h); r = random.Random(seed)
    for k in range(n):
        a = -math.pi / 2 + (k - (n - 1) / 2) * 2.0 / n + r.gauss(0, .08); fern(A, w / 2 + (k - n / 2) * .8, h, L * r.uniform(.8, 1.05), a, r, .18, .85, W=.3)
    return A
add('FERN', fern_stamp(81, 7, 34, 64, 38)); add('FERN2', fern_stamp(82, 5, 23, 42, 26))
def grass(seed, w, h, n, flowers):
    A = Art(w, h); r = random.Random(seed)
    for k in range(n):
        x = r.uniform(4, w - 4); L = h * r.uniform(.35, .8); A.fill(lambda c: leaf(c, x, h + 1, -math.pi / 2 + r.gauss(0, .25), L, 1.3, r.uniform(-4, 4)), MOSS, r.uniform(.35, .95))
    for k in range(flowers):
        x = r.uniform(6, w - 6); y = h * r.uniform(.1, .45)
        A.fill(lambda c: (c.set_line_width(.8), c.move_to(x, h), c.line_to(x + 1, y), c.stroke()), LEAF, .6)
        for a in range(5): A.fill(lambda c: leaf(c, x + 1, y + 1, a * math.tau / 5 + k, 3.0, 1.2), BLOOM, .8 + .04 * a)
        A.fill(lambda c: (c.arc(x + 1, y + 1, .9, 0, 7), c.fill()), GOLD, .8)
    return A
add('GRASS', grass(91, 44, 17, 34, 0)); add('MEADOW', grass(92, 48, 20, 26, 6))
def broad(seed, n, L, w, h):
    A = Art(w, h); r = random.Random(seed)
    order = sorted(range(n), key=lambda k: -abs(k - (n - 1) / 2))
    for k in order:
        a = -math.pi / 2 + (k - (n - 1) / 2) * 2.3 / n; l = L * r.uniform(.75, 1.05)
        A.fill(lambda c: (c.set_line_width(1.6), c.move_to(w / 2, h), c.line_to(w / 2 + math.cos(a) * l * .35, h + math.sin(a) * l * .35), c.stroke()), LEAF, .25)
        bigleaf(A, w / 2 + math.cos(a) * l * .28, h + math.sin(a) * l * .28, a, l * .72, l * .2, .15, .82, split=5, bend=8 * (1 if math.cos(a) > 0 else -1) * -math.sin(-a) * -1 * .6)
    return A
add('BROAD', broad(101, 7, 46, 84, 50))
def blossom_tree():
    """a small crooked tree with gold bells hanging off it"""
    w, h = 118, 126; A = Art(w, h); r = random.Random(5)
    tube(A, [(30, h + 3), (34, 96), (24, 70), (44, 44)], 13, 7, BARK, .2, .95, 111, moss=.35)
    ends = [[(44, 46), (60, 30), (86, 30), (108, 44)], [(36, 60), (58, 56), (74, 62), (88, 78)], [(44, 46), (42, 26), (56, 12), (74, 8)], [(30, 76), (14, 62), (8, 46)]]
    for i, e in enumerate(ends): tube(A, e, 5.5, 1.4, BARK, .3, 1.0, 112 + i)
    tube(A, [(30, 118), (48, 112), (60, 122)], 7, 3, BARK, .2, .9, 120, moss=.5)
    for x, y in ((108, 44), (97, 36), (86, 31), (88, 78), (76, 64), (74, 8), (60, 12), (8, 46), (15, 62), (66, 58), (72, 29)):
        L = r.uniform(5, 13)
        A.fill(lambda c: (c.set_line_width(.8), c.move_to(x, y), c.line_to(x, y + L), c.stroke()), LEAF, .5)
        A.fill(lambda c: (c.move_to(x - .9, y + L), c.curve_to(x - 2, y + L + 3, x - 2.4, y + L + 6, x - 3.4, y + L + 8), c.line_to(x + 3.4, y + L + 8), c.curve_to(x + 2.4, y + L + 6, x + 2, y + L + 3, x + .9, y + L), c.fill()), GOLD, .72)
        A.fill(lambda c: (c.move_to(x + .3, y + L + 1), c.line_to(x + 2.6, y + L + 7.5), c.line_to(x + .8, y + L + 7.5), c.fill()), GOLD, 1.0)
        for s in (-1, 1): A.fill(lambda c: leaf(c, x, y, math.pi / 2 + s * 1.2, 6, 1.9), LEAF, r.uniform(.5, .95))
    return A
add('BELLS', blossom_tree())
def pads():
    A = Art(58, 9)
    for x, y, r_, s in ((13, 5, 11, .62), (35, 3.4, 8, .5), (46, 6, 9, .72)):
        A.fill(lambda c: (c.save(), c.translate(x, y), c.scale(r_, 2.1), c.arc(0, 0, 1, .4, 6.1), c.line_to(0, 0), c.restore(), c.fill()), MOSS, s)
        A.fill(lambda c: (c.save(), c.translate(x + 1, y - .5), c.scale(r_ * .75, 1.1), c.arc(0, 0, 1, 3.3, 6.1), c.restore(), c.fill()), MOSS, 1.0)
    return A
add('PADS', pads())
def reeds():
    A = Art(34, 54); r = random.Random(9)
    for k in range(7):
        x = 5 + k * 4; L = r.uniform(24, 50); b = r.uniform(-5, 5)
        A.fill(lambda c: (c.set_line_width(1.1), c.move_to(x, 54), c.curve_to(x, 54 - L / 2, x + b, 54 - L * .8, x + b, 54 - L), c.stroke()), MOSS, .55)
        for i in range(4): t = .4 + .16 * i; A.fill(lambda c: leaf(c, x + b * t * t, 54 - L * t, -math.pi / 2 + (1 if i % 2 else -1) * .9, 6, 1.5), GOLD if k % 3 == 0 else MOSS, r.uniform(.6, .95))
    return A
add('REEDS', reeds())

# ------------------------------------------------------------------ things he can use: a touch of gold on each
def log():
    w, h = 50, 42; A = Art(w, h); ns = noise(h, w, 18, 3, 131); yy, xx = np.mgrid[0:h, 0:w]
    body = A.mask(lambda c: (c.move_to(9, 2), c.line_to(43, 3), c.curve_to(51, 9, 51, 34, 43, 41), c.line_to(9, 41), c.curve_to(0, 34, 0, 9, 9, 2), c.fill()))
    A.put(body, BARK, (.95 - yy / h * .75 + (ns - .5) * .5).astype(np.float32))
    A.fill(lambda c: (c.save(), c.translate(9.5, 21.5), c.scale(8.5, 19), c.arc(0, 0, 1, 0, 7), c.restore(), c.fill()), BARK, .85)
    A.fill(lambda c: (c.save(), c.translate(10, 21.5), c.scale(6, 15), c.arc(0, 0, 1, 0, 7), c.restore(), c.fill()), INK, .12)
    A.fill(lambda c: (c.set_line_width(2.6), c.move_to(24, 3), c.curve_to(28, 14, 28, 30, 24, 41), c.stroke()), GOLD, .62)
    A.fill(lambda c: (c.set_line_width(1), c.move_to(24.6, 3), c.curve_to(28.6, 14, 28.6, 30, 24.6, 41), c.stroke()), GOLD, .95)
    clump(A, 30, 5, 13, 3, 40, 4.5, .4, 1.0, random.Random(3), MOSS); return A
add('LOG', log())
def pod(k):
    """the flower that opens when he hums: k 0 (a bud) .. 1 (a floor)"""
    w, h = 60, 46; A = Art(w, h); cx, by = 30, 45
    A.fill(lambda c: (c.set_line_width(4), c.move_to(cx, h + 2), c.curve_to(cx - 3, 38, cx + 2, 32, cx, 24), c.stroke()), LEAF, .4)
    A.fill(lambda c: (c.set_line_width(1.4), c.move_to(cx + 1, h + 2), c.curve_to(cx - 2, 38, cx + 3, 32, cx + 1, 24), c.stroke()), LEAF, .85)
    y0 = 25
    for i in (0, 6, 1, 5, 2, 4, 3):                                 # petals fold out from upright to flat
        s = (i - 3) / 3.0
        a_shut = -math.pi / 2 + s * .32; a_open = -math.pi / 2 + (1 if s > 0 else -1 if s < 0 else 0) * (1.47 - .12 * (3 - abs(i - 3)) ) if i != 3 else -math.pi / 2
        a = a_shut + (a_open - a_shut) * k; L = 22 + 6 * k * abs(s) + (0 if i != 3 else -14 * k); W = 5.5 - 2 * k
        bigleaf(A, cx, y0 - 5 * k, a, L, W, .35, .95, BLOOM if i % 2 else BLOOM, bend=(-5 * s * (1 - k) + (4 if s > 0 else -4 if s < 0 else 0) * k * -1 * -1))
    A.fill(lambda c: (c.save(), c.translate(cx, y0 + 1), c.scale(6, 4.5), c.arc(0, 0, 1, 0, 7), c.restore(), c.fill()), LEAF, .6)
    if k > .1:
        A.fill(lambda c: (c.save(), c.translate(cx, y0 - 6), c.scale(4 + 20 * k, 1.2 + 1.2 * k), c.arc(0, 0, 1, 0, 7), c.restore(), c.fill()), BLOOM, 1.0)
        A.fill(lambda c: (c.save(), c.translate(cx, y0 - 6.3), c.scale(2 + 10 * k, .9 + .5 * k), c.arc(0, 0, 1, 0, 7), c.restore(), c.fill()), GOLD, 1.0)
    return A
for i in range(5): add('POD%d' % i, pod(i / 4))
def voice():
    """an old Voice: a great horn of living wood, bound in gold, its mouth to the sky"""
    w, h = 132, 150; A = Art(w, h)
    pts = []
    for i in range(26):
        t = i / 25; a = 2.5 - t * 6.6; r_ = 8 + 34 * t ** .8; pts.append((62 + math.cos(a) * r_ , 104 + math.sin(a) * r_ * .92))
    pts += [(96, 60), (92, 34), (78, 16)]
    tube(A, [(18, h + 4), (34, 132), (60, 128)], 24, 14, BARK, .15, .7, 141, moss=.6); tube(A, [(112, h + 4), (92, 134), (70, 130)], 26, 14, BARK, .15, .8, 142, moss=.6)
    tube(A, pts, 8, 46, BARK, .18, .95, 143, moss=.3, taper=1.7)
    A.fill(lambda c: (c.save(), c.translate(74, 13), c.rotate(-.55), c.scale(27, 10), c.arc(0, 0, 1, 0, 7), c.restore(), c.fill()), GOLD, .7)
    A.fill(lambda c: (c.save(), c.translate(74, 13), c.rotate(-.55), c.scale(23, 7.5), c.arc(0, 0, 1, 0, 7), c.restore(), c.fill()), INK, .1)
    P = np.array(pts)
    for i, wd in ((10, 11), (17, 17), (23, 23), (27, 30)):
        d = P[min(i + 1, len(P) - 1)] - P[i - 1]; d /= np.linalg.norm(d); n = np.array([-d[1], d[0]])
        for lw, s in ((4, .55), (1.4, 1.0)): A.fill(lambda c: (c.set_line_width(lw), c.move_to(*(P[i] - n * wd * .62)), c.line_to(*(P[i] + n * wd * .62)), c.stroke()), GOLD, s)
    clump(A, 30, 140, 22, 7, 60, 7, .25, .95, random.Random(2), MOSS); clump(A, 104, 140, 20, 7, 60, 7, .25, .95, random.Random(3), MOSS)
    return A
add('VOICE', voice())
def wedge():
    A = Art(22, 18)
    A.fill(lambda c: (c.move_to(1, 8), c.line_to(20, 2), c.line_to(21, 12), c.fill()), BARK, .8); A.fill(lambda c: (c.move_to(1, 8), c.line_to(20, 2), c.line_to(20, 5), c.fill()), GOLD, .9); return A
add('WEDGE', wedge())
def fallen():
    """the fallen giant: too low to walk under"""
    w, h = 150, 74; A = Art(w, h)
    tube(A, [(12, 36), (40, 34), (100, 39), (160, 32)], 46, 44, BARK, .1, .9, 151, moss=.75)
    for k in range(4): y = 18 + k * 9; tube(A, [(12, y + 3), (50, y), (100, y + 5), (160, y)], 4, 3, BARK, .2, .75, 152 + k)
    for rx, ry, sh in ((9, 23, .5), (7.6, 20.5, .92), (5.6, 15, .7), (3.6, 9.5, .92), (1.6, 4, .6)):       # its cut end
        A.fill(lambda c: (c.save(), c.translate(12, 36), c.scale(rx, ry), c.arc(0, 0, 1, 0, 7), c.restore(), c.fill()), BARK, sh)
    r = random.Random(12)
    for x in range(14, 146, 13): clump(A, x + r.uniform(-4, 4), 13 + r.uniform(-2, 3), 11, 5, 40, 6.5, .3, 1.0, r, MOSS)
    for x, l in ((22, 15), (63, 11), (91, 16), (128, 12)): vine(A, x, 56, l, r, .25, .7)
    fern(A, 46, 12, 22, -1.1, r); fern(A, 104, 12, 24, -2.0, r)
    return A
add('FALLEN', fallen())

# ------------------------------------------------------------------ so near the eye that they are only shapes
def soft(A, s):
    A.a = ndi.gaussian_filter(A.a, s); return A
def near_leaves():
    A = Art(130, 118); r = random.Random(15)
    for a, L, W in ((-.2, 104, 17), (.35, 100, 18), (.85, 98, 17), (1.35, 92, 15)): bigleaf(A, 4, 4, a, L, W, .05, .5, split=6, bend=12)
    return soft(A, .8)
add('NEARLEAF', near_leaves())
def near_frond():
    A = Art(130, 74); r = random.Random(16)
    fern(A, 2, 70, 120, -.75, r, .05, .4, W=.24); fern(A, 2, 74, 96, -.25, r, .05, .35, W=.22); return soft(A, .7)
add('NEARFROND', near_frond())
def near_trunk():
    A = Art(58, 330); tube(A, [(30, 340), (24, 200), (32, 90), (26, -10)], 44, 36, BARK, .02, .32, 171, moss=.3)
    r = random.Random(3); vine(A, 47, 0, 150, r, .1, .35); return soft(A, .7)
add('NEARTRUNK', near_trunk())

# ================================================================== the ground
W, H = 2340, 320
POOLS = [(316, 578, 234), (1320, 1480, 254), (1800, 1965, 254)]
key = [(0,224),(90,228),(180,221),(262,227),(300,232),(330,243),(560,243),(584,230),(640,227),   # shore, pool, shore
       (640.5,170),(700,172),(800,168),(899.5,171),                                              # a shelf
       (900,229),(1000,231),(1100,229),(1179.5,230),                                             # a hollow
       (1180,122),(1250,124),(1319.5,121),(1320,300),(1480,300),(1480.5,128),                    # a high shelf, a drop
       (1560,130),(1639.5,127),(1640,33),(1720,36),(1799.5,33),(1800,300),(1965,300),(1965.5,128),   # a cliff with a vine, a gap with a vine
       (2040,131),(2120,126),(2220,129),(2340,124)]
kx, ky = zip(*key)
x = np.arange(W); top = np.interp(x, kx, ky)
sm = ndi.gaussian_filter1d(top, 6); jump = ndi.maximum_filter1d(np.abs(np.gradient(top)), 26) > 6
top = np.where(jump, top, sm) 
walk = top.copy()

def ground():
    A = Art(W, H); yy, xx = np.mgrid[0:H, 0:W]
    solid = yy >= top
    for x0, x1, wy in POOLS: solid &= ~((xx > x0 - 6 + 5 * np.sin(yy / 5.)) & (xx < x1 + 6 + 5 * np.sin(yy / 6.)) & (yy >= wy - 1))
    solid = np.pad(solid, 12, mode='edge')
    d = ndi.distance_transform_edt(solid)[12:-12, 12:-12]; s = solid[12:-12, 12:-12]
    ds = ndi.gaussian_filter(d, 1.5); gy_, gx = np.gradient(ndi.gaussian_filter(d, 3)); up = np.clip(gy_, 0, 1); right = np.clip(-gx, 0, 1)
    n1 = noise(H, W, 26, 9, 201); n2 = noise(H, W, 9, 7, 202); n3 = noise(H, W, 60, 40, 203)
    # moss lies thick on what looks up, and hangs down a little over the sides
    thick = 6 + 13 * n1 * up + 4 * n2
    moss = np.clip((thick * np.clip(up * 1.5 - .35, 0, 1) - d) / 1.5, 0, 1)
    rock = .52 * np.exp(-d / 26) * (.55 + .6 * right + .3 * up) + (n2 - .5) * .28 * np.exp(-d / 30) + .05 + .10 * (n3 - .4) * np.exp(-d / 60)
    # boulders under the skin
    cells = np.random.default_rng(5).random((1130, 2)) * (W, H); from scipy.spatial import cKDTree
    q = np.stack([xx.ravel(), yy.ravel() * 1.35], 1); dd, _ = cKDTree(cells * (1, 1.35)).query(q, k=2)
    crack = np.clip((dd[:, 1] - dd[:, 0]).reshape(H, W) / 5, 0, 1)
    rock = rock * (.45 + .55 * crack)
    A.put(s.astype(np.float32), ROCK, np.clip(rock, .04, 1).astype(np.float32))
    ms = np.clip(1.02 - d / thick * .62 + (n2 - .5) * .7, .12, 1)
    A.put((moss * s).astype(np.float32), MOSS, ms.astype(np.float32))
    r = random.Random(33)
    for x0, y0, pts, w0 in ((640, 172, [(0, 4), (-7, 24), (-3, 44), (-12, 62)], 8), (650, 172, [(0, 6), (4, 30), (-2, 60)], 6), (1180, 124, [(2, 4), (-8, 34), (-4, 70), (-14, 108)], 9),
                            (1190, 124, [(0, 6), (3, 44), (-3, 90)], 6), (898, 174, [(0, 2), (8, 24), (5, 44), (14, 60)], 8), (1318, 124, [(0, 2), (7, 40), (2, 80), (10, 128)], 8), (1482, 130, [(0, 2), (-7, 40), (-3, 82), (-9, 124)], 8), (1640, 36, [(2, 2), (-5, 30), (-1, 56), (-8, 80)], 8), (1799, 36, [(0, 2), (7, 50), (2, 100), (9, 136)], 9), (1967, 130, [(0, 2), (-7, 40), (-2, 82), (-9, 124)], 8)):
        # roots over the edges of the shelves
        sub = Art(60, 150); tube(sub, [(28 + a, 8 + b) for a, b in pts], w0, 3, BARK, .2, .85, x0, moss=.35)
        ox, oy = x0 - 28, y0 - 8; hh = min(150, H - oy); B = np.s_[oy:oy + hh, ox:ox + 60]; m = sub.a[:hh]
        A.sh[B] = A.sh[B] * (1 - m) + sub.sh[:hh] * m; A.mat[B] = np.where(m > .5, sub.mat[:hh], A.mat[B]); A.a[B] = np.maximum(A.a[B], m)
    # the grass on top, dab by dab
    for x0 in range(0, W, 120):
        ln = min(150, W - x0); sub = Art(ln, H)
        for g in range(5):
            def dr(c):
                for _ in range(80):
                    px = r.uniform(0, 120); gx_ = min(W - 1, int(x0 + px))
                    if any(a - 8 < gx_ < b + 8 for a, b, _ in POOLS) and top[gx_] > 233: continue
                    leaf(c, px, top[gx_] + 3 - g * .3, -math.pi / 2 + r.gauss(0, .55), r.uniform(4, 8.5), 1.35)
            sub.fill(dr, MOSS, .42 + .14 * g)
        m = sub.a; B = np.s_[:, x0:x0 + ln]
        A.sh[B] = A.sh[B] * (1 - m) + sub.sh * m; A.mat[B] = np.where(m > .5, MOSS, np.where(A.a[B] < .02, MOSS, A.mat[B])); A.a[B] = np.maximum(A.a[B], m)
    A.sh = np.where(d > 34, np.round(A.sh * 12) / 12, A.sh)         # deep down it is nearly flat: long runs, small file
    return A
G = ground()

# ================================================================== packing
def pack(A):
    """a row: tokens. 00 skip n, 01 n pixels follow, 10 n (pixel, alpha) pairs, 11 one pixel n times; n = low 6 bits + 1"""
    q = (A.mat.astype(int) << 5 | np.clip(np.round(A.sh * 31), 0, 31).astype(int)); a = np.clip(np.round(A.a * 16), 0, 16).astype(int); a[a == 15] = 16; a[a == 1] = 0
    out = bytearray(); rows = []
    for y in range(A.h):
        rows.append(len(out)); Q, al = q[y], a[y]; i = 0; w = A.w
        last = np.nonzero(al)[0]; end = last[-1] + 1 if len(last) else 0
        while i < end:
            j = i
            if al[i] == 0:
                while j < end and al[j] == 0: j += 1
                n = j - i
                while n > 0: k = min(n, 64); out.append(k - 1); n -= k
            elif al[i] < 16:
                while j < end and 0 < al[j] < 16 and j - i < 64: j += 1
                out.append(0x80 | j - i - 1)
                for t in range(i, j): out += bytes((Q[t], al[t]))
            else:
                while j < end and al[j] == 16 and Q[j] == Q[i] and j - i < 64: j += 1
                if j - i >= 3: out.append(0xC0 | j - i - 1); out.append(Q[i])
                else:
                    j = i
                    while j < end and al[j] == 16 and j - i < 64 and not (j + 2 < end and al[j+1] == 16 == al[j+2] and Q[j] == Q[j+1] == Q[j+2]): j += 1
                    if j == i: j = i + 1
                    out.append(0x40 | j - i - 1); out += bytes(int(v) for v in Q[i:j])
            i = j
    rows.append(len(out)); return rows, bytes(out)

def main():
    CH = 93; chunks = []
    for i, x0 in enumerate(range(0, W, CH)):
        B = Art(CH, H - 24); B.mat, B.sh, B.a = G.mat[24:, x0:x0 + CH], G.sh[24:, x0:x0 + CH], G.a[24:, x0:x0 + CH]; chunks.append(('GROUND%d' % i, B))
    allst = stamps + chunks; data = bytearray(); rows = []; meta = []
    for n, A in allst:
        r_, d = pack(A); meta.append((n, A.w, A.h, len(rows), len(data))); rows += r_; data += d
        assert len(d) < 65536, n
        print('%-10s %4d x %-4d %6d' % (n, A.w, A.h, len(d)))
    print('all', len(data) + 2 * len(rows), 'bytes')
    with open(os.path.join(HERE, '..', 'art.h'), 'w') as f:
        f.write('/* made by tools/make_art.py: do not edit */\n#pragma once\n#include <stdint.h>\n')
        f.write('enum { %s, NSTAMP };\n' % ', '.join('S_' + m[0] for m in meta))
        f.write('typedef struct { uint16_t w, h, row; uint32_t at; } stamp_t;\nstatic const stamp_t STAMPS[NSTAMP] = {%s};\n' % ', '.join('{%d,%d,%d,%d}' % m[1:] for m in meta))
        f.write('static const uint16_t STAMP_ROWS[%d] = {%s};\n' % (len(rows), ','.join(map(str, rows))))
        f.write('#define GROUND_CH %d\n#define GROUND_N %d\n#define GROUND_Y 24\n#define WORLD_W %d\n' % (CH, len(chunks), W))
        f.write('static const uint8_t WALK[%d] = {%s};   /* the ground, every 2 pixels; 255: none */\n' % (W // 2, ','.join(str(int(255 if v > 250 else round(v))) for v in walk[::2])))
        f.write('static const uint8_t STAMP_DATA[%d] = {\n' % len(data))
        for i in range(0, len(data), 32): f.write(','.join(map(str, data[i:i + 32])) + ',\n')
        f.write('};\n')
    # a sheet to look at
    from PIL import Image
    ramp = {LEAF: ((6,34,36),(40,128,60),(190,232,110)), BARK: ((18,24,32),(92,84,66),(226,214,170)), ROCK: ((8,20,28),(52,86,82),(180,200,170)), GOLD: ((90,40,10),(236,160,40),(255,240,170)),
            WATER: ((10,50,60),(60,150,160),(230,255,250)), INK: ((0,4,8),(30,40,50),(120,130,140)), BLOOM: ((90,20,70),(240,130,150),(255,244,230)), MOSS: ((4,46,36),(44,140,36),(200,240,90))}
    lut = np.zeros((256, 3));
    for m, (a, b, c) in ramp.items():
        for s in range(32): t = s / 31; lut[m << 5 | s] = [np.interp(t, (0, .5, 1), (a[k], b[k], c[k])) for k in range(3)]
    def img(A): q = A.mat.astype(int) << 5 | np.clip(np.round(A.sh * 31), 0, 31).astype(int); return lut[q] * A.a[..., None] + np.array((120, 150, 140)) * (1 - A.a[..., None])
    sheet = np.full((900, 1300, 3), 60.); X = Y = rowh = 0
    for n, A in stamps:
        if X + A.w > 1300: X = 0; Y += rowh + 4; rowh = 0
        im = img(A)[:max(0, 900 - Y)]; sheet[Y:Y + im.shape[0], X:X + A.w] = im; X += A.w + 4; rowh = max(rowh, A.h)
    Image.fromarray(np.clip(sheet, 0, 255).astype(np.uint8)).save('/tmp/sheet.png'); Image.fromarray(np.clip(img(G), 0, 255).astype(np.uint8)).save('/tmp/ground.png')
main()
