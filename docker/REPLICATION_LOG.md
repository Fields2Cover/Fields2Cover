---
venue: RAL
year: 2023
repo: Fields2Cover__Fields2Cover
url: https://github.com/Fields2Cover/Fields2Cover
commit: 070ee81
paper: "Fields2Cover: An Open-Source Coverage Path Planning Library for Unmanned Agricultural Vehicles"
languages: C++, Python (SWIG bindings)
ros: none
upstream_docker: Dockerfile works (Python module not importable without PYTHONPATH)
replication_files: docker/Dockerfile.demo, docker/run_demo.sh, docker/experiments/paper_experiments.py
base_image: ghcr.io/osgeo/gdal:ubuntu-small-3.13.1 (via upstream Dockerfile)
gpu_required: "no"
data: bundled (data/ fields for tutorials) + synthetic (38 convex fields generated in the script; Nilsson's benchmark not redistributed)
demo: ctest + pytest, 9 C++ and 9 Python tutorials, then the paper's 3 simulation experiments (Table II, Fig. 3, Fig. 4 analogues) on 38 synthetic convex fields
run_command: docker build -t osrr/fields2cover__fields2cover:upstream . && docker build -f docker/Dockerfile.demo -t osrr/fields2cover__fields2cover:demo . && docker run --rm --cpus=3 -v $PWD/results:/results osrr/fields2cover__fields2cover:demo
result: success
result_detail: "gtest 347/347 passed, pytest 113 passed; 18/18 tutorials OK; 684 coverage paths (38 fields x 3 objectives x 3 patterns x 2 curves), L0 bous<=snake<=spiral in 114/114, turn share 1.2-27%; 1 ha in 1.05 s (coverage) / 0.42-0.48 s (n_swaths, swath_length) vs paper 3.5 s / 0.5 s"
fixes: PYTHONPATH=/usr/local/lib/python3.14/site-packages (upstream installs SWIG module outside python3's path); GNUTERM=dumb + stdin </dev/null so Visualizer::show() does not block headless; rebuild with tutorials; paper experiments re-implemented on synthetic fields
image_size: 3.13 GB
build_minutes: 11
work_minutes: 30
date: "2026-12-06"
---

## Summary

Fields2Cover is a C++17 coverage path planning library with Python bindings
(headland generation, brute-force swath-angle optimisation, boustrophedon,
snake, spiral and OR-tools route planning, Dubins and Reeds-Shepp turns). The
upstream `Dockerfile` (GDAL 3.13.1 / Ubuntu 26.04 base, OR-tools 9.9) builds
unchanged. A demo image on top of it runs the full C++ gtest suite (347
tests) and the Python test suite (113 tests), all 18 tutorials (C++ and
Python), and a script that re-runs the paper's three simulation experiments.
The paper used Nilsson's benchmark fields, which are not redistributed, so the
script uses 38 synthetic convex fields scaled the same way. The qualitative
results match the paper: brute-force swath-angle optimisation per objective;
boustrophedon < snake < spiral for in-place-turn length L0 in every case;
Reeds-Shepp paths shorter than Dubins; field coverage is the slowest objective;
time grows with the square root of the area for the n_swaths and swath_length
objectives. Measured times are below the paper's (1.05 s vs < 3.5 s for 1 ha
with field coverage).

## Repository

- HEAD `070ee81` (2026-10-27, "Adhere discretization setting (#257)"), a
  v2.x release, long after the paper (RAL Apr 2023; arXiv Oct 2022). The paper
  era was v1.1.0/v1.2.0 (2022-10-18). The module and class names used in the
  paper are unchanged in the current API (ConstHL, BruteForce + NSwath /
  SwathLength / FieldCoverage, Boustrophedon / Snake / Spiral, Dubins /
  ReedsShepp), so the experiments were run on HEAD. No paper-era worktree was
  needed. For reference, v1.2.1 was cloned to the scratch dir, and its tree
  holds no benchmark data or experiment scripts either.
- No experiment scripts or benchmark data are in the repo. `data/` holds only
  small test fields: test1.xml (GML), json/geojson, ee_field_130.wkt.
- Tests: `tests/cpp` (one gtest binary `unittests`, 347 tests in 72 suites) and
  `tests/python` (pytest). Tutorials: `tutorials/*.cpp` and
  `tutorials/python/*.py` (1-8 + quick_start).

## Steps

1. Read README, CMakeLists, the Dockerfile and tutorials, and the paper PDF. Sec. III-A has three
   simulation experiments:
   - Table II: optimal swaths for REC_A, CIR_B and SAL_B (100 m²) under 3 objectives.
   - Fig. 3: 38 convex Nilsson fields at 1 ha, 7.5 m headland, 3 objectives × 3
     route patterns × Dubins/Reeds-Shepp, comparing L_R with L0.
   - Fig. 4: computation time vs area, and the Eq. (7) fit.

   Nilsson & Zhou's (Biosyst. Eng. 2020) field set could not be found in any
   public repo (journal supplement only).
2. Built the upstream `Dockerfile` as is, with `--cpuset-cpus=0-2`. Its `make
   -j4` was thus confined to 3 cores. The build finished in about 10 min and
   produced `osrr/fields2cover__fields2cover:upstream`.
3. Added `docker/Dockerfile.demo`, layered on the upstream image, which
   reconfigures with `BUILD_TUTORIALS=ON` and runs `make -j3`. First build:
   `ModuleNotFoundError: No module named 'fields2cover'`. The cause: the SWIG
   module is installed to `/usr/local/lib/python3.14/site-packages`, which
   Ubuntu's python3 (dist-packages) does not search. Fix:
   `ENV PYTHONPATH=/usr/local/lib/python3.14/site-packages`.
4. First tutorial run: each `Visualizer::show()` hung for about 60 s. It
   starts gnuplot with an interactive terminal and there is no display. Fix:
   `GNUTERM=dumb` and stdin `</dev/null`, after which a Python tutorial takes
   about 1.6 s. The gnuplot "Reading from '-' inside a multiplot" warnings made
   the tutorial logs 30-80 MB, so only their tail is kept.
5. Wrote `docker/experiments/paper_experiments.py`, which runs on the Python
   bindings:
   - 38 synthetic convex fields: rectangles 1:1-4:1 (some rotated), a circle,
     ellipses, regular polygons, triangles, trapezoids, parallelograms, a kite,
     a "SAL" irregular hexagon, and seeded random convex hulls.
   - Exp. 1: REC/CIR/SAL at 100 m², operational width 3 m, no headland.
   - Exp. 2: 1 ha, ConstHL 7.5 m, robot width 2.5 m (AgBot), r_min 2.1 m,
     Spiral(6).
   - Exp. 3: 4 fields × {0.1, 0.25, 0.5, 1, 2, 4} ha, with Boustrophedon and
     Dubins.
   - L0 is computed with Eq. (6). First run failed on `Swaths.areaCovered`,
     which does not exist in the bindings; coverage is now computed with
     `OBJ_FieldCoverage().computeCost(cell, swaths)`.
   - Exp. 1 at 1 m width gave 7-14 swaths per field, so it was switched to
     3 m to get the few-swath regime of Table II.
6. Full demo run with `--cpus=3`: 5 min 54 s, `[demo] RESULT: PASS`. Host load
   average was about 10-11 throughout. The container used about 1 core during
   brute force: `par_unseq` does not seem to spread across threads here.

## Result

```
[demo] ===== C++ unit tests (ctest -j3) =====
1/1 Test #1: unittests ........................   Passed    1.67 sec   (347 gtest tests, all PASSED)
[demo] ===== Python unit tests (pytest) =====
113 passed in 6.77s
[demo]   quick_start / 1..8 C++ tutorials: OK (35 figures);  9 Python tutorials: OK (35 figures)

=== Exp. 1 (Table II analogue): fields scaled to 100 m^2, op. width 3 m, no headland ===
  REC_2  n_swaths        swaths=  2 turns=  1 sum_len=  28.28 m  coverage= 84.85 %  angle=  0.0 deg
  REC_2  swath_length    swaths=  2 turns=  1 sum_len=  28.28 m  coverage= 84.85 %  angle=  0.0 deg
  REC_2  field_coverage  swaths=  5 turns=  4 sum_len=  35.36 m  coverage=100.00 %  angle= 90.0 deg
  CIR    n_swaths        swaths=  4 turns=  3 sum_len=  35.10 m  coverage= 94.39 %  angle=  0.0 deg
  CIR    swath_length    swaths=  4 turns=  3 sum_len=  35.10 m  coverage= 94.39 %  angle=  0.0 deg
  CIR    field_coverage  swaths=  4 turns=  3 sum_len=  35.12 m  coverage= 94.44 %  angle= 25.0 deg
  SAL    n_swaths        swaths=  3 turns=  2 sum_len=  35.81 m  coverage= 95.37 %  angle=  0.0 deg
  SAL    swath_length    swaths=  4 turns=  3 sum_len=  31.32 m  coverage= 88.95 %  angle=108.0 deg
  SAL    field_coverage  swaths=  3 turns=  2 sum_len=  35.95 m  coverage= 96.89 %  angle=173.0 deg

=== Exp. 2 (Fig. 3 analogue): 38 fields x 1 ha, headland 7.5 m, robot width 2.5 m, r_min 2.1 m ===
  684 coverage paths computed in 229.6 s (0 failures)
  turn share (LR-L0)/LR over all paths: min 1.2 %  median 4.0 %  max 27.1 %  (paper: 0.5 % .. 50 %)
  n_swaths        mean L0: bous 2860  snake 2960  spiral 3048 m | mean LR dubins: bous 3066 snake 3061 spiral 3161 | RS: bous 2945 snake 3020 spiral 3112
  swath_length    mean L0: bous 2848  snake 2975  spiral 3073 m | mean LR dubins: bous 3102 snake 3091 spiral 3206 | RS: bous 2953 snake 3048 spiral 3151
  field_coverage  mean L0: bous 2913  snake 3069  spiral 3224 m | mean LR dubins: bous 3449 snake 3246 spiral 3453 | RS: bous 3141 snake 3210 spiral 3380
  L0 ordering boustrophedon <= snake <= spiral holds in 114 / 114 field-objective cases (paper: always)

=== Exp. 3 (Fig. 4 analogue): ConstHL(3w) + BruteForce + Boustrophedon + Dubins; fields REC_2, CIR, SAL, TRAP_A ===
  host load at start: 9.98 10.91 11.18
  area  0.10 ha:  n_swaths 0.082 s  swath_length 0.094 s  field_coverage 0.178 s
  area  0.25 ha:  n_swaths 0.168 s  swath_length 0.180 s  field_coverage 0.384 s
  area  0.50 ha:  n_swaths 0.252 s  swath_length 0.318 s  field_coverage 0.623 s
  area  1.00 ha:  n_swaths 0.477 s  swath_length 0.418 s  field_coverage 1.053 s
  area  2.00 ha:  n_swaths 0.636 s  swath_length 0.748 s  field_coverage 1.691 s
  area  4.00 ha:  n_swaths 1.065 s  swath_length 1.364 s  field_coverage 2.507 s
  Eq.(7) fit n_swaths     : Tc = 0.01446*sqrt(A)/Rw + -0.1257  (R^2 = 0.924)
  Eq.(7) fit swath_length : Tc = 0.01847*sqrt(A)/Rw + -0.2109  (R^2 = 0.903)
  1 ha: field_coverage max 1.27 s (paper < 3.5 s), n_swaths/swath_length max 0.80 s (paper ~0.5 s)
[exp] RESULT: PASS
[demo] host load: 9.71 10.69 11.09
[demo] RESULT: PASS
```

Comparison with the paper:

- **Table II:** as in the paper, minimising the number of swaths gives the
  fewest turns (REC: 1 turn). Field coverage gives more swaths or turns and
  angles aligned with an edge (REC: 5 swaths, 100 % coverage, perpendicular
  to the long side). Swath length can choose an angle that shortens the total
  length at the cost of coverage (SAL: 31.3 m vs 35.8 m, coverage 89 %). The
  exact numbers differ because the field shapes and operational width are
  not those of the paper.
- **Fig. 3** (`results/paper/exp2_fig3.png`, same 3×3 layout):
  - Boustrophedon has the shortest L0, then snake, then spiral, in all 114
    field/objective cases (the paper says the same).
  - Turns take 1.2-27 % of the path. The paper reports 0.5-50 % on its
    fields.
  - Boustrophedon suffers the most from r_min with Dubins (largest gap above
    the 1:1 line), and Reeds-Shepp is always below Dubins.
  - n_swaths shows the smallest turn overhead, matching the paper's remark on
    the first column.
  - Field coverage and swath length are not "equal" here: field coverage
    gives longer paths. That is likely due to the shapes.
- **Fig. 4 / Eq. (7):**
  - Field coverage is the most expensive objective, about 2.2× the others.
  - At 1 ha, field coverage took 1.05 s on average (max 1.27 s), within the
    paper's "< 3.5 s". The other two objectives took 0.42-0.48 s on average
    (max 0.80 s), vs the paper's about 0.5 s.
  - The sqrt(A)/Rw fit gives R² = 0.90-0.92.
  - Conditions: 3-CPU container limit (about 1 core actually used), host load
    about 10. The paper used an i7-7700HQ laptop and the 2022 code.

## How to reproduce

```bash
git clone -b osrr-replication https://github.com/OpenSourceRoboticsRepos/Fields2Cover__Fields2Cover.git
cd Fields2Cover__Fields2Cover
docker build --progress=plain -t osrr/fields2cover__fields2cover:upstream .
docker build --progress=plain -f docker/Dockerfile.demo -t osrr/fields2cover__fields2cover:demo .
mkdir -p results
docker run --rm --cpus=3 --name osrr_f2c -v "$PWD/results:/results" osrr/fields2cover__fields2cover:demo
# quick variant (6 fields in exp. 2, smaller areas in exp. 3, no unit tests):
docker run --rm --cpus=3 -e F2C_QUICK=1 -e SKIP_TESTS=1 -v "$PWD/results:/results" osrr/fields2cover__fields2cover:demo
```

Outputs are written to `results/`:

- `ctest.txt`, `pytest.txt`
- `tutorials_cpp/*.png`, `tutorials_py/*.png`
- `paper/summary.txt`
- `paper/exp1_table2.csv` and `exp1_*.png`
- `paper/exp2_fig3.csv` and `.png`
- `paper/exp3_fig4.csv` and `.png`

## Limitations / notes

- Nilsson's benchmark (38 of 54 convex fields, used in the paper) is not
  available in the repo or any public repository found. Synthetic convex
  fields of the same sizes were used, so the numbers are not directly
  comparable; the qualitative claims were checked. Fields2Benchmark (Zenodo
  14524735, 350 fields, mostly non-convex, later work) was not used.
- The experiments ran on the current v2.x code (commit 070ee81), not the
  2022 v1.x code. The API concepts are the same, but implementations have
  changed since. For example, FieldCoverage now uses buffered lines.
- The real-robot field experiment (AgBot 5.115T2, Fig. 5) cannot be
  replicated.
- Brute force uses `std::execution::par_unseq`, but during the runs the
  container stayed at about 100 % CPU (one core). Timings are therefore
  single-thread-ish and were taken with a host load average of about 10.
- The upstream image is Ubuntu 26.04 / Python 3.14 (`gdal:ubuntu-small-3.13.1`)
  with the OR-tools 9.9 Ubuntu 22.04 binary tarball. It builds and works
  today, but the floating GDAL base and the cross-distro tarball could rot.
- No GPU and no ROS needed. The ROS wrappers are separate repositories.
