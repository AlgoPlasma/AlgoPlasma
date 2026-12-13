#!/usr/bin/env bash
# 2026-12-06 23:11 +08:00 | Zhijun Zhou | edit (Codex-assisted)
set -eu
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
d03="$root/D_Poisson/D03_hypre_3Draz_uniform"
d08="$root/D_Poisson/D08_ep_3Draz_uniform"
build=$(mktemp -d)
trap 'rm -rf -- "$build"' EXIT
cd "$build"
lib_flags=()
if [[ -n "${HYPRE_LIB:-}" ]]; then
    lib_flags=(-L"$HYPRE_LIB" -Wl,-rpath,"$HYPRE_LIB")
fi
fc=${MPIFC:-mpif90}
"$fc" -O2 -cpp -fdefault-real-8 -fcheck=bounds \
    -I"${HYPRE_INC:-/usr/include/hypre}" -I"$d03" -I"$d08" -c \
    "$d03/mod_D03_hypre_3Draz_uniform.f90" "$d08/mod_D08_ep_3Draz_uniform.f90" \
    "$d08/mod_D08_ep_fieldstep.f90"
for test_name in test_ep_fieldstep test_ep_oscillation test_ep_reuse test_ep_nonconvergence; do
    "$fc" -O2 -fdefault-real-8 -fcheck=bounds "$here/$test_name.f90" \
        mod_D03_hypre_3Draz_uniform.o mod_D08_ep_3Draz_uniform.o mod_D08_ep_fieldstep.o \
        "${lib_flags[@]}" -lHYPRE -o "$test_name"
    "${MPIEXEC:-mpirun}" -n "${NPROC:-2}" "./$test_name"
done
# 2026-12-06 23:20 +08:00 | Zhijun Zhou | edit (Codex-assisted)
# 2026-12-06 23:49 +08:00 | Zhijun Zhou | edit (Codex-assisted)
# Contributor: Zhijun Zhou (Codex-assisted), 2026-12-13 19:37 +08:00
# 2026-12-13 19:39 +08:00 | Zhijun Zhou | edit (Codex-assisted)
