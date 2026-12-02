#!/bin/bash
# батч-прогон: ea и pso на выборке кейсов, валидация через benchmark.py
set -u
ROOT=/home/timur/projects/ai_hack
BENCH=$ROOT/benchmarks
BIN=$ROOT/build/gcc14/rebalancer
OUT=/tmp/batch_results.csv
echo "case,method,score,unmet,km,valid" > "$OUT"

CASES=""
for seed in 11 22 33 34; do
  for level in easy medium hard; do
    CASES="$CASES ${level}_morning_s$seed"
  done
done

for case in $CASES; do
  for method in ea pso; do
    $BIN --case $BENCH/cases/$case.json --time-limit-ms 3000 --optimizer $method --out /tmp/sol_$method.json > /dev/null 2>&1
    metrics=$(python3 $BENCH/benchmark.py evaluate $BENCH/cases/$case.json /tmp/sol_$method.json 2>/dev/null | python3 -c "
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
