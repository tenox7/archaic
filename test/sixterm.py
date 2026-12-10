# sixterm.py - a terminal for the test of archaic-sixel (run.sh 12), on a pty.
#   sixterm.py MODE COLS ROWS CW CH DIR archaic-sixel ARGS...
# MODE xterm: it answers as xterm -ti vt340 (sizes, 1024 registers, the
# mouse in pixels), each image has its own registers. vt340: only DA1,
# DA2, DSR, CPR and its color table (DECRQTSR), the registers are shared
# and stay. decterm: as vt340, as DECterm answers (DA2 28), its size in
# pixels is its whole window, and a CSI 14, 16 or 18 t is an error
# (DECSLPP: DECterm makes its window that many lines high). vt340 and
# decterm: after an image the cursor is on the row of the pixel under
# its last band (as DECterm), and a scroll there is an error. vt100: DA1
# with no sixel.
# Steps: the screen once still (DIR/a.ppm), a click at 20,12 (xterm: SGR
# in pixels; vt340: Ctrl-P and ReGIS's report), x, the screen (DIR/b.ppm).
# xterm also: 5 keys, still (c), and a new size of the text: 90 x 30 (d).
# Then Ctrl-D. vt340 and decterm: palette=1 if their own color table
# came back at the end. Prints a key=value line for each step: images, bytes,
# color definitions, pixels outside the image or the window, pixels of
# registers with no color, the widest and highest image, the last one's
# height.
#   sixterm.py cmp SIX.ppm HEADLESS.ppm NPEN ROWS
# HEADLESS's pixels through archaic-sixel's pens, as the terminal shows
# them, against SIX: the pixels of the first ROWS rows that differ.
import os, pty, sys, select, signal, time, struct, fcntl, termios, re

CGA = [(255, 255, 255), (0, 0, 170), (0, 170, 0), (0, 170, 170),
       (170, 0, 0), (170, 0, 170), (170, 85, 0), (0, 0, 0),
       (85, 85, 85), (85, 85, 255), (85, 255, 85), (85, 255, 255),
       (255, 85, 85), (255, 85, 255), (255, 255, 85), (170, 170, 170)]
# the color table that vt340 and decterm give (DECterm's 15 is 67 %)
CTAB = b'\x1bP2$s' + b''.join(b'%d;2;%d;%d;%d/' % ((i,) + c) for i, c in enumerate(
    [(0, 0, 0), (20, 20, 80), (80, 13, 13), (20, 80, 20), (80, 20, 80),
     (20, 80, 80), (80, 80, 20), (53, 53, 53), (26, 26, 26), (33, 33, 60),
     (60, 26, 26), (33, 60, 33), (60, 33, 60), (33, 60, 60), (60, 60, 33),
     (67, 67, 67)])) + b'\x1b\\'
VT340 = [(0, 0, 0), (20, 20, 80), (80, 13, 13), (20, 80, 20), (80, 20, 80),
         (20, 80, 80), (80, 80, 20), (53, 53, 53), (26, 26, 26),
         (33, 33, 60), (60, 26, 26), (33, 60, 33), (60, 33, 60),
         (33, 60, 60), (60, 60, 33), (80, 80, 80)]


