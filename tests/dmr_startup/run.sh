#!/usr/bin/env bash
set -euo pipefail
test_dir="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$test_dir/../.." && pwd)"
build="$(mktemp -d)"
trap 'rm -rf "$build"' EXIT

"${CC:-cc}" -std=gnu11 -Wall -Wextra -Werror \
  -I"$test_dir" -I"$root/host-direct/src" \
  "$test_dir/test.c" "$root/host-direct/src/dmr_startup.c" -o "$build/test"
"$build/test"
