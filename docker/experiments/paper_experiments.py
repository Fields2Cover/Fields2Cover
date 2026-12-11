#!/usr/bin/env python3
"""Re-run the three simulation experiments of the Fields2Cover RAL 2023 paper
(Sec. III-A) with the Python bindings of the checked-out library.

The paper uses 38 convex fields of Nilsson's benchmark (Nilsson & Zhou,
Biosyst. Eng. 2020), which are NOT distributed with the repository (journal
supplementary material). We therefore use 38 synthetic convex fields
(rectangles of several aspect ratios, circle, ellipses, regular polygons,
trapezoids, parallelograms, triangles and seeded random convex hulls),
re-scaled exactly as in the paper (100 m^2 for exp. 1, 1 ha for exp. 2).
Exp. 1 uses REC_A / CIR_B / SAL_B *analogues* (rectangle, circle, irregular
'salient' convex polygon).

Outputs (in OUT dir): exp1_table2.csv + exp1_*.png, exp2_fig3.csv +
exp2_fig3.png, exp3_fig4.csv + exp3_fig4.png, summary.txt.
"""
import csv
import math
import os
import random
import sys
import time

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import fields2cover as f2c

OUT = sys.argv[1] if len(sys.argv) > 1 else "/results"
QUICK = os.environ.get("F2C_QUICK", "0") == "1"
os.makedirs(OUT, exist_ok=True)
summary = []


def log(msg):
    print(msg, flush=True)
    summary.append(msg)


# ----------------------------------------------------------------- fields
def poly_area(pts):
    a = 0.0
    for (x1, y1), (x2, y2) in zip(pts, pts[1:] + pts[:1]):
        a += x1 * y2 - x2 * y1
    return 0.5 * a


def convex_hull(pts):
    pts = sorted(set(pts))
    def cross(o, a, b):
        return (a[0]-o[0])*(b[1]-o[1]) - (a[1]-o[1])*(b[0]-o[0])
    lo, up = [], []
    for p in pts:
        while len(lo) >= 2 and cross(lo[-2], lo[-1], p) <= 0:
            lo.pop()
        lo.append(p)
    for p in reversed(pts):
        while len(up) >= 2 and cross(up[-2], up[-1], p) <= 0:
            up.pop()
        up.append(p)
    return lo[:-1] + up[:-1]


def regular(n, rx=1.0, ry=1.0, rot=0.0):
    return [(rx*math.cos(rot + 2*math.pi*i/n), ry*math.sin(rot + 2*math.pi*i/n))
            for i in range(n)]


def rotate(pts, ang):
    c, s = math.cos(ang), math.sin(ang)
    return [(c*x - s*y, s*x + c*y) for x, y in pts]


def make_fields():
    F = {}
    for ar in (1, 1.5, 2, 3, 4):
        F["REC_%g" % ar] = [(0, 0), (ar, 0), (ar, 1), (0, 1)]
    F["REC_2_rot20"] = rotate(F["REC_2"], math.radians(20))
    F["REC_3_rot45"] = rotate(F["REC_3"], math.radians(45))
    F["CIR"] = regular(64)
    F["ELL_2"] = regular(64, 2, 1)
    F["ELL_3_rot30"] = rotate(regular(64, 3, 1), math.radians(30))
    for n in (3, 5, 6, 8):
        F["POLY_%d" % n] = regular(n, rot=0.3)
    F["TRI_right"] = [(0, 0), (2, 0), (0, 1)]
    F["TRI_obtuse"] = [(0, 0), (3, 0), (2.4, 1)]
    F["TRAP_A"] = [(0, 0), (3, 0), (2.2, 1), (0.6, 1)]
    F["TRAP_B"] = [(0, 0), (2, 0), (2, 1.5), (0, 0.8)]
    F["TRAP_C"] = [(0, 0), (4, 0), (3.5, 1.2), (0, 1)]
    F["PARA_A"] = [(0, 0), (2, 0), (2.8, 1), (0.8, 1)]
    F["PARA_B"] = [(0, 0), (3, 0), (4.5, 1.2), (1.5, 1.2)]
    F["KITE"] = [(0, 0), (1, -0.6), (3, 0), (1, 0.6)]
    F["SAL"] = [(0, 0), (2.2, -0.3), (3.0, 0.6), (2.6, 1.6), (0.7, 1.9), (-0.4, 1.0)]
    rng = random.Random(2023)
    i = 0
    while len(F) < 38:
        n = rng.randint(6, 14)
        sx, sy = rng.uniform(1, 4), 1.0
        pts = [(rng.uniform(0, sx), rng.uniform(0, sy)) for _ in range(n)]
        hull = convex_hull(pts)
        if len(hull) >= 4:
            F["RND_%02d" % i] = rotate(hull, rng.uniform(0, math.pi))
            i += 1
    return F


