#!/usr/bin/env bash
# Headless demo for Fields2Cover (RAL 2023): unit tests (C++ ctest + Python
# pytest), all C++ and Python tutorials, then the paper's three simulation
# experiments (docker/experiments/paper_experiments.py).
# Results (PNG/CSV/summary) go to /results (mount a host dir to keep them).
# Env: F2C_QUICK=1 -> reduced experiment set; SKIP_TESTS=1 -> skip unit tests.
set -u
SRC=/workspace/fields2cover
BUILD=$SRC/build
OUT=${OUT:-/results}
JOBS=${JOBS:-3}
mkdir -p "$OUT"
status=0

if [ "${SKIP_TESTS:-0}" != "1" ]; then
  echo "[demo] ===== C++ unit tests (ctest -j$JOBS) ====="
  (cd "$BUILD" && ctest -j"$JOBS" --test-dir tests --output-on-failure 2>&1 | tail -25) | tee "$OUT/ctest.txt"
  grep -q "100% tests passed" "$OUT/ctest.txt" || { echo "[demo] ctest: failures"; status=1; }

  echo "[demo] ===== Python unit tests (pytest) ====="
  (cd "$SRC/tests/python" && python3 -m pytest -q -p no:cacheprovider . 2>&1 | tail -8) | tee "$OUT/pytest.txt"
  grep -Eq "[0-9]+ passed" "$OUT/pytest.txt" && ! grep -Eq "[0-9]+ failed|error" "$OUT/pytest.txt" \
    || { echo "[demo] pytest: failures"; status=1; }
fi

echo "[demo] ===== C++ tutorials ====="
mkdir -p "$OUT/tutorials_cpp" && cd "$OUT/tutorials_cpp"
for t in "$BUILD"/tutorials/quick_start "$BUILD"/tutorials/[1-8]_*; do
  [ -x "$t" ] || continue
  # gnuplot warnings make logs huge: keep only the tail
  timeout 600 "$t" </dev/null 2>&1 | tail -c 20000 > "$(basename "$t").log"
  if [ "${PIPESTATUS[0]}" -eq 0 ]; then echo "[demo]   $(basename "$t"): OK";
  else echo "[demo]   $(basename "$t"): FAIL"; tail -5 "$(basename "$t").log"; status=1; fi
done
echo "[demo]   $(ls *.png 2>/dev/null | wc -l) C++ tutorial figures"

echo "[demo] ===== Python tutorials ====="
mkdir -p "$OUT/tutorials_py" && cd "$OUT/tutorials_py"
for t in "$SRC"/tutorials/python/*.py; do
  timeout 600 python3 "$t" </dev/null 2>&1 | tail -c 20000 > "$(basename "$t").log"
  if [ "${PIPESTATUS[0]}" -eq 0 ]; then echo "[demo]   $(basename "$t"): OK";
  else echo "[demo]   $(basename "$t"): FAIL"; tail -5 "$(basename "$t").log"; status=1; fi
done
echo "[demo]   $(ls *.png 2>/dev/null | wc -l) Python tutorial figures"

echo "[demo] ===== Paper experiments (RAL 2023, Sec. III-A) ====="
cd "$OUT"
python3 /workspace/fields2cover/docker/experiments/paper_experiments.py "$OUT/paper" 2> "$OUT/paper_stderr.log" || { status=1; tail -20 "$OUT/paper_stderr.log"; }
[ -f "$OUT/paper/summary.txt" ] || status=1

echo "[demo] host load: $(cat /proc/loadavg)"
if [ $status -eq 0 ]; then echo "[demo] RESULT: PASS"; else echo "[demo] RESULT: FAIL"; fi
exit $status
