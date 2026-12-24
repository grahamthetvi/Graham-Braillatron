#!/usr/bin/env python3
"""Can printed parts replace the custom metal? Sizing checks.

Run:  python3 low_metal.py
Needs numpy. The loads and sizes come from head_analysis.py and the 3D model.

These are hand-calculation methods, not a full strength simulation, and
everything marked ASSUMED needs a bench test. They leave out heat, creep
(plastic slowly giving way under a steady load), wear, and the give in the
bearings, rail, screws, and anvil.
"""
import math
import numpy as np
from head_analysis import (BEAM_SPAN, CAM_TO_PIVOT, DOT, F_DOT, WHEEL_STROKE,
                           WHEEL_TO_PIVOT)

E_AL, E_STEEL = 69e3, 200e3     # MPa
E_PRINT = 1500.0                # MPa, printed PETG, ASSUMED on the low side
POISSON = 0.38
FULL = 6 * F_DOT                # N, a full cell
ARM = FULL / 2                  # N on one wheel
CAM = ARM * WHEEL_TO_PIVOT / CAM_TO_PIVOT    # N on the press from one arm
THROW = WHEEL_STROKE * CAM_TO_PIVOT / WHEEL_TO_PIVOT / 2
TO_PIN = WHEEL_TO_PIVOT / CAM_TO_PIVOT       # what a sag at the press costs at the pins
HAND = 50.0                     # N, a firm hand on a table edge


def head(s):
    print("\n== " + s)


def arm(e_mod, thick, tall=14.2, plates=2):
    """Sag at the wheel (mm) and peak stress (MPa) of one arm.

    A beam held at the pivot and the press, loaded at the wheel, with the
    bearing holes taken out. Includes shear, since the arm is short and deep.
    """
    x = np.linspace(0, CAM_TO_PIVOT, 4001)
    a, load = WHEEL_TO_PIVOT, ARM / plates
    hole = np.zeros_like(x)
    for centre, r in ((0, 6.0), (a, 5.5)):
        hole = np.maximum(hole, 2 * np.sqrt(np.clip(r * r - (x - centre) ** 2, 0, None)))
    inertia = thick * (tall ** 3 - hole ** 3) / 12
    area = thick * (tall - hole)
    left = load * (CAM_TO_PIVOT - a) / CAM_TO_PIVOT
    shear = np.where(x < a, left, left - load)
    moment = np.where(x < a, left * x, left * x - load * (x - a))
    g = e_mod / (2 * (1 + POISSON))
    energy = moment ** 2 / (e_mod * inertia) + 1.2 * shear ** 2 / (g * area)
    sag = ((energy[1:] + energy[:-1]) / 2 * np.diff(x)).sum() / load
    return sag, (moment * tall / 2 / inertia).max()


def rod_bend(d, span=39.0):
    """Sag of a plain rod under both arms, mm, and its stress, MPa."""
    f = 2 * CAM
    return (f * span ** 3 / (48 * E_STEEL * math.pi * d ** 4 / 64),
            f * span / 4 / (math.pi * d ** 3 / 32))


def side_plate(e_mod, thick, load, tall=91.0, wide=60.0):
    return load * tall / (e_mod * thick * wide)


def edge(e_mod, thick, reach, wide=40.0):
    """Sag (mm) and stress (MPa) of a table edge with a hand on 40 mm of it."""
    i = wide * thick ** 3 / 12
    return HAND * reach ** 3 / (3 * e_mod * i), HAND * reach * thick / 2 / i


def beams():
    return 2 * FULL * BEAM_SPAN ** 3 / (48 * E_AL * 46000.0)


def dot_heights(sag):
    """Dot height for 1, 3 and 6 dots, with the anvil set so that 3 are right."""
    machine, dot = FULL / sag, F_DOT / DOT
    share = {n: machine / (machine + n * dot) for n in (1, 3, 6)}
    return {n: DOT * share[n] / share[3] for n in share}


def main():
    head("1. Rocker arms, two plates each, 90 N on the wheel")
    for name, e, t in (("aluminum, 4 mm plates", E_AL, 4), ("steel, 3 mm plates", E_STEEL, 3),
                       ("printed, 4 mm plates", E_PRINT, 4), ("printed, 6 mm plates", E_PRINT, 6)):
        s, p = arm(e, t)
        print(f"  {name:<24} sags {s:5.3f} mm, peak {p:4.1f} MPa")

    head("2. Press shaft: a plain rod with a printed eccentric sleeve")
    print(f"  offset {THROW:.2f} mm, {CAM:.0f} N from each arm")
    for d, outside in ((5, 12), (8, 15)):
        s, p = rod_bend(d)
        print(f"  {d} mm rod, {outside} mm bearing bore: thinnest plastic "
              f"{(outside - d) / 2 - THROW:.2f} mm, rod bends {s:.3f} mm at {p:.0f} MPa, "
              f"plastic squeezed at {CAM / (d * 10):.1f} MPa")
    f, r = CAM / 2 / 4.0, 10.5          # one bearing under each 4 mm plate, 21 mm across
    e_star = E_PRINT / (1 - POISSON ** 2)
    print(f"  bearing rolling on bare plastic: {math.sqrt(f * e_star / (math.pi * r)):.0f} MPa, "
          "so glue a steel strip under each arm")

    head("3. Side plates, worst case: all of a full cell on one side")
    for name, e, t in (("aluminum, 8 mm", E_AL, 8), ("printed, 12 mm", E_PRINT, 12)):
        print(f"  {name:<16} stretches {side_plate(e, t, FULL):.3f} mm "
              f"at {FULL / (60 * t):.2f} MPa")

    head("4. Table edges over the moving arms, a 50 N hand (gaps 1.0 and 0.9 mm)")
    for name, e, t, reach in (("infeed: printed, 1.2 mm", E_PRINT, 1.2, 18),
                              ("infeed: printed, 2.0 mm", E_PRINT, 2.0, 18),
                              ("infeed: 0.9 mm steel strip", E_STEEL, 0.9, 18),
                              ("easel: printed, 1.3 mm", E_PRINT, 1.3, 8),
                              ("easel: 0.9 mm steel strip", E_STEEL, 0.9, 8)):
        s, p = edge(e, t, reach)
        print(f"  {name:<28} bends {s:5.2f} mm at {p:4.0f} MPa")

    head("5. What a full cell loses in the middle of the page")
    rows = {}
    for name, e, t, plate, rod in (("archived, machined", E_AL, 4, (E_AL, 8), 12),
                                   ("printed, printed arms", E_PRINT, 4, (E_PRINT, 12), 8),
                                   ("printed, steel arms", E_STEEL, 3, (E_PRINT, 12), 8)):
        parts = dict(beams=beams(), arms=arm(e, t)[0], rod=rod_bend(rod)[0] * TO_PIN,
                     sides=side_plate(*plate, FULL / 2))
        rows[name] = sum(parts.values())
        print(f"  {name:<24} " + ", ".join(f"{k} {v:.3f}" for k, v in parts.items())
              + f" = {rows[name]:.3f} mm")
    print("  dot height with the anvil set for 3-dot cells (target 0.48 mm):")
    for name, sag in rows.items():
        h = dot_heights(sag)
        print(f"    {name:<24} 1 dot {h[1]:.2f}, 3 dots {h[3]:.2f}, 6 dots {h[6]:.2f} mm")
    print("  force is taken to rise evenly with depth, ASSUMED until the one-dot test")


if __name__ == "__main__":
    main()
