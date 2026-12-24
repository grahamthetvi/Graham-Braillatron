#!/usr/bin/env python3
"""Sizing checks for the octagon-wheel embossing head.

Run:  python3 head_analysis.py [text-file]
Needs numpy. Uses liblouis' lou_translate for contracted braille when it is
installed; otherwise it falls back to uncontracted letters.

Everything marked ASSUMED is a guess that the bench tests must replace.
"""
import itertools, math, shutil, subprocess, sys
import numpy as np

# ---- geometry, mm -------------------------------------------------------
CELL, COL, ROW, LINE = 6.0, 2.5, 2.5, 10.0
APOTHEM = 9.2          # wheel centre to a flat
PIN_OUT = 1.3          # pin tip above the flat
TIP_R = APOTHEM + PIN_OUT
DOT = 0.48             # dot height, Library of Congress NLS Specification 800
DOT_BASE = 1.44        # dot width at the base, same source
PAPER = 0.25           # sheet thickness, ASSUMED (about 200 gsm)
DOT_CLEAR = 0.9        # gap that lets finished dots pass under the anvil
WHEEL_TO_PIVOT = 32.0
CAM_TO_PIVOT = 45.25
WHEEL_STROKE = 2.5
CELL_OFFSET = 4 * CELL + COL   # wheel B sits four cells and one column to the right
LEFT_DELAY = CELL_OFFSET - COL # wheel B prints first; wheel A needs this much more travel
LINE_CELLS = 33
BEAM_SPAN = 374.0      # length of the beams in the 3D model
GROOVE = 2.0           # width of the anvil grooves

# ---- loads --------------------------------------------------------------
F_DOT = 30.0           # N per dot at full depth, ASSUMED until test 1
SUPPLY = 15.0          # V, the plug-in supply
CARRIAGE_KG = 1.25     # ASSUMED, two arms, three motors, and the block
SETTLE = 0.010         # s for the carriage to stop shaking, ASSUMED

# ---- motors: hold torque N.m, rated A, ohm, H, rotor kg.m2 (check datasheets)
M14 = dict(T=0.18, I=0.8, R=6.8, L=10e-3, J=1.2e-6)
M17P = dict(T=0.45, I=1.5, R=2.3, L=4.0e-3, J=5.4e-6)
M17S = dict(T=0.13, I=1.0, R=3.7, L=4.5e-3, J=1.6e-6)


def pullout(m, w, run=1.0):
    """Two-phase stepper pull-out torque at w rad/s, limited by the supply."""
    k = m["T"] / (math.sqrt(2) * m["I"])
    z = math.hypot(m["R"], 50 * w * m["L"])
    t = k * SUPPLY / z - k * k * w * m["R"] / z ** 2
    return max(0.0, min(t, m["T"] * run))


def head(s):
    print("\n== " + s)


def punch_layout():
    head("0. Where the print contract needs each punch to be on the head")
    target = {1: (0, 1), 2: (0, 2), 3: (0, 3), 4: (COL, 1), 5: (COL, 2), 6: (COL, 3)}
    for name, late in (("Row A 1,3,5 / Row B 2,4,6 (notetaker)", (2, 4, 6)),
                       ("left 1,2,3 / right 4,5,6 (columns)", (4, 5, 6))):
        where = {}
        for d, (x, row) in target.items():
            where.setdefault((x - (COL if d in late else 0), row), []).append(d)
        shared = [v for v in where.values() if len(v) > 1]
        print(f"  {name}: {len(where)} separate punch spots, shared by {shared}")
    print(f"  twin wheels: right column first, left column {LEFT_DELAY:.0f} mm "
          f"({LEFT_DELAY/CELL:.0f} cells) later")
    print(f"  a {LINE_CELLS}-cell line needs {(LINE_CELLS-1)*CELL+LEFT_DELAY:.0f} mm of carriage travel, "
          f"40 cells would need {39*CELL+LEFT_DELAY:.0f} mm")


