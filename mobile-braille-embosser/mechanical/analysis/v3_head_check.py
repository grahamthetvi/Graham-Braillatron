#!/usr/bin/env python3
"""Sizing checks for the version 3 embosser: a die that comes down to the wheels.

Companion to head_analysis.py and "Version 3 Proposal.md". Units: N, mm, s unless
said. Nothing here is measured. ASSUMED marks a guess that a bench test must replace.

Run:  python3 v3_head_check.py     (needs numpy)
"""
import math
import numpy as np
import head_analysis as v2

# ---- the head, mm ------------------------------------------------------------
TIP_R = 24.5            # wheel axis to pin tip
MOTOR_HALF = 21.15      # half of a 42.3 mm NEMA 17
SPACING_CELLS = 8       # the wheels are 8 cells and one column apart
SPACING = SPACING_CELLS * v2.CELL + v2.COL
WHEEL_W = 8.0           # wheel width along its axis
ROWS = (-2.5, 0.0, 2.5)
WIRES = (-3.75, -1.25, 1.25, 3.75)
LAND = (4.5, 6.7)       # where the die's flat edge pinches paper on the lift plate, from the middle row
PIN_D, PIN_L = 1.5, 19.5   # loose needle rollers with rounded ends
HUB_R = 5.0             # steel shaft collar that the pins stand on

# ---- the press ---------------------------------------------------------------
STROKE = 2.8            # how far the die moves
LIFT_CLEAR = 0.30       # the lifting plate holds the paper this far above the tips
PRESS_N = 240.0         # wanted force between die and head, ASSUMED: 6 x 30 N and a third more
HINGE, ROD = 90.0, 23.0 # hinge behind the wheel line, push rod in front of it

# ---- structure ---------------------------------------------------------------
SPAN = 336.0            # between the arms
E_ALU, I_2040, I_2020 = 69e3, 46000.0, 6700.0
E_PETG = 1900.0         # MPa, ASSUMED for a printed part
RUBBER_T, RUBBER_W, RUBBER_E = 6.0, 13.0, 2.5   # 50 to 55 shore A, E is ASSUMED
DIE_T, DIE_W = 8.0, 13.4
SIDE_K = 300.0          # N/mm for one arm, rod, bearing and side plate together, ASSUMED


def head(s):
    print("\n== " + s)


def die_shape():
    """Does the paper fit between the wires without being pinched?"""
    head("1. Wire die: room for the paper on each side of a dot")
    t, h = v2.PAPER, v2.DOT
    for pin in (1.0, 1.1, 1.5):
        for wire in (0.8, 1.0):
            r, w = pin / 2, wire / 2
            zc = h - t - r                       # centre of the round pin tip; die face at 0
            reach = r + t + w
            room = math.hypot(1.25, w - zc) - reach
            shift = 1.25 - math.sqrt(max(reach ** 2 - (w - zc) ** 2, 0))
            print(f"  {pin:.1f} mm pin, {wire:.1f} mm wire: {room:4.2f} mm spare, the rows may sit "
                  f"{shift:4.2f} mm off before the paper is pinched")
    band = (v2.COL + v2.DOT_BASE / 2, v2.LINE - v2.COL - v2.DOT_BASE / 2)
    print(f"  between two lines, {band[0]:.2f} to {band[1]:.2f} mm from the middle row is always blank: "
          "the die's flat edge lands there")
    lo, hi = LAND
    print(f"  it lands from {lo} to {hi} mm: "
          + (f"inside the band, with {band[1]-hi:.2f} mm to spare" if lo > band[0] and hi < band[1]
             else "TOO WIDE for the band"))


