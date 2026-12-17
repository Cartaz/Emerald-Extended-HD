#!/usr/bin/env bash
# Builds the Windows desktop hub (launcher/EmeraldHD.c). The hub resolves every
# path from its own folder, so the default output is the repository root.
# A running hub locks EmeraldHD.exe: close it first or pass another output path.
set -euo pipefail
export PATH="/mingw64/bin:/usr/bin:$PATH"
cd "$(dirname "${BASH_SOURCE[0]}")"
output="${1:-EmeraldHD.exe}"
gcc -std=c11 -O2 -Wall -Wextra -Werror -municode -mwindows \
 launcher/EmeraldHD.c -o "$output"
echo "HUB_BUILD_OK $output"
