#!/usr/bin/env bash
set -euo pipefail

# Change these defaults or pass all three cell counts on the command line.
nx=4
ny=4
nz=4
cell=()
if (( $# == 3 || $# == 6 )); then
    nx=$1; ny=$2; nz=$3
    if (( $# == 6 )); then cell=("$4" "$5" "$6"); fi
elif (( $# != 0 )); then
    echo "Usage: $0 [NX NY NZ [I J K]]" >&2
    exit 1
fi
for n in "$nx" "$ny" "$nz"; do
    [[ $n =~ ^[1-9][0-9]*$ ]] || { echo "Expected positive integer cell counts." >&2; exit 1; }
done
for i in "${cell[@]}"; do
    [[ $i =~ ^(0|[1-9][0-9]*)$ ]] || { echo "Expected nonnegative cell indices." >&2; exit 1; }
done

case_dir=$(cd -- "$(dirname -- "$0")" && pwd -P)
repo=$(cd -- "$case_dir/../../.." && pwd -P)
geometry="$repo/M_Boundary/M02_multimaterial_eb_geometry"
build=${ALGOPLASMA_EB_BUILD_DIR:-"$repo/.build-m02"}
out=${ALGOPLASMA_EB_OUTPUT_DIR:-"$PWD/hall_channel_results"}/"${nx}x${ny}x${nz}"
if (( ${#cell[@]} )); then out+="/cell-${cell[0]}-${cell[1]}-${cell[2]}"; fi
cmake -S "$geometry" -B "$build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" --config Release --parallel 2 --target hall_channel_case
exe="$build/hall_channel_case"
if grep -q '^CMAKE_CONFIGURATION_TYPES:' "$build/CMakeCache.txt"; then exe="$build/Release/hall_channel_case"; fi
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1 MKL_NUM_THREADS=1 NUMEXPR_NUM_THREADS=1
mkdir -p "$out"
temp=$(mktemp --suffix=.json "$out/.hall_channel.XXXXXXXX")
trap 'rm -f -- "$temp" "${temp%.json}.png"' EXIT
status=0
"$exe" "$nx" "$ny" "$nz" "${cell[@]}" > "$temp" || status=$?
if (( status != 0 && status != 3 )); then exit "$status"; fi
python3 "$case_dir/plot.py" "$temp"
mv -- "$temp" "$out/hall_channel.json"
mv -- "${temp%.json}.png" "$out/hall_channel.png"
echo "C++ data: $out/hall_channel.json"
echo "Figure: $out/hall_channel.png"
if (( status == 3 )); then echo "C++ returned no complete snapshot for the requested domain or cell." >&2; fi
exit "$status"

# 2026-12-01 18:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-01 18:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-01 18:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-01 19:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
