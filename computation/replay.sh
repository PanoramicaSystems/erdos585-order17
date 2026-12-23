#!/usr/bin/env bash
# All generated files are placed in a fresh directory beneath the caller's cwd.
set -euo pipefail
umask 077
ulimit -c 0
export LC_ALL=C
export OMP_NUM_THREADS=${OMP_NUM_THREADS:-4}
here=$(cd -- "$(dirname -- "$0")" && pwd -P)
mode=${1:-quick}
case "$mode" in
  quick|full) ;;
  *) echo 'Usage: bash replay.sh [quick|full]' >&2; exit 2 ;;
esac
(cd "$here" && sha256sum --quiet -c SHA256SUMS)
exp="$here/expected"
work=$(mktemp -d "$PWD/cycles17.XXXXXXXX")
cd -- "$work"
echo "Work directory: $work"
echo "OpenMP threads: $OMP_NUM_THREADS"
for unit in ladder check controls census; do
  g++ -std=c++17 -O3 -march=native -fopenmp "$here/$unit.cpp" -o "$unit"
done
python3 -IB "$here/cutoffs.py"
./controls | tee controls.txt
cmp "$exp/controls.txt" controls.txt
if [[ $mode == full ]]; then
  ./ladder 2 16 | tee search.txt
  cmp "$exp/search.txt" search.txt
  ./check 2 16 | tee audit.txt
  cmp "$exp/audit.txt" audit.txt
  ./census . > census.txt
  awk '{print $1,$2,$3}' audit.txt | cmp - census.txt
else
  ./ladder 2 9 > search.txt
  awk '$1<=9' "$exp/search.txt" | cmp - search.txt
  cp "$here"/input/L1{4,5,6}.g6 .
  ./check 2 9 > audit.txt
  ./check 15 16 >> audit.txt
  awk '$1<=9 || $1>=15' "$exp/audit.txt" | cmp - audit.txt
fi
mkdir input
cp L1{4,5,6}.g6 "$here/input/L17.g6" input/
python3 -IB "$here/lower.py" > lower.txt
cmp "$exp/lower.txt" lower.txt
python3 -IB "$here/secondary.py" | tee secondary.txt
# Either order of the two final representatives is valid.
sort secondary.txt | cmp - <(sort "$exp/secondary.txt")
if [[ $mode == full ]]; then
  python3 -IB "$here/damage.py" ./check final
  echo 'PASS complete replay. The maximum at order 17 is 58.'
else
  python3 -IB "$here/damage.py" ./check
  echo 'PASS partial replay. Coverage for orders 10 through 14 was skipped.'
fi
