#!/usr/bin/env bash
# 2026-12-06 23:09 +08:00 | Zhijun Zhou | edit
set -eu

here=$(cd "$(dirname "$0")" && pwd)
poisson=$(cd "$here/../../../D_Poisson" && pwd)
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
cd "$build"
"${FC:-gfortran}" -std=f2008 -cpp -fdefault-real-8 -O0 -g -fcheck=all \
    -I"$poisson/D03_hypre_3Draz_uniform" \
    "$poisson/D08_ep_3Draz_uniform/mod_D08_ep_3Draz_uniform.f90" \
    "$here/test_ep_uniform.f90" -o test_ep_uniform
./test_ep_uniform
# 2026-12-13 19:39 +08:00 | Zhijun Zhou | edit
# 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
