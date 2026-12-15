#!/bin/sh
# Builds and runs the host-side firmware file tests. Needs a C compiler.
set -e
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
${CC:-cc} -std=c11 -Wall -Wextra -Werror -O1 \
    -I"$root/include" \
    "$root/src/firmware_files.c" "$here/test_firmware_files.c" \
    -o "$out/test_firmware_files"
"$out/test_firmware_files"