def to_cell(pts, area):
    if poly_area(pts) < 0:
        pts = pts[::-1]
    k = math.sqrt(area / abs(poly_area(pts)))
    vp = [f2c.Point(k*x, k*y) for x, y in pts] + [f2c.Point(k*pts[0][0], k*pts[0][1])]
    return f2c.Cell(f2c.LinearRing(f2c.VectorPoint(vp)))


def to_cells(pts, area):
    return f2c.Cells(to_cell(pts, area))


# ----------------------------------------------------------------- helpers
def objectives():
    return {"n_swaths": f2c.OBJ_NSwath(),
            "swath_length": f2c.OBJ_SwathLength(),
            "field_coverage": f2c.OBJ_FieldCoverage()}


def swath_stats(swaths, cell, width):
    n = swaths.size()
    tot = sum(swaths.at(i).length() for i in range(n))
    cov = f2c.OBJ_FieldCoverage().computeCost(cell, swaths) if n else 0.0
    return n, tot, cov


def l0(swaths):
    """Eq. (6): path length with in-place turns."""
    tot = 0.0
    for i in range(swaths.size()):
        s = swaths.at(i)
        tot += s.length()
        if i > 0:
            p, q = swaths.at(i-1).endPoint(), s.startPoint()
            tot += math.hypot(p.getX() - q.getX(), p.getY() - q.getY())
    return tot


def best_angle_deg(swaths):
    s = swaths.at(0)
    a, b = s.startPoint(), s.endPoint()
    return math.degrees(math.atan2(b.getY()-a.getY(), b.getX()-a.getX())) % 180


fields = make_fields()
log("[exp] %d synthetic convex fields; Fields2Cover python module: %s" % (len(fields), f2c.__file__))

# ================================================================== Exp. 1
log("\n=== Exp. 1 (Table II analogue): best swaths per objective, fields scaled to 100 m^2, op. width 3 m, no headland ===")
bf = f2c.SG_BruteForce()
rows = []
for name in ("REC_2", "CIR", "SAL"):
    cell = to_cell(fields[name], 100.0)
    for oname, obj in objectives().items():
        sw = bf.generateBestSwaths(obj, 3.0, cell)
        n, tot, cov = swath_stats(sw, cell, 3.0)
        ang = best_angle_deg(sw)
        rows.append([name, oname, n, n - 1, round(tot, 2), round(100*cov, 2), round(ang, 1)])
        log("  %-6s %-15s swaths=%3d turns=%3d sum_len=%7.2f m  coverage=%6.2f %%  angle=%5.1f deg"
            % (name, oname, n, n-1, tot, 100*cov, ang))
        f2c.Visualizer.figure()
        f2c.Visualizer.plot(f2c.Cells(cell))
        f2c.Visualizer.plot(sw)
        f2c.Visualizer.save(os.path.join(OUT, "exp1_%s_%s.png" % (name, oname)))
with open(os.path.join(OUT, "exp1_table2.csv"), "w", newline="") as fh:
    w = csv.writer(fh)
    w.writerow(["field", "objective", "n_swaths", "n_turns", "sum_swath_length_m", "coverage_pct", "angle_deg"])
    w.writerows(rows)