def pct(c):
    return tuple((v * 100 + 127) // 255 for v in c)


def rgb(p):
    return tuple((v * 255 + 50) // 100 for v in p)


def ppm(name, w, h, px):
    with open(name, 'wb') as f:
        f.write(b'P6\n%d %d\n255\n' % (w, h))
        f.write(bytes(v for p in px for v in p))


def readppm(name):
    d = open(name, 'rb').read()
    m = re.match(rb'P6\s+(\d+)\s+(\d+)\s+255\s', d)
    w, h = int(m.group(1)), int(m.group(2))
    b = d[m.end():]
    return w, h, [tuple(b[i:i + 3]) for i in range(0, w * h * 3, 3)]


def cmp():
    sw, sh, six = readppm(sys.argv[2])
    hw, hh, hd = readppm(sys.argv[3])
    n, rows = int(sys.argv[4]), int(sys.argv[5])
    if n >= 256:
        pens = [(k // 36 * 51, k // 6 % 6 * 51, k % 6 * 51) for k in range(216)]
    elif n >= 16:
        pens = CGA
    else:
        pens = [(255, 255, 255), (0, 0, 0)]
    near = {}
    bad, first = 0, ''
    for y in range(rows):
        for x in range(hw):
            v = hd[y * hw + x]
            i = (v[0] >> 4, v[1] >> 4, v[2] >> 4)
            if i not in near:
                r, g, b = i[0] * 17, i[1] * 17, i[2] * 17
                best, k = None, 0
                for j, p in enumerate(pens):
                    d = 3 * (r - p[0]) ** 2 + 4 * (g - p[1]) ** 2 + 2 * (b - p[2]) ** 2
                    if best is None or d < best:
                        best, k = d, j
                near[i] = rgb(pct(pens[k]))
            if x >= sw or six[y * sw + x] != near[i]:
                bad += 1
                if not first:
                    first = ' first at %d,%d: %s, not %s' % (
                        x, y, six[y * sw + x] if x < sw else None, near[i])
    print('differ=%d%s' % (bad, first))


if sys.argv[1] == 'cmp':
    cmp()
    sys.exit(0)

mode = sys.argv[1]
cols, rows, cw, ch = (int(a) for a in sys.argv[2:6])
out = sys.argv[6]
W, H = cols * cw, rows * ch
NOT = (1, 2, 3)
scr = [NOT] * (W * H)
shared = dict(enumerate(VT340))
st = dict(images=0, bytes=0, defs=0, outside=0, undefined=0, maxh=0, maxw=0, last=0,
          scroll=0)
bad = dict(slpp=0)
cur = [1, 1]
text = {}
pend = b''
regis = None
pick = [False]
raw = []

pid, fd = pty.fork()
if pid == 0:
    px = (cols * cw + 27, rows * ch + 43) if mode == 'decterm' else (0, 0)
    fcntl.ioctl(0, termios.TIOCSWINSZ, struct.pack('HHHH', rows, cols, *px))
    os.execv(sys.argv[7], sys.argv[7:])


def answer(s):
    os.write(fd, s)


def sixel(body, x0, y0):
    regs = shared if mode != 'xterm' else {}
    m = re.match(rb'"(\d+);(\d+);(\d+);(\d+)', body)
    w = h = None
    i = 0
    if m:
        w, h, i = int(m.group(3)), int(m.group(4)), m.end()
    st['maxh'] = max(st['maxh'], h or 0)
    st['maxw'] = max(st['maxw'], w or 0)
    st['last'] = h or 0
    x = y = 0
    c = None
    rc = re.compile(rb'#(\d+)(?:;(\d+);(\d+);(\d+);(\d+))?')
    rr = re.compile(rb'!(\d+)([?-~])')
    while i < len(body):
        b = body[i]
        if b == 0x23:
            m = rc.match(body, i)
            c = int(m.group(1))
            if m.group(2):
                regs[c] = (int(m.group(3)), int(m.group(4)), int(m.group(5)))
                st['defs'] += 1
            i = m.end()
            continue
        if b == 0x21:
            m = rr.match(body, i)
            n, bits, i = int(m.group(1)), m.group(2)[0] - 63, m.end()
        elif 63 <= b <= 126:
            n, bits, i = 1, b - 63, i + 1
        else:
            if b == 0x24:
                x = 0
            elif b == 0x2d:
                x, y = 0, y + 6
            i += 1
            continue
        if bits:
            if c not in regs:
                st['undefined'] += 1
            v = rgb(regs.get(c, (99, 0, 99)))
            for k in range(6):
                if not bits >> k & 1:
                    continue
                Y = y0 + y + k
                for xx in range(x, x + n):
                    X = x0 + xx
                    if (h is not None and y + k >= h) or (w is not None and xx >= w) \
                            or X >= W or Y >= H - ch:
                        st['outside'] += 1
                    else:
                        scr[Y * W + X] = v
        x += n


def csi(pfx, par, mid, fin):
    p = [int(a) if a else 0 for a in par.split(b';')] if par else []
    p0 = p[0] if p else 0
    if fin == b'H':
        cur[0], cur[1] = (p + [1, 1])[0] or 1, (p + [1, 1])[1] or 1
    elif fin == b'J' and p0 == 2:
        for i in range(len(scr)):
            scr[i] = NOT
    elif fin == b'n' and p0 == 5:
        answer(b'\x1b[0n')
    elif fin == b'c' and not pfx:
        answer({'xterm': b'\x1b[?63;1;2;4;6;9;15;22c',
                'vt340': b'\x1b[?63;1;2;3;4;6;7;8;9;13;15;18;19c',
                'decterm': b'\x1b[?63;1;2;2;3;4;6;8;9;15;16;22;29c',
                'vt100': b'\x1b[?62;1;2;6;9;15;22c'}[mode])
    elif fin == b'c' and pfx == b'>':
        answer({'xterm': b'\x1b[>41;390;0c', 'vt340': b'\x1b[>19;10;0c',
                'decterm': b'\x1b[>28;44;0c', 'vt100': b'\x1b[>1;10;0c'}[mode])
    elif mode == 'xterm':
        pass
    elif fin == b'n' and p0 == 6:
        answer(b'\x1b[%d;%dR' % (cur[0], cur[1]))
    elif fin == b'u' and mid == b'$' and p0 == 2:
        answer(CTAB)
        return
    elif fin == b't' and mode == 'decterm':
        bad['slpp'] += 1
    if mode != 'xterm':
        return
    elif fin == b't' and p0 == 14:
        answer(b'\x1b[4;%d;%dt' % (H, W))
    elif fin == b't' and p0 == 16:
        answer(b'\x1b[6;%d;%dt' % (ch, cw))
    elif fin == b't' and p0 == 18:
        answer(b'\x1b[8;%d;%dt' % (rows, cols))
    elif fin == b'S' and pfx == b'?' and p0 == 1:
        answer(b'\x1b[?1;0;1024S')
    elif fin == b'S' and pfx == b'?' and p0 == 2:
        answer(b'\x1b[?2;0;%d;%dS' % (W, H))
    elif fin == b'p' and mid == b'$' and p0 == 1016:
        answer(b'\x1b[?1016;2$y')


rcsi = re.compile(rb'\x1b\[([<=>?]?)([0-9;]*)([ -/]*)([@-~])')
rdcs = re.compile(rb'\x1bP([0-9;]*)([a-z])')


def feed(b):
    global pend, regis
    pend += b
    while pend:
        if regis is not None:
            i = pend.find(b'\x1b\\')
            if i < 0:
                regis += pend
                pend = b''
                if regis.endswith(b'R(P(I))'):
                    pick[0] = True
                return
            regis = None
            pend = pend[i + 2:]
            continue
        i = pend.find(b'\x1b')
        t = pend if i < 0 else pend[:i]
        for c in t:
            if 32 <= c < 127:
                text.setdefault(cur[0], {})[cur[1]] = chr(c)
                cur[1] += 1
        if i < 0:
            pend = b''
            return
        pend = pend[i:]
        if len(pend) < 2:
            return
        k = pend[1:2]
        if k == b'[':
            m = rcsi.match(pend)
            if not m:
                if re.match(rb'\x1b\[[<=>?]?[0-9;]*[ -/]*$', pend):
                    return
                pend = pend[2:]
                continue
            csi(m.group(1), m.group(2), m.group(3), m.group(4))
            pend = pend[m.end():]
        elif k == b'P':
            m = rdcs.match(pend)
            if not m:
                if re.match(rb'\x1bP[0-9;]*$', pend):
                    return
                pend = pend[2:]
                continue
            if m.group(2) == b'p':
                regis = b''
                pend = pend[m.end():]
                continue
            e = pend.find(b'\x1b\\', m.end())
            if e < 0:
                return
            sixel(pend[m.end():e], (cur[1] - 1) * cw, (cur[0] - 1) * ch)
            st['images'] += 1
            if mode != 'xterm':     # the cursor: under the last band
                cur[0] += 6 * (pend[m.end():e].count(b'-') + 1) // ch
                if cur[0] > rows:
                    st['scroll'] += 1
                    cur[0] = rows
            pend = pend[e + 2:]
        elif k == b']':
            e = pend.find(b'\x1b\\')
            if e < 0:
                return
            pend = pend[e + 2:]
        else:
            pend = pend[2:]


def pump(still=2.0, limit=40):
    t0 = last = time.time()
    while True:
        r, _, _ = select.select([fd], [], [], 0.1)
        if r:
            try:
                b = os.read(fd, 65536)
            except OSError:
                return 'eof'
            if not b:
                return 'eof'
            raw.append(b)
            st['bytes'] += len(b)
            feed(b)
            last = time.time()
        if pick[0]:
            return 'pick'
        if time.time() - last >= still:
            return 'still'
        if time.time() - t0 > limit:
            return 'timeout'


def step(name):
    print('%s=%s images=%d bytes=%d defs=%d outside=%d undefined=%d maxw=%d maxh=%d last=%d '
          'scroll=%d' % (name, r, st['images'], st['bytes'], st['defs'], st['outside'],
                         st['undefined'], st['maxw'], st['maxh'], st['last'], st['scroll']))
    for k in st:
        st[k] = 0


r = pump()
if mode == 'vt100':
    print('a=%s text=%s' % (r, ''.join(text.get(1, {}).values())))
    print('exit=%d' % (os.waitpid(pid, 0)[1] >> 8))
    sys.exit(0)
ppm(os.path.join(out, 'a.ppm'), W, H - ch, scr[:W * (H - ch)])
print('hint=%s' % ''.join(text.get(rows, {}).values()).strip())
step('a')
X, Y = 20, 12
if mode == 'xterm':
    answer(b'\x1b[<0;%d;%dM\x1b[<0;%d;%dm' % (X + 1, Y + 1, X + 1, Y + 1))
else:
    answer(b'\x10')
    r = pump(5.0)
    sa = b'S(A[0,0][%d,%d])' % (W - 1, H - 1) in (regis or b'')
    print('pick=%s%s' % (r, ' sa=%d' % sa if mode == 'decterm' else ''))
    pick[0] = False
    answer(b'\x1b[241~[%d,%d]\r' % (X, Y))
time.sleep(0.5)
answer(b'x')
r = pump()
ppm(os.path.join(out, 'b.ppm'), W, H - ch, scr[:W * (H - ch)])
step('b')
if mode == 'xterm':
    # more than 8 images, then still: all of it again, as one image
    for c in b'abcde':
        answer(bytes([c]))
        pump(0.3)
    r = pump()
    step('c')
    # a new size: SIGWINCH, and the window is as large as the text
    W, H = 90 * cw, 30 * ch
    rows, cols = 30, 90
    scr[:] = [NOT] * (W * H)
    fcntl.ioctl(fd, termios.TIOCSWINSZ, struct.pack('HHHH', 30, 90, 0, 0))
    try:
        os.kill(pid, signal.SIGWINCH)
    except OSError:
        pass
    r = pump()
    step('d')
raw[:] = []
answer(b'\x04')
r = pump(3.0)
tail = b''.join(raw)
print('bye=%s cursor=%d palette=%d slpp=%d' % (
    r, b'\x1b[?25h' in tail, b'#7;2;53;53;53' in tail and b'#15;2;67;67;67' in tail,
    bad['slpp']))
print('exit=%d' % (os.waitpid(pid, 0)[1] >> 8))
