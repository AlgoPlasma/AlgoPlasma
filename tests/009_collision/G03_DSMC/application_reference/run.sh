#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# 2026-12-17 02:04 +08:00 | Yingjie Chen | Codex-assisted
set -euo pipefail

here=$(cd -- "$(dirname -- "$0")" && pwd)
module=$(cd -- "$here/../../../../G_Collision/G03_DSMC" && pwd)
python=${PYTHON:-python3}
mode=${1:-all}

usage() {
    echo "usage: bash run.sh [all|smoke|plots RESULT_DIR]" >&2
    exit 2
}
case "$mode" in
    plots) [[ $# == 2 ]] || usage
           exec "$python" "$here/plot_application.py" "$2" ;;
    all|smoke) (( $# <= 1 )) || usage ;;
    *) usage ;;
esac
if [[ $mode == all ]]; then
    "$python" -c 'import numpy, matplotlib'
fi

results=$(dirname "$here")/results
mkdir -p "$results"
out=$(mktemp -d "$results/xe-$mode.XXXXXXXX")
echo "Results: $out"
compiler=${MPICXX:-mpicxx}
launcher=${MPIEXEC:-mpiexec}
export OMP_NUM_THREADS=1
"$compiler" -std=c++20 -O2 -DOMPI_SKIP_MPICXX -DMPICH_SKIP_MPICXX -I"$module" \
    -Wall -Wextra -Wpedantic -Werror "$here"/source_cpp/*.cpp \
    "$module"/fun_G03_dsmc_{calibration,collision,model,rate,scatter}.cpp -o "$out/xe_flow"

for name in FM HS VHS VSS FM_fine VSS_fine; do
    mesh=main
    if [[ $name == *_fine ]]; then mesh=fine; fi
    mkdir "$out/$name"
    "$launcher" -n 8 "$out/xe_flow" "${name%_fine}" "$mesh" "$mode" "$out/$name"
done
if [[ $mode == all ]]; then
    "$python" "$here/plot_application.py" "$out"
fi
echo "PASS: Xe $mode ($out)"
