"""What happens to dot height if the embosser's custom metal parts are 3D printed.

Companion to head_analysis.py and "Printed Parts Proposal.md". Units: N, mm, MPa.

    pip install gmsh scikit-fem numpy scipy
    python3 printed_parts_check.py

Two parts are solved as flat plates (2D plane stress): the rocker arm and the side plate.
The rest are beam formulas. Everything here is calculated. Nothing has been built, and none of
it covers heat, creep, impact, screws pulling out, or weak layer bonds.
"""
import logging
import math

import gmsh
import numpy as np
from skfem import (Basis, BilinearForm, ElementTriDG, ElementTriP1, ElementTriP2, ElementVector,
                   FacetBasis, LinearForm, MeshTri, condense, solve)
from skfem.helpers import sym_grad
from skfem.models.elasticity import linear_elasticity

logging.disable(logging.CRITICAL)

ALUMINIUM = dict(E=68900.0, nu=0.33)
# Bambu PETG HF data sheet: 1810 MPa flat on the bed, 1540 MPa between layers, 34 MPa strength.
PETG = dict(E=1810.0, nu=0.35)
# Bambu PLA Basic data sheet V2.0: 2680 MPa flat on the bed, 39 MPa strength, softens at 54 to 57 C.
PLA = dict(E=2680.0, nu=0.35)
STEEL_E = 200000.0

DOT_N = 30.0          # assumed force for one dot, as everywhere else in the project
WHEEL_N = 3 * DOT_N   # one full column
CELL_N = 2 * WHEEL_N  # one full cell
REACH, TIP, PAD = 32.0, 45.25, 7.0  # rocker arm: pivot to wheel, pivot to press, pad below pivot
DOT_HEIGHT = 0.48


def _mesh(outline, extra, holes, slots, size):
    gmsh.initialize()
    gmsh.option.setNumber("General.Terminal", 0)
    occ = gmsh.model.occ

    def face(points):
        p = [occ.addPoint(x, y, 0) for x, y in points]
        lines = [occ.addLine(p[i], p[(i + 1) % len(p)]) for i in range(len(p))]
        return (2, occ.addPlaneSurface([occ.addCurveLoop(lines)]))

    body = [face(outline)]
    add = [face(s) if isinstance(s, list) else (2, occ.addDisk(s[0], s[1], 0, s[2], s[2])) for s in extra]
    if add:
        body, _ = occ.fuse(body, add)
    cut = [(2, occ.addDisk(x, y, 0, r, r)) for x, y, r in holes]
    cut += [(2, occ.addRectangle(x, y, 0, w, h)) for x, y, w, h in slots]
    occ.cut(body, cut)
    occ.synchronize()
    gmsh.option.setNumber("Mesh.MeshSizeMax", size)
    gmsh.option.setNumber("Mesh.MeshSizeFromCurvature", 40)
    gmsh.model.mesh.generate(2)
    tags, xyz, _ = gmsh.model.mesh.getNodes()
    xyz = xyz.reshape(-1, 3)[:, :2]
    tri = gmsh.model.mesh.getElements(2)[2][0].reshape(-1, 3).astype(int)
    gmsh.finalize()
    index = {int(t): i for i, t in enumerate(tags)}
    tri = np.vectorize(index.get)(tri)
    used = np.unique(tri)
    renumber = -np.ones(len(xyz), int)
    renumber[used] = np.arange(len(used))
    return MeshTri(np.ascontiguousarray(xyz[used].T), np.ascontiguousarray(renumber[tri].T))


def _setup(mesh, E, nu, thick):
    lam, mu = E * nu / (1 - nu**2), E / (2 * (1 + nu))
    basis = Basis(mesh, ElementVector(ElementTriP2()))
    return lam, mu, basis, linear_elasticity(lam, mu).assemble(basis) * thick


def _hole_push(mesh, x0, y0, r, force):
    """A pin pushing on half of a hole's edge. Positive force is up."""
    facets = mesh.facets_satisfying(
        lambda x: abs(np.hypot(x[0] - x0, x[1] - y0) - r) < 0.05, boundaries_only=True)
    basis = FacetBasis(mesh, ElementVector(ElementTriP2()), facets=facets)
    peak, side = abs(force) / (math.pi * r / 2), math.copysign(1, force)

    @LinearForm
    def push(v, w):
        d = np.hypot(w.x[0] - x0, w.x[1] - y0)
        nx, ny = (w.x[0] - x0) / d, (w.x[1] - y0) / d
        return np.where(side * ny > 0, abs(ny), 0) * peak * (nx * v[0] + ny * v[1])

    return push.assemble(basis)


