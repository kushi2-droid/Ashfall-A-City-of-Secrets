#!/usr/bin/env bash
# Host-side verification for ASHFALL logic modules.
# Runs `make test` (gcc -std=c99 -Wall -Wextra -Werror -pedantic) and reports an honest status.
# Run from the project root (the folder containing the Makefile).
set -u

if [ ! -f Makefile ]; then
  echo "verify_host: no Makefile in $(pwd). Run from the ASHFALL project root." >&2
  exit 2
fi

if ! command -v gcc >/dev/null 2>&1; then
  echo "verify_host: gcc not found; cannot run host tests. Status stays 'Implemented'." >&2
  exit 2
fi

if make test; then
  echo "STATUS: Built + host unit tests PASSED (gcc C99). Not yet emulator- or hardware-tested."
else
  echo "STATUS: host build or tests FAILED. Do not report this as tested."
  exit 1
fi

if command -v arm-none-eabi-gcc >/dev/null 2>&1 || [ -x "${DEVKITARM:-/opt/devkitpro/devkitARM}/bin/arm-none-eabi-gcc" ]; then
  echo "devkitARM found: next run 'make rom' and inspect build/ashfall.gba in mGBA."
else
  echo "devkitARM not found: ROM build NOT attempted (install devkitPro + libgba + grit, then 'make rom')."
fi
