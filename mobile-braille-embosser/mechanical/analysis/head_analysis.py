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
SUPPLY = 24.0          # V, the plug-in supply
CARRIAGE_KG = 1.25     # ASSUMED, two arms, three motors, and the block
SETTLE = 0.020         # s for the carriage to stop shaking, ASSUMED
RUN = 0.7              # motor current the drivers start at, as a share of the rating
MARGIN = 2.0           # motor torque over load torque, the usual stepper allowance
PRESS_HZ = 12.0        # quickest press turn the design uses
X_SPEED = 0.6          # m/s, top speed of the carriage
FEED = 0.10            # s to feed one line, after the carriage zero is checked

# ---- motors: hold torque N.m, rated A, ohm, H, rotor kg.m2 (check datasheets)
M14 = dict(T=0.18, I=0.8, R=6.8, L=10e-3, J=1.2e-6)
M17P = dict(T=0.45, I=1.5, R=2.3, L=4.0e-3, J=5.4e-6)
M17M = dict(T=0.26, I=1.0, R=3.5, L=4.5e-3, J=3.5e-6)   # 34 mm body, typical, no part chosen


def at_supply(volts, fn, *args):
    """Run fn with another supply voltage."""
    global SUPPLY
    old, SUPPLY = SUPPLY, volts
    try:
        return fn(*args)
    finally:
        SUPPLY = old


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
        a = pullout(M17P, 2 * math.pi * hz, RUN)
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


R_PULLEY = 0.040 / (2 * math.pi)     # m, GT2 20-tooth pulley, 40 mm/rev


def carriage_time(mm, motor, kg):
    d = mm / 1000
    inertia = kg * R_PULLEY ** 2 + motor["J"]
    t = move_time(d / R_PULLEY, lambda w: pullout(motor, w, RUN), inertia)
    if 2 * d / t <= X_SPEED:
        return t
    accel = 0.5 * pullout(motor, X_SPEED / R_PULLEY, RUN) / inertia * R_PULLEY
    return d / X_SPEED + X_SPEED / accel


def wheel_times():
    """Seconds to turn a wheel by 0 to 4 sides."""
    inertia = M14["J"] + 1.5e-6
    return [0] + [move_time(math.radians(45 * k), lambda w: pullout(M14, w, RUN), inertia)
                  for k in (1, 2, 3, 4)]


def line_time(lines, pos, frac, motor, settle, waits, hz=PRESS_HZ, wheels=2, heads=1, gap=22,
              kg=None):
    """Slowest full line, from the first move to ready for the next line.

    waits: the press goes slowly while the pins are clear, so it can wait for
    the carriage, and quickly while they are in the paper. Without it the press
    turns at one steady speed, and that speed is set by the clear part.
    heads: twin heads on one carriage, gap cells apart.
    """
    kg = kg or CARRIAGE_KG * heads
    ts = wheel_times()
    cells = LINE_CELLS if heads == 1 else gap
    delay = round(LEFT_DELAY / CELL)
    worst = 0
    for line in lines:
        line = line + [(0, 0)] * (heads * cells - len(line))
        parts = [line[h * cells:(h + 1) * cells] for h in range(heads)]
        stops = []                  # carriage step, then the side each wheel needs
        if wheels == 1:
            for a, b in parts[0]:
                stops += [(CELL - COL, [pos[a]]), (COL, [pos[b]])]
        else:
            for i in range(cells + delay):
                sides = []
                for part in parts:
                    sides += [pos[part[i][1]] if i < cells else 0,
                              pos[part[i - delay][0]] if 0 <= i - delay < cells else 0]
                stops.append((CELL, sides))
        step = {mm: carriage_time(mm, motor, kg) for mm in {m for m, _ in stops}}
        t, last = 0.0, [0] * len(stops[0][1])
        for mm, sides in stops:
            window = max([step[mm]] + [ts[turn(a, b)] for a, b in zip(sides, last)]) + settle
            last = sides
            if waits:
                t += max(window, frac / hz) + (1 - frac) / hz
            else:
                t += max(window / frac, 1 / hz)
        travel = sum(mm for mm, _ in stops[1:])
        worst = max(worst, t + carriage_time(travel, motor, kg) + FEED)
    return worst


