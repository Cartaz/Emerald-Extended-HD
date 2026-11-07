#!/usr/bin/env bash
set -euo pipefail
export PATH="/mingw64/bin:/usr/bin:$PATH"
cd '/c/Giochi/Sviluppo/Emerald HD'
test -f 'upstream/mgba/include/mgba/core/core.h'
test -f 'research/field_object_event_probe.h'
test -f 'local-build/mgba/libmgba.dll'
mkdir -p local-build/bin
gcc -std=c11 -D_GNU_SOURCE -O2 -Wall -Wextra -Werror -Wno-unused-function \
 -Iupstream/mgba/include -Ilocal-build/mgba/include -Iresearch -Iresearch/native \
 research/object_event_runtime_probe.c research/native/emerald_world.c \
 research/native/emerald_map.c -Llocal-build/mgba -lmgba \
 -o local-build/bin/object_event_runtime_probe.exe
echo 'READ_ONLY_ORIGINAL_OBJECT_EVENT_PROBE_BUILD_OK'
