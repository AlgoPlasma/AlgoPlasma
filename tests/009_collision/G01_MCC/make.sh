#!/usr/bin/env bash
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

# 2026-12-16 16:56 +08:00 | Baisheng Wang (Codex-assisted)
# 2026-12-16 19:00 +08:00 | Baisheng Wang (Codex-assisted)
# 2026-12-16 19:20 +08:00 | Baisheng Wang (Codex-assisted)
# 2026-12-16 21:01 +08:00 | Baisheng Wang (Codex-assisted)
# 2026-12-16 21:43 +08:00 | Baisheng Wang (Codex-assisted)

# 2026-12-16 22:09 +08:00 | Baisheng Wang (Codex-assisted)

# 2026-12-17 11:05 +08:00 | Baisheng Wang (Codex-assisted)
