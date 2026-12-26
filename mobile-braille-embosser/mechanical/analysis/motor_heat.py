"""Where the motors' heat goes in the printed-parts embosser: an estimate.

Every motor, the motor plate, the printed carriage body and the air inside are one
lump each. Heat moves between them by conduction, moving air and radiation. Inputs
that nobody has measured are given as ranges, and each case is solved many times
with values drawn from them. The result is a middle value and a 5 to 95 % range.
Nothing here is measured. Check it with a thermometer before trusting it.

Run: python3 motor_heat.py
"""
import numpy as np

N = 1000
rng = np.random.default_rng(1)

# Copper loss = 2 phases x I(rms)^2 x R. Resistance per phase at 20 C, data-sheet values.
R17, R14 = 2.3, 6.8                      # ohm: NEMA 17 40 mm 1.5 A, NEMA 14 34 mm 0.8 A
RUN17, RUN14 = 0.85, 0.56                # A rms, from firmware-embosser/emboss_machine.c
OLD17 = 1.05                             # what the three big motors ran at before December 26, 2026
COPPER = 0.0039                          # resistance rise per K
SIGMA = 5.67e-8

# Bare outside area of each lump, m2, from the 3D model (faces against other parts left out)
A17 = (4 * 42.3 * 40 + 42.3 ** 2) * 1e-6
A14 = (4 * 35.2 * 34 + 35.2 ** 2) * 1e-6
A_PLATE = 0.0070
A_BODY = 0.040
SINK = 0.007                             # a 40 x 40 x 11 mm stick-on heat sink, useful extra area

NAMES = ["left wheel motor", "right wheel motor", "press motor", "motor plate",
         "carriage body, average", "carriage motor", "paper-feed motor", "air inside"]
A, B, P, PLATE, BODY, X, F, AIR = range(8)
AREA = np.array([A14, A14, A17, A_PLATE, A_BODY, A17, A17])
MASS_CP = np.array([.18 * 460, .18 * 460, .28 * 460, .085 * 900, .45 * 1300, .28 * 460, .28 * 460, 60.])


def u(lo, hi):
    return rng.uniform(lo, hi, N)


def draw():
    d = {}
    d["r"] = u(.95, 1.10)                # resistance of a real motor against its data sheet
    d["iron"] = u(.3, 2.0)               # W, iron loss and current ripple in each moving motor
    d["emis"] = u(.3, .7)                # bare laminations and end caps
    d["emis_plate"] = u(.75, .9)         # dark anodized; bare metal would be near 0.1
    d["still"] = u(5.5, 8.5)             # W/m2K, still air plus the carriage's own movement
    d["jet"] = u(11, 24)                 # W/m2K, both fans on, averaged over the carriage's travel
    d["low"] = u(7, 13)                  # W/m2K, fans on, at the two motors out of the jets
    d["flow"] = u(20, 38) / 3600 * 1.19 * 1006   # W/K, both fans through guards and slots
    d["walls"] = u(1.2, 2.6)             # W/K, walls and slots with no fan
    d["c17"] = u(1.5, 3.5)               # W/K, motor face to the plate
    d["c14"] = u(.6, 1.6)
    d["body"] = u(.05, .15)              # W/K, plate into the plastic behind it
    d["mount"] = u(.01, .03)             # W/K, carriage or feed motor into its plastic mount
    return d


def powers(d, T, i17=RUN17, i14=RUN14, ix=None, moving=1.0, feed_run=.11, hold=.5):
    """W made in each lump. A motor still for 0.4 s drops to its holding current."""
    ix = i17 if ix is None else ix
    hot = 1 + COPPER * (T - 20)
    q = np.zeros_like(T)
    f = moving + (1 - moving) * hold ** 2
    for k, i, r in ((A, i14, R14), (B, i14, R14), (P, i17, R17), (X, ix, R17)):
        q[k] = 2 * i * i * r * d["r"] * hot[k] * f + d["iron"] * moving
    g = feed_run * moving + (1 - feed_run * moving) * hold ** 2
    q[F] = 2 * i17 ** 2 * R17 * d["r"] * hot[F] * g + d["iron"] * .02 * moving
    return q


def flows(d, T, room, fans, sink=SINK):
    """W leaving each lump, split by how it goes. sink is extra area on the carriage motor, m2."""
    area = AREA.copy()
    area[X] += sink
    air = T[AIR]
    share = fans / 2
    h = d["still"] + (d["jet"] - d["still"]) * share
    low = d["still"] + (np.maximum(d["low"], d["still"]) - d["still"]) * share
    hc = np.array([h, h, h, h, h * .7, low, low])
    eps = np.array([d["emis"]] * 3 + [d["emis_plate"], np.full(N, .9), d["emis"], d["emis"]])
    K, Ka = T[:7] + 273.15, air + 273.15
    conv = hc * area[:, None] * (T[:7] - air)
    rad = eps * SIGMA * area[:, None] * (K ** 4 - Ka ** 4)
    link = {(A, PLATE): d["c14"], (B, PLATE): d["c14"], (P, PLATE): d["c17"], (PLATE, BODY): d["body"]}
    out = np.zeros_like(T)
    out[:7] = conv + rad
    for (i, j), g in link.items():
        w = g * (T[i] - T[j])
        out[i] += w
        out[j] -= w
    mount = d["mount"] * (T[[X, F]] - air)
    out[X] += mount[0]
    out[F] += mount[1]
    leave = (d["walls"] + d["flow"] * share) * (air - room)
    out[AIR] = leave - (conv + rad).sum(0) - mount.sum(0)
    return out, conv, rad, mount, d["body"] * (T[PLATE] - T[BODY])


