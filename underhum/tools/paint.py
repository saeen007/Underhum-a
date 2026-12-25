# SPDX-License-Identifier: GPL-3.0-or-later
# UNDERHUM's painter: everything in the jungle is painted here, by code, into small stamps of (material, shade, alpha).
# The FM-1 colours them as it draws, so one tree can stand near, far or deep in the mist.
import math, random
import numpy as np, cairocffi as cairo
from scipy import ndimage as ndi

LEAF, BARK, ROCK, GOLD, WATER, INK, BLOOM, MOSS = range(8)
SEED = [1]

def noise(h, w, sx, sy=None, seed=0, oct=3):
    """smooth noise, 0..1, sx/sy the size of its blobs"""
    sy = sy or sx
    r = np.random.default_rng(seed); out = np.zeros((h, w), np.float32); amp = 1; tot = 0
    for o in range(oct):
        kx, ky = max(sx / 2**o, 1), max(sy / 2**o, 1)
        g = r.random((int(h / ky) + 4, int(w / kx) + 4), np.float32)
        yy = np.arange(h) / ky; xx = np.arange(w) / kx
        c = np.meshgrid(yy, xx, indexing='ij')
        out += amp * ndi.map_coordinates(g, c, order=3, mode='nearest'); tot += amp; amp *= .55
    out /= tot
    return np.clip((out - .5) * 1.5 + .5, 0, 1)

class Art:
    def __init__(s, w, h):
        s.w, s.h = w, h
        s.mat = np.zeros((h, w), np.uint8); s.sh = np.zeros((h, w), np.float32); s.a = np.zeros((h, w), np.float32)
    def mask(s, draw):
        su = cairo.ImageSurface(cairo.FORMAT_A8, s.w, s.h); c = cairo.Context(su)
        c.set_source_rgba(1, 1, 1, 1); c.set_line_cap(cairo.LINE_CAP_ROUND); c.set_line_join(cairo.LINE_JOIN_ROUND)
        draw(c); su.flush()
        return (np.frombuffer(su.get_data(), np.uint8).reshape(s.h, su.get_stride())[:, :s.w] / 255.0).astype(np.float32)
    def put(s, m, mat, sh, k=1.0, inside=False):
        """paint shade sh (a number or a picture) through mask m; inside: only where there is paint already"""
        m = m * k
        if inside: m = m * (s.a > .5)
        s.sh = np.where(s.a + m > 0, s.sh * (1 - m) + sh * m if True else 0, s.sh) if inside else \
               np.where(m > 0, (s.sh * s.a * (1 - m) + sh * m) / np.maximum(s.a * (1 - m) + m, 1e-4), s.sh)
        s.mat = np.where(m > .5, mat, np.where((s.a < .02) & (m > 0), mat, s.mat)).astype(np.uint8)
        if not inside: s.a = s.a * (1 - m) + m
    def fill(s, draw, mat, sh, **k): s.put(s.mask(draw), mat, sh, **k)

def leaf(c, x, y, ang, L, W, bend=0.0):
    """one pointed leaf from (x, y)"""
    dx, dy = math.cos(ang), math.sin(ang); nx, ny = -dy, dx
    ex, ey = x + dx * L + nx * bend, y + dy * L + ny * bend
    c.move_to(x, y)
    c.curve_to(x + dx*L*.3 + nx*W, y + dy*L*.3 + ny*W, x + dx*L*.7 + nx*(W*.8+bend), y + dy*L*.7 + ny*(W*.8+bend), ex, ey)
    c.curve_to(x + dx*L*.7 + nx*(-W*.8+bend), y + dy*L*.7 + ny*(-W*.8+bend), x + dx*L*.3 - nx*W, y + dy*L*.3 - ny*W, x, y)
    c.close_path(); c.fill()

