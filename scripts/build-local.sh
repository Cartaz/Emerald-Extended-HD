#!/usr/bin/env bash
set -Eeuo pipefail
export PATH=/mingw64/bin:/usr/bin:$PATH
cd "/c/Giochi/Sviluppo/Emerald HD"
echo "=== mGBA upstream 0.10.5 ==="
test -f upstream/mgba/CMakeLists.txt && echo 'mGBA 0.10.5 sources present'
echo "=== configure ==="
cmake -S upstream/mgba -B build/mgba -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
  -DBUILD_QT=OFF -DBUILD_SDL=OFF -DBUILD_SHARED=ON -DBUILD_STATIC=OFF \
  -DBUILD_LTO=OFF -DUSE_EPOXY=ON \
  -DBUILD_GL=OFF -DBUILD_GLES2=OFF -DBUILD_GLES3=OFF \
  -DUSE_FFMPEG=OFF -DUSE_LUA=OFF -DENABLE_SCRIPTING=OFF \
  -DUSE_EDITLINE=OFF -DUSE_LIBZIP=OFF -DUSE_SQLITE3=OFF \
  -DUSE_ELF=OFF -DUSE_LZMA=OFF -DUSE_DISCORD_RPC=OFF \
  -DBUILD_TEST=OFF -DBUILD_SUITE=OFF -DBUILD_ROM_TEST=OFF
echo "=== compile library ==="
cmake --build build/mgba --target mgba --parallel 6
echo "=== compile SmeraldoHD_World ==="
gcc -std=c11 -D_GNU_SOURCE -O2 -Wall -Wextra -Werror -Wno-unused-function \
 -Iupstream/mgba/include -Ibuild/mgba/include -Iresearch/native \
 $(pkg-config --cflags sdl2) \
 research/mgba_sdl_world.c research/native/emerald_map.c research/native/emerald_world.c \
 -Lbuild/mgba -lmgba $(pkg-config --libs sdl2) \
 -o build/SmeraldoHD_World.exe
echo "=== compile SmeraldoHD_Experimental ==="
gcc -std=c11 -D_GNU_SOURCE -O2 -Wall -Wextra -Werror -Wno-unused-function \
 -Iupstream/mgba/include -Ibuild/mgba/include -Iresearch/native \
 $(pkg-config --cflags sdl2) \
 research/mgba_sdl_extended.c research/native/emerald_map.c \
 -Lbuild/mgba -lmgba $(pkg-config --libs sdl2) \
 -o build/SmeraldoHD_Experimental.exe
mkdir -p HD_compilato_locale
cp build/SmeraldoHD_World.exe build/SmeraldoHD_Experimental.exe HD_compilato_locale/
find build/mgba -iname 'libmgba.dll' -type f -exec cp {} HD_compilato_locale/ \;
ldd build/SmeraldoHD_World.exe | awk '/=> \/mingw64\/bin\// {print $3}' | while read -r lib; do
 cp -n "$lib" HD_compilato_locale/
done
echo "=== done ==="
ls -lah HD_compilato_locale/*.exe HD_compilato_locale/*.dll
