#!/data/data/com.termux/files/usr/bin/bash
set -e
cd "$(dirname "$0")/.."
PREFIX=/data/data/com.termux/files/usr
mkdir -p apk_build/lib/arm64-v8a
bash "./raid/deps.sh" linux
D="./.build/net/linux"
g++ --target=aarch64-linux-android26 -std=c++17 -DGOUZU_RAID -DJUICE_STATIC -DSODIUM_STATIC -I"$D/include" -O2 -fPIC -I src -I"$PREFIX/include" $(pkg-config --cflags pangocairo fontconfig) \
  -shared -Wl,-z,max-page-size=16384 -Wl,-soname,libgouzu.so -Wl,--allow-shlib-undefined -Wl,-rpath-link,"$PREFIX/lib" \
  src/game.cpp src/data.cpp src/sequel_data.cpp src/sequel_part2.cpp src/sequel_part3.cpp src/render.cpp apk/android_main.cpp apk/audio_android.cpp \
  -o apk_build/lib/arm64-v8a/libgouzu.so \
  "$D/lib/libjuice.a" "$D/lib/libsodium.a" -L"$PREFIX/lib" -lpangocairo-1.0 -lpango-1.0 -lcairo -lgobject-2.0 -lglib-2.0 -lfontconfig \
  -L/system/lib64 -l:libEGL.so -l:libGLESv1_CM.so -l:libaaudio.so -l:libandroid.so -l:liblog.so -lm
python3 apk/bundle_libs.py
