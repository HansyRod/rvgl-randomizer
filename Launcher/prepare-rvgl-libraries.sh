#!/bin/bash
set -e

rvgl_executable=$1
cd -- "$(dirname -- "$rvgl_executable")"
ldd_output=$(LC_ALL=C ldd -- "$rvgl_executable")

# Match the Linux RVGL wrapper's three bundled-library checks for x86-64.
for library in libenet.so.7 libopenal.so.1 libunistring.so.2; do
    if [[ -e "lib/lib64/$library" ]] && grep -F -- "$library" <<< "$ldd_output" | grep -q 'not found'; then
        # The loader expands $ORIGIN to the game directory, including any spaces.
        printf '$ORIGIN/lib/lib64/%s:' "$library"
    fi
done
