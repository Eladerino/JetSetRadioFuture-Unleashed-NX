#!/bin/bash
# build-host.sh -- build the dk_bake host tool (cmake + make, host toolchain).
# Leaves the tool at tools/dk_bake/build/dk_bake. Incremental: a second run
# is a no-op when nothing changed. Needs cmake, make and a C/C++ compiler;
# the uam build is the slow part the first time (Mesa's GLSL front end and
# nouveau codegen, a few minutes on a laptop).
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cmake -S "$HERE" -B "$HERE/build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$HERE/build" -j 4
echo "dk_bake: $HERE/build/dk_bake"
