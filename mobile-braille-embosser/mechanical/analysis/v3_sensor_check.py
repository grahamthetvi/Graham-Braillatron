#!/usr/bin/env python3
"""Checks the version 3 machine's sensors: does each magnet reach its sensor, when
does the press sensor say "clear", and what do the lights draw?

Lengths in mm, fields in mT. x runs along the line, y points away from the reader,
z = 0 at the pin tips. Each magnet is worked out alone, as if no steel were near.
Nothing here is measured. ASSUMED marks a guess that a bench test must replace.

Run:  python3 v3_sensor_check.py     (needs numpy)
"""
import math
import numpy as np

# ---- the magnetic sensor, Allegro A1122: the data sheet's limits
ON_AT, OFF_AT = 20.0, 11.0      # it is surely on above 20 mT, and surely off below 11 mT
DEEP = 0.5                      # its sensing spot lies this far under its marked face, ASSUMED

# ---- the magnets: 6 x 3 mm discs, grade N35
D, L, BR = 6.0, 3.0, 1.17

# ---- the wheels
WHEEL_X, AXLE_Z = 25.25, -24.5  # wheel axes at x = -25.25 and 25.25
FACE_R = 22.2                   # magnet's outer end, from the wheel's axis. It sits under 0.9 mm of plastic
SENSOR_Y = -4.9                 # the wheel sensor's marked face

# ---- the press
THROW = 1.758                   # cam offset
OFFSET_UP = 3.5                 # magnet below the sensor's spot, with the die up
CLEAR_DROP = 1.33               # the push rod may drop this far before the die meets the paper


def field(point, centre, axis):
    """Field of one disc magnet, from charge spread over its two ends."""
    p, c, a = (np.array(v, float) for v in (point, centre, axis))
    u = np.cross(a, [0, 1, 0]) if abs(a[1]) < 0.9 else np.cross(a, [1, 0, 0])
    u /= np.linalg.norm(u)
    v = np.cross(a, u)
    n, m = 24, 48
    r = (np.arange(n) + .5) / n * D / 2
    th = (np.arange(m) + .5) / m * 2 * math.pi
    r, th = (q.ravel() for q in np.meshgrid(r, th))
    area = r * (D / 2 / n) * (2 * math.pi / m)
    total = np.zeros(3)
    for side in (1, -1):
        q = c + a * side * L / 2 + np.outer(r * np.cos(th), u) + np.outer(r * np.sin(th), v)
        d = p - q
        total += side * BR / (4 * math.pi) * (d * (area / np.linalg.norm(d, axis=1) ** 3)[:, None]).sum(0)
    return total * 1000


def at_wheel_sensor(angle, off_x=0.0, off_y=0.0):
    """Field into the sensor from one wheel. angle: how far its magnet is from pointing at the other wheel."""
    a = math.radians(angle)
    axis = np.array([math.cos(a), 0, math.sin(a)])
    centre = np.array([-WHEEL_X, 0, AXLE_Z]) + axis * (FACE_R - L / 2)
    return abs(field((off_x, SENSOR_Y - DEEP + off_y, AXLE_Z), centre, axis)[1])


def wheels():
    print("1. One sensor for both wheels")
    print(f"  It must see {ON_AT:.0f} mT. A magnet that points straight at the other wheel gives "
          f"{at_wheel_sensor(0):.0f} mT")
    print(f"  With the sensor 0.7 mm off to the side and 0.4 mm too deep: {at_wheel_sensor(0, .7, -.4):.0f} mT")
    on = [a for a in np.arange(0, 40, .5) if at_wheel_sensor(a) > ON_AT][-1]
    off = [a for a in np.arange(0, 40, .5) if at_wheel_sensor(a) > OFF_AT][-1]
    print(f"  It turns on within {on:.0f} to {off:.0f} degrees of straight. The program takes the middle of the pulse")
    print(f"  At rest on a pattern, a magnet is at least 22.5 degrees away: {at_wheel_sensor(22.5):.1f} mT, "
          f"well under {OFF_AT:.0f}")
    print("  So with both wheels at rest the sensor reads nothing, and a turning wheel is seen by itself")
    print("  Stray field from the motors isn't included. Nobody has measured it\n")


def press():
    print("2. The press sensor: how far may the rod drop before 'die is up' goes away?")
    for gap in (1.0, 1.5, 2.0):
        ends = []
        for level in (ON_AT, OFF_AT):
            for deg in np.arange(0, 180, 1.0):
                p = math.radians(deg)
                drop = THROW * (1 - math.cos(p))
                sway = THROW * math.sin(p) * 0.55      # the rod swings a little as it drops
                f = field((0, 0, 0), (gap + DEEP + L / 2, sway, -OFFSET_UP - drop), (1, 0, 0))[0]
                if f < level:
                    break
            ends.append((drop, deg))
        (a, da), (b, db) = ends
        print(f"  {gap:.1f} mm between magnet and sensor: gone after {a:.2f} to {b:.2f} mm, "
              f"{da:.0f} to {db:.0f} degrees of the turn")
    print(f"  The die meets the paper after {CLEAR_DROP} mm, and reaches the pins at about 1.7 mm")
    print("  So the sensor's place must be tried and set on the real machine. The program should also count")
    print("  steps, and stop if 'die is up' comes or goes at the wrong step\n")


def lights():
    print("3. The two optical sensors' lights, one after the other on 5 V")
    for ohm in (150, 180, 220):
        row = [(5 - 2 * v) / ohm * 1000 for v in (1.1, 1.25, 1.4)]
        print(f"  {ohm} ohm: {row[1]:.0f} mA, or {row[2]:.0f} to {row[0]:.0f} mA as the parts vary")
    print("  If either light fails, both go dark. That reads as 'no paper' and 'at the start', so the program must stop\n")


def start():
    print("4. Head start")
    wall, beam, tip = 183.0, 8.0, 57.9                  # plate's inner face, light above the sensor's foot, finger
    print(f"  The finger cuts the light when the head is {wall - beam - tip:.1f} mm left of the middle. "
          "The head's stop is at 120 mm")


if __name__ == "__main__":
    wheels()
    press()
    lights()
    start()
