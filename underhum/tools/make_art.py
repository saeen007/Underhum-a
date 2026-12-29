# SPDX-License-Identifier: GPL-3.0-or-later
# The jungle of UNDERHUM, painted and packed: python3 tools/make_art.py  ->  art.h (stamps, and the ground a foot can feel)
import sys, os
sys.path.insert(0, os.path.dirname(__file__))
from paint import *
HERE = os.path.dirname(os.path.abspath(__file__)); rnd = random.Random(7)
stamps = []                                                       # name, Art

def add(name, art): stamps.append((name, art)); return art
def calm(A, q=2):
    """fewer shades: it packs smaller, and at this size nobody misses them"""
    A.sh = (np.round(ndi.gaussian_filter(A.sh, .45) * 31 / q) * q / 31).astype(np.float32); return A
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
def ss_dark(at): return np.clip((at - .45) / .55, 0, 1)
def voice():
    """an old Voice: a great golden horn. Its mouthpiece low on the left, one long curl, its bell open to the sky"""
    w, h = 132, 150; A = Art(w, h); ss = np.linspace(0, 1, 400)
    from scipy.interpolate import CubicSpline
    P = np.array([(43, 119), (62, 126), (84, 126), (103, 114), (109, 93), (102, 70), (90, 46), (79, 20)], float); tt = np.linspace(0, 1, len(P))
    path = CubicSpline(tt, P)(ss); d = np.gradient(path, axis=0); d /= np.linalg.norm(d, axis=1)[:, None]; n = np.stack([-d[:, 1], d[:, 0]], 1)
    rad = 6.0 + 6.5 * ss + 27 * np.clip((ss - .52) / .48, 0, 1) ** 2.6 + 3.0 * np.exp(-(ss / .03) ** 2)
    tube(A, [(58, h + 4), (62, 140), (70, 124)], 11, 8, ROCK, .2, .7, 141, moss=.3); tube(A, [(112, h + 4), (107, 138), (100, 118)], 12, 8, ROCK, .2, .75, 142, moss=.3)
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32); m = np.zeros((h, w), np.float32); sh = np.zeros((h, w), np.float32); at = np.zeros((h, w), np.float32)
    best = np.full((h, w), 1e9)
    for i in range(400):                                            # which piece of the pipe is nearest; how far across it
        rx, ry = xx - path[i, 0], yy - path[i, 1]; r2 = np.hypot(rx, ry) / rad[i]; k = r2 < best
        best[k] = r2[k]; q = (rx * n[i, 0] + ry * n[i, 1]) / rad[i]; sh[k] = q[k]; at[k] = ss[i]
    m = np.clip((1.0 - best) * 7, 0, 1).astype(np.float32); m[(yy < 17 + (80 - xx) * .30)] = 0
    lx = np.interp(at, ss, n[:, 0]) * sh; ly = np.interp(at, ss, n[:, 1]) * sh                                                  # light from up and left
    body = .40 - .30 * (lx * .6 + ly * .8) + .30 * np.exp(-((lx * .6 + ly * .8 + .55) / .16) ** 2) - .22 * np.clip(np.abs(sh) - .82, 0, 1) / .18 + (noise(h, w, 5, 9, 143) - .5) * .22 - .10 * ss_dark(at)
    tarn = np.clip((noise(h, w, 5, 8, 144) - .69) * 6, 0, 1) * m
    A.put(m, GOLD, np.clip(body, .05, .95).astype(np.float32)); A.put((tarn > .4).astype(np.float32) * m, MOSS, np.clip(body * .9, .1, .8).astype(np.float32))
    for c_ in (.10, .27, .44, .60, .76):                             # rings that go right round it
        A.put(m * (np.abs(at - c_) < .013).astype(np.float32), GOLD, np.clip(body + .34, .3, 1).astype(np.float32)); A.put(m * (np.abs(at - c_ - .021) < .008).astype(np.float32), GOLD, np.full((h, w), .10, np.float32))
    def lip(rx, ry, mat, v): A.fill(lambda c: (c.save(), c.translate(74, 15), c.rotate(-.28), c.scale(rx, ry), c.arc(0, 0, 1, 0, 7), c.restore(), c.fill()), mat, v)
    lip(45, 13.5, GOLD, .55); lip(43.5, 12, GOLD, 1.0); lip(39.5, 9.6, GOLD, .22); lip(33, 6.8, INK, .1)
    A.fill(lambda c: (c.save(), c.translate(43, 119), c.rotate(.25), c.scale(5, 11), c.arc(0, 0, 1, 0, 7), c.restore(), c.fill()), GOLD, 1.0)
    A.fill(lambda c: (c.save(), c.translate(42.5, 119), c.rotate(.25), c.scale(3.2, 8.5), c.arc(0, 0, 1, 0, 7), c.restore(), c.fill()), INK, .05)
    for cx_, cy_, a_, b_, n_ in ((112, 92, 5, 9, 16), (100, 66, 5, 7, 12), (106, 34, 6, 9, 16), (72, 118, 9, 3, 14)): clump(A, cx_, cy_, a_, b_, n_, 5, .3, .95, random.Random(cx_), MOSS)       # it has stood here a long time
    clump(A, 60, 142, 14, 5, 34, 6, .25, .95, random.Random(2), MOSS); clump(A, 108, 142, 14, 5, 34, 6, .25, .95, random.Random(3), MOSS)
    return A
add('VOICE', voice())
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

