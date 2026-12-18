#!/usr/bin/env bash
# Build the 3D cylindrical PIC test with GNU Fortran, MPI and double-precision HYPRE.
set -eu

if [[ $# -ne 1 ]]; then
    echo "Usage: bash build.sh /path/to/pic_3draz" >&2
    exit 2
fi
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../../.." && pwd)
output_dir=$(cd "$(dirname "$1")" && pwd)
output="$output_dir/$(basename "$1")"
fc=${MPIFC:-mpif90}
hypre_inc=${HYPRE_INC:-/usr/include/hypre}
if [[ ! -r "$hypre_inc/HYPREf.h" ]]; then
    echo "Could not find HYPREf.h in $hypre_inc. Set HYPRE_INC to the HYPRE include directory." >&2
    exit 1
fi
hypre_inc=$(cd "$hypre_inc" && pwd)
lib_flags=()
if [[ -n "${HYPRE_LIB:-}" ]]; then
    hypre_lib=$(cd "$HYPRE_LIB" && pwd)
    lib_flags=(-L"$hypre_lib" "-Wl,-rpath,$hypre_lib")
fi

a01="$root/A_Pusher/A01_Boris_3Dxyz"
d03="$root/D_Poisson/D03_hypre_3Draz_uniform"
d08="$root/D_Poisson/D08_ep_3Draz_uniform"
build=$(mktemp -d)
trap 'rm -rf -- "$build"' EXIT
cd "$build"
"$fc" -O3 -cpp -fdefault-real-8 -I"$hypre_inc" -I"$a01" -I"$d03" -I"$d08" \
    "$a01/mod_A01_Boris_3Dxyz.f90" \
    "$d03/mod_D03_hypre_3Draz_uniform.f90" \
    "$d08/mod_D08_ep_3Draz_uniform.f90" \
    "$d08/mod_D08_ep_fieldstep.f90" \
    "$here/pic_particles.f90" "$here/pic_main.f90" \
    "${lib_flags[@]}" -lHYPRE -o "$output"
printf 'Built %s\n' "$output"

# 2026-12-07 00:10 +08:00 | Zhijun Zhou | edit
# 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit
# 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