def direct_drive():
    head("1. One NEMA 14 per dot, as printer.cfg has it (40 mm/rev, 2.0 mm stroke)")
    for dist in (40, 8, 4):
        f = 2 * math.pi * M14["T"] / (dist / 1000)
        print(f"  {dist:>3} mm/rev: {f:6.0f} N ideal at full holding torque, "
              f"{f*0.5:5.0f} N with a normal 2x stepper margin (need {F_DOT:.0f})")


def press():
    head("2. One shared eccentric press")
    ratio = CAM_TO_PIVOT / WHEEL_TO_PIVOT
    e = WHEEL_STROKE * ratio / 2
    phi = np.radians(np.arange(0, 180, 0.25))       # 0 = bottom, 180 = top
    lift = WHEEL_STROKE * (1 - np.cos(phi)) / 2
    depth = np.clip(lift - (WHEEL_STROKE - DOT), 0, None)
    for dots in (6, 2):
        f = F_DOT * dots * depth / DOT               # linear rise, ASSUMED
        t = f * WHEEL_STROKE / 2 * np.sin(phi) / 1000
        t += f / ratio * 0.015 * 4 / 1000            # bearing friction
        print(f"  {dots} dots: peak {f.max():4.0f} N on the paper, "
              f"{f.max()/ratio:4.0f} N at the eccentric, {t.max()*100:4.1f} N.cm at the motor")
        if dots == 6:
            need = t.max()
    print(f"  eccentric offset e = {e:.2f} mm for {WHEEL_STROKE} mm at the wheel")
    for hz in (5, 8, 10, 12):
        a = pullout(M17P, 2 * math.pi * hz, 0.8)
        print(f"  {hz:>2} presses/s: motor can give {a*100:4.1f} N.cm, margin {a/need:3.1f}x")
    # clear window: pin tip below the gap finished dots pass through
    clear = lift < WHEEL_STROKE - DOT - PAPER - DOT_CLEAR
    frac = clear.mean()
    print(f"  pins are clear of the sheet for {frac*100:.0f}% of each turn")
    return frac, need


def beams():
    head(f"3. What holds the anvil still ({BEAM_SPAN:.0f} mm span, load in the middle)")
    f = 6 * F_DOT
    rows = [("two 8 mm rods", 200e3, 2 * math.pi * 8 ** 4 / 64),
            ("12 x 12 steel bar", 200e3, 12 ** 4 / 12),
            ("2020 extrusion", 69e3, 6700.0),
            ("2040 extrusion on edge", 69e3, 46000.0)]
    for n, em, i in rows:
        d = f * BEAM_SPAN ** 3 / (48 * em * i)
        share = 200 * d / DOT        # the upper and lower beams both give way
        print(f"  {n:<24} bends {d:5.2f} mm, a pair gives up {share:3.0f}% of a {DOT} mm dot")


def braille_columns(path):
    text = open(path).read() if path else SAMPLE
    if shutil.which("lou_translate"):
        out = subprocess.run(["lou_translate", "--forward", "unicode.dis,en-ueb-g2.ctb"],
                             input=text, capture_output=True, text=True).stdout
        src = "contracted UEB"
    else:
        t = dict(zip("abcdefghijklmnopqrstuvwxyz",
             [1,3,9,25,17,11,27,19,10,26,5,7,13,29,21,15,31,23,14,30,37,39,58,45,61,53]))
        out = "".join(chr(0x2800 + t.get(c, 0)) for c in text.lower())
        src = "uncontracted letters"
    cells = [ord(c) - 0x2800 if 0x2800 <= ord(c) < 0x2840 else 0 for c in out if c != "\n"]
    return cells, src


def turn(a, b):
    d = abs(a - b) % 8
    return min(d, 8 - d)


