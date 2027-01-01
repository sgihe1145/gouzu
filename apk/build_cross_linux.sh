#!/usr/bin/env bash
# Cross-compile from a Linux x86_64 workspace with prepared SDK/NDK and old runtime assets.
set -euo pipefail
SOURCE="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$(cd "${BUILD_DIR:?set BUILD_DIR to existing tool/work directory}" && pwd)"
NDK="$BUILD/android-ndk-r27c/toolchains/llvm/prebuilt/linux-x86_64"
H="$BUILD/headers/data/data/com.termux/files/usr"
OLD="$BUILD/old"
LIB="$BUILD/out/lib/arm64-v8a"
mkdir -p "$LIB"
bash "$SOURCE/raid/deps.sh" android
D="$SOURCE/.build/net/android"
cp "$OLD"/lib/arm64-v8a/*.so "$LIB/"
rm -f "$LIB/libgouzu.so"
"$NDK/bin/aarch64-linux-android26-clang++" -std=c++17 -DGOUZU_RAID -DJUICE_STATIC -DSODIUM_STATIC -I"$D/include" -O2 -fPIC \
  -I"$SOURCE/src" -I"$H/include" -I"$H/include/pango-1.0" -I"$H/include/cairo" \
  -I"$H/include/glib-2.0" -I"$H/lib/glib-2.0/include" -I"$H/include/harfbuzz" \
  -I"$H/include/freetype2" -I"$H/include/libpng16" -shared \
  -Wl,-z,max-page-size=16384 -Wl,-soname,libgouzu.so -Wl,--no-undefined -Wl,-rpath-link,"$LIB" \
  "$SOURCE"/src/{game,data,sequel_data,sequel_part2,sequel_part3,render}.cpp \
  "$SOURCE"/apk/{android_main,audio_android}.cpp -o "$LIB/libgouzu.so" \
  "$D/lib/libjuice.a" "$D/lib/libsodium.a" -L"$LIB" -lpangocairo-1.0 -lpango-1.0 -lcairo -lgobject-2.0 -lglib-2.0 -lfontconfig \
  -lEGL -lGLESv1_CM -laaudio -landroid -llog -lm
cd "$BUILD"
./android-14/aapt2 compile --dir "$SOURCE/apk/res" -o res.zip
./android-14/aapt2 link -o base.apk -I android-34/android.jar --manifest "$SOURCE/apk/AndroidManifest.xml" \
  -A old/assets --min-sdk-version 26 --target-sdk-version 34 res.zip
bash "$SOURCE/apk/build_dex.sh" "$BUILD/android-34/android.jar" "$BUILD/android-14/d8" "$BUILD/classes.dex"
python3 - "$SOURCE/raid/NETWORK-LICENSES.txt" <<'PY'
import sys
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
with ZipFile('base.apk') as src, ZipFile('unsigned.apk','w', ZIP_DEFLATED,compresslevel=6) as dst:
 for e in src.infolist():dst.writestr(e,src.read(e))
 dst.write("classes.dex","classes.dex")
 dst.write(sys.argv[1],"assets/NETWORK-LICENSES.txt")
 for f in sorted(Path('out/lib/arm64-v8a').glob('*.so')):dst.write(f,'lib/arm64-v8a/'+f.name)
PY
./android-14/zipalign -f 4 unsigned.apk aligned.apk
echo "Unsigned build: $BUILD/aligned.apk; use your existing authorized test signing key with apksigner, never publish keystore/password."
