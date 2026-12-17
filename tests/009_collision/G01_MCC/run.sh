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
  check_failure() {
    local bytes=$1 mode=$2 message=$3 output
    if output=$("./build/test_mcc_$bytes" "$mode" 2>&1) || ! grep -Fq "G01: $message" <<<"$output"; then
      echo "FAIL: $mode (real bytes=$bytes) did not produce the expected diagnostic."
      printf '%s\n' "$output"
      exit 1
    fi
  }
  check_failure 8 outside "zero rate bound"
  check_failure 8 full "insufficient ionization capacity"
  for bytes in 4 8; do
    check_failure "$bytes" outside_next "zero rate bound"
    check_failure "$bytes" overflow_dt0 "collision frequency overflow"
    check_failure "$bytes" overflow_dt1 "collision frequency overflow"
  done
  # tau uses double precision even with four-byte default reals.
  check_failure 8 overflow_tau "collision optical depth overflow"
  echo "PASS: energy range, ionization capacity and overflow diagnostics."
fi

# 2026-12-16 16:56 +08:00 | Baisheng Wang
# 2026-12-16 19:00 +08:00 | Baisheng Wang
# 2026-12-16 19:20 +08:00 | Baisheng Wang
# 2026-12-16 20:30 +08:00 | Baisheng Wang
# 2026-12-16 21:01 +08:00 | Baisheng Wang
# 2026-12-16 21:43 +08:00 | Baisheng Wang
# 2026-12-16 22:09 +08:00 | Baisheng Wang
# 2026-12-17 11:05 +08:00 | Baisheng Wang
# 2026-12-17 14:44 +08:00 | Baisheng Wang