def run(d, room=22., fans=2, minutes=None, T=None, record=None, sink=SINK, **kw):
    """Step through time. With no time given, go on until nothing changes (4 hours)."""
    T = np.full((8, N), float(room)) if T is None else T.copy()
    dt, total, log = 4.0, 60 * (minutes or 240), []
    for n in range(int(total / dt)):
        q = powers(d, T, **kw)
        T += dt * (q - flows(d, T, room, fans, sink)[0]) / MASS_CP[:, None]
        if record and n % int(record * 60 / dt) == 0:
            log.append(((n + 1) * dt / 60, T.copy()))
    return (T, log) if record else T


def band(x):
    lo, mid, hi = np.percentile(x, [5, 50, 95])
    return f"{mid:5.0f} ({lo:.0f} to {hi:.0f})"


if __name__ == "__main__":
    d = draw()
    old = dict(i17=OLD17, sink=0.)       # before the lower current and the heat sink
    cases = [
        ("Printing nonstop, both fans, 22 C room", {}),
        ("Same, 30 C room", dict(room=30.)),
        ("One fan stopped, 22 C", dict(fans=1)),
        ("Both fans stopped, 22 C, heat switches missing", dict(fans=0)),
        ("Still, first minute's holding current for ever, no fans, 22 C", dict(fans=0, moving=0.)),
        ("Heat sink fallen off, both fans, 22 C", dict(sink=0.)),
        ("Set wrong: full 1.5 / 0.8 A, both fans, 22 C", dict(i17=1.5, i14=.8)),
        ("Before the change, both fans, 22 C", old),
        ("Before, 30 C room", dict(old, room=30.)),
        ("Before, one fan stopped, 22 C", dict(old, fans=1)),
        ("Before, both fans stopped, 22 C", dict(old, fans=0)),
    ]
    for name, kw in cases:
        T = run(d, **kw)
        k = {a: b for a, b in kw.items() if a not in ("room", "fans", "sink")}
        q = powers(d, T, **k)
        out, conv, rad, mount, body = flows(d, T, kw.get("room", 22.), kw.get("fans", 2), kw.get("sink", SINK))
        print(f"\n== {name}\n   heat made {band(q.sum(0))} W: on the carriage {band(q[[A, B, P]].sum(0))} W, "
              f"carriage motor {band(q[X])} W, feed motor {np.median(q[F]):.1f} W")
        for i in (A, P, PLATE, X, F, AIR):
            print(f"   {NAMES[i]:24s} {band(T[i])} C")
        c = [A, B, P, PLATE]
        gone = conv[c].sum(0) + rad[c].sum(0) + body
        print(f"   carriage heat leaves by moving air {100*np.median(conv[c].sum(0)/gone):.0f} %, radiation "
              f"{100*np.median(rad[c].sum(0)/gone):.0f} %, into the plastic body {100*np.median(body/gone):.0f} %"
              f" ({np.median(body):.1f} W)")
        print(f"   chance in these ranges: plate over 60 C {100*(T[PLATE]>60).mean():.0f} %, "
              f"carriage motor over 70 C {100*(T[X]>70).mean():.0f} %")
    print("\n== Warming up from 22 C, printing nonstop: middle value of the plate, C")
    for fans in (2, 0):
        _, log = run(d, fans=fans, minutes=121, record=10)
        print(f"   {fans} fans: " + ", ".join(f"{t:.0f} min {np.median(x[PLATE]):.0f}" for t, x in log))
    print("\n== Both fans stop after a long print: when the plate passes 60 C, and the carriage motor then")
    for name, kw in (("now", {}), ("before the change", old)):
        _, log = run(d, fans=0, T=run(d, **kw), minutes=90, record=1, **kw)
        path, xs = (np.array([x[i] for _, x in log]) for i in (PLATE, X))
        t = np.argmax(path > 60, 0)
        print(f"   {name}: after {band(t)} min, carriage motor {band(xs[t, np.arange(N)])} C")
    # Easel over the motors, 0.9 mm gap, 4 mm of PETG, room air above
    for name, kw in (("both fans", {}), ("no fans", dict(fans=0))):
        T = run(d, **kw)
        for what, f in (("while the carriage moves", .2), ("carriage parked under one spot", 1.)):
            gap, up = 29 * f, 1 / (.004 / .2 + 1 / 8)
            back = 8 * (1 - f)
            e = (gap * T[A] + back * T[AIR] + up * 22) / (gap + back + up)
            print(f"   easel underside, {name}, {what}: {band(e)} C")

    # Paper-feed motor: a 10 mm line in 0.1 s, 20 to 80 teeth, 31.75 mm of paper per motor turn.
    # Turning mass in kg m2 from the 3D model's weights. What the paper pulls with is a guess.
    print("\n== Torque the paper-feed motor has, against what it needs")
    load = .5 * (.159 * .0039 ** 2 + .044 * .0255 ** 2 + 2 * .0134 * .0202 ** 2)
    turn = 5.4e-6 + 1e-7 + load / 16
    lever = 31.75e-3 / (2 * np.pi)
    for pull, paper in ((3, .05), (10, .15)):
        need = (turn + paper * lever ** 2) * 785 + pull * lever / .85
        print(f"   {pull} N pull and {paper * 1000:.0f} g of moving paper: {.45 * RUN17 / 1.5 / need:.1f} times"
              f" (before: {.45 * OLD17 / 1.5 / need:.1f})")
