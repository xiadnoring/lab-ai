#!/bin/bash
# solves every given case and validates the solution with the official evaluator
set -u
BIN=/home/timur/projects/ai_hack/build/gcc14/rebalancer
cd /home/timur/projects/ai_hack/benchmarks_v2 || exit 1
for f in "$@"; do
  id=$(basename "$f" .json)
  "$BIN" --case "$f" --time-limit-ms "${TIME_LIMIT_MS:-3000}" --out "/tmp/v2sol_$id.json" \
      > "/tmp/v2log_$id.log" 2>&1
  if [ ! -f "/tmp/v2sol_$id.json" ]; then
    echo "$id: SOLVER_ERROR: $(tail -1 /tmp/v2log_$id.log)"
    continue
  fi
  res=$(python3 benchmark.py evaluate "$f" "/tmp/v2sol_$id.json" 2>&1 | python3 /tmp/eval_one.py)
  echo "$id: $res"
done