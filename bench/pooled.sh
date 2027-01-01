#!/bin/bash
# Rebuild the published aggregate from both original, unmodified captures.
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")/.."
first=docs/benchmark/raw.csv
second=docs/benchmark-repeat/raw.csv
# Validate each session independently before offsetting its run numbers.
for input in "$first" "$second"; do ./bench/report.sh "$input" >/dev/null; done
awk -F, -v first="$first" '
    BEGIN { OFS="," }
    FNR==1 { if (NR==1) print; next }
    FILENAME==first { if ($2+0>total) total=$2+0; print; next }
    { $2+=total; print }
' "$first" "$second" | ./bench/report.sh /dev/stdin | sed \
    -e '1s/$/ · Both sessions/' \
    -e '3c\
[Method](../../bench/README.md) · [First session](results.md) · [Second session](../benchmark-repeat/results.md)\
\
Runs 1–24 come from the first session and runs 25–72 from the second. All timed frames contribute to the percentiles.'
