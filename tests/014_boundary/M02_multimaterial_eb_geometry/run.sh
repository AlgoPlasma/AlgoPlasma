#!/usr/bin/env bash
set -euo pipefail

case_dir=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
repo_dir=$(CDPATH= cd -- "$case_dir/../../.." && pwd -P)
source_dir="$repo_dir/M_Boundary/M02_multimaterial_eb_geometry"
build_dir=${ALGOPLASMA_EB_BUILD_DIR:-"$repo_dir/.build-m02"}
if [[ "$build_dir" != /* ]]; then
    build_dir="$(pwd -P)/$build_dir"
fi

cmake -S "$source_dir" -B "$build_dir" -DCMAKE_BUILD_TYPE=Release "$@" -DBUILD_TESTING=ON
cmake --build "$build_dir" --config Release --parallel 2 \
    --target regular_cell_section_tests material_topology_getting_started hall_channel_case

export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1 MKL_NUM_THREADS=1 NUMEXPR_NUM_THREADS=1
for check in graph controls; do
    ctest --test-dir "$build_dir" -C Release --parallel 1 --output-on-failure \
        --no-tests=error -R "^cell_regular_section_double_cap_${check}$"
done

example="$build_dir/material_topology_getting_started"
if grep -q '^CMAKE_CONFIGURATION_TYPES:' "$build_dir/CMakeCache.txt"; then
    example="$build_dir/Release/material_topology_getting_started"
fi
status=0
output=$("$example" double-cap) || status=$?
printf '%s\n' "$output"
if (( status != 0 )); then
    exit "$status"
fi

expected='physical_cells=1 fragments=2 eb_faces=1 faces=11 incidences=12'
if [[ "$output" != "$expected" ]]; then
    printf 'Expected example output: %s\n' "$expected" >&2
    exit 1
fi

# At 35 mm the circle touches a grid boundary. Check the actual C++ mesh and
# the two distinct plasma neighbours of the corner wall in the exported graph.
"$(dirname -- "$example")/hall_channel_case" 4 4 4 3 3 0 | python3 -c '
import json, sys
from collections import Counter
from fractions import Fraction
result = json.load(sys.stdin)
params_mm = {k: 1000 * Fraction(v) for k, v in result["parameters_m"].items()}
if params_mm != {"a": 50, "b": 35, "c": 25, "R": 75}:
    sys.exit(f"Incorrect Hall wall parameters in mm: {params_mm}")
for axis, edges in enumerate(result["edges_m"]):
    low = 0 if axis == 2 else -70
    expected = [Fraction(low * (4-i) + 70*i, 4000) for i in range(5)]
    if list(map(Fraction, edges)) != expected:
        sys.exit(f"Incorrect Hall grid edges on axis {axis}: {edges}")
graph = result["local"]["graph"]
local_labels = {f["id"]: f["material"] for f in graph["fragments"]}
if (len(graph["fragments"]) != 2 or set(local_labels.values()) != {"plasma", "wall"} or
        len(graph["links"]) != 1 or not graph["links"][0]["eb"] or
        set(graph["links"][0]["ends"]) != set(local_labels)):
    sys.exit("Incorrect Hall corner material connectivity")
print("Hall 4^3 corner: 1 plasma fragment, 1 wall, 1 EB face")

graph = result["graph"]
if graph is None:
    sys.exit("Missing full Hall graph: " + str(result["diagnostics"]))
labels = {f["id"]: f["material"] for f in graph["fragments"]}
if Counter(labels.values()) != {"plasma": 64, "wall": 32}:
    sys.exit("Incorrect fragment counts on the full Hall mesh")
neighbours = {i: set() for i in labels}
faces = Counter()
for link in graph["links"]:
    a, b = link["ends"]
    if link["eb"] != (labels[a] != labels[b]):
        sys.exit(f"Incorrect materials across Hall face {link}")
    faces["eb" if link["eb"] else labels[a]] += 1
    if not link["eb"]:
        neighbours[a].add(b)
        neighbours[b].add(a)
if faces != {"eb": 32, "plasma": 140, "wall": 48}:
    sys.exit(f"Incorrect full Hall face counts: {faces}")
components = Counter()
unseen = set(labels)
while unseen:
    first = unseen.pop()
    components[labels[first]] += 1
    stack = [first]
    while stack:
        new = neighbours[stack.pop()] & unseen
        unseen.difference_update(new)
        stack.extend(new)
if components != {"plasma": 1, "wall": 2}:
    sys.exit(f"Incorrect connected materials on the full Hall mesh: {components}")
print("Full Hall grid: 96 fragments, 188 ordinary openings, 32 EB faces; 1 plasma and 2 wall components")
'

# The closest point in any bottom corner cell is now at r = 52.5*sqrt(2) mm.
"$(dirname -- "$example")/hall_channel_case" 8 8 8 | python3 -c '
import json, sys
graph = json.load(sys.stdin)["graph"]
for i in (0, 7):
    for j in (0, 7):
        materials = [f["material"] for f in graph["fragments"] if f["cell"] == [i, j, 0]]
        if materials != ["wall"]:
            sys.exit(f"Unexpected Hall fragments in cell {(i, j, 0)}: {materials}")
print("Hall 8^3 bottom corners: one wall fragment per cell")
'

# 2026-11-29 14:53 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-01 22:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-01 23:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-17 13:24 +0800 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-17 13:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
