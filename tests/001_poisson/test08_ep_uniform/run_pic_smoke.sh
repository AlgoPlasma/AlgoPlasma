#!/usr/bin/env bash
# Small end-to-end PIC regression. GNU Fortran, MPI and double-precision HYPRE are required.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
build=$(mktemp -d)
trap 'rm -rf -- "$build"' EXIT
export OMP_NUM_THREADS=1
mpiexec=${MPIEXEC:-mpirun}
ranks=${NPROC:-2}
bash "$root/examples/002_ep_3draz/build.sh" "$build/pic_3draz"

run_case() {
    local name=$1 method=$2 dt=$3 steps=$4 stable=$5
    local case_dir="$build/$name"
    mkdir "$case_dir"
    (
        cd "$case_dir"
        cat > input.nml <<EOF
&pic
 case_kind='cold', method='$method', nr=4, na=8, nz=8, ppc=8,
 dt=$dt, steps=$steps, sample_every=1, seed=84323, perturbation=1.e-5
/
EOF
        if ! "$mpiexec" -n "$ranks" "$build/pic_3draz" input.nml > run.log 2>&1; then
            cat run.log >&2
            exit 1
        fi
        if ! awk -v steps="$steps" -v stable="$stable" '
            /^PIC_RESULT / {
                if ($4 !~ /^[0-9.]+[Ee][+-]?[0-9]+$/ || $4+0 > 5.e-12) exit 1
                valid = 1
                completed = $2+0
            }
            END {
                if (!valid || (stable && completed != steps) || (!stable && completed >= steps)) exit 1
            }
        ' run.log; then
            cat run.log >&2
            echo "$name: unexpected step count or charge error" >&2
            exit 1
        fi
        if ! awk -F, -v stable="$stable" '
            NR == 2 { initial_rms = $9+0 }
            NR >= 2 {
                if ($4 !~ /^[[:space:]]*[+-]?[0-9.]+[Ee][+-]?[0-9]+$/ ||
                    $9 !~ /^[[:space:]]*[+-]?[0-9.]+[Ee][+-]?[0-9]+$/) {
                    bad = 1
                    exit
                }
                if (previous * ($4+0) < 0) crossings++
                previous = $4+0
                if ($9+0 > peak) peak = $9+0
            }
            END {
                if (bad || initial_rms <= 0) exit 1
                if (stable && (crossings < 2 || peak > 10*initial_rms)) exit 1
                if (!stable && peak <= 10*initial_rms) exit 1
                printf "peak/initial rms = %.5g; mode sign changes = %d\n",peak/initial_rms,crossings
            }
        ' modes.csv; then
            echo "$name: unexpected electric field history" >&2
            exit 1
        fi
        echo "PASS $name ($ranks MPI ranks)"
    )
}

# omega_p*dt is approximately 0.2 in the first pair and 4 in the second.
run_case explicit_small explicit 3.5442e-11 128 1
run_case ep_small ep 3.5442e-11 128 1
run_case explicit_large explicit 7.0884e-10 24 0
run_case ep_large ep 7.0884e-10 48 1

# 2026-12-07 00:14 +08:00 | Zhijun Zhou | edit (Codex-assisted)
# 2026-12-13 19:39 +08:00 | Zhijun Zhou | edit (Codex-assisted)
