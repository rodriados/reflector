#!/usr/bin/env bash
set -euo pipefail

build=$(realpath "$1")
supertuple=${2:-"$build/_deps/supertuple-src"}
cmake --build "$build" --target ReflectorPackSourceCode
cmake --install "$build" --prefix "$build/install"

cmake -S test/consumer -B "$build/test/consumer" \
  -DCMAKE_PREFIX_PATH="$build/install" \
  -DCMAKE_CXX_STANDARD=17 \
  -DPACKED_HEADER_DIR="$build" \
  -DSUPERTUPLE_INCLUDE_DIR="$supertuple/src"
cmake --build "$build/test/consumer"
ctest --test-dir "$build/test/consumer" --output-on-failure --no-tests=error