def rocker_arm(E, nu, thick, load, deep=False):
    """Returns (how far the wheel drops, highest stress away from the contact point)."""
    outline = [(-TIP - 5, -PAD), (-REACH + 6, -PAD), (-3, -7.6), (12, -6.5), (15.5, -3), (15.5, 3),
               (6, 6.6), (-3, 7.5), (-14, 6.4), (-REACH, 7.1), (-TIP - 1, 1.5), (-TIP - 5, -2)]
    extra = [(0, 0, 7.6), (-REACH, 0, 7.1)]
    if deep:  # 12 mm more plastic below, curved to go round the 24 mm press bearing under the arm's tip
        extra.append([(-39.5, -6), (-38, -7.5), (-35, -9.8), (-33, -12.2), (-31.3, -15.5), (-30.5, -19),
                      (-8, -19), (4, -7)])
    mesh = _mesh(outline, extra, [(0, 0, 6), (-REACH, 0, 5.5), (-11.2, 0, 1.6), (11.75, -1, 1.6)], [], 0.5)
    lam, mu, basis, K = _setup(mesh, E, nu, thick)
    f = _hole_push(mesh, -REACH, 0, 5.5, -load)

    pivot = FacetBasis(mesh, ElementVector(ElementTriP2()), facets=mesh.facets_satisfying(
        lambda x: abs(np.hypot(x[0], x[1]) - 6) < 0.03, boundaries_only=True))

    @BilinearForm
    def bearing(u, v, w):  # holds the pivot hole round, but lets it turn
        d = np.hypot(w.x[0], w.x[1])
        nx, ny = w.x[0] / d, w.x[1] / d
        return 1e6 * (u[0] * nx + u[1] * ny) * (v[0] * nx + v[1] * ny)

    pad = basis.get_dofs(lambda x: (abs(x[1] + PAD) < 1e-6) & (abs(x[0] + TIP) < 0.75)).all("u^2")
    u = solve(*condense(K + bearing.assemble(pivot), f, D=pad))
    ring = np.abs(np.hypot(mesh.p[0] + REACH, mesh.p[1]) - 5.5) < 0.03
    drop = -u[basis.nodal_dofs][1][ring].mean()

    points = Basis(mesh, ElementTriDG(ElementTriP1()), intorder=4)
    e = sym_grad(Basis(mesh, ElementVector(ElementTriP2()), quadrature=points.quadrature).interpolate(u))
    tr = e[0, 0] + e[1, 1]
    sx, sy, sxy = lam * tr + 2 * mu * e[0, 0], lam * tr + 2 * mu * e[1, 1], 2 * mu * e[0, 1]
    mises = np.sqrt(sx**2 - sx * sy + sy**2 + 3 * sxy**2)
    xq = points.global_coordinates().value
    return drop, float(np.where(np.hypot(xq[0] + TIP, xq[1] + PAD) > 2, mises, 0).max())


def side_plate_stretch(E, nu, thick, load):
    """How far the upper beam's bolts rise when the press pushes the two beams apart."""
    outline = [(-98, 0), (102, 0), (102, 162), (92, 170), (16, 174), (-22, 174), (-38, 113), (-98, 108)]
    holes = [(0, 10, 2.65), (0, 30, 2.65), (-5, 163, 2.15), (5, 163, 2.15), (-48, 83.9, 11),
             (-60, 39.5, 11.15), (-85, 92, 2.65), (90, 128, 2.65)]
    mesh = _mesh(outline, [], holes, [(-2.7, 117, 5.4, 8), (-2.7, 137, 5.4, 8)], 3)
    _, _, basis, K = _setup(mesh, E, nu, thick)
    f = _hole_push(mesh, -5, 163, 2.15, load / 2) + _hole_push(mesh, 5, 163, 2.15, load / 2)

    def low_bolts(x):
        a = (abs(np.hypot(x[0], x[1] - 10) - 2.65) < 0.05) & (x[1] < 10)
        b = (abs(np.hypot(x[0], x[1] - 30) - 2.65) < 0.05) & (x[1] < 30)
        return a | b

    u = solve(*condense(K, f, D=basis.get_dofs(low_bolts).all()))
    x = mesh.p
    ring = (np.hypot(x[0] - 5, x[1] - 163) < 2.2) | (np.hypot(x[0] + 5, x[1] - 163) < 2.2)
    return u[basis.nodal_dofs][1][ring].mean()


def second_moment(width, height):
    return width * height**3 / 12


def jack_tilt(E, thick, load):
    """The jack block pushes 14 mm out from the plate's middle, so it tips the 22 mm of plate above the beam."""
    return load * 14 * 22 / (E * second_moment(100, thick)) * 14


def front_cheek(E, thick):
    """The pivot pin sticks out of the front cheek and tilts it. Returned as a drop at the wheel."""
    pivot = WHEEL_N * (1 - REACH / TIP)
    tilt = pivot * 20 * 34 / (E * second_moment(45, thick))
    return tilt * 20 * (TIP - REACH) / TIP