# ------------------------------------------------------------------ the Still Village: gourd-shaped huts on stilts
def hut(seed, w, h, bw, bh, roof):
    A = Art(w, h); cx = w * .5; by = h - 44; r = random.Random(seed); yy, xx = np.mgrid[0:h, 0:w]
    for k in (-.42, -.16, .16, .42): tube(A, [(cx + k * bw, by - 6), (cx + k * bw * 1.18, h + 4)], 5, 4, BARK, .12, .6, seed + int(k * 50) + 40)
    tube(A, [(cx - bw * .46, h - 16), (cx + bw * .1, by + 2)], 2.4, 2.4, BARK, .15, .5, seed + 9); tube(A, [(cx + bw * .5, h - 14), (cx, by + 2)], 2.4, 2.4, BARK, .15, .55, seed + 8)
    body = A.mask(lambda c: (c.move_to(cx - bw * .36, by), c.curve_to(cx - bw * .62, by - bh * .3, cx - bw * .52, by - bh * .95, cx - bw * .2, by - bh), c.line_to(cx + bw * .2, by - bh),
                             c.curve_to(cx + bw * .52, by - bh * .95, cx + bw * .62, by - bh * .3, cx + bw * .36, by), c.close_path(), c.fill()))
    weave = ((yy // 3 + xx // 5) % 2) * .10 + (noise(h, w, 9, 3, seed) - .5) * .3
    A.put(body, BARK, (.40 + .42 * np.clip((xx - cx) / bw + .35, -.3, 1) + weave - .004 * (yy - by + bh)).astype(np.float32))
    for t in (.3, .72): A.fill(lambda c: (c.set_line_width(1.6), c.move_to(cx - bw * .53, by - bh * t), c.curve_to(cx - bw * .2, by - bh * t + 5, cx + bw * .2, by - bh * t + 5, cx + bw * .53, by - bh * t), c.stroke()), BARK, .82)
    # a door with light behind it, a round window
    dx = cx - bw * .22
    A.fill(lambda c: (c.move_to(dx - 8.5, by), c.line_to(dx - 8.5, by - 20), c.curve_to(dx - 8, by - 31, dx + 8, by - 31, dx + 8.5, by - 20), c.line_to(dx + 8.5, by), c.fill()), BARK, .2)
    A.fill(lambda c: (c.move_to(dx - 6.5, by), c.line_to(dx - 6.5, by - 19), c.curve_to(dx - 6, by - 28, dx + 6, by - 28, dx + 6.5, by - 19), c.line_to(dx + 6.5, by), c.fill()), WATER, .72)
    wx, wy = cx + bw * .24, by - bh * .5
    A.fill(lambda c: (c.arc(wx, wy, 9.5, 0, 7), c.fill()), BARK, .2); A.fill(lambda c: (c.arc(wx, wy, 7.6, 0, 7), c.fill()), WATER, .85); A.fill(lambda c: (c.arc(wx + 1, wy + 1.5, 4, 0, 7), c.fill()), WATER, 1.0)
    A.fill(lambda c: (c.set_line_width(1.2), c.move_to(wx - 8, wy), c.line_to(wx + 8, wy), c.move_to(wx, wy - 8), c.line_to(wx, wy + 8), c.stroke()), BARK, .25)
    # the roof: reeds, laid in rows, a knot on top
    ty = by - bh - roof
    for g in range(5):
        def dr(c):
            for k in range(46):
                t = (k + r.random()) / 46 * 2 - 1; u = .18 + .82 * (1 - g / 5) if g else 1.0
                y0 = ty + (by - bh + 8 - ty) * (u - .22 if u > .3 else 0); y1 = ty + (by - bh + 12 - ty) * u + r.uniform(-1, 3)
                x0 = cx + t * bw * .74 * max(u - .2, .03) ; x1 = cx + t * bw * .74 * u
                leaf(c, x0, y0, math.atan2(y1 - y0, x1 - x0), math.hypot(x1 - x0, y1 - y0), 1.7)
        A.fill(dr, BARK, .42 + .11 * g)
    A.fill(lambda c: (c.move_to(cx - 3, ty + 7), c.line_to(cx, ty - 5), c.line_to(cx + 3, ty + 7), c.fill()), BARK, .9)
    # a landing with a rail
    tube(A, [(cx - bw * .72, by + 1), (cx + bw * .66, by + 1)], 5, 5, BARK, .3, .95, seed + 3)
    for t in np.linspace(-.7, -.42, 3): A.fill(lambda c: (c.set_line_width(1.6), c.move_to(cx + bw * t, by), c.line_to(cx + bw * t, by - 13), c.stroke()), BARK, .6)
    A.fill(lambda c: (c.set_line_width(1.8), c.move_to(cx - bw * .72, by - 13), c.line_to(cx - bw * .4, by - 12), c.stroke()), BARK, .85)
    clump(A, cx + bw * .1, ty + roof * .55, bw * .3, 4, 22, 5, .3, .9, r, MOSS)
    return A
add('HUT', hut(301, 118, 142, 74, 48, 34)); add('HUT2', hut(317, 96, 118, 56, 36, 30))
def lantern():
    A = Art(13, 22); A.fill(lambda c: (c.set_line_width(1), c.move_to(6.5, 0), c.line_to(6.5, 6), c.stroke()), BARK, .5)
    A.fill(lambda c: (c.save(), c.translate(6.5, 13), c.scale(5.4, 6.6), c.arc(0, 0, 1, 0, 7), c.restore(), c.fill()), WATER, .7); A.fill(lambda c: (c.save(), c.translate(7, 14), c.scale(3, 4), c.arc(0, 0, 1, 0, 7), c.restore(), c.fill()), WATER, 1.0)
    for y in (6.6, 19.4): A.fill(lambda c: (c.set_line_width(1.8), c.move_to(3.6, y), c.line_to(9.4, y), c.stroke()), BARK, .35)
    return A
add('LANTERN', lantern())
def boat():
    w, h = 84, 26; A = Art(w, h); yy, xx = np.mgrid[0:h, 0:w]
    m = A.mask(lambda c: (c.move_to(1, 1), c.curve_to(10, 9, 14, 10, 24, 10), c.line_to(62, 10), c.curve_to(70, 10, 75, 8, 83, 2), c.curve_to(80, 17, 72, 25, 60, 25), c.line_to(24, 25), c.curve_to(12, 25, 5, 15, 1, 1), c.fill()))
    A.put(m, BARK, (.95 - (yy - 6) * .035 + (noise(h, w, 22, 2, 333) - .5) * .35).astype(np.float32))
    A.fill(lambda c: (c.set_line_width(2), c.move_to(3, 4), c.curve_to(11, 11, 15, 11.5, 24, 11.5), c.line_to(62, 11.5), c.curve_to(70, 11.5, 75, 10, 81, 5), c.stroke()), GOLD, .72)
    for y in (16, 20.5): A.fill(lambda c: (c.set_line_width(.8), c.move_to(9, y), c.line_to(75, y), c.stroke()), BARK, .2)
    return A
add('BOAT', boat())
def shell():
    A = Art(22, 18)
    A.fill(lambda c: (c.move_to(11, 17), c.curve_to(-2, 14, 1, 3, 11, 1), c.curve_to(21, 3, 24, 14, 11, 17), c.fill()), GOLD, .62)
    for k in range(-3, 4): A.fill(lambda c: (c.set_line_width(1), c.move_to(11, 16), c.line_to(11 + k * 3.1, 3.4 + abs(k) * 1.3), c.stroke()), GOLD, .95 if k % 2 == 0 else .4)
    A.fill(lambda c: (c.arc(12, 12, 3, 0, 7), c.fill()), GOLD, 1.0); return A
add('SHELL', shell())
def clam():
    A = Art(20, 12); A.fill(lambda c: (c.move_to(1, 11), c.curve_to(2, 0, 18, 0, 19, 11), c.fill()), ROCK, .55)
    for k in range(-2, 3): A.fill(lambda c: (c.set_line_width(.9), c.move_to(10, 11), c.line_to(10 + k * 4, 3 + abs(k)), c.stroke()), ROCK, .8)
    return A
add('CLAM', clam())
def kelp(seed, w, h, n):
    A = Art(w, h); r = random.Random(seed)
    for k in range(n):
        x = w * (.25 + .5 * k / max(1, n - 1)); L = h * r.uniform(.65, .98); px = x
        for i in range(int(L)):
            qx = x + math.sin(i * .09 + k * 2) * 3; A.fill(lambda c: (c.set_line_width(1.5), c.move_to(px, h - i), c.line_to(qx, h - i - 1), c.stroke()), MOSS, .4); px = qx
            if i % 7 == 3: sd = 1 if (i // 7) % 2 else -1; A.fill(lambda c: leaf(c, qx, h - i, -math.pi / 2 + sd * .75, r.uniform(9, 14), 2.6, sd * 2), MOSS, .35 + .5 * i / L)
    return A
add('KELP', kelp(341, 44, 104, 3)); add('KELP2', kelp(342, 36, 62, 3))
def pots():
    A = Art(44, 26); yy, xx = np.mgrid[0:26, 0:44]
    for x, w_, h_ in ((10, 8, 17), (24, 7, 13), (35, 6, 10)):
        m = A.mask(lambda c: (c.move_to(x - w_ * .45, 26 - h_), c.curve_to(x - w_ * 1.3, 26 - h_ * .7, x - w_, 26, x - w_ * .5, 26), c.line_to(x + w_ * .5, 26), c.curve_to(x + w_, 26, x + w_ * 1.3, 26 - h_ * .7, x + w_ * .45, 26 - h_), c.fill()))
        A.put(m, BARK, (.55 + .35 * np.clip((xx - x) / w_, -1, 1)).astype(np.float32)); A.fill(lambda c: (c.set_line_width(2), c.move_to(x - w_ * .5, 26 - h_), c.line_to(x + w_ * .5, 26 - h_), c.stroke()), BARK, .95)
        A.fill(lambda c: (c.set_line_width(1.2), c.move_to(x - w_ * .85, 26 - h_ * .55), c.line_to(x + w_ * .85, 26 - h_ * .55), c.stroke()), GOLD, .6)
    return A
add('POTS', pots())

# ------------------------------------------------------------------ the Drowned Steps: old stone, and things that ring
def stones(seed, w, h, rows, wear):
    """a course of cut stone, old, mossed where rain sits"""
    A = Art(w, h); r = random.Random(seed); n = noise(h, w, 7, 5, seed); yy, xx = np.mgrid[0:h, 0:w]
    A.a[:] = 1; A.mat[:] = ROCK; A.sh[:] = .16
    rh = h / rows
    for k in range(rows):
        x = -r.uniform(0, 14) if k % 2 else 0
        while x < w:
            bw = r.uniform(14, 24); y0 = k * rh
            if x + bw > w - 8: bw = w - x
            m = A.mask(lambda c: (c.rectangle(x + .8, y0 + .8, bw - 1.6, rh - 1.6), c.fill()))
            sh = r.uniform(.42, .56) + (n - .5) * .34 + .16 * np.clip(1 - (yy - y0) / 3, 0, 1) - .14 * np.clip((yy - y0 - rh + 4) / 3, 0, 1) + .08 * np.clip((xx - x - bw + 4) / 3, 0, 1)
            A.put(m, ROCK, sh.astype(np.float32)); x += bw
    mo = (noise(h, w, 13, 6, seed + 1) > 1 - wear); A.put(ndi.gaussian_filter(mo.astype(np.float32), .6), MOSS, (.25 + .5 * noise(h, w, 4, 4, seed + 2)).astype(np.float32), k=.9)
    return A
add('STONE', stones(401, 48, 24, 2, .10)); add('STONE2', stones(407, 48, 24, 2, .27))
def cap():
    """the lip along the top of a wall: a carved ledge, grass on it"""
    A = Art(48, 20); yy, xx = np.mgrid[0:20, 0:48]
    A.put(A.mask(lambda c: (c.rectangle(0, 8, 48, 12), c.fill())), ROCK, (.72 - (yy - 8) * .035 + (noise(20, 48, 6, 4, 411) - .5) * .3).astype(np.float32))
    for x in range(3, 48, 9): A.fill(lambda c: (c.set_line_width(1.2), c.move_to(x, 17), c.line_to(x, 12), c.line_to(x + 5, 12), c.line_to(x + 5, 15), c.stroke()), ROCK, .26)
    r = random.Random(8)
    for k in range(34): x = r.uniform(0, 48); A.fill(lambda c: leaf(c, x, 10, -math.pi / 2 + r.gauss(0, .5), r.uniform(4, 8), 1.3), MOSS, r.uniform(.4, 1))
    clump(A, 24, 9, 24, 3, 40, 4, .35, 1.0, r, MOSS); return A
add('CAP', cap())
def pillar():
    w, h = 34, 170; A = Art(w, h); yy, xx = np.mgrid[0:h, 0:w]; n = noise(h, w, 5, 16, 421)
    A.put(A.mask(lambda c: (c.rectangle(7, 14, 20, 142), c.fill())), ROCK, (.30 + .42 * np.clip((xx - 7) / 20, 0, 1) + .09 * np.sin(xx * 1.5) + (n - .5) * .35).astype(np.float32))
    for y, g in ((2, 34), (8, 28), (152, 28), (160, 34)): A.put(A.mask(lambda c: (c.rectangle(17 - g / 2, y, g, 8), c.fill())), ROCK, (.45 + .3 * xx / w - .03 * (yy - y) + (n - .5) * .2).astype(np.float32))
    for y in range(34, 150, 26):                                    # a hill with a face, over and over
        A.fill(lambda c: (c.set_line_width(1.3), c.arc(17, y + 8, 7, math.pi, 0), c.move_to(12.5, y + 5), c.line_to(15, y + 6), c.move_to(19, y + 6), c.line_to(21.5, y + 5), c.stroke()), ROCK, .2)
    for k in range(4): clump(A, random.Random(k).uniform(6, 28), 14 + k * 40, 8, 10, 26, 5, .25, .9, random.Random(k), MOSS)
    return A
add('PILLAR', pillar())
def temple():
    """the steps themselves, far off: a stair of terraces with one dark door"""
    w, h = 210, 138; A = Art(w, h); yy, xx = np.mgrid[0:h, 0:w]; n = noise(h, w, 8, 5, 431); r = random.Random(3)
    for k in range(7):
        y = 20 + k * 17; hw = 24 + k * 13.5
        A.put(A.mask(lambda c: (c.rectangle(105 - hw, y, hw * 2, 18), c.fill())), ROCK, (.40 + .30 * np.clip((xx - 105) / hw, -1, 1) - .012 * (yy - y) + (n - .5) * .3).astype(np.float32))
        A.fill(lambda c: (c.rectangle(105 - hw - 1.5, y, hw * 2 + 3, 3), c.fill()), ROCK, .86)
        for q in range(3): x = r.uniform(-hw, hw); clump(A, 105 + x, y + 2, 10, 4, 22, 4.5, .3, .95, r, MOSS)
    A.put(A.mask(lambda c: (c.move_to(93, 138), c.line_to(97, 24), c.line_to(113, 24), c.line_to(117, 138), c.fill())), ROCK, (.55 + .22 * ((yy // 4) % 2) + (n - .5) * .1).astype(np.float32))
    A.put(A.mask(lambda c: (c.rectangle(88, 4, 34, 18), c.fill())), ROCK, (.6 + (n - .5) * .3).astype(np.float32)); A.fill(lambda c: (c.move_to(99, 22), c.line_to(99, 12), c.curve_to(100, 6, 110, 6, 111, 12), c.line_to(111, 22), c.fill()), INK, .1)
    A.fill(lambda c: (c.rectangle(85, 1, 40, 4), c.fill()), ROCK, .9)
    return A
add('TEMPLE', temple())
def bell(k):
    w, h = ((44, 50), (34, 39), (25, 29))[k]; A = Art(w, h); yy, xx = np.mgrid[0:h, 0:w]; cx = w / 2
    m = A.mask(lambda c: (c.move_to(cx - w * .16, h * .16), c.curve_to(cx - w * .40, h * .3, cx - w * .34, h * .7, cx - w * .46, h * .90), c.line_to(cx + w * .46, h * .90), c.curve_to(cx + w * .34, h * .7, cx + w * .40, h * .3, cx + w * .16, h * .16), c.fill()))
    A.put(m, ROCK, (.32 + .55 * xx / w + (noise(h, w, 6, 6, 441 + k) - .5) * .25).astype(np.float32))
    A.fill(lambda c: (c.set_line_width(2.4), c.arc(cx, h * .12, w * .10, 0, 7), c.stroke()), ROCK, .7)
    for t, lw in ((.80, 2.6), (.36, 1.4)): A.fill(lambda c: (c.set_line_width(lw), c.move_to(cx - w * (.41 if t > .5 else .32), h * t), c.line_to(cx + w * (.41 if t > .5 else .32), h * t), c.stroke()), GOLD, .75)
    for q in range(3 - k): A.fill(lambda c: (c.arc(cx + (q - (2 - k) / 2) * 6, h * .58, 1.7, 0, 7), c.fill()), GOLD, .95)
    A.fill(lambda c: (c.arc(cx, h * .92, w * .09, 0, 7), c.fill()), ROCK, .3); return A
for k in range(3): add('BELL%d' % k, bell(k))
def lotus():
    A = Art(40, 20); r = random.Random(4)
    A.fill(lambda c: (c.save(), c.translate(20, 16), c.scale(18, 3), c.arc(0, 0, 1, 0, 7), c.restore(), c.fill()), MOSS, .5)
    for a in (-1.35, 1.35, -.95, .95, -.5, .5, 0): bigleaf(A, 20, 15, -math.pi / 2 + a, 13, 3.4, .55, 1.0, BLOOM)
    A.fill(lambda c: (c.arc(20, 11, 2.2, 0, 7), c.fill()), GOLD, .9); return A
add('LOTUS', lotus())

# ------------------------------------------------------------------ the deep hall: a round door as tall as three boys, and what has grown over it
def gate():
    """a millstone of a door: rings cut in it, and gold let into the middle one. The same whichever way it is turned, so it can roll"""
    n = 94; A = Art(n, n); yy, xx = np.mgrid[0:n, 0:n] + .5; c0 = n / 2; d = np.hypot(xx - c0, yy - c0); lit = ((xx - c0) * .55 - (yy - c0) * .83) / 46; ns = noise(n, n, 12, 9, 611)
    A.put(A.mask(lambda c: (c.arc(c0, c0, 46, 0, 7), c.fill())), ROCK, (.46 + .16 * lit + (ns - .5) * .26).astype(np.float32))
    for r0, r1, up in ((46, 40, 1), (31, 27, 1), (14, 11, 1)):                       # raised rings: light on the side to the light, dark on the other
        ring = np.clip(r0 - d, 0, 1) * np.clip(d - r1, 0, 1); A.put(ring.astype(np.float32), ROCK, (.60 + .26 * lit + (ns - .5) * .2).astype(np.float32), inside=True)
        A.put((np.clip(1.4 - np.abs(d - r1 + .6), 0, 1)).astype(np.float32), ROCK, (.24 + .1 * -lit).astype(np.float32), inside=True)
    for k in range(12):                                                             # spokes between the rings
        t = k * math.pi / 6; A.fill(lambda c: (c.set_line_width(2.2), c.move_to(c0 + 32 * math.cos(t), c0 + 32 * math.sin(t)), c.line_to(c0 + 39 * math.cos(t), c0 + 39 * math.sin(t)), c.stroke()), ROCK, .2, inside=True)
    for k in range(8):                                                              # the hum, going out: gold
        t = k * math.pi / 4 + .39
        A.fill(lambda c: (c.set_line_width(2.4), c.arc(c0, c0, 20.5, t - .24, t + .24), c.stroke()), GOLD, .62 + .2 * math.cos(t + .9), inside=True)
    A.fill(lambda c: (c.arc(c0, c0, 6.5, 0, 7), c.fill()), GOLD, .7, inside=True); A.fill(lambda c: (c.arc(c0 - .8, c0 + 1, 3.4, 0, 7), c.fill()), GOLD, .3, inside=True)
    r = random.Random(5)
    for k in range(4):                                                              # cracks
        t = r.uniform(0, 6.28); x, y = c0 + 45 * math.cos(t), c0 + 45 * math.sin(t); q = [(x, y)]
        for i in range(4): t2 = t + math.pi + r.uniform(-.8, .8); x += 5 * math.cos(t2); y += 5 * math.sin(t2); q.append((x, y))
        A.fill(lambda c: (c.set_line_width(1), c.move_to(*q[0]), [c.line_to(*v) for v in q[1:]], c.stroke()), ROCK, .12, inside=True)
    mo = (noise(n, n, 11, 8, 617) > .66).astype(np.float32) * np.clip((yy - 40) / 40, 0, 1) ** .5; A.put(ndi.gaussian_filter(mo, .6).astype(np.float32), MOSS, (.22 + .4 * noise(n, n, 4, 4, 619)).astype(np.float32), k=.85, inside=True)
    return A
add('GATE', calm(gate()))
def portal():
    """half of what it stands in: a pier, and stones round an arch (the other half is this one, turned)"""
    w, h = 74, 142; A = Art(w, h); yy, xx = np.mgrid[0:h, 0:w] + .5; cy = 80; ns = noise(h, w, 12, 9, 623); r = random.Random(9)
    A.put(A.mask(lambda c: (c.rectangle(4, 26, 22, 116), c.fill())), ROCK, (.34 + .3 * xx / 26 + (ns - .5) * .3).astype(np.float32))
    for y in range(26, 142, 19): A.fill(lambda c: (c.rectangle(4, y, 22, 1.6), c.fill()), ROCK, .15); A.fill(lambda c: (c.rectangle(4, y + 1.6, 22, 1.4), c.fill()), ROCK, .66)
    A.put(((np.hypot(xx - w, yy - cy) > 51) & (yy > 14) & (yy < cy) & (xx > 25)).astype(np.float32), ROCK, .16)
    for k in range(8):                                                              # the stones of the arch
        t0 = math.pi + k * math.pi / 14.6; t1 = t0 + math.pi / 14.6 - .03
        A.fill(lambda c: (c.arc(w, cy, 67, t0, t1), c.arc_negative(w, cy, 50, t1, t0), c.close_path(), c.fill()), ROCK, (r.uniform(.42, .58) + .012 * (67 - np.hypot(xx - w, yy - cy)) + (ns - .5) * .3).astype(np.float32))
    A.fill(lambda c: (c.set_line_width(1.6), c.arc(w, cy, 58.5, math.pi, math.pi * 1.5), c.stroke()), GOLD, .5, inside=True)
    A.put(A.mask(lambda c: (c.move_to(0, 26), c.line_to(0, 16), c.line_to(30, 8), c.line_to(74, 3), c.line_to(74, 13), c.line_to(40, 19), c.line_to(30, 26), c.fill())), ROCK, (.62 + (ns - .5) * .3 - .012 * (yy - 10)).astype(np.float32))
    A.put(A.mask(lambda c: (c.rectangle(0, 134, 34, 8), c.fill())), ROCK, (.55 + (ns - .5) * .3).astype(np.float32))
    for x, y, rx in ((8, 14, 12), (30, 9, 14), (56, 5, 14), (14, 60, 6), (20, 104, 7)): clump(A, x, y, rx, 4, int(rx * 3), 5, .25, .95, r, MOSS)
    for x, L in ((10, 44), (24, 30), (46, 20)): vine(A, x, 16, L, r, .25, .8)
    return A
add('PORTAL', calm(portal()))
def strand(k):
    """old weed, as thick as his arm: rooted at one foot of the door, drawn tight across it, holding on at the other side"""
    w, h = ((120, 122), (120, 118), (124, 70))[k]; A = Art(w, h); r = random.Random(631 + k)
    P = (((8, 118), (22, 88), (52, 66), (80, 40), (108, 6)), ((112, 114), (100, 84), (66, 62), (36, 34), (12, 6)), ((3, 34), (30, 48), (62, 52), (94, 46), (121, 30)))[k]
    from scipy.interpolate import CubicSpline
    t = np.linspace(0, 1, len(P)); X, Y = CubicSpline(t, [p[0] for p in P]), CubicSpline(t, [p[1] for p in P])
    def off(a, amp, fr): return [(float(X(q)) + amp * math.sin(q * fr + a), float(Y(q)) + amp * math.cos(q * fr + a) * .8) for q in np.linspace(0, 1, 9)]
    for i in range(16):                                                             # leaves behind
        q = r.uniform(.04, .96); a = r.uniform(0, 6.28); bigleaf(A, float(X(q)), float(Y(q)), a, r.uniform(11, 18), 3.4, .16, .5, MOSS, bend=r.uniform(-5, 5))
    tube(A, off(2.2, 3.6, 15), 6.5, 4.5, BARK, .10, .55, 640 + k, moss=.35)          # two ropes of it, twisted round each other
    tube(A, off(5.3, 3.6, 15), 7.5, 5.0, MOSS, .14, .72, 650 + k)
    for i in range(5): q = .1 + .19 * i + r.uniform(-.03, .03); x, y = float(X(q)), float(Y(q)); s = r.choice((-1, 1)); tube(A, [(x, y), (x + 5 * s, y - 7), (x + 9 * s, y - 3), (x + 7 * s, y + 3)], 2.2, .9, MOSS, .3, .85, 660 + i)      # tendrils
    for i in range(15):                                                             # and leaves in front, where the light is
        q = r.uniform(.02, .98); a = r.uniform(-2.8, .2); bigleaf(A, float(X(q)), float(Y(q)), a, r.uniform(8, 14), 2.9, .4, 1.0, MOSS, bend=r.uniform(-4, 4))
    return A
for k in range(3): add('STRAND%d' % k, calm(strand(k), 1))
def fish(k):
    A = Art(19, 11); b = (0, 1.6)[k]; yy, xx = np.mgrid[0:11, 0:19]
    A.fill(lambda c: (c.move_to(6, 5.5), c.line_to(1, 2 + b), c.line_to(2.5, 5.5), c.line_to(1, 9 + b * .6), c.close_path(), c.fill()), GOLD, .6)
    A.put(A.mask(lambda c: (c.move_to(4.5, 5.5), c.curve_to(8, .6, 15, 1, 18, 5.4), c.curve_to(15, 9.6, 8, 10, 4.5, 5.5), c.fill())), ROCK, (1.0 - .055 * yy).astype(np.float32))
    A.fill(lambda c: (c.set_line_width(1.5), c.move_to(5, 5.5), c.curve_to(9, 4.2, 13, 4.2, 16, 5), c.stroke()), GOLD, .85, inside=True); A.fill(lambda c: (c.move_to(9, 2.4), c.line_to(11.5, 0), c.line_to(13, 2.2), c.fill()), GOLD, .7)
    A.fill(lambda c: (c.arc(15, 4.3, .9, 0, 7), c.fill()), INK, 0.); return A
add('FISH0', fish(0)); add('FISH1', fish(1))

# ------------------------------------------------------------------ so near the eye that they are only shapes
def soft(A, s):
    A.a = ndi.gaussian_filter(A.a, s); A.sh = (np.round(ndi.gaussian_filter(A.sh, (.6, 1.2)) * 31 / 2) * 2 / 31).astype(np.float32); return A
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
    A = Art(58, 330); tube(A, [(28, 342), (28, 318), (24, 200), (32, 90), (28, 12), (28, -12)], 41, 41, BARK, .02, .32, 171, moss=.3)
    r = random.Random(3); vine(A, 47, 0, 150, r, .1, .35); A = soft(A, .7)
    A.sh = (np.round(ndi.gaussian_filter(A.sh, (5.0, 3.4)) * 31 / 3) * 3 / 31).astype(np.float32); return A                # out of focus: broad strokes will do, and they pack small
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
ROOTS = ((640, 172, [(0, 4), (-7, 24), (-3, 44), (-12, 62)], 8), (650, 172, [(0, 6), (4, 30), (-2, 60)], 6), (1180, 124, [(2, 4), (-8, 34), (-4, 70), (-14, 108)], 9),
                            (1190, 124, [(0, 6), (3, 44), (-3, 90)], 6), (898, 174, [(0, 2), (8, 24), (5, 44), (14, 60)], 8), (1318, 124, [(0, 2), (7, 40), (2, 80), (10, 128)], 8), (1482, 130, [(0, 2), (-7, 40), (-3, 82), (-9, 124)], 8), (1640, 36, [(2, 2), (-5, 30), (-1, 56), (-8, 80)], 8), (1799, 36, [(0, 2), (7, 50), (2, 100), (9, 136)], 9), (1967, 130, [(0, 2), (-7, 40), (-2, 82), (-9, 124)], 8))
def shape(key, W):
    kx, ky = zip(*key); x = np.arange(W); top = np.interp(x, kx, ky)
    sm = ndi.gaussian_filter1d(top, 6); jump = ndi.maximum_filter1d(np.abs(np.gradient(top)), 26) > 6
    return np.where(jump, top, sm)
walk = shape(key, W)

def ground(W, H, top, POOLS, ROOTS, wet=9999):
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
    cells = np.random.default_rng(5).random((int(1130 * W * H / 2340 / 320), 2)) * (W, H); from scipy.spatial import cKDTree
    q = np.stack([xx.ravel(), yy.ravel() * 1.35], 1); dd, _ = cKDTree(cells * (1, 1.35)).query(q, k=2)
    crack = np.clip((dd[:, 1] - dd[:, 0]).reshape(H, W) / 5, 0, 1)
    crack = crack + (1 - crack) * np.clip((d - 34) / 26, 0, 1)            # deep down the stones run together into the dark
    rock = rock * (.45 + .55 * crack)
    rock = np.where(d > 62, .05, rock)
    A.put(s.astype(np.float32), ROCK, np.clip(rock, .04, 1).astype(np.float32))
    if wet < 9999:                                                  # the river's bed: sand in ripples, a little weed
        under = yy > wet; sand = np.clip((7 + 9 * n1 - d) / 2, 0, 1) * under; moss = moss * ~under
        A.put((sand * s).astype(np.float32), ROCK, np.clip(.78 - d * .035 + .09 * np.sin(xx * .35 + yy * .5 + n1 * 9) + (n2 - .5) * .3, 0, 1).astype(np.float32))
        A.put((np.clip(n1 * 2.4 - 1.35, 0, 1) * sand * s).astype(np.float32), MOSS, (.3 + .5 * n2).astype(np.float32))
    ms = np.clip(1.02 - d / thick * .62 + (n2 - .5) * .7, .12, 1)
    A.put((moss * s).astype(np.float32), MOSS, ms.astype(np.float32))
    r = random.Random(33)
    for x0, y0, pts, w0 in ROOTS:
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
                    if any(a - 8 < gx_ < b + 8 for a, b, _ in POOLS) and top[gx_] > 233 or top[gx_] > wet - 2: continue
                    leaf(c, px, top[gx_] + 3 - g * .3, -math.pi / 2 + r.gauss(0, .55), r.uniform(4, 8.5), 1.35)
            sub.fill(dr, MOSS, .42 + .14 * g)
        m = sub.a; B = np.s_[:, x0:x0 + ln]
        A.sh[B] = A.sh[B] * (1 - m) + sub.sh * m; A.mat[B] = np.where(m > .5, MOSS, np.where(A.a[B] < .02, MOSS, A.mat[B])); A.a[B] = np.maximum(A.a[B], m)
    A.sh = np.where(d > 22, np.round(A.sh * 11) / 11, A.sh)         # deep down it is nearly flat: long runs, small file
    return A
G = ground(W, H, walk, POOLS, ROOTS)
VW, VH = 1760, 492                                                  # the village: a shore, a river, a high bank
vkey = [(0,222),(120,224),(300,221),(392,223),(430,235),(470,262),(540,302),(640,352),(760,392),(900,402),(1000,388),(1100,397),(1239.5,392),(1240,160),(1320,158),(1410,168),(1510,204),(1610,224),(1760,222)]
vwalk = shape(vkey, VW)
VG = ground(VW, VH, vwalk, [], ((1240, 162, [(2, 2), (-7, 40), (-3, 80), (-10, 126)], 9), (1252, 162, [(0, 6), (4, 40), (-3, 90)], 6)), wet=236)

SW, SH = 2480, 470                                                  # the drowned steps: a shore, a basin, a wall, an islet, a way under, a hall
skey = [(0,186),(110,190),(250,185),(318,189),(520,292),(640,372),(760,390),(899.5,392),(900,126),(995.5,126),(996,390),(1030,382),(1182,194),(1195,186),(1226,186),(1240,196),(1388,362),
        (1560,361),(1580,400),(1636,402),(1652,362),(1790,362),(1880,398),(2060,406),(2199.5,404),(2200,150),(2300,148),(2400,152),(2480,150)]
swalk = shape(skey, SW)
SG = ground(SW, SH, swalk, [], ((2200, 152, [(2, 2), (-7, 40), (-3, 80), (-10, 126)], 9), (2212, 152, [(0, 6), (4, 40), (-3, 90)], 6)), wet=205)

# ================================================================== the kit: ground in pieces that fit each other
KW, KH, K0 = 96, 176, 30                                            # a piece; its surface is K0 down at the edges
def kit(kind, seed):
    """F flat, U a slope up to the right (36), C a cliff on the left. Lower case: the bed of a river. Every edge is the same and
    is its own mirror image, so any piece fits any other, turned round or not"""
    wet = kind.islower(); K = kind.upper(); W_ = KW; pad = 40; w = W_ + 2 * pad; h = KH; x = np.arange(w) - pad
    rs = np.random.default_rng(seed)
    dy = {'F': 0, 'U': -36, 'C': 0}[K]
    t = np.clip((x - 8) / (W_ - 16.), 0, 1); sl = dy * (t * t * (3 - 2 * t))
    bump = np.interp(x, np.linspace(0, W_, 7), [0, *(rs.uniform(-3.2, 3.2, 5) if K == 'F' else rs.uniform(-1, 1, 5)), 0]); bump = ndi.gaussian_filter1d(bump, 5) * np.clip(np.minimum(x, W_ - x) / 14., 0, 1)
    top = K0 + (36 if K == 'U' else 0) + sl + bump
    yy, xx = np.mgrid[0:h, 0:w]; X = xx - pad
    solid = yy >= top
    if K == 'C': solid &= X >= 3 + 2.5 * np.sin(yy / 6.) + 2 * np.sin(yy / 2.7 + 1)
    d0 = ndi.distance_transform_edt(np.pad(solid, 60, mode='edge'))[60:-60, 60:-60]
    # fields: the piece's own, melting into the common edge
    ew = 16.; we = np.clip(np.minimum(X, W_ - X) / ew, 0, 1); we = we * we * (3 - 2 * we)
    if K == 'C': we = np.where(X < W_ / 2, 1, we)
    rel = (yy - top + 40).astype(int).clip(0, h - 1); near = np.abs(np.where(X < W_ / 2, X, W_ - X)).astype(int).clip(0, 79)
    def fld(sx, sy, k):
        own = noise(h + 80, w, sx, sy, seed * 10 + k)[yy, xx]; ed = noise(h + 80, 80, sx, sy, 900 + k + (50 if wet else 0))[rel, near]
        return own * we + ed * (1 - we)
    n1, n2, n3 = fld(26, 9, 1), fld(9, 7, 2), fld(60, 40, 3)
    gy_, gx = np.gradient(ndi.gaussian_filter(d0, 3)); up = np.clip(gy_, 0, 1); right = np.clip(np.abs(gx), 0, 1) if K == 'C' else np.clip(-gx, 0, 1) * we
    d = d0; s_ = solid; thick = 6 + 13 * n1 * up + 4 * n2
    moss = np.clip((thick * np.clip(up * 1.5 - .35, 0, 1) - d) / 1.5, 0, 1)
    # stones: the edge's are shared, and mirrored about it
    er = np.random.default_rng(77 + wet); base = er.random((26, 2)) * (18, h + 20); cells = []
    for cx_, cy_ in base:
        for bx, tp in ((0, K0 + (36 if K == 'U' else 0)), (W_, K0 + (36 if K == 'U' else 0) + dy)):
            for sg in (1, -1): cells.append((bx + sg * (cx_ + 2), cy_ - 10 + tp - K0))
    for cx_, cy_ in rs.random((70, 2)) * (W_ - 40, h + 20): cells.append((20 + cx_, cy_ - 10))
    from scipy.spatial import cKDTree
    q = np.stack([X.ravel(), yy.ravel() * 1.35], 1); dd, _ = cKDTree(np.array(cells) * (1, 1.35)).query(q, k=2)
    crack = np.clip((dd[:, 1] - dd[:, 0]).reshape(h, w) / 5, 0, 1); crack = crack + (1 - crack) * np.clip((d - 30) / 24, 0, 1)
    rock = .52 * np.exp(-d / 26) * (.55 + .6 * right + .3 * up) + (n2 - .5) * .28 * np.exp(-d / 30) + .05 + .10 * (n3 - .4) * np.exp(-d / 60)
    rock = np.where(d > 56, .05, rock * (.45 + .55 * crack))
    A = Art(w, h); A.put(s_.astype(np.float32), ROCK, np.clip(rock, .04, 1).astype(np.float32))
    if wet:
        sand = np.clip((7 + 9 * n1 - d) / 2, 0, 1); A.put((sand * s_).astype(np.float32), ROCK, np.clip(.78 - d * .035 + (n2 - .5) * .4, 0, 1).astype(np.float32))
        A.put((np.clip(n1 * 2.4 - 1.3, 0, 1) * sand * s_).astype(np.float32), MOSS, (.3 + .5 * n2).astype(np.float32))
    else:
        A.put((moss * s_).astype(np.float32), MOSS, np.clip(1.02 - d / thick * .62 + (n2 - .5) * .7, .12, 1).astype(np.float32))
        def dabs(rr, x0, x1, n, mirror):
            for g in range(5):
                L = [(rr.uniform(x0, x1), rr.gauss(0, .55), rr.uniform(4, 8.5)) for _ in range(n)]
                def dr(c):
                    for px, an, l in L:
                        for sx, qx, qa in ((1, px, an),) if not mirror else ((1, px, an), (1, -px, -an), (1, W_ + px, an), (1, W_ - px, -an)):
                            i_ = int(qx + pad)
                            if 0 <= i_ < w and (K != 'C' or qx > 3): leaf(c, qx + pad, top[i_] + 3 - g * .3, -math.pi / 2 + qa, l, 1.35)
                A.fill(dr, MOSS, .42 + .14 * g)
        dabs(random.Random(seed), 9, W_ - 9, 52, False); dabs(random.Random(5), 0, 9, 6, True)
    A.sh = np.where(d > 20, np.round(A.sh * 11) / 11, A.sh)
    if K == 'C':                                                    # a root over the edge
        tube(A, [(pad + 8, K0 + 4), (pad + 1, K0 + 30), (pad + 5, K0 + 62), (pad - 3, K0 + 96)], 7, 3, BARK, .2, .85, seed, moss=.35)
    lp = 8 if K == 'C' else 0                                       # a cliff's root hangs out a little
    B = Art(W_ + lp, h); sl_ = np.s_[:, pad - lp:pad + W_]; B.mat, B.sh, B.a = A.mat[sl_], A.sh[sl_], A.a[sl_]
    return B, top[pad:pad + W_]
KIT = [('F', 1), ('F', 2), ('F', 3), ('F', 4), ('U', 5), ('C', 6), ('f', 7), ('f', 8), ('u', 9), ('c', 10)]
kitwalk = []
for i_, (k_, sd) in enumerate(KIT):
    B_, tp_ = kit(k_, sd); add('KIT%d' % i_, B_); kitwalk.append(tp_ - K0)

# ------------------------------------------------------------------ things for the new places
def crate():
    A = Art(38, 36); yy, xx = np.mgrid[0:36, 0:38]; n = noise(36, 38, 16, 3, 501)
    A.put(A.mask(lambda c: (c.rectangle(1, 1, 36, 34), c.fill())), BARK, (.62 - .010 * yy + (n - .5) * .4).astype(np.float32))
    for y in (12, 23): A.fill(lambda c: (c.set_line_width(1), c.move_to(2, y), c.line_to(36, y), c.stroke()), BARK, .15)
    A.fill(lambda c: (c.set_line_width(4), c.rectangle(3, 3, 32, 30), c.stroke()), BARK, .78); A.fill(lambda c: (c.set_line_width(3.4), c.move_to(5, 31), c.line_to(33, 5), c.stroke()), BARK, .88)
    A.fill(lambda c: (c.set_line_width(1), c.rectangle(1, 1, 36, 34), c.stroke()), BARK, .12)
    for x, y in ((4, 4), (34, 4), (4, 32), (34, 32)): A.fill(lambda c: (c.arc(x, y, 1.9, 0, 7), c.fill()), GOLD, .85)
    return A
add('CRATE', crate())
def hollow():
    """a hollow tree that keeps a sound and gives it back"""
    A = Art(76, 128); tube(A, [(38, 134), (35, 80), (42, 34), (38, 8)], 46, 34, BARK, .12, .8, 511, moss=.5)
    for k in (-1, 1): tube(A, [(38 + k * 34, 132), (38 + k * 20, 116), (38 + k * 12, 92)], 13, 5, BARK, .15, .7, 512 + k, moss=.4)
    A.fill(lambda c: (c.save(), c.translate(37, 76), c.scale(11, 21), c.arc(0, 0, 1, 0, 7), c.restore(), c.fill()), BARK, .95); A.fill(lambda c: (c.save(), c.translate(37.6, 77), c.scale(8.4, 18), c.arc(0, 0, 1, 0, 7), c.restore(), c.fill()), INK, .08)
    A.fill(lambda c: (c.set_line_width(1.2), c.save(), c.translate(37, 76), c.scale(12.5, 23), c.arc(0, 0, 1, 0, 7), c.restore(), c.stroke()), GOLD, .7)
    clump(A, 34, 10, 20, 7, 50, 6, .25, .95, random.Random(5), MOSS); return A
add('HOLLOW', hollow())
def echo():
    """a listening stone: five rings, low to high"""
    A = Art(44, 66); yy, xx = np.mgrid[0:66, 0:44]; n = noise(66, 44, 7, 7, 521)
    A.put(A.mask(lambda c: (c.move_to(3, 66), c.curve_to(4, 30, 6, 8, 22, 2), c.curve_to(38, 8, 40, 30, 41, 66), c.fill())), ROCK, (.36 + .3 * xx / 44 - .002 * yy + (n - .5) * .4).astype(np.float32))
    A.fill(lambda c: (c.set_line_width(1.2), c.move_to(9, 62), c.curve_to(9, 34, 11, 14, 22, 8), c.curve_to(33, 14, 35, 34, 35, 62), c.stroke()), ROCK, .2)
    clump(A, 10, 63, 11, 4, 20, 5, .3, .9, random.Random(1), MOSS); clump(A, 33, 64, 10, 3, 16, 5, .3, .9, random.Random(2), MOSS); return A
add('ECHO', echo())

# ------------------------------------------------------------------ under the lake
def hang(seed, w, h, n):
    """rock that hangs from above: long stone teeth, wet"""
    r = random.Random(seed); T = [(w * (k + .5) / n + r.uniform(-7, 7), r.uniform(.38, .98) * h, r.uniform(9, 19)) for k in range(n)]
    A = Art(w, h); yy, xx = np.mgrid[0:h, 0:w]; bot = np.full(w, 9.) + 7 * noise(1, w, 13, 1, seed)[0]; x = np.arange(w)
    for cx, L, hw in T: bot = np.maximum(bot, L * np.clip(1 - np.abs(x - cx) / hw, 0, 1) ** 1.5)
    bot *= np.clip(np.minimum(x, w - 1 - x) / 14., 0, 1) ** .6
    m = np.clip(bot - yy, 0, 1).astype(np.float32); g = np.gradient(ndi.gaussian_filter1d(bot, 1.5)); n1 = noise(h, w, 4, 26, seed + 3)
    A.put(m, ROCK, np.clip(.42 - np.clip(g * .10, -.32, .32) - .22 * np.exp(-yy / 16.) + (n1 - .5) * .34 + .25 * np.exp(-(bot - yy) / 5.), .03, 1).astype(np.float32)); A.sh = np.round(A.sh * 9) / 9
    for cx, L, hw in T:
        if 22 < cx < w - 22: A.fill(lambda c: (c.arc(cx, bot[int(cx)] - 1.5, 1.2, 0, 7), c.fill()), MOSS, .9)
    return A
add('HANG', hang(601, 150, 92, 7)); add('HANG2', hang(607, 84, 60, 4))
def coral():
    A = Art(58, 60); r = random.Random(11); tips = []
    def br(x, y, a, L, w, d):
        ex, ey = x + math.cos(a) * L, y + math.sin(a) * L
        A.fill(lambda c: (c.set_line_width(w), c.move_to(x, y), c.line_to(ex, ey), c.stroke()), BLOOM, .16 + .13 * (4 - d))
        if d == 0: tips.append((ex, ey)); return
        for q in (-1, 1): br(ex, ey, a + q * r.uniform(.25, .6), L * r.uniform(.68, .86), w * .72, d - 1)
    for a in (-1.95, -1.55, -1.15): br(29, 60, a, 16, 5, 3)
    for x, y in tips: A.fill(lambda c: (c.arc(x, y, 1.9, 0, 7), c.fill()), BLOOM, .98)
    return A
add('CORAL', coral())
def tubes():
    A = Art(44, 50); r = random.Random(12)
    for x, L, a in ((10, 26, -.16), (34, 30, .14), (17, 40, -.05), (27, 34, .06), (22, 20, 0)):
        tube(A, [(x, 50), (x + a * 20, 50 - L * .5), (x + a * 46, 50 - L)], 8, 10, MOSS, .1, .85, int(x)); ex, ey = x + a * 46, 50 - L
        A.fill(lambda c: (c.save(), c.translate(ex, ey), c.scale(5.2, 2.2), c.arc(0, 0, 1, 0, 7), c.restore(), c.fill()), GOLD, .8); A.fill(lambda c: (c.save(), c.translate(ex, ey + .3), c.scale(3.4, 1.2), c.arc(0, 0, 1, 0, 7), c.restore(), c.fill()), INK, .1)
    return A
add('TUBES', tubes())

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
def even(rows, d):
    """for the few stamps with a row of over 255 bytes: every row an even length (one more pixel skipped at its end), so half of it is what is kept"""
    out = bytearray(); r = [0]
    for a, b in zip(rows, rows[1:]): out += d[a:b] + (b'\0' if (b - a) & 1 else b''); r.append(len(out))
    return r, bytes(out)

def main():
    CH = 93; chunks = []; cy = []
    for tag, g, w in (('GROUND', G, W), ('VGROUND', VG, VW), ('SGROUND', SG, SW)):
        for i, x0 in enumerate(range(0, w, CH)):
            c = np.s_[:, x0:min(w, x0 + CH)]; rows_ = np.nonzero(g.a[c].max(1) > .05)[0]; y0 = int(rows_[0]) if len(rows_) else 0
            B = Art(min(CH, w - x0), g.h - y0); B.mat, B.sh, B.a = g.mat[c][y0:], g.sh[c][y0:], g.a[c][y0:]; chunks.append((tag + str(i), B)); cy.append(y0)
    for n, A in stamps:
        if n in ('HILLS', 'TEMPLE', 'GIANT', 'ELDER', 'OUM', 'BANK', 'HUT'): calm(A)
    allst = stamps + chunks; data = bytearray(); at8 = []; lens = bytearray(); meta = []        # where a row begins: every eighth is written out, the others are added up
    for n, A in allst:
        r_, d = pack(A); sh = int(max(b - a for a, b in zip(r_, r_[1:])) > 255)
        if sh: r_, d = even(r_, d)
        meta.append((n, A.w, A.h, len(lens), sh, len(data))); data += d
        ln = [(b - a) >> sh for a, b in zip(r_, r_[1:])]; assert max(ln) < 256, n
        at8 += r_[:-1][::8]; lens += bytes(ln + [0] * (-len(ln) % 8))
        assert len(d) < 65536, n
        print('%-10s %4d x %-4d %6d' % (n, A.w, A.h, len(d)))
    print('all', len(data) + 2 * len(at8) + len(lens), 'bytes')
    with open(os.path.join(HERE, '..', 'art.h'), 'w') as f:
        f.write('/* made by tools/make_art.py: do not edit */\n#pragma once\n#include <stdint.h>\n')
        f.write('enum { %s, NSTAMP };\n' % ', '.join('S_' + m[0] for m in meta))
        f.write('typedef struct { uint16_t w, h, row, half; uint32_t at; } stamp_t;\nstatic const stamp_t STAMPS[NSTAMP] = {%s};\n' % ', '.join('{%d,%d,%d,%d,%d}' % m[1:] for m in meta))
        f.write('static const uint16_t STAMP_ROW8[%d] = {%s};\nstatic const uint8_t STAMP_LEN[%d] = {%s};\n' % (len(at8), ','.join(map(str, at8)), len(lens), ','.join(map(str, lens))))
        f.write('#define GROUND_CH %d\n#define GROUND_N %d\n#define VGROUND_N %d\n#define SGROUND_N %d\n' % (CH, -(-W // CH), -(-VW // CH), -(-SW // CH)))
        f.write('static const uint16_t CHUNK_Y[%d] = {%s};\n' % (len(cy), ','.join(map(str, cy))))
        f.write('/* the ground a foot can feel, every 2 pixels; 400: none (the jungle\'s deep water) */\n')
        for nm, v, lim in (('WALK_GREEN', walk, 250), ('WALK_VILLAGE', vwalk, 9999), ('WALK_STEPS', swalk, 9999)):
            f.write('#define %s_W %d\nstatic const uint16_t %s[%d] = {%s};\n' % (nm, len(v), nm, len(v) // 2, ','.join(str(int(400 if q > lim else round(q))) for q in v[::2])))
        f.write('#define KIT_W %d\n#define KIT_H %d\n#define KIT_0 %d\nstatic const int8_t KIT_WALK[%d][%d] = {%s};\n' % (KW, KH, K0, len(KIT), KW // 2, ','.join('{' + ','.join(str(int(round(q))) for q in t[::2]) + '}' for t in kitwalk)))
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
    for n, A in stamps[::-1]:
        if X + A.w > 1300: X = 0; Y += rowh + 4; rowh = 0
        im = img(A)[:max(0, 900 - Y)]; sheet[Y:Y + im.shape[0], X:X + A.w] = im; X += A.w + 4; rowh = max(rowh, A.h)
    row = np.zeros((KH, KW * 14, 3)); x_ = 0
    for i_, fl in ((0, 0), (1, 0), (2, 1), (3, 0), (0, 1), (2, 0), (1, 1), (3, 1), (6, 0), (7, 0), (6, 1), (7, 1)):
        im = img(dict(stamps)['KIT%d' % i_]); row[:, x_:x_ + KW] = im[:, ::-1] if fl else im; x_ += KW
    Image.fromarray(np.clip(row, 0, 255).astype(np.uint8)).save('/tmp/kit.png')
    Image.fromarray(np.clip(sheet, 0, 255).astype(np.uint8)).save('/tmp/sheet.png'); Image.fromarray(np.clip(img(VG), 0, 255).astype(np.uint8)).save('/tmp/ground.png'); Image.fromarray(np.clip(img(SG), 0, 255).astype(np.uint8)).save('/tmp/ground2.png')
main()
