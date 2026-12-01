#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

build_dir="${BUILD_DIR:-build}"
build_type="${BUILD_TYPE:-Release}"

cmake -S . -B "$build_dir" \
    -DCMAKE_BUILD_TYPE="$build_type" \
    -DCMAKE_INSTALL_PREFIX="${CMAKE_INSTALL_PREFIX:-$HOME/.local}"

cmake --build "$build_dir" -j "$(nproc)"

if [[ "${RUN_TESTS:-1}" == "1" ]]; then
    ctest --test-dir "$build_dir" --output-on-failure
fi

echo
echo "Build complete: $build_dir/omniclicker"
echo "Install with:   cmake --install $build_dir"
