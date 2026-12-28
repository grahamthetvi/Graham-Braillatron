#!/usr/bin/env python3
"""Checks the version 3 wiring: the routes, the cut-off chain, the head's cable
loop, and the small electrical sums. Run it with no arguments.

The routes are the centre lines drawn in the version 3 model, in mm. x runs
along the line of braille, y points away from the reader, and z = 0 at the pin
tips. Nothing here has been built or measured.
"""
import itertools
import math

# ---- The cut-off chain, in order. Wire W0 comes before the first switch.
SWITCHES = ["Stop, contact 1", "feed heat", "left hood", "right hood",
            "press heat", "belt heat", "head heat", "Stop, contact 2"]
SLEEVE = 3.4  # 18 AWG silicone wire in its braided sleeve
CHAIN = {
    "W0": [(-238, 94.2, -4), (-240, 94.2, -50), (-240, 50, -50), (-234, 46, -12)],
    "W1": [(-232, 10, -12), (-248, 4, -22), (-248, -24, -44), (-225, -34, -59),
           (-206, -38, -62), (-206, -50, -62), (-203, -63, -57),
           (-201, -64, -52), (-195.5, -64.5, -46)],
    "W2": [(-195.5, -60, -46), (-196.5, -53.5, -49.5), (-192, -52, -50),
           (-180, -52, -50), (-160, -60, -50), (-150, -61.4, -50),
           (-144.6, -56, -50.5), (-144.6, -40, -50.5), (-144.6, -33.4, -47), (-144.6, -33.2, -40.6)],
    "W3": [(-135.8, -33.2, -40.6), (-135.8, -33.4, -47), (-135.8, -40, -50.5), (-135.8, -56, -50.5),
           (-135.8, -61.4, -51.5), (-132, -64.6, -54), (132, -64.6, -54),
           (135.8, -61.4, -51.5), (135.8, -56, -50.5), (135.8, -40, -50.5),
           (135.8, -33.4, -47), (135.8, -33.2, -40.6)],
    "W4": [(144.6, -33.2, -40.6), (144.6, -33.4, -47), (144.6, -40, -50.5), (144.6, -56, -50.5),
           (150, -61.4, -50), (160, -60, -50), (176, -53, -50), (184, -52, -50),
           (196.5, -52, -50), (198, -50, -60.5), (198, -35, -60.5),
           (194.9, -33.2, -52)],
    "W5": [(194.9, -28.5, -52), (196, -20, -56), (196, 0, -63), (196.5, 17, -63),
           (197.5, 23, -57), (196.5, 24, -52), (178, 24, -52), (180.6, 24, -64),
           (180.8, 24.5, -94), (172, 26.9, -100.3), (150, 26.9, -100.3), (142, 26.9, -100.3), (138.5, 27.8, -99)],
    "W6": [(134.5, 32, -97), (128, 40, -95), (121, 60, -86), (119, 69, -75),
           (114, 73.2, -73.5), (104, 73.4, -73.5), (62, 73.4, -73.5), (57, 67.8, -73.5),
           (55, 67.8, -80), (53, 73, -82), (52.4, 74, -89), (52.4, 69, -93),
           (44, 55.3, -103.7), (24, 55.3, -103.7)],
    "W7": [(24, 58.9, -103.7), (40, 58.9, -103.7), (47.4, 69, -93), (47.4, 74, -89),
           (43, 73, -82), (36, 67.8, -80), (31, 67.8, -74), (25, 73.4, -73.5),
           (-161, 73.4, -73.5), (-171, 71, -73.5), (-198.5, 71, -73.5),
           (-205.4, 71, -69), (-205.4, 67, -62), (-207, 58, -61),
           (-207, 52, -57), (-201, 47, -46), (-205.6, 45, -28),
           (-212, 45, -17), (-218, 45, -12)],
    "W8": [(-216, 10, -12), (-222, 10, -27), (-224, 50, -33), (-228, 60, -35),
           (-247.5, 64, -35.5), (-249, 66.5, -10), (-247.5, 66.5, 12)],
}
# The part of W6 and W7 that rides in the head's moving cable.
HEAD_LOOP = 226 + 90

# ---- Other drawn cables: centre line and outside diameter.
CABLES = {
    "Right-hand cable": (5.0, [
        (246, 9, -27), (236, 9.5, -46), (214, 11, -51), (202, 12, -52), (176.5, 12, -52),
        (179.6, 19.6, -60), (179.8, 19.6, -70), (179.8, 18, -92), (172, 17.7, -99.6), (150, 17.7, -99.6),
        (138, 17.7, -99.6), (127, 27, -99.6), (124, 50, -100), (123, 64, -101),
        (120, 74, -101.2), (106, 74.2, -101.2), (-150, 74.2, -101.2),
        (-163.5, 74.2, -97), (-172, 69.5, -95.8),
        (-184, 67.5, -92), (-198, 67.5, -92), (-202, 66, -84), (-207, 60, -78),
        (-207, 51, -72), (-201.5, 40, -58), (-201.5, 38, -42),
        (-207.4, 37, -32), (-207.4, 30, -25), (-214, 29, -29)]),
    "Head cable": (4.6, [
        (24, 63.2, -103.2), (35, 63.2, -103), (42, 68, -96.4), (41, 74.2, -95.8),
        (30, 74.2, -95.8), (-150, 74.2, -95.8), (-163, 74, -90),
        (-173, 62, -91.5),
        (-184, 60.6, -92), (-198, 60.6, -92), (-202, 61.8, -93), (-207, 59.5, -92),
        (-207, 50, -88), (-201.5, 34, -58), (-201.5, 28, -42),
        (-207.4, 26, -32), (-207.4, 21, -26), (-214, 20, -30)]),
    "Feed motor cable": (3.4, [
        (-227, -23.8, -23), (-229, -24.5, -34.5), (-231, -17, -35.5),
        (-231, 30, -36.5), (-224, 38, -38)]),
    "Motor supply": (3.4, [
        (-247.5, 83.5, 12), (-249.5, 84, -20), (-245, 105, -27), (-239, 113, -28.5),
        (-239, 113, -34.2)]),
    "Motor supply to PWR IN": (3.4, [
        (-239, 113, -54.1), (-238, 127, -75), (-222, 128.2, -98), (-217, 125.2, -98)]),
    "Paper sensor cable": (2.6, [
        (-96, -58.6, -13.2), (-96, -57.5, -30), (-96, -57, -52), (-95, -57, -60),
        (-97.5, -61, -61.6), (-102.5, -64.6, -61.6), (-129, -64.6, -61.6),
        (-134, -61.2, -61.8), (-170, -56, -62.5), (-184, -54, -62.5),
        (-200, -54, -62.8), (-202.5, -51, -69.5), (-204, -34, -76)]),
}
# The wheel sensor's wires ride on the head, so they are given in the head's own axes.
WHEEL_SENSOR = (2.4, [(0, -5.4, -36.5), (0, -5.4, -45.5), (0, -1.5, -48.6), (0, 14, -48.6),
                      (0, 50, -48.5), (4, 57.6, -48.7), (9, 61.5, -51.6)])

