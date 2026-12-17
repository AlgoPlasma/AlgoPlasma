#!/usr/bin/env bash
# Baisheng WANG (2026/12/17)
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../../.." && pwd)"

cd "${SCRIPT_DIR}"
mkdir -p build

COMMON_FLAGS=(
  -cpp
  -Wall
  -Wextra
  -fcheck=bounds
  -fdefault-real-8
  -fsanitize=address
  -fno-omit-frame-pointer
)

gfortran "${COMMON_FLAGS[@]}" -I "${REPO_ROOT}" \
  -o build/test_cross_section_loader source_f90/main.f90

gfortran "${COMMON_FLAGS[@]}" -I "${REPO_ROOT}" \
  -o build/test_cross_section_loader_too_many source_f90/test_too_many_rows.f90

# Optional MPI checks use the same module as the caller.
if [[ ${G01_MPI_TEST:-0} == 1 ]]; then
  src="$REPO_ROOT/G_Collision/G01_MCC"
  for bytes in 4 8; do
    flags=(-cpp -Wall -Wextra -fcheck=all -ffpe-trap=invalid,zero,overflow)
    if [[ $bytes == 8 ]]; then flags+=(-fdefault-real-8 -fdefault-double-8); fi
    mkdir -p "build/mod-$bytes"
    mpifort "${flags[@]}" -J"build/mod-$bytes" -I"$src" \
      "$src/mod_G01_collision.f90" source_f90/test_mcc.f90 -o "build/test_mcc_$bytes"
  done
fi