def face_order(cells):
    head("4. Which pattern goes on which face")
    left = [c & 7 for c in cells]
    right = [(c >> 3) & 7 for c in cells]
    n = np.zeros((8, 8))
    for s in (left, right):
        for a, b in zip(s, s[1:]):
            n[a, b] += 1
    n += n.T
    best = None
    for p in itertools.permutations(range(1, 8)):
        if p[0] > p[-1]:
            continue
        o = (0,) + p
        pos = [0] * 8
        for i, v in enumerate(o):
            pos[v] = i
        c = sum(n[a, b] * turn(pos[a], pos[b]) for a in range(8) for b in range(a))
        if best is None or c < best[0]:
            best = (c, o)
    natural = sum(n[a, b] * turn(a, b) for a in range(8) for b in range(a))
    tot = n.sum() / 2
    names = ["".join(str(d + 1) for d in range(3) if v >> d & 1) or "blank" for v in best[1]]
    print(f"  counting order: {natural/tot*45:4.1f} deg average turn")
    print(f"  best order:     {best[0]/tot*45:4.1f} deg average turn -> " + ", ".join(names))
    pos = {v: i for i, v in enumerate(best[1])}
    return pos, left, right


def move_time(dist, tmax_at, inertia):
    """Shortest triangular move using half of the pull-out torque at top speed."""
    for ms in range(4, 400):
        t = ms / 1000
        w = 2 * dist / t
        need = 4 * dist / t ** 2 * inertia
        if need <= 0.5 * tmax_at(w):
            return t
    return 0.4


def speed(cells, pos, left, right, frac):
    head("5. Speed")
    r = 0.040 / (2 * math.pi)               # GT2 20-tooth pulley, 40 mm/rev
    jx = CARRIAGE_KG * r * r + M17P["J"]
    tx = move_time(CELL / 1000 / r, lambda w: pullout(M17P, w, 0.8), jx)
    tx_s = move_time(CELL / 1000 / r, lambda w: pullout(M17S, w, 0.85), CARRIAGE_KG * r * r + M17S["J"])
    print(f"  6 mm carriage step: {tx*1000:.0f} ms with the 17HS15, {tx_s*1000:.0f} ms with the slim 17HS08")
    a_cfg = 0.5
    print(f"  the same step at printer.cfg max_accel 500: {2*math.sqrt(0.006/a_cfg)*1000:.0f} ms")
    jw = M14["J"] + 1.5e-6
    ts = [0] + [move_time(math.radians(45 * k), lambda w: pullout(M14, w, 1.0), jw) for k in (1, 2, 3, 4)]
    print("  wheel turn 45/90/135/180 deg: " + "/".join(f"{t*1000:.0f}" for t in ts[1:]) + " ms")
    print(f"  allowing {SETTLE*1000:.0f} ms for the carriage to settle (ASSUMED)")
    press_hz = 12.0
    total2 = total1 = 0.0
    off = 4
    seq = list(zip(left, right))
    for i in range(1, len(seq)):
        ra, rb = pos[right[i - 1]], pos[right[i]]
        j, k = max(i - off - 1, 0), max(i - off, 0)
        sel = max(ts[turn(ra, rb)], ts[turn(pos[left[j]], pos[left[k]])])
        window = max(tx_s, sel) + SETTLE
        total2 += max(window / frac, 1 / press_hz)
        # one wheel: left then right column, 2.5 then 3.5 mm steps
        for a, b in ((pos[right[i - 1]], pos[left[i]]), (pos[left[i]], pos[right[i]])):
            total1 += max((max(tx_s * 0.8, ts[turn(a, b)]) + SETTLE) / frac, 1 / press_hz)
    n = len(seq) - 1
    # The twin head makes four more stops at the end of each line, for the left
    # columns still waiting, and both return the carriage (0.6 s, ASSUMED).
    for name, t, extra in (("one wheel", total1, 0), ("two wheels", total2, off)):
        line = (LINE_CELLS + extra) * t / n + 0.6
        print(f"  {name:<10}: {n/t:4.1f} stops/s in mid-line, {LINE_CELLS}-cell line {line:4.1f} s, "
              f"{LINE_CELLS/line:3.1f} cells/s overall, 25-line page {25*line/60:3.1f} min")