def tip_room(tip_r, wire):
    """Spare room beside a pin whose end is a dome of radius tip_r, mm. Below 0 the paper is pinched."""
    x = np.linspace(0, PIN_D / 2, 500)
    z = np.sqrt(tip_r ** 2 - x ** 2) - tip_r                # 0 at the tip
    side = z[-1] - np.linspace(0, 2, 200)
    x, z = np.append(x, np.full(200, PIN_D / 2)), np.append(z, side)
    up = v2.DOT - v2.PAPER                                  # how far the tip passes the die face
    return np.hypot(x - 1.25, z + up - wire / 2).min() - wire / 2 - v2.PAPER


def pin_choice():
    head("1b. Pins that can be bought in the US")
    print("  section 1 takes the tip as half a ball, 0.75 mm radius. Real ends may be flatter:")
    for r, what in ((0.75, "half a ball"), (0.90, "nearly half a ball"),
                    (1.50, "DIN 6325 dowel pin, radius = width"),
                    (9.90, "flattest end that ISO 3096 still calls rounded")):
        print(f"    {r:4.2f} mm: " + ", ".join(f"{tip_room(r, w):+.2f} mm with {w} mm wire"
                                                 for w in (1.0, 0.8, 0.6)) + f"  ({what})")
    print("  length errors allowed: rollers 0 to -0.33 mm, dowel pins +/-0.26 mm. A dot is only "
          f"{v2.DOT} mm, so match the pins")
    for length, plus in ((19.5, 0.0), (19.8, 0.0), (20.0, 0.26)):
        gap = SPACING - 2 * (HUB_R + length)
        print(f"  {length} mm pins on a {HUB_R:.0f} mm collar: wheels {gap:.1f} mm apart, "
              f"{gap - 2*plus:.2f} mm with the longest pins")


def layout():
    head("2. Does the motor fit behind its wheel, under the paper?")
    top = TIP_R - MOTOR_HALF
    print(f"  the motor's top is {top:.2f} mm below the pin tips")
    print(f"  wheels are {SPACING:.1f} mm apart and {2*TIP_R:.1f} mm across: "
          f"{SPACING-2*TIP_R:.1f} mm between them, {SPACING-2*MOTOR_HALF:.1f} mm between motors")
    drop = TIP_R * (1 - math.cos(math.radians(45)))
    print(f"  the next pattern on the wheel is {drop:.1f} mm below the paper")
    travel = (v2.LINE_CELLS - 1) * v2.CELL + SPACING - v2.COL
    print(f"  carriage travel for {v2.LINE_CELLS} cells: {travel:.0f} mm")
    print(f"  pins {PIN_L} mm long stand on a steel collar of {HUB_R:.0f} mm radius: tip at "
          f"{HUB_R+PIN_L:.1f} mm")
    print(f"  bearing pressure under a pin with 30 N on plastic {30/(math.pi*PIN_D**2/4):.0f} MPa, "
          "too much for PETG, so they stand on steel")


def dot_energy():
    head("3. Is 30 N for a dot believable?")
    for mj in (8, 10):
        print(f"  {mj} mJ over a 0.5 mm dot, force rising in a line: peak {2*mj/0.5:.0f} N")
    print("  8 to 10 mJ is a published figure for good dots on 120 to 140 gsm paper, by impact.")
    print("  Some of it is lost in rubber, and heavier paper needs more. Test the real paper.")


def rubber_sag(force, loads):
    """Local sag of the die on its rubber, a beam on an elastic bed. loads: x of each push."""
    k = RUBBER_E / RUBBER_T * RUBBER_W
    ei = E_PETG * DIE_W * DIE_T ** 3 / 12
    lam = (k / (4 * ei)) ** 0.25
    each = force / len(loads)
    a = lam * abs(loads[0] - loads[-1])
    near = 1 + (math.exp(-a) * (math.cos(a) + math.sin(a)) if len(loads) > 1 else 0)
    return each * lam / (2 * k) * near


def give(x, i_beam=I_2040, one=False):
    """mm per N between die and head, at x mm from the middle of the page."""
    a = SPAN / 2 + x
    b = SPAN - a
    beam = a * a * b * b / (3 * E_ALU * i_beam * SPAN)
    ends = ((a / SPAN) ** 2 + (b / SPAN) ** 2) / SIDE_K
    return 2 * beam + ends + rubber_sag(1.0, [0] if one else [0, SPACING])