# ================================================================== Exp. 2
log("\n=== Exp. 2 (Fig. 3 analogue): 38 fields x 1 ha, headland 7.5 m, robot width 2.5 m, r_min 2.1 m ===")
robot = f2c.Robot(2.5, 2.5)
robot.setMinTurningRadius(2.1)
hg = f2c.HG_Const_gen()
pp = f2c.PP_PathPlanning()
curves = {"dubins": f2c.PP_DubinsCurves(), "reeds_shepp": f2c.PP_ReedsSheppCurves()}
patterns = {"boustrophedon": f2c.RP_Boustrophedon(), "snake": f2c.RP_Snake(), "spiral": f2c.RP_Spiral(6)}
rows2 = []
names = list(fields)[: (6 if QUICK else 38)]
t0 = time.time()
fails = 0
for name in names:
    cells = to_cells(fields[name], 1e4)
    no_hl = hg.generateHeadlands(cells, 3.0 * robot.getWidth())
    for oname, obj in objectives().items():
        sw = bf.generateBestSwaths(obj, robot.getCovWidth(), no_hl.getGeometry(0))
        for pname, pat in patterns.items():
            ssw = pat.genSortedSwaths(sw)
            L0 = l0(ssw)
            for cname, cur in curves.items():
                try:
                    LR = pp.planPath(robot, ssw, cur).length()
                except Exception as e:  # noqa
                    LR = float("nan"); fails += 1
                rows2.append([name, oname, pname, cname, ssw.size(), round(L0, 2), round(LR, 2)])
log("  %d coverage paths computed in %.1f s (%d failures)" % (len(rows2), time.time() - t0, fails))
with open(os.path.join(OUT, "exp2_fig3.csv"), "w", newline="") as fh:
    w = csv.writer(fh)
    w.writerow(["field", "objective", "pattern", "curve", "n_swaths", "L0_m", "LR_m"])
    w.writerows(rows2)

