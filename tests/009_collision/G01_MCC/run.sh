#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
cd "${SCRIPT_DIR}"

bash make.sh
./build/test_cross_section_loader

set +e
overflow_output="$(./build/test_cross_section_loader_too_many 2>&1)"
overflow_status=$?
set -e

printf '%s\n' "${overflow_output}"

if [[ ${overflow_status} -eq 0 ]]; then
  echo "FAIL: oversized cross-section table returned a zero exit status."
  exit 1
fi

if grep -q "AddressSanitizer" <<< "${overflow_output}"; then
  echo "FAIL: oversized cross-section table caused an out-of-bounds access."
  exit 1
fi

if ! grep -q "ERROR: i > Nmax in sub_G01_load_cross_section." <<< "${overflow_output}"; then
  echo "FAIL: expected oversized-table diagnostic was not printed."
  exit 1
fi

echo "PASS: oversized cross-section table rejected without an out-of-bounds access."

if [[ ${G01_MPI_TEST:-0} == 1 ]]; then
  for bytes in 4 8; do
    "./build/test_mcc_$bytes"
    mpirun -np 2 "./build/test_mcc_$bytes"
  done

  # An aborted MPI job alone does not identify the intended error.
  for mode in outside full; do
    if [[ $mode == outside ]]; then message="zero rate bound"; else message="insufficient ionization capacity"; fi
    if output=$(./build/test_mcc_8 "$mode" 2>&1) || ! grep -Fq "$message" <<<"$output"; then
      echo "FAIL: $mode did not produce the expected diagnostic."
      printf '%s\n' "$output"
      exit 1
    fi
  done
  echo "PASS: energy range and ionization capacity diagnostics."
fi

# 2026-12-16 16:56 +08:00 | Baisheng Wang (Codex-assisted)
# 2026-12-16 19:00 +08:00 | Baisheng Wang (Codex-assisted)
# 2026-12-16 19:20 +08:00 | Baisheng Wang (Codex-assisted)
# 2026-12-16 20:30 +08:00 | Baisheng Wang (Codex-assisted)
# 2026-12-16 21:01 +08:00 | Baisheng Wang (Codex-assisted)
# 2026-12-16 21:43 +08:00 | Baisheng Wang (Codex-assisted)

# 2026-12-16 22:09 +08:00 | Baisheng Wang (Codex-assisted)

# 2026-12-17 11:05 +08:00 | Baisheng Wang (Codex-assisted)