def length(points):
    return sum(math.dist(a, b) for a, b in zip(points, points[1:]))


def seg_gap(p1, q1, p2, q2):
    """Shortest distance between two line segments."""
    def sub(a, b): return tuple(x - y for x, y in zip(a, b))
    def dot(a, b): return sum(x * y for x, y in zip(a, b))
    d1, d2, r = sub(q1, p1), sub(q2, p2), sub(p1, p2)
    a, e, f = dot(d1, d1), dot(d2, d2), dot(d2, r)
    c, b = dot(d1, r), dot(d1, d2)
    den = a * e - b * b
    s = min(1, max(0, (b * f - c * e) / den)) if den > 1e-9 else 0.0
    t = (b * s + f) / e
    if t < 0:
        t, s = 0.0, min(1, max(0, -c / a))
    elif t > 1:
        t, s = 1.0, min(1, max(0, (b - c) / a))
    return math.dist([x + s * y for x, y in zip(p1, d1)],
                     [x + t * y for x, y in zip(p2, d2)])


def gap(one, two):
    return min(seg_gap(a, b, c, d) for a, b in zip(one, one[1:])
               for c, d in zip(two, two[1:]))


def main():
    print("Cut-off chain: length of each wire, before adding slack")
    total = 0
    for name, points in CHAIN.items():
        extra = HEAD_LOOP if name in ("W6", "W7") else 0
        total += length(points) + extra
        print(f"  {name}: {length(points) + extra:5.0f} mm")
    print(f"  Whole chain: {total / 1000:.2f} m\n")

    print("What is skipped if two chain wires rub through and touch,")
    print("and how close the drawing brings them (sleeve to sleeve)")
    names = list(CHAIN)
    worst = []
    for i, j in itertools.combinations(range(len(names)), 2):
        space = gap(CHAIN[names[i]], CHAIN[names[j]]) - SLEEVE
        if j - i == 1 or space > 15:
            continue
        worst.append((space, names[i], names[j], SWITCHES[i:j]))
    for space, a, b, skipped in sorted(worst):
        stop = "Stop still cuts" if not {SWITCHES[0], SWITCHES[-1]} <= set(skipped) else "STOP IS SKIPPED"
        print(f"  {a} and {b}: {space:4.1f} mm apart. Skips {', '.join(skipped)}. {stop}")
    print("  Neighbours in the chain share one switch, so touching skips only that one.\n")

    out, back = ["W2", "W3", "W4"], ["W7"]
    print("Outside the box, wire going out to wire coming back: "
          f"{min(gap(CHAIN[a], CHAIN[b]) for a in out for b in back):.0f} mm at the closest\n")

    print("Head cable loop, anchored at x = 19, leaving the ledge at x = 2 + travel")
    top, floor, half = -50.0, -108.0, 120.0
    r = (top - floor) / 2
    anchor = 19.0
    left, right = 2 - half, 2 + half
    straight = anchor - left           # all of it on the floor at the far left
    print(f"  Needs {straight + math.pi * r:.0f} mm between the two ties. Bend radius {r:.0f} mm")
    print(f"  Reaches x = {left - r:.0f} at the far left. The left wall is at -183")
    x_curve = (right + anchor - straight) / 2
    print(f"  At the far right the bend is at x = {x_curve:.0f}, so {right - x_curve:.0f} mm hangs loose above the floor\n")

    print("Electrical sums")
    ohm_per_m, contact = 0.021, 0.03   # 18 AWG copper; assumed for each contact
    ohms = total / 1000 * ohm_per_m + contact * (len(SWITCHES) + 2)
    for amps in (1.5, 3.0):
        print(f"  At {amps} A the chain drops {amps * ohms:.2f} V and warms by {amps**2 * ohms:.1f} W in all")
    for volts in (24, 28):
        print(f"  X-MAX divider, 75 k and 10 k: {volts} V in gives {volts * 10 / 85:.2f} V")
    peak, logic = 80 / 24, 5.0 * 1.2 / 0.85 / 24
    print(f"  Version 2's worst case was 80 W, or {peak:.1f} A. About {logic:.1f} A of it skips the chain,"
          f"\n  which leaves about {peak - logic:.1f} A for the switches. The hood switches are rated 5 A, for a plain load.")


if __name__ == "__main__":
    main()