def speed(cells, pos, left, right, frac):
    head("5. Speed")
    seq = list(zip(left, right))
    lines = [seq[i:i + LINE_CELLS] for i in range(0, len(seq) - LINE_CELLS + 1, LINE_CELLS)]
    print(f"  6 mm carriage step: {carriage_time(CELL, M17P, CARRIAGE_KG)*1000:.0f} ms with a 40 mm "
          f"motor, {carriage_time(CELL, M17M, CARRIAGE_KG)*1000:.0f} ms with a 34 mm one")
    print(f"  the same step at printer.cfg max_accel 500: {2*math.sqrt(0.006/0.5)*1000:.0f} ms")
    print("  wheel turn 45/90/135/180 deg: " + "/".join(f"{t*1000:.0f}" for t in wheel_times()[1:]) + " ms")
    print(f"  {'a full 33-cell line, by time to settle':<52} 10 ms  20 ms  30 ms")
    rows = [
        ("34 mm motor, steady press, 15 V", 15, M17M, dict(waits=False)),
        ("40 mm motor, steady press, 15 V", 15, M17P, dict(waits=False)),
        ("40 mm motor, press waits, 15 V, 10 presses/s", 15, M17P, dict(waits=True, hz=10)),
        ("40 mm motor, press waits, 24 V, 12 presses/s", 24, M17P, dict(waits=True)),
        ("  the same with a 1.6 kg head", 24, M17P, dict(waits=True, kg=1.6)),
        ("  the same with one wheel", 24, M17P, dict(waits=True, wheels=1)),
        ("  the same with two twin heads, 2.5 kg", 24, M17P, dict(waits=True, heads=2)),
    ]
    for name, volts, motor, kw in rows:
        t = [at_supply(volts, lambda s=s: line_time(lines, pos, frac, motor, s, **kw))
             for s in (0.010, 0.020, 0.030)]
        print(f"  {name:<52}" + "".join(f"{x:5.1f}  " for x in t) + "s")
    print("  settling, head weight, and motor data are ASSUMED until measured")


def press_margin(need):
    head("9. Quickest press turn that keeps a 2x torque margin")
    for force in (30, 40, 50, 60):
        out = []
        for volts in (15, 24):
            ok = [hz / 4 for hz in range(4, 81)
                  if at_supply(volts, pullout, M17P, 2 * math.pi * hz / 4, RUN)
                  >= MARGIN * need * force / F_DOT]
            out.append(f"{volts} V: " + (f"{max(ok):4.1f}/s" if ok else "none"))
        print(f"  {force} N per dot   " + "   ".join(out))
    limit = F_DOT * M17P["T"] * RUN / (MARGIN * need)
    print(f"  above about {limit:.0f} N per dot there is no such speed: resize the press")


def two_heads():
    head("10. Beams with two twin heads, 132 mm apart")
    f, e, i, a = 6 * F_DOT, 69e3, 46000.0, BEAM_SPAN / 2 - 66
    one = f * BEAM_SPAN ** 3 / (48 * e * i)
    two = f * a * (3 * BEAM_SPAN ** 2 - 4 * a ** 2) / (24 * e * i)
    for name, d in (("one head", one), ("two heads", two)):
        print(f"  {name}: each beam bends {d:.2f} mm, a pair gives up {200*d/DOT:.0f}% of a dot")
    presses = (LINE_CELLS + 4) * 27
    print(f"  a full page is {presses} presses, so a million presses is {1e6/presses:.0f} pages")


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
    for kg in (1.0, 1.5):
        # The same rules as the wheels: the cranks wait for the carriage, then
        # strike. A cell needs two stops, and no stops are added at the end.
        t = sum(max(carriage_time(mm, M17P, kg) + SETTLE, frac / PRESS_HZ) + (1 - frac) / PRESS_HZ
                for mm in (COL, CELL - COL))
        line = LINE_CELLS * t + carriage_time((LINE_CELLS - 1) * CELL + COL, M17P, kg) + FEED
        print(f"  {kg:.1f} kg head: 33-cell line {line:3.1f} s with {SETTLE*1000:.0f} ms to settle")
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
    frac, need = press()
    beams()
    cells, src = braille_columns(sys.argv[1] if len(sys.argv) > 1 else None)
    print(f"\n({len(cells)} cells of {src})")
    pos, l, r = face_order(cells)
    speed(cells, pos, l, r, frac)
    accuracy()
    travelling_hammers()
    pin_tip()
    press_margin(need)
    two_heads()