# summary: turn fraction and ordering of L0 by pattern
fr = [(r[6]-r[5])/r[6] for r in rows2 if r[6] == r[6] and r[6] > 0]
log("  turn share (LR-L0)/LR over all paths: min %.1f %%  median %.1f %%  max %.1f %%  (paper: 0.5 %% .. 50 %%)"
    % (100*min(fr), 100*sorted(fr)[len(fr)//2], 100*max(fr)))
for oname in objectives():
    agg = {}
    for p in patterns:
        for c in curves:
            sel = [r for r in rows2 if r[1] == oname and r[2] == p and r[3] == c and r[6] == r[6]]
            agg[(p, c)] = (sum(r[5] for r in sel)/len(sel), sum(r[6] for r in sel)/len(sel))
    log("  %-15s mean L0: bous %.0f  snake %.0f  spiral %.0f m | mean LR dubins: bous %.0f snake %.0f spiral %.0f | RS: bous %.0f snake %.0f spiral %.0f"
        % (oname, agg[("boustrophedon", "dubins")][0], agg[("snake", "dubins")][0], agg[("spiral", "dubins")][0],
           agg[("boustrophedon", "dubins")][1], agg[("snake", "dubins")][1], agg[("spiral", "dubins")][1],
           agg[("boustrophedon", "reeds_shepp")][1], agg[("snake", "reeds_shepp")][1], agg[("spiral", "reeds_shepp")][1]))
order_ok = 0; order_n = 0
for name in names:
    for oname in objectives():
        v = {r[2]: r[5] for r in rows2 if r[0] == name and r[1] == oname and r[3] == "dubins"}
        order_n += 1
        order_ok += (v["boustrophedon"] <= v["snake"] + 1e-6 and v["snake"] <= v["spiral"] + 1e-6)
log("  L0 ordering boustrophedon <= snake <= spiral holds in %d / %d field-objective cases (paper: always)" % (order_ok, order_n))

fig, axs = plt.subplots(3, 3, figsize=(11, 10), sharex=True, sharey=True)
for i, p in enumerate(patterns):
    for j, o in enumerate(objectives()):
        ax = axs[i][j]
        for c, col in (("dubins", "red"), ("reeds_shepp", "blue")):
            sel = [r for r in rows2 if r[1] == o and r[2] == p and r[3] == c]
            ax.scatter([r[5] for r in sel], [r[6] for r in sel], s=8, c=col, label=c)
        lim = [min(r[5] for r in rows2), max(r[6] for r in rows2 if r[6] == r[6])]
        ax.plot(lim, lim, "k-", lw=0.8)
        if i == 0: ax.set_title(o)
        if j == 0: ax.set_ylabel("%s\nL_R [m]" % p)
        if i == 2: ax.set_xlabel("L_0 [m]")
axs[0][0].legend()
fig.tight_layout(); fig.savefig(os.path.join(OUT, "exp2_fig3.png"), dpi=110)

# ================================================================== Exp. 3
areas_ha = [0.1, 0.25, 0.5, 1, 2] if QUICK else [0.1, 0.25, 0.5, 1, 2, 4]
tfields = ["REC_2", "CIR", "SAL", "TRAP_A"][: (2 if QUICK else 4)]
log("\n=== Exp. 3 (Fig. 4 analogue): computation time vs area; ConstHL(3w) + BruteForce + Boustrophedon + Dubins; fields %s ===" % tfields)
log("  host load at start: %s" % open("/proc/loadavg").read().strip())
rows3 = []
for name in tfields:
    for a in areas_ha:
        for oname, obj in objectives().items():
            t = time.perf_counter()
            cells = to_cells(fields[name], a * 1e4)
            no_hl = hg.generateHeadlands(cells, 3.0 * robot.getWidth())
            sw = bf.generateBestSwaths(obj, robot.getCovWidth(), no_hl.getGeometry(0))
            ssw = f2c.RP_Boustrophedon().genSortedSwaths(sw)
            path = pp.planPath(robot, ssw, curves["dubins"])
            dt = time.perf_counter() - t
            rows3.append([name, a, oname, round(dt, 4)])
for a in areas_ha:
    line = "  area %5.2f ha:" % a
    for oname in objectives():
        ts = [r[3] for r in rows3 if r[1] == a and r[2] == oname]
        line += "  %s %.3f s" % (oname, sum(ts)/len(ts))
    log(line)
log("  host load at end: %s" % open("/proc/loadavg").read().strip())
with open(os.path.join(OUT, "exp3_fig4.csv"), "w", newline="") as fh:
    w = csv.writer(fh)
    w.writerow(["field", "area_ha", "objective", "time_s"])
    w.writerows(rows3)

# Eq. (7) fit: Tc = C0*sqrt(A)/Rw + C1 for n_swaths and swath_length
for oname in ("n_swaths", "swath_length"):
    xs = [math.sqrt(r[1]*1e4)/2.5 for r in rows3 if r[2] == oname]
    ys = [r[3] for r in rows3 if r[2] == oname]
    n = len(xs); mx = sum(xs)/n; my = sum(ys)/n
    c0 = sum((x-mx)*(y-my) for x, y in zip(xs, ys)) / sum((x-mx)**2 for x in xs)
    c1 = my - c0*mx
    ss_res = sum((y-(c0*x+c1))**2 for x, y in zip(xs, ys)); ss_tot = sum((y-my)**2 for y in ys)
    log("  Eq.(7) fit %-13s: Tc = %.5f*sqrt(A)/Rw + %.4f  (R^2 = %.3f)" % (oname, c0, c1, 1-ss_res/ss_tot))

fig, ax = plt.subplots(figsize=(6, 4))
for oname, col in zip(objectives(), ("tab:green", "tab:orange", "tab:purple")):
    xs = [r[1] for r in rows3 if r[2] == oname]; ys = [r[3] for r in rows3 if r[2] == oname]
    ax.scatter(xs, ys, s=10, c=col, label=oname)
ax.set_xlabel("field area [ha]"); ax.set_ylabel("computation time [s]"); ax.legend()
fig.tight_layout(); fig.savefig(os.path.join(OUT, "exp3_fig4.png"), dpi=110)

t1 = [r[3] for r in rows3 if r[1] == 1 and r[2] == "field_coverage"]
t2 = [r[3] for r in rows3 if r[1] == 1 and r[2] != "field_coverage"]
log("  1 ha: field_coverage max %.2f s (paper < 3.5 s), n_swaths/swath_length max %.2f s (paper ~0.5 s)" % (max(t1), max(t2)))

with open(os.path.join(OUT, "summary.txt"), "w") as fh:
    fh.write("\n".join(summary) + "\n")
ok = len(rows) == 9 and fails == 0 and len(rows3) > 0
print("[exp] RESULT: %s" % ("PASS" if ok else "FAIL"), flush=True)
sys.exit(0 if ok else 1)
