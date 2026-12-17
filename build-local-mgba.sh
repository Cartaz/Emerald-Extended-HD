#!/usr/bin/env bash
set -euo pipefail
export PATH="/mingw64/bin:/usr/bin:$PATH"
cd "$(dirname "${BASH_SOURCE[0]}")"
test -f "upstream/mgba/CMakeLists.txt"
test -f "research/mgba_sdl_world.c"
test -x "/mingw64/bin/gcc.exe"
output="${1:-local-build/bin}"
mkdir -p "$output"
cmake -S upstream/mgba -B local-build/mgba -G Ninja \
 -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
 -DBUILD_QT=OFF -DBUILD_SDL=OFF -DBUILD_SHARED=ON -DBUILD_STATIC=OFF \
 -DBUILD_LTO=OFF -DUSE_EPOXY=ON \
 -DBUILD_GL=OFF -DBUILD_GLES2=OFF -DBUILD_GLES3=OFF \
 -DUSE_FFMPEG=OFF -DUSE_LUA=OFF -DENABLE_SCRIPTING=OFF \
 -DUSE_EDITLINE=OFF -DUSE_LIBZIP=OFF -DUSE_SQLITE3=OFF \
 -DUSE_ELF=OFF -DUSE_LZMA=OFF -DUSE_DISCORD_RPC=OFF \
 -DBUILD_TEST=OFF -DBUILD_SUITE=OFF -DBUILD_ROM_TEST=OFF
cmake --build local-build/mgba --target mgba --parallel 4
# One renderer, two link variants: the game binary carries no autopilot code;
# the fieldwork binary adds joypad-only survey agents (research/hd_autopilot.h).
hd_sources="research/mgba_sdl_world.c research/native/emerald_map.c research/native/emerald_world.c
 research/native/hd_host_av.c research/native/bpei_identity.c"
for variant in "SmeraldoHD_World_HD:research/hd_autopilot_none.c" \
               "SmeraldoHD_Fieldwork:research/hd_autopilot_fieldwork.c"; do
  gcc -std=c11 -D_GNU_SOURCE -O2 -Wall -Wextra -Werror -Wno-unused-function \
   -Iupstream/mgba/include -Ilocal-build/mgba/include -Iresearch/native \
   $(pkg-config --cflags sdl2) $hd_sources "${variant#*:}" \
   -Llocal-build/mgba -lmgba $(pkg-config --libs sdl2) \
   -o "$output/${variant%%:*}.exe"
done
gcc -std=c11 -D_GNU_SOURCE -O2 -Wall -Wextra -Werror \
 -Iupstream/mgba/include -Ilocal-build/mgba/include \
 research/mgba_local_scout.c -Llocal-build/mgba -lmgba -lz \
 -o "$output/mgba_local_scout.exe"
# Independent read-only native ObjectEvent RAM probe (ROM via binary stdin).
gcc -std=c11 -D_GNU_SOURCE -O2 -Wall -Wextra -Werror -Wno-unused-function \
 -Iupstream/mgba/include -Ilocal-build/mgba/include -Iresearch -Iresearch/native \
 research/object_event_runtime_probe.c research/native/emerald_world.c \
 research/native/emerald_map.c -Llocal-build/mgba -lmgba \
 -o "$output/object_event_runtime_probe.exe"
find local-build/mgba -type f \( -iname 'libmgba.dll' -o -iname 'mgba.dll' \) -exec cp -v '{}' "$output/" \;
cp /mingw64/bin/SDL2.dll "$output/"
for bin in "$output"/*.exe; do
  ldd "$bin" | awk '/=> \/mingw64\/bin\// {print $3}' | sort -u | while read -r dll; do
     if test -f "$dll"; then cp -n "$dll" "$output/"; fi
  done
done
echo "BUILD_OK"
ls -l "$output"/*.exe
