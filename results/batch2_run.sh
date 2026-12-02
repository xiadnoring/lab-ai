#!/bin/bash
# большой батч: ea vs pso на 24 кейсах (3 сложности x 4 времени суток x 2 сида), валидация benchmark.py
set -u
ROOT=/home/timur/projects/ai_hack
BENCH=$ROOT/benchmarks
BIN=$ROOT/build/gcc14/rebalancer
OUT=/tmp/batch2_results.csv
echo "case,method,score,unmet,km,valid" > "$OUT"

CASES=""
for level in easy medium hard; do
  for tod in daytime evening morning night; do
    for seed in 100 105; do
      CASES="$CASES ${level}_${tod}_s$seed"
    done
  done
done

for case in $CASES; do
  [ -f "$BENCH/cases/$case.json" ] || continue
  for method in ea pso; do
    timeout 15 $BIN --case $BENCH/cases/$case.json --time-limit-ms 3000 --optimizer $method --out /tmp/sol2_$method.json > /dev/null 2>&1
    metrics=$(python3 $BENCH/benchmark.py evaluate $BENCH/cases/$case.json /tmp/sol2_$method.json 2>/dev/null | python3 -c "
import json,sys
try:
    m=json.load(sys.stdin)
    print(f\"{m['score']:.2f},{m['unmet_target']},{m['distance_km']:.2f},ok\")
except Exception:
    print('0,0,0,FAIL')
")
    echo "$case,$method,$metrics" >> "$OUT"
  done
  echo "done: $case"
done
echo "results in $OUT"