def clump(art, cx, cy, rx, ry, n, size, lo, hi, rnd, mat=LEAF, ang=None, sun=(.55, -.83)):
    """a mass of foliage: dabs from dark and low to bright and high"""
    pts = []
    for _ in range(n):
        t = rnd.random() * math.tau; r = math.sqrt(rnd.random())
        x, y = math.cos(t) * r, math.sin(t) * r
        pts.append((x * sun[0] + y * sun[1] + rnd.gauss(0, .28), x, y))
    pts.sort()
    G = 10                                    # dabs are painted in ten passes, each one shade
    for g in range(G):
        part = pts[len(pts) * g // G: len(pts) * (g + 1) // G]
        def dr(c):
            for _, x, y in part:
                a = ang + rnd.gauss(0, .5) if ang is not None else rnd.random() * math.tau
                L = size * rnd.uniform(.6, 1.25)
                leaf(c, cx + x * rx, cy + y * ry, a, L, L * rnd.uniform(.28, .42))
        art.fill(dr, mat, lo + (hi - lo) * (g / (G - 1)) ** 1.35)

def tube(art, pts, w0, w1, mat, lo, hi, seed, moss=0.0, side=.62, taper=1.0):
    """a branch, root or trunk along pts, lit from the right and above"""
    P = np.array(pts, float); n = 40
    if len(P) > 2:
        t = np.linspace(0, 1, len(P)); tt = np.linspace(0, 1, n)
        from scipy.interpolate import CubicSpline
        P = np.stack([CubicSpline(t, P[:, 0])(tt), CubicSpline(t, P[:, 1])(tt)], 1)
    else: P = np.linspace(P[0], P[1], n)
    d = np.gradient(P, axis=0); d /= np.linalg.norm(d, axis=1)[:, None] + 1e-9
    N = np.stack([-d[:, 1], d[:, 0]], 1); W = w0 + (w1 - w0) * np.linspace(0, 1, n) ** taper
    def shape(k0, k1):
        def dr(c):
            A = P + N * (W * k0)[:, None] / 2; B = P + N * (W * k1)[:, None] / 2
            c.move_to(*A[0]); [c.line_to(*q) for q in A[1:]]; [c.line_to(*q) for q in B[::-1]]; c.close_path(); c.fill()
        return dr
    # which side has the light
    lit = 1 if (N[:, 0] * .6 - N[:, 1] * .8).mean() > 0 else -1
    art.fill(shape(-1, 1), mat, lo)
    ns = noise(art.h, art.w, 3, 14, seed)
    for i in range(6):
        k = -.75 + i * .3
        art.put(art.mask(shape(k * lit, .97 * lit)), mat, lo + (hi - lo) * ((i + 1) / 6) ** 1.6 + (ns - .5) * .16, k=.8)
    if moss:
        m = art.mask(shape(.1 * lit, 1.02 * lit)) * (noise(art.h, art.w, 9, 9, seed + 5) > 1 - moss)
        art.put(ndi.gaussian_filter(m, .5), MOSS, .45 + .5 * noise(art.h, art.w, 3, 3, seed + 6), k=.95)

def fern(art, x, y, L, ang, rnd, lo=.25, hi=.8, W=.3, mat=LEAF):
    n = int(L / 2.6); px, py = x, y; a = ang; bend = (1 if math.cos(ang) >= 0 else -1) * 1.5 / n
    for i in range(n):
        t = i / n; l = L * W * math.sin(math.pi * min(1, (t * .9 + .12))) ** .8
        def dr(c):
            leaf(c, px, py, a - 1.05, l, 1.15); leaf(c, px, py, a + 1.05, l * .9, 1.15)
        art.fill(dr, mat, lo + (hi - lo) * (.35 + .65 * t) + rnd.gauss(0, .04))
        nx, ny = px + math.cos(a) * 2.6, py + math.sin(a) * 2.6
        art.fill(lambda c: (c.set_line_width(1.1), c.move_to(px, py), c.line_to(nx, ny), c.stroke()), mat, lo * .8)
        px, py = nx, ny; a += bend

def bigleaf(art, x, y, ang, L, W, lo, hi, mat=LEAF, split=0, bend=0.):
    """a broad jungle leaf: a rib, a dark half, a bright half, cuts at its edge"""
    dx, dy = math.cos(ang), math.sin(ang); nx, ny = -dy, dx
    m = art.mask(lambda c: leaf(c, x, y, ang, L, W, bend))
    if split:
        cut = art.mask(lambda c: [ (c.set_line_width(1.3), c.move_to(x+dx*L*t+nx*W*.28*s, y+dy*L*t+ny*W*.28*s),
              c.line_to(x+dx*L*(t+.16)+nx*W*1.3*s, y+dy*L*(t+.16)+ny*W*1.3*s), c.stroke()) for t in np.linspace(.2, .8, split) for s in (1, -1)])
        m = m * (1 - cut)
    yy, xx = np.mgrid[0:art.h, 0:art.w]
    u = ((xx - x) * dx + (yy - y) * dy) / L; v = ((xx - x) * nx + (yy - y) * ny - bend * np.clip(u, 0, 1) ** 2) / W
    up = 1 if ny < 0 else -1
    sh = lo + (hi - lo) * np.clip(.42 + .38 * np.sign(v * up) * np.clip(np.abs(v) * 5, 0, 1) + .25 * u - .3 * np.abs(v), 0, 1)
    sh = sh + .05 * np.sin((u * 9 - np.abs(v) * 2.2) * math.tau) * (hi - lo) * 1.4
    art.put(m, mat, sh.astype(np.float32))
    rib = np.clip(1.0 - np.abs(v) * W / .8, 0, 1) * (u > 0) * (u < .97)
    art.put((rib * m).astype(np.float32), mat, hi * 1.05, k=.6)

def vine(art, x, y, L, rnd, lo=.2, hi=.6):
    px = x
    for i in range(int(L)):
        t = i / L; qx = x + math.sin(i * .07 + x) * 2.2
        if i % 3 == 0:
            s = rnd.choice((-1, 1))
            art.fill(lambda c: leaf(c, qx, y + i, math.pi/2 + s * .9, rnd.uniform(3, 5), 1.5), LEAF, lo + (hi - lo) * rnd.random())
        art.fill(lambda c: (c.set_line_width(.9), c.move_to(px, y + i), c.line_to(qx, y + i + 1), c.stroke()), LEAF, lo * .7)
        px = qx
