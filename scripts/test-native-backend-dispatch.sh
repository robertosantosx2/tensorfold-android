#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
CC=${CC:-cc}
TMP=$(mktemp)
trap 'rm -f "$TMP"' EXIT HUP INT TERM
"$CC" -std=c11 -Wall -Wextra -Werror -I "$ROOT/app/src/main/cpp" \
  "$ROOT/tests/native_backend_dispatch_test.c" -o "$TMP"
"$TMP"
