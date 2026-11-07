#!/usr/bin/env bash
set -euo pipefail
export PATH="/mingw64/bin:/usr/bin:$PATH"
cd "/c/Giochi/Sviluppo/Emerald HD"
test -f "upstream/mgba/CMakeLists.txt"
test -f "research/mgba_sdl_world.c"
test -x "/mingw64/bin/gcc.exe"
mkdir -p local-build/bin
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
gcc -std=c11 -D_GNU_SOURCE -O2 -Wall -Wextra -Werror -Wno-unused-function \
 -Iupstream/mgba/include -Ilocal-build/mgba/include -Iresearch/native \
 $(pkg-config --cflags sdl2) \
 research/mgba_sdl_world.c research/native/emerald_map.c research/native/emerald_world.c \
 -Llocal-build/mgba -lmgba $(pkg-config --libs sdl2) \
 -o local-build/bin/SmeraldoHD_World_HD.exe
# The controller and original/HD parity harness use the historical filename.
# Keep them on the EXACT same newly compiled HD binary, never a stale copy.
cp -f local-build/bin/SmeraldoHD_World_HD.exe local-build/bin/SmeraldoHD_World.exe
gcc -std=c11 -D_GNU_SOURCE -O2 -Wall -Wextra -Werror -Wno-unused-function \
 -Iupstream/mgba/include -Ilocal-build/mgba/include -Iresearch/native \
 $(pkg-config --cflags sdl2) \
 research/mgba_sdl_extended.c research/native/emerald_map.c \
 -Llocal-build/mgba -lmgba $(pkg-config --libs sdl2) \
 -o local-build/bin/SmeraldoHD_Experimental.exe
gcc -std=c11 -D_GNU_SOURCE -O2 -Wall -Wextra -Werror \
 -Iupstream/mgba/include -Ilocal-build/mgba/include \
 research/mgba_local_scout.c -Llocal-build/mgba -lmgba -lz \
 -o local-build/bin/mgba_local_scout.exe
# Independent read-only native ObjectEvent RAM probe (ROM via binary stdin).
gcc -std=c11 -D_GNU_SOURCE -O2 -Wall -Wextra -Werror -Wno-unused-function \
 -Iupstream/mgba/include -Ilocal-build/mgba/include -Iresearch -Iresearch/native \
 research/object_event_runtime_probe.c research/native/emerald_world.c \
 research/native/emerald_map.c -Llocal-build/mgba -lmgba \
 -o local-build/bin/object_event_runtime_probe.exe
find local-build/mgba -type f \( -iname 'libmgba.dll' -o -iname 'mgba.dll' \) -exec cp -v '{}' local-build/bin/ \;
cp /mingw64/bin/SDL2.dll local-build/bin/
for bin in local-build/bin/*.exe; do
  ldd "$bin" | awk '/=> \/mingw64\/bin\// {print $3}' | sort -u | while read -r dll; do
     if test -f "$dll"; then cp -n "$dll" local-build/bin/; fi
  done
done
echo "BUILD_OK"
ls -l local-build/bin/*.exe