# Travel left after the die meets the stops. The rubber and the frame take it up.
OVER = PRESS_N * give(0)


def press_force():
    head("4. Press force across the page, with the die landing on the head")
    print(f"  the cam goes {OVER:.2f} mm further than the stops, which makes {PRESS_N:.0f} N mid-page")
    for name, i in (("two 2040 bars", I_2040), ("two 2020 bars", I_2020)):
        over = PRESS_N * give(0, i)
        row = [over / give(x, i) for x in (0, 50, 100)]
        print(f"  {name}: middle {row[0]:3.0f} N, 50 mm out {row[1]:3.0f} N, 100 mm out {row[2]:3.0f} N")
    lone = OVER / give(100, one=True)
    print(f"  at the ends of a line only one wheel is under the die: {lone:3.0f} N, and it needs "
          f"at most {3*v2.F_DOT:.0f} N")
    for err in (-0.15, 0.15):
        print(f"  parts {err:+.2f} mm out: middle {(OVER+err)/give(0):3.0f} N")
    print(f"  rubber alone gives {rubber_sag(PRESS_N,[0,SPACING]):.2f} mm under {PRESS_N:.0f} N")
    worst = max(OVER / give(x) for x in range(0, 121, 10))
    return worst


def motor(worst):
    head("5. Press motor")
    phi = np.radians(np.arange(0, 180, 0.25))               # 0 = die fully down
    z = -(v2.DOT - v2.PAPER) - OVER + STROKE * (1 - np.cos(phi)) / 2
    touch = v2.PAPER + 0.0                                   # paper meets the pins
    bottom = z.min()
    f = worst * np.clip((touch - z) / (touch - bottom), 0, None)
    t = f * STROKE / 2 * np.sin(phi) / 1000 * 1.15           # 15 % for friction, ASSUMED
    need = t.max()
    print(f"  the die rises to {z.max():.2f} mm above the pin tips and needs "
          f"{need*100:.1f} N.cm at the shaft")
    for hz in (6, 8, 10, 12):
        a = v2.pullout(v2.M17P, 2 * math.pi * hz, v2.RUN)
        print(f"  {hz:>2} presses/s: motor gives {a*100:4.1f} N.cm, margin {a/need:3.1f}x")
    clear = (z > LIFT_CLEAR + v2.PAPER).mean()
    print(f"  the head may move for {clear*100:.0f}% of each turn (version 2: 40%)")
    feed = z.max() - (LIFT_CLEAR + v2.PAPER + v2.DOT)
    print(f"  with the die parked up, finished dots clear it by {feed:.2f} mm for the paper feed")
    mass, w = 0.45, 2 * math.pi * 10
    print(f"  shaking the {mass} kg die bar at 10 a second takes only {mass*STROKE/2000*w*w:.1f} N")
    e = STROKE * (HINGE + ROD) / HINGE / 2
    print(f"  cam offset {e:.2f} mm for a push rod {ROD:.0f} mm in front of the wheels, hinge "
          f"{HINGE:.0f} mm behind")
    return clear, need


def dot_height():
    head("6. How much a full cell sinks compared with a single dot")
    f = 3 * v2.F_DOT
    shaft = f * 26 ** 3 / (48 * 200e3 * math.pi * 5 ** 4 / 64)
    walls = f / 2 / (10 * 42) / E_PETG * 25
    play = 0.02                                             # two bearings, ASSUMED
    die = f * sum(LAND) ** 3 / (48 * E_PETG * 15 * DIE_T ** 3 / 12)
    total = shaft + walls + play + die
    print(f"  shaft {shaft:.3f} + walls {walls:.3f} + bearings {play:.3f} + die {die:.3f} "
          f"= {total:.2f} mm, {total/v2.DOT*100:.0f}% of a dot (version 2: 0.21 mm, 44%)")
    print("  the beams, arms and side plates drop out, because the die rests on the head")


