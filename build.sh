#!/data/data/com.termux/files/usr/bin/bash
set -e
cd "$(dirname "$0")"
CXX=${CXX:-g++}
PKGS="gtk+-3.0 pangocairo fontconfig libpulse-simple libpulse sdl2"
SRCS="src/main.cpp src/game.cpp src/data.cpp src/sequel_data.cpp src/sequel_part2.cpp src/sequel_part3.cpp src/render.cpp src/audio.cpp"
CFLAGS="$(pkg-config --cflags $PKGS)"
LIBS="$(pkg-config --libs $PKGS) -lm"
bash raid/deps.sh linux
D=.build/net/linux
CFLAGS="$CFLAGS -DGOUZU_RAID -DJUICE_STATIC -DSODIUM_STATIC -I$D/include"
LIBS="$LIBS $D/lib/libjuice.a $D/lib/libsodium.a -pthread -lcurl"
mkdir -p .build
OBJS=""
echo "[build] 增量编译 狗族三部曲 ..."
for f in $SRCS; do
  obj=".build/$(basename "$f" .cpp).o"
  for dep in src/*.h raid/*.h p2p/*.h; do
    if [ "$dep" -nt "$obj" ]; then rm -f "$obj"; break; fi
  done
  if [ ! -f "$obj" ] || [ "$f" -nt "$obj" ]; then
    echo "[build] compile $f"
    $CXX -std=c++17 -O2 -I src $CFLAGS -c "$f" -o "$obj"
  fi
  OBJS="$OBJS $obj"
done
$CXX $OBJS -o gouzu $LIBS
echo "[build] 完成: ./gouzu"
