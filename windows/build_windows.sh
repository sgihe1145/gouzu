#!/usr/bin/env bash
set -euo pipefail
# Usage: build_windows.sh DIR LLVM_ROOT MSYS2_UCRT_ROOT RUNTIME_TEMPLATE_ZIP MAKENSIS SDL2_ROOT (NSISDIR may be set)
SRC="$(cd "$(dirname "$0")/.." && pwd)"
B="$(realpath -m "$1")"; LLVM="$(realpath "$2")"; P="$(realpath "$3")"
RUNTIME_ZIP="$(realpath "$4")"; NSIS="$(realpath "$5")"
SDL="$(realpath "$6")"/x86_64-w64-mingw32
mkdir -p "$B"
MINGW_CC="$LLVM/bin/x86_64-w64-mingw32-clang" PATH="$LLVM/bin:$PATH" bash "$SRC/raid/deps.sh" windows
D="$SRC/.build/net/windows"
cd "$B"
mkdir -p runtime
unzip -oq "$RUNTIME_ZIP" -d runtime
python3 "$SRC/windows/icon.py"
"$LLVM/bin/x86_64-w64-mingw32-windres" watch.rc -O coff -o watch.o
"$LLVM/bin/x86_64-w64-mingw32-clang++" -std=c++17 -DGOUZU_RAID -DJUICE_STATIC -DSODIUM_STATIC -I"$D/include" -O2 -I"$SRC/src" -I"$SDL/include/SDL2" \
 -I"$P/include" -I"$P/include/gtk-3.0" -I"$P/include/glib-2.0" -I"$P/lib/glib-2.0/include" -I"$P/include/cairo" -I"$P/include/pango-1.0" -I"$P/include/harfbuzz" -I"$P/include/atk-1.0" -I"$P/include/gdk-pixbuf-2.0" -I"$P/include/freetype2" -I"$P/include/libpng16" -I"$P/include/pixman-1" \
 "$SRC"/src/{main,game,data,sequel_data,sequel_part2,sequel_part3,render}.cpp "$SRC/windows/audio_windows.cpp" watch.o -o runtime/gouzu.exe \
 "$D/lib/libjuice.a" "$D/lib/libsodium.a" -lws2_32 -lbcrypt -liphlpapi -L"$SDL/lib" -lSDL2 -L"$P/lib" -lgtk-3 -lgdk-3 -lpangocairo-1.0 -lpango-1.0 -lharfbuzz -latk-1.0 -lcairo-gobject -lcairo -lgdk_pixbuf-2.0 -lgio-2.0 -lgobject-2.0 -lglib-2.0 -lfontconfig -lfreetype -lshlwapi -lwinmm -limm32 -lwinhttp -ladvapi32 -lshell32 -mwindows
cp "$LLVM"/x86_64-w64-mingw32/bin/{libc++.dll,libunwind.dll} runtime/
cp "$SDL/bin/SDL2.dll" runtime/
cp "$SDL/../LICENSE.txt" runtime/SDL2-LICENSE.txt
cp "$SRC/windows/操作说明.txt" "$SRC/windows/启动游戏.bat" runtime/
cp "$SRC/raid/NETWORK-LICENSES.txt" runtime/
cp "$SRC/windows/setup.nsi" .
"$NSIS" -V3 setup.nsi
python3 - <<'PY'
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
root=Path('runtime')
with ZipFile('狗族-Windows.zip','w',ZIP_DEFLATED,compresslevel=6) as z:
    for p in sorted(root.rglob('*')):
        if p.is_file(): z.write(p,p.relative_to(root))
PY
unzip -tq '狗族-Windows.zip'
sha256sum '狗族-Windows.zip' '狗族-Windows安装程序.exe'