J_WHEEL = 0.5 * math.pi * 0.0231 ** 2 * (WHEEL_W / 1000) * 1270 * 0.0231 ** 2 + 0.8e-6


def wheel_times(run):
    j = v2.M17P["J"] + J_WHEEL
    return [0] + [v2.move_time(math.radians(45 * k), lambda w: v2.pullout(v2.M17P, w, run), j)
                  for k in (1, 2, 3, 4)]


def speed(clear, kg=1.0, run=0.45):
    head("7. Speed, with the same rules as version 2")
    cells, _ = v2.braille_columns(None)
    n = v2.LINE_CELLS
    order = [0, 1, 2, 3, 4, 7, 5, 6]                        # blank 1 2 12 3 123 13 23
    pos = {v: i for i, v in enumerate(order)}
    ts = wheel_times(run)
    print(f"  wheel turn 45/90/135/180 deg: " + "/".join(f"{t*1000:.0f}" for t in ts[1:])
          + f" ms at {run*100:.0f}% current; 6 mm step "
          f"{v2.carriage_time(6, v2.M17P, kg)*1000:.0f} ms with a {kg:.1f} kg head")
    seq = [(c & 7, (c >> 3) & 7) for c in cells]
    lines = [seq[i:i + n] for i in range(0, len(seq) - n + 1, n)]
    for hz in (8, 10, 12):
        out = []
        for wheels in (2, 1):
            worst = 0
            for line in lines:
                if wheels == 2:
                    stops = [(v2.CELL, [pos[line[i][1]] if i < n else 0,
                                        pos[line[i - SPACING_CELLS][0]] if i >= SPACING_CELLS else 0])
                             for i in range(n + SPACING_CELLS)]
                else:
                    stops = [s for a, b in line for s in ((v2.CELL - v2.COL, [pos[a]]), (v2.COL, [pos[b]]))]
                t, last = 0.0, [0, 0]
                for mm, sides in stops:
                    move = max([v2.carriage_time(mm, v2.M17P, kg)]
                               + [ts[v2.turn(a, b)] for a, b in zip(sides, last)]) + v2.SETTLE
                    last = sides
                    t += max(move, clear / hz) + (1 - clear) / hz
                back = v2.carriage_time(sum(m for m, _ in stops[1:]), v2.M17P, kg)
                worst = max(worst, t + back + v2.FEED)
            out.append(worst)
        print(f"  {hz:>2} presses/s: two wheels {out[0]:3.1f} s a line, one wheel {out[1]:3.1f} s")
    return ts


def heat():
    head("8. Motor heat with no fans, 22 C room (5 to 95% range)")
    rng = np.random.default_rng(1)
    u = lambda lo, hi: rng.uniform(lo, hi, 20000)
    area = (4 * 42.3 * 40 + 42.3 ** 2) * 1e-6
    for name, amps in (("each wheel motor", 0.45), ("press motor", 0.74), ("carriage motor", 0.74)):
        # W/m2K for still air plus radiation, W of iron loss, and warm air inside: all ASSUMED
        rise = (2 * amps ** 2 * 2.3 * u(.95, 1.1) * u(1.08, 1.2) + u(.3, 2.0)) / (area * u(8, 13)) + u(2, 8)
        lo, mid, hi = np.percentile(22 + rise, (5, 50, 95))
        print(f"  {name} at {amps:.2f} A: about {mid:.0f} C ({lo:.0f} to {hi:.0f})")
    print("  PETG softens near 69 C, and the plan is to stop at 60 C. So the wheel motors should")
    print("  manage alone, and the two on the frame need a fan. Measure before leaving it out.")


if __name__ == "__main__":
    die_shape()
    pin_choice()
    layout()
    dot_energy()
    worst = press_force()
    clear, _ = motor(worst)
    dot_height()
    speed(clear)
    heat()
