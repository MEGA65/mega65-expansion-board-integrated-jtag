#!/bin/sh
# Builds and runs the host-side clock tests. Needs a C compiler (cc or gcc).
set -e
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
${CC:-cc} -std=c11 -Wall -Wextra -Werror -O1 \
    -I"$root/include" \
    "$root/src/clock_util.c" "$here/test_clock_util.c" \
    -o "$out/test_clock_util"
"$out/test_clock_util"