def pin_tip():
    head("8. Pin width for a standard dot")
    # A dot is taken as a round cap DOT_BASE wide and DOT tall on the reading
    # side. The pin is inside the sheet, so its radius is smaller by the paper.
    cap = ((DOT_BASE / 2) ** 2 + DOT ** 2) / (2 * DOT)
    for paper in (0.20, PAPER):
        print(f"  {paper:.2f} mm paper: round tip about {2*(cap-paper):.2f} mm wide")
    for tip in (1.0, 1.5):
        print(f"  a {tip:.1f} mm pin leaves {(GROOVE-tip)/2:.2f} mm each side in a {GROOVE:.0f} mm groove, "
              f"for {PAPER} mm paper")
    print("  this ignores stretch and spring-back, so make both pins and let readers choose")


def travelling_hammers():
    head("7. Travelling hammers over a dimpled roller, one NEMA 14 crank per dot row")
    phi = np.radians(np.arange(0, 180, 0.25))
    lift = WHEEL_STROKE * (1 - np.cos(phi)) / 2
    f = F_DOT * np.clip(lift - (WHEEL_STROKE - DOT), 0, None) / DOT
    need = (f * WHEEL_STROKE / 2 * np.sin(phi) / 1000 + f * 0.015 * 4 / 1000).max()
    print(f"  one dot needs {need*100:.1f} N.cm at the crank")
    frac = (lift < WHEEL_STROKE - DOT - PAPER - DOT_CLEAR).mean()
    r = 0.040 / (2 * math.pi)
    for name, kg in (("light head, 1.0 kg", 1.0), ("heavier head, 1.5 kg", 1.5)):
        j = kg * r * r + M17P["J"]
        t = 0.0
        for step in (COL, CELL - COL):
            tx = move_time(step / 1000 / r, lambda w: pullout(M17P, w, 0.8), j)
            # the crank stops between strikes when a dot is skipped, so allow a
            # stop-start turn as well as the carriage window
            tc = move_time(2 * math.pi, lambda w: pullout(M14, w) - need, M14["J"] + 1.5e-6)
            t += max(tx / frac, tc)
        print(f"  {name}: {1/t:4.1f} cells/s, 33-cell line {33*t+0.6:3.1f} s, 25-line page {25*(33*t+0.6)/60:3.1f} min")
    for hz in (5, 8, 10):
        a = pullout(M14, 2 * math.pi * hz)
        print(f"  {hz:>2} strikes/s: motor can give {a*100:4.1f} N.cm, margin {a/need:3.1f}x")


def accuracy():
    head("6. Dot placement, 200 000 random heads (mm)")
    rng = np.random.default_rng(1)
    n = 200_000
    u = lambda w: rng.uniform(-w, w, n)
    step = np.radians(u(1.0))               # wheel angle error, deg ASSUMED
    x = (TIP_R * np.sin(step) + u(0.05)     # pin hole position
         + u(0.05)                          # belt / carriage
         + u(0.05))                         # wheel A to wheel B offset after calibration
    p = np.percentile(np.abs(x), 95)
    print(f"  95% of dots within {p:.2f} mm; a wheel error of 1 deg moves a dot {TIP_R*math.sin(math.radians(1)):.2f} mm")
    print(f"  one 45 deg face is {200/8:.0f} full motor steps, so a face never sits between steps")


SAMPLE = """The student read the page aloud and then wrote a short answer. Braille gives
a reader who is blind the same access to spelling, punctuation and layout that print
gives a sighted reader. When the class went outside, everyone described what they could
hear: wind in the trees, a dog across the street, and children running to the bus. After
lunch they worked on mathematics, and the teacher asked each of them to explain how they
had found the answer. Some of the problems were difficult, but nobody wanted to stop
before the last one was finished. Knowledge is something that people build together, and
it should be available to every child who is ready to learn. """

if __name__ == "__main__":
    punch_layout()
    direct_drive()
    frac, _ = press()
    beams()
    cells, src = braille_columns(sys.argv[1] if len(sys.argv) > 1 else None)
    print(f"\n({len(cells)} cells of {src})")
    pos, l, r = face_order(cells)
    speed(cells, pos, l, r, frac)
    accuracy()
    travelling_hammers()
    pin_tip()