def base_overhang(E, thick):
    """Cheek and bearing loads just past the four rail screws."""
    load = CELL_N * REACH / TIP / 2 + CELL_N * (1 - REACH / TIP)
    return load * 10**3 / (3 * E * second_moment(64, thick))


def table_lip(E, thick):
    """A 50 N fingertip on 25 mm of a table edge that sticks out 7.5 mm."""
    return 50 * 7.5**3 / (3 * E * second_moment(25, thick))


def main():
    print("Check on the method: aluminium arm, 90 N on one plate, as in the 3D model's saved test")
    drop, stress = rocker_arm(**ALUMINIUM, thick=4, load=90)
    print(f"  peak {stress:.1f} MPa here, 27.4 MPa in the model's test. Wheel drops {drop:.4f} mm\n")

    print("Rocker arm, a full column shared by its two plates")
    arms = {}
    for name, material, thick, deep in (
            ("aluminium, 4 mm", ALUMINIUM, 4, False), ("PETG, same shape", PETG, 4, False),
            ("PLA, same shape", PLA, 4, False), ("PETG, 4 mm, deeper", PETG, 4, True), ("PLA, 4 mm, deeper", PLA, 4, True)):
        arms[name] = rocker_arm(**material, thick=thick, load=WHEEL_N / 2, deep=deep)
        print(f"  {name:30s} wheel drops {arms[name][0]:.3f} mm, peak {arms[name][1]:.1f} MPa")

    # With the carriage in the middle of the page, each side plate takes half.
    half = CELL_N / 2
    print("\nSide plate, carriage in the middle of the page (stretch, then tipping of the jack block)")
    sides = {}
    for name, material, thick in (("aluminium, 8 mm", ALUMINIUM, 8), ("PETG, 8 mm", PETG, 8), ("PETG, 12 mm", PETG, 12)):
        a, b = side_plate_stretch(**material, thick=thick, load=half), jack_tilt(material["E"], thick, half)
        sides[name] = a + b
        print(f"  {name:30s} {a:.3f} + {b:.3f} = {a + b:.3f} mm")

    beams = 0.12  # two 2040 beams, from head_analysis.py
    print("\nHeight a full cell could lose in the middle of the page, before any shimming")
    al, pl = ALUMINIUM["E"], PETG["E"]
    for name, arm, side, cheek, base in (
            ("machined metal", arms["aluminium, 4 mm"][0], sides["aluminium, 8 mm"], front_cheek(al, 6), base_overhang(al, 7)),
            ("same shapes, printed", arms["PETG, same shape"][0], sides["PETG, 8 mm"], front_cheek(pl, 6), base_overhang(pl, 7)),
            ("redrawn, PETG arms", arms["PETG, 4 mm, deeper"][0], sides["PETG, 12 mm"], front_cheek(pl, 12), base_overhang(pl, 7)),
            ("redrawn, PLA arms", arms["PLA, 4 mm, deeper"][0], sides["PETG, 12 mm"], front_cheek(pl, 12), base_overhang(pl, 7)),
            ("redrawn, metal arms", arms["aluminium, 4 mm"][0], sides["PETG, 12 mm"], front_cheek(pl, 12), base_overhang(pl, 7))):
        total = beams + arm + side + cheek + base
        print(f"  {name:22s} beams {beams:.2f}  arms {arm:.3f}  sides {side:.3f}  cheek {cheek:.3f}  base {base:.3f}"
              f"  total {total:.2f} mm, {100 * total / DOT_HEIGHT:.0f}% of a dot")

    print("\nPress shaft, 127 N in the middle of a 38 mm span")
    load, span = 2 * WHEEL_N * REACH / TIP, 38.4
    for name, E, d in (("8 mm steel rod", STEEL_E, 8), ("12 mm shaft, all PETG", 1540.0, 12)):
        print(f"  {name:30s} bends {load * span**3 / (48 * E * math.pi * d**4 / 64):.3f} mm")
    for name, bore, od in (("6801", 12, 21), ("6802", 15, 24), ("6803", 17, 26)):
        print(f"  printed cam inside a {name} bearing: thinnest wall round the rod {bore / 2 - 4 - 1.79:.2f} mm,"
              f" shaft sits {(od - 21) / 2:.1f} mm lower")

    print("\nTable edge over the moving arms, 0.9 to 1.0 mm above them, pressed by a fingertip")
    for name, E, thick in (("aluminium, 1.3 mm", al, 1.3), ("PETG, 1.3 mm", pl, 1.3), ("stainless ruler, 1.0 mm", 193000.0, 1.0)):
        print(f"  {name:30s} bends {table_lip(E, thick):.2f} mm")


if __name__ == "__main__":
    main()
